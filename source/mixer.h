// 0.50: software mixer. One waveOut stream carries the set track and every sound cue.
// Live reverb (Freeverb layout: 8 combs + 4 allpasses per channel) with a room-size control and
// two sends: the room (music, zombies, effects) and the weapons. "Above the ceiling" is a live
// filter on the master: bass passes and booms, mids and highs are blocked by the slab.
#pragma once
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mutex>
#include <thread>
#include <atomic>
#include <vector>
#include <string>
#include <cmath>

namespace mix {
constexpr int SR = 44100, FR = 1024, NB = 4;

std::vector<short> track;                // stereo interleaved, decoded once
std::atomic<bool> trackReady{false}, trackPlay{false}, running{false};
std::atomic<long long> trackPos{0};      // frame index
std::atomic<float> musicGain{1}, roomSend{.45f}, weaponSend{.6f}, roomSize{.7f};
std::atomic<bool> ceiling{true};

struct Src { const short* d; int n, pos; float gain, send; };
std::vector<Src> srcs, incoming;
std::mutex m;

struct Comb { std::vector<float> b; int i = 0; float st = 0;
  float run(float x, float fb, float damp) { float y = b[i]; st = y * (1 - damp) + st * damp; b[i] = x + st * fb; if (++i >= (int)b.size()) i = 0; return y; } };
struct AP { std::vector<float> b; int i = 0;
  float run(float x) { float y = b[i]; float o = y - x; b[i] = x + y * .5f; if (++i >= (int)b.size()) i = 0; return o; } };
Comb comb[2][8]; AP ap[2][4]; std::vector<float> pre; int preI = 0;

struct Bq { float b0, b1, b2, a1, a2, z1[2] = {}, z2[2] = {};
  float run(float x, int c) { float y = b0 * x + z1[c]; z1[c] = b1 * x - a1 * y + z2[c]; z2[c] = b2 * x - a2 * y; return y; } };
Bq ceil5[5];

Bq makeBq(int kind, float f, float q, float gdb) {
  float a = powf(10.f, gdb / 40), w = 2 * 3.14159265f * f / SR, cs = cosf(w), sn = sinf(w), al = sn / (2 * q), b[3], d[3];
  if (kind == 0) { b[0] = 1 + al * a; b[1] = -2 * cs; b[2] = 1 - al * a; d[0] = 1 + al / a; d[1] = -2 * cs; d[2] = 1 - al / a; }          // peak
  else if (kind == 1) { float s2 = 2 * sqrtf(a) * al;                                                                                     // low shelf
    b[0] = a * ((a + 1) - (a - 1) * cs + s2); b[1] = 2 * a * ((a - 1) - (a + 1) * cs); b[2] = a * ((a + 1) - (a - 1) * cs - s2);
    d[0] = (a + 1) + (a - 1) * cs + s2; d[1] = -2 * ((a - 1) + (a + 1) * cs); d[2] = (a + 1) + (a - 1) * cs - s2; }
  else if (kind == 2) { float s2 = 2 * sqrtf(a) * al;                                                                                     // high shelf
    b[0] = a * ((a + 1) + (a - 1) * cs + s2); b[1] = -2 * a * ((a - 1) + (a + 1) * cs); b[2] = a * ((a + 1) + (a - 1) * cs - s2);
    d[0] = (a + 1) - (a - 1) * cs + s2; d[1] = 2 * ((a - 1) - (a + 1) * cs); d[2] = (a + 1) - (a - 1) * cs - s2; }
  else { b[0] = (1 - cs) / 2; b[1] = 1 - cs; b[2] = (1 - cs) / 2; d[0] = 1 + al; d[1] = -2 * cs; d[2] = 1 - al; }                        // low pass
  return Bq{b[0] / d[0], b[1] / d[0], b[2] / d[0], d[1] / d[0], d[2] / d[0]};
}

void initDSP() {
  const int ct[8] = {1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617}, at[4] = {556, 441, 341, 225};
  for (int c = 0; c < 2; c++) { for (int k = 0; k < 8; k++) comb[c][k].b.assign(ct[k] + 23 * c, 0.f); for (int k = 0; k < 4; k++) ap[c][k].b.assign(at[k] + 23 * c, 0.f); }
  pre.assign(SR / 8, 0.f);
  // Same curve as tools/ceiling_audio.py: +4 dB below 110 Hz, slab ring at 72 Hz, two low passes, highs -8 dB.
  ceil5[0] = makeBq(1, 110, .7f, 4); ceil5[1] = makeBq(0, 72, 1.2f, 3); ceil5[2] = makeBq(3, 1000, .7f, 0); ceil5[3] = makeBq(3, 2600, .6f, 0); ceil5[4] = makeBq(2, 3500, .7f, -8);
}

// Mix nf stereo frames into out (float, interleaved). Shared by the live stream and the offline test.
void render(float* out, int nf) {
  { std::lock_guard<std::mutex> g(m); for (auto& s : incoming) srcs.push_back(s); incoming.clear(); }
  float size = roomSize.load(), fb = .7f + .27f * size, damp = .45f - .2f * size, rs = roomSend.load(), ws = weaponSend.load(), mg = musicGain.load();
  int preLen = int(SR * (.008f + .05f * size));
  bool playT = trackPlay.load() && trackReady.load(), ce = ceiling.load();
  long long tp = trackPos.load(); long long tn = (long long)track.size() / 2;
  for (int f = 0; f < nf; f++) {
    float dl = 0, dr = 0, send = 0;
    if (playT && tp < tn) { float l = track[2 * tp] / 32768.f * mg, r = track[2 * tp + 1] / 32768.f * mg; dl += l; dr += r; send += (l + r) * .5f * rs; tp++; }
    for (auto& s : srcs) if (s.pos < s.n) { float v = s.d[s.pos++] / 32768.f * s.gain; dl += v; dr += v; send += v * s.send; }
    // pre-delay grows with the room, then the tank
    pre[preI] = send; int rd = preI - preLen; if (rd < 0) rd += (int)pre.size(); float in = pre[rd] * .015f; if (++preI >= (int)pre.size()) preI = 0;
    float wl = 0, wr = 0;
    for (int k = 0; k < 8; k++) { wl += comb[0][k].run(in, fb, damp); wr += comb[1][k].run(in, fb, damp); }
    for (int k = 0; k < 4; k++) { wl = ap[0][k].run(wl); wr = ap[1][k].run(wr); }
    float l = dl + wl * 2.f, r = dr + wr * 2.f;
    if (ce) for (auto& q : ceil5) { l = q.run(l, 0); r = q.run(r, 1); }
    out[2 * f] = l * .45f; out[2 * f + 1] = r * .45f;
  }
  if (playT) trackPos.store(tp);
  srcs.erase(std::remove_if(srcs.begin(), srcs.end(), [](const Src& s) { return s.pos >= s.n; }), srcs.end());
}

HWAVEOUT wo = nullptr; WAVEHDR hdr[NB]; short pcm[NB][FR * 2]; HANDLE ev = nullptr; std::thread worker;
void fill(int b) {
  static float tmp[FR * 2]; render(tmp, FR);
  for (int i = 0; i < FR * 2; i++) { float x = tmp[i]; x = x > 1 ? 1 : x < -1 ? -1 : x; x = x * (1.5f - .5f * x * x); pcm[b][i] = short(x * 32000); } // soft clip
  hdr[b].dwFlags &= ~WHDR_DONE; waveOutWrite(wo, &hdr[b], sizeof(WAVEHDR));
}
bool start() {
  initDSP();
  ev = CreateEventW(nullptr, FALSE, FALSE, nullptr);
  WAVEFORMATEX f = {WAVE_FORMAT_PCM, 2, SR, SR * 4, 4, 16, 0};
  if (waveOutOpen(&wo, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { wo = nullptr; return false; }
  for (int b = 0; b < NB; b++) { hdr[b] = {}; hdr[b].lpData = (LPSTR)pcm[b]; hdr[b].dwBufferLength = FR * 4; waveOutPrepareHeader(wo, &hdr[b], sizeof(WAVEHDR)); fill(b); }
  running = true;
  worker = std::thread([] { while (running) { WaitForSingleObject(ev, 50); for (int b = 0; b < NB; b++) if (hdr[b].dwFlags & WHDR_DONE) fill(b); } });
  worker.detach();
  return true;
}
void play(const std::vector<short>& d, float gain, float send) {
  if (d.empty()) return; std::lock_guard<std::mutex> g(m);
  if (incoming.size() + srcs.size() > 48) return;
  incoming.push_back({d.data(), int(d.size()), 0, gain, send});
}

// Decode an mp3 to 44.1 kHz stereo 16-bit with Media Foundation (runs on its own thread).
bool decode(const std::wstring& path, std::vector<short>& outPcm) {
  if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) {}
  if (FAILED(MFStartup(MF_VERSION, MFSTARTUP_LITE))) return false;
  IMFSourceReader* rd = nullptr; bool ok = false;
  if (SUCCEEDED(MFCreateSourceReaderFromURL(path.c_str(), nullptr, &rd))) {
    IMFMediaType* t = nullptr; MFCreateMediaType(&t);
    t->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio); t->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
    t->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16); t->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, SR); t->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, 2);
    t->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 4); t->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, SR * 4);
    if (SUCCEEDED(rd->SetCurrentMediaType(MF_SOURCE_READER_FIRST_AUDIO_STREAM, nullptr, t))) {
      outPcm.reserve(size_t(SR) * 2 * 310);
      for (;;) { DWORD fl = 0; IMFSample* s = nullptr;
        if (FAILED(rd->ReadSample(MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, nullptr, &fl, nullptr, &s))) break;
        if (fl & MF_SOURCE_READERF_ENDOFSTREAM) { if (s) s->Release(); ok = true; break; }
        if (!s) continue; IMFMediaBuffer* b = nullptr;
        if (SUCCEEDED(s->ConvertToContiguousBuffer(&b))) { BYTE* p; DWORD n; if (SUCCEEDED(b->Lock(&p, nullptr, &n))) { outPcm.insert(outPcm.end(), (short*)p, (short*)(p + n)); b->Unlock(); } b->Release(); }
        s->Release(); }
    }
    t->Release(); rd->Release();
  }
  MFShutdown();
  return ok && outPcm.size() > SR;
}
}  // namespace mix
