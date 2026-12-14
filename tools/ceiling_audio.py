"""0.46: "heard from above the club ceiling" versions of the set track and the gun/explosion sounds.

Physics, simplified:
- A ceiling slab passes low frequencies and blocks high ones (mass law, about -6 dB per octave
  above a few hundred Hz). Kick and bass come through, vocals and hats get dull.
- The slab and the attic ring at low frequencies: a small bump around 60-80 Hz.
- What reaches the listener is mostly the room sound of the club (its reverb), not the direct
  sound, so the wet part is larger and longer than in the hall version.
Usage: py -3 tools/ceiling_audio.py  (reads the dry sources outside the repo, writes into audio/)
"""
import subprocess, os, sys
import numpy as np
from scipy import signal

SR = 44100
ROOT = r"D:\Python1\DiscoDust"
SRC = r"D:\Python1\DiscoDust_src"
rng = np.random.default_rng(54)


def biquad(kind, f, q=0.707, gain_db=0.0):
    a = 10 ** (gain_db / 40)
    w = 2 * np.pi * f / SR
    cs, sn = np.cos(w), np.sin(w)
    al = sn / (2 * q)
    if kind == "peak":
        b = [1 + al * a, -2 * cs, 1 - al * a]; d = [1 + al / a, -2 * cs, 1 - al / a]
    elif kind == "lowshelf":
        s2 = 2 * np.sqrt(a) * al
        b = [a * ((a + 1) - (a - 1) * cs + s2), 2 * a * ((a - 1) - (a + 1) * cs), a * ((a + 1) - (a - 1) * cs - s2)]
        d = [(a + 1) + (a - 1) * cs + s2, -2 * ((a - 1) + (a + 1) * cs), (a + 1) + (a - 1) * cs - s2]
    elif kind == "highshelf":
        s2 = 2 * np.sqrt(a) * al
        b = [a * ((a + 1) + (a - 1) * cs + s2), -2 * a * ((a - 1) + (a + 1) * cs), a * ((a + 1) + (a - 1) * cs - s2)]
        d = [(a + 1) - (a - 1) * cs + s2, 2 * ((a - 1) - (a + 1) * cs), (a + 1) - (a - 1) * cs - s2]
    elif kind == "lowpass":
        b = [(1 - cs) / 2, 1 - cs, (1 - cs) / 2]; d = [1 + al, -2 * cs, 1 - al]
    elif kind == "highpass":
        b = [(1 + cs) / 2, -(1 + cs), (1 + cs) / 2]; d = [1 + al, -2 * cs, 1 - al]
    b, d = np.array(b) / d[0], np.array(d) / d[0]
    return b, d


def chain(x, stages):
    for st in stages:
        b, d = biquad(*st)
        x = signal.lfilter(b, d, x, axis=0)
    return x


CEILING = [("lowshelf", 110, .7, 4.0), ("peak", 72, 1.2, 3.0), ("lowpass", 1000, .7), ("lowpass", 2600, .6),
           ("highshelf", 3500, .7, -8.0)]


def impulse(rt60, length, pre=.03, ch=1):
    n = int(length * SR)
    t = np.arange(n) / SR
    env = np.exp(-6.91 * t / rt60)
    ir = rng.standard_normal((n, ch)) * env[:, None]
    ir = chain(ir, [("highpass", 120), ("lowpass", 4000, .6)])  # the room itself is darker up top
    for k, (dt, g) in enumerate([(.011, .5), (.019, .38), (.027, .3), (.041, .22)]):  # early reflections
        i = int(dt * SR)
        ir[i] += g * (1 if k % 2 == 0 else -1)
    ir = np.vstack([np.zeros((int(pre * SR), ch)), ir])
    return ir / np.sqrt((ir ** 2).sum(axis=0, keepdims=True))


def reverb(x, rt60, length, wet):
    ch = x.shape[1]
    ir = impulse(rt60, length, ch=ch)
    w = np.stack([signal.fftconvolve(x[:, c], ir[:, c]) for c in range(ch)], axis=1)
    y = np.zeros_like(w)
    y[:len(x)] = x
    return y + w * wet


def rms(x):
    return float(np.sqrt((x ** 2).mean()) + 1e-12)


def read_any(path):
    raw = subprocess.run(["ffmpeg", "-v", "error", "-i", path, "-f", "s16le", "-ac", "2", "-ar", str(SR), "-"],
                         capture_output=True, check=True).stdout
    return np.frombuffer(raw, np.int16).reshape(-1, 2).astype(np.float32) / 32768


def write_mp3(x, path):
    pcm = (np.clip(x, -1, 1) * 32767).astype(np.int16).tobytes()
    subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "s16le", "-ac", "2", "-ar", str(SR), "-i", "-",
                    "-b:a", "160k", path], input=pcm, check=True)


def wav_mono(x, path):
    import wave
    with wave.open(path, "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
        w.writeframes((np.clip(x, -1, 1) * 32767).astype(np.int16).tobytes())


def track():
    hall = read_any(os.path.join(ROOT, "audio", "tracks", "set1.mp3"))  # level reference: current hall version
    x = read_any(os.path.join(SRC, "tracks", "mixdown13.mp3"))
    y = reverb(x, 1.9, 2.6, .55)[:len(x)]
    y = chain(y, CEILING)
    y *= rms(hall) / rms(y)
    pk = np.abs(y).max()
    if pk > .98:
        y *= .98 / pk
    out = os.path.join(ROOT, "audio", "tracks", "set1_ceiling.mp3")
    write_mp3(y, out)
    print("track", out, "rms", rms(y), "peak", float(np.abs(y).max()))


def guns():
    os.makedirs(os.path.join(ROOT, "audio", "ceiling"), exist_ok=True)
    import wave
    for f in sorted(os.listdir(os.path.join(SRC, "audio_dry"))):
        with wave.open(os.path.join(SRC, "audio_dry", f)) as w:
            sr, ch = w.getframerate(), w.getnchannels()
            x = np.frombuffer(w.readframes(w.getnframes()), np.int16).astype(np.float32).reshape(-1, ch).mean(axis=1) / 32768
        if sr != SR:
            x = signal.resample_poly(x, SR, sr)
        with wave.open(os.path.join(ROOT, "audio", f)) as w:  # hall version = loudness reference
            hall = np.frombuffer(w.readframes(w.getnframes()), np.int16).astype(np.float32) / 32768
        y = reverb(x[:, None], 1.7, 2.4, .85)[:, 0]
        y = chain(y, CEILING)
        n = min(len(y), int(2.98 * SR))
        y = y[:n]
        fade = int(.25 * SR)
        y[-fade:] *= np.linspace(1, 0, fade)
        y *= rms(hall) / rms(y) * 1.1
        pk = np.abs(y).max()
        if pk > .97:
            y *= .97 / pk
        wav_mono(y, os.path.join(ROOT, "audio", "ceiling", f))
        print("gun", f, round(n / SR, 2), "s")


if __name__ == "__main__" and len(sys.argv) == 1:
    guns()
    track()


# ---- 0.50: reverb slider. Guns: dry part and echo tail in separate files, mixed live by the game
# (slider 50% = the 0.46 sound). Track: three echo levels per listening mode, the game picks one.
def split_guns():
    import wave
    for mode in ("hall", "ceiling"):
        d_dir = os.path.join(ROOT, "audio", "rev", mode, "dry"); w_dir = os.path.join(ROOT, "audio", "rev", mode, "wet")
        os.makedirs(d_dir, exist_ok=True); os.makedirs(w_dir, exist_ok=True)
        for f in sorted(os.listdir(os.path.join(SRC, "audio_dry"))):
            with wave.open(os.path.join(SRC, "audio_dry", f)) as w:
                sr, ch = w.getframerate(), w.getnchannels()
                x = np.frombuffer(w.readframes(w.getnframes()), np.int16).astype(np.float32).reshape(-1, ch).mean(axis=1) / 32768
            if sr != SR:
                x = signal.resample_poly(x, SR, sr)
            ref_path = os.path.join(ROOT, "audio", "ceiling", f) if mode == "ceiling" else os.path.join(ROOT, "audio", f)
            with wave.open(ref_path) as w:
                ref = np.frombuffer(w.readframes(w.getnframes()), np.int16).astype(np.float32) / 32768
            rt, ln, wet = (1.7, 2.4, .85) if mode == "ceiling" else (1.15, 2.2, .30)
            ir = impulse(rt, ln)[:, 0]
            tail = signal.fftconvolve(x, ir)
            n = int(2.98 * SR)
            dry = np.zeros(n); dry[:min(n, len(x))] = x[:n]
            wt = np.zeros(n); wt[:min(n, len(tail))] = tail[:n] * wet
            if mode == "ceiling":
                dry = chain(dry, CEILING); wt = chain(wt, CEILING)
            fade = int(.25 * SR)
            wt[-fade:] *= np.linspace(1, 0, fade)
            k = rms(ref) / rms(dry + wt)
            dry *= k; wt *= k
            pk = max(np.abs(dry).max(), np.abs(dry + 2 * wt).max())  # 100% slider = double echo
            if pk > .97:
                dry *= .97 / pk; wt *= .97 / pk
            last = max(int(np.nonzero(np.abs(dry) > 1e-4)[0].max()) + 1 if np.any(np.abs(dry) > 1e-4) else 1, 1)
            wav_mono(dry[:last], os.path.join(d_dir, f)); wav_mono(wt, os.path.join(w_dir, f))
        print("split", mode)


def track_levels():
    hall_ref = read_any(os.path.join(ROOT, "audio", "tracks", "set1.mp3"))
    x = read_any(os.path.join(SRC, "tracks", "mixdown13.mp3"))
    for mode, levels in (("hall", {"low": (.8, .12), "high": (1.8, .62)}), ("ceiling", {"low": (1.3, .25), "high": (2.6, 1.0)})):
        for name, (rt, wet) in levels.items():
            y = reverb(x, rt, rt * 1.4, wet)[:len(x)]
            if mode == "ceiling":
                y = chain(y, CEILING)
            y *= rms(hall_ref) / rms(y)
            pk = np.abs(y).max()
            if pk > .98:
                y *= .98 / pk
            out = os.path.join(ROOT, "audio", "tracks", f"set1_{mode}_{name}.mp3")
            write_mp3(y, out)
            print("track", out)


if __name__ == "__main__" and len(sys.argv) > 1 and sys.argv[1] == "rev":
    split_guns()
    track_levels()
