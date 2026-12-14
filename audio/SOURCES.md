# Звуки DISCO MORTIS

Все файлы нарезаны из бесплатных бандлов Sonniss GDC Game Audio (royalty-free, коммерческое использование без указания автора разрешено; запрещено использовать для обучения ИИ). Лицензия: https://sonniss.com/gdc-bundle-license/ (копия PDF в бандле).

Скачивались выборочно (tools/pick_sonniss.py через торренты Sonniss), нарезка — tools/make_sounds.py.

| Файл | Что в игре | Источник (бандл / студия / файл) |
|---|---|---|
| snap.wav | Пистолет | GDC 2020 · Super Thump — Weapons of World War II Designed · Pistol Luger Shot X5 |
| drive.wav | Калаш | GDC 2018 · Pole Position — Indoor Gun Acoustics · AK47 catacombs burst |
| slam.wav | Дробовик | GDC 2024 · Dramatic Cat — Saiga-12 · DESIGNED Single Shot Core Long |
| launch.wav | РПГ | GDC 2018 · SoundMorph — Steampunk Weapons · Rocket Launcher Shot 04 |
| ion.wav | Плазма | GDC 2020 · PMSFX — Sci-Fi Gunnery · Weapon 4_4 Futuristic |
| flare.wav | Ракетница | GDC 2024 · BluezoneCorp — Steampunk Weapon · flare shot explosion 003 |
| burst.wav | Взрыв | GDC 2024 · David Dumais — Explosion SFX · Medium Realistic Explosion 15 |
| impact0–2.wav, hit.wav | Попадание по гостю | GDC 2015 · Soundopolis Gore Toolkit HD · Punch Spurt Blood; GDC 2026 · Epic Stock Media Halloween · Gore Splat 01; GDC 2015 · Timothy McHugh Gorification · impact blood squirt 104 |
| voice0–3.wav | Крики гостей | GDC 2016 · Bottle Rocket Fx Scream · Grunt Pain Male, Scream Frightened Male, Gasp Quick Female; GDC 2026 · Epic Stock Media · Female Dying High Grunt |
| level.wav | Новый уровень | GDC 2026 · Epic Stock Media Anime Game · Power Up Bright 05 |
| choose.wav | Выбор бонуса | GDC 2026 · Cinematic Sound Design · Accept Boing Crunch |
| pickup.wav | Подбор | GDC 2026 · Cinematic Sound Design · Ting Coins |
| ice.wav | Лёд | GDC 2026 · Epic Stock Media Tower Defense · Skill Freeze Shatter 03 |
| sweep.wav | Клининг-машина | GDC 2026 · Epic Stock Media Tower Defense · Robot Motor Servo 04 |

## 0.26
- step0–3: Tovusound, Edward Foleyart Collection Add-On Extended Footsteps — 015_Foley_Footsteps_Asphalt_Boot_Walk_Fast_Run_Jog_Close (GDC 2017).
- growl0–2: Coll Anderson, Monster Zombie Vocal — EFX SD Aggressive Zombie 32 C (GDC).
- growl3–4: Coll Anderson — EFX SD Rage Monster 13 B (GDC). growl5: EFX SD Aggressive Zombie 02 C (GDC).
- growl6: SmartSoundFX, Monsters — ZOMBIE Idle 04 (GDC 2020).
- growl7: MatiasMacSD, INFECTED ZONE — ZombieVocalizationsGeneral_003 (GDC 2016).
- growl8–9: 344 Audio, Zombie Specimens Vol. 2 — Test Subject 2 12, Test Subject 4 05 (GDC 2023).

## 0.27
- drive (Калашников): FLYSOUND, AK-74 — AKSD0813 AK-74 spot A close burst 03 rounds (GDC 2020), последний выстрел очереди с хвостом, фильтр выше 7 кГц срезан.

## 0.34
- burst (взрыв): два слоя — BluezoneCorp, Detonation - Explosion — Bluezone_BC0277_explosion_urban_004_02 (GDC 2023) + Shapeforms Audio, Sci-Fi Weapons Cyberpunk Arsenal — EXPLDsgn_Explosion Rumble Distorted_07 (GDC 2023, низ до 900 Гц). Сборка — tools/mix_sounds.py.
- ion (плазма): Async Audio, Sci-Fi Blaster — Blast Laser 4 (GDC 2020), 0,06–0,75 с.

## 0.37
Все — Sonniss GDC Game Audio Bundle (royalty-free, коммерческое использование). Сборка — tools/mix_sounds37.py.
- gren (граната вблизи): Mortar Explosion 08 + Stefano Cremona DeepExplosion02 (GDC 2020, низ до 500 Гц).
- grendull (граната вдали): те же слои через фильтр ниже 650/300 Гц.
- bomb (фугас): Stefano Cremona BigExplosion02 + DeepExplosion02 (низ до 160 Гц), GDC 2020.
- pop (бомбочки кассеты): BluezoneCorp explosion_mortar_002_01 (GDC 2023), фильтр ниже 2,2 кГц.
- ignite, flame (напалм): Gregor Quendel, Designed Fire — Large, ignition 03; Burst, evolving 34.
- shield (стекло): SoundMorph, Future Weapons 3 — Shield_03.
- shatter (стекло бьётся): Soundopolis Glass_Break_Pane_702T_Fienup_005 + BluezoneCorp BC0275 rubble_glass_010.
- clank (модуль моста): SoundBits Metal_Plate_Hit_02_06.
- girder (пуля в ферму): Kopeikin, steel bulkhead hit low 01.
- collapse (пролёт падает): Kopeikin, dry rusty metal impact with collapse 08.
- swish (бросок): Mechanical Wave, Fast Action Swish_HW 05.
- roll (каток): Sound Ex Machina, Metallic ball rolling on concrete 02.
- thud (каток бьёт): Soundrangers, boulder_impact_on_stones_14.

## 0.38 Gore (DiscoDust)

Звуки (Sonniss GDC Game Audio Bundle, royalty-free, коммерческое использование разрешено):
- thud0.wav — Gamemaster Audio, Punch Sound Pack: punch_general_body_impact_03
- thud1.wav — The Chris Alan, Hand-to-Hand Combat: Body Hits - Deep Punch 02
- thud2.wav — Red Libraries, Bodyfall: RL_bodyfall_Concrete_Generic_Feet_Mid_Mono_Med_Impact_02
- squelch.wav — Epic Stock Media, Tower Defense Game: Hit Blood Spill Splat Wood Impact Light Hit Squelch Small Thump 03

Модели и текстуры в props.dat (CC0):
- Poly Haven (polyhaven.com, CC0): sofa_02, coffee_table_round_01, metal_stool_02, wine_bottles_01, brass_goblets.
- OpenGameArt «3D dungeon debris – gibs» и «skull and bones» 1–2 (CC0); текстуры органики 3dtextures.me organic-matter-001 (CC0), сердце и лёгкие — Scribe (CC0).

Модели Sketchfab (лицензия Sketchfab Free Standard — коммерческое использование в игре разрешено, сами файлы не распространяем; CC BY — с указанием автора):
- Бластер — «1p87 valdai weapon sight», Diamonddogkz (Free Standard)
- Калаш — «SUPRESSOR WEAPON», TerMaty (@TermalDarknough) (Free Standard)
- Ракетница — «Sci-Fi Weapon Automatic Rifle Gun Halo Inspired», BlackHawk0512 (Free Standard)
- Гранатомёт — «Pestilence - Weapon (Hand-painted version)», Rookster (Free Standard)
- Огнемёт — «Ork Loota Plasma Deffgun For Xcom2 Mod», Black Bladder (@IronGroin) (Free Standard)
- Хилка — «Small bottle», shuvalov.di (Free Standard)
- Портал — «Time Machine», vertexmonster (Free Standard)
- Керхер — «forklift IBEE Corp model 2403-97», Gwenaël Hervé (@Gwenael_Herve), CC BY 4.0
- Барная стойка — «Bar counter American Diner v1», Skapeloff, CC BY 4.0

Персонажи Mixamo (Adobe, royalty-free для игр, исходники не распространяем): The Boss, Prisoner B Styperek, Sporty Granny, Jackie, Girlscout T Masuyama, Ortiz.

Музыка сета: tracks/set1.mp3 — трек автора игры (Mixdown 13), с лёгким эхом клуба (реверберация 0,8 с, без низа, 17%). Дропы: 0:30,49 и 3:33,35, обрыв баса 2:01,47.
