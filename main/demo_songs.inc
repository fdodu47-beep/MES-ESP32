/*
 * Die vier Demo-Songs (eingebunden in demo.c). Schreibweise der Patterns: siehe demo.h.
 * Drums laufen als Sound B im Split unter dem Splitpunkt (Split 24, +3 Oktaven: Noten 36–59 kommen an).
 * Eine Drum-Zeile wiederholt sich nach ihrer eigenen Länge; so tragen lange Zeilen Fills und Becken.
 */

#define R2(x)  x " " x
#define R4(x)  R2(x) " " R2(x)
#define R8(x)  R4(x) " " R4(x)
#define R16(x) R8(x) " " R8(x)
#define DOT16  "................"
#define DOT32  DOT16 DOT16
#define DOT64  DOT32 DOT32
#define DOT128 DOT64 DOT64
#define DOT112 DOT64 DOT32 DOT16

/* ================================================================== */
/* 1  Night Circuit – Berliner Schule, 120 BPM, d-Moll                 */
/*    Sound A Sequenzer (Poly VA, über dem Split), Sound B Streicher   */
/*    bzw. Solo-Lead (darunter, +3/+4 Oktaven). Sequenzen werden wie   */
/*    früher am Keyboard parallel transponiert.                        */
/* ================================================================== */
#define NC_SEQ1  "D2! A2 D3 F3 A3 F3 D3 A2 D2! A2 D3 E3 F3 E3 C3 A2"
#define NC_SEQ1B "D2! D3 A2 D3 F3 D3 A3 D3 C3! D3 A2 D3 G3 F3 E3 C3"
#define NC_SEQ2  "A4? D5 F5? E5 D5? C5"
#define NC_PAD   "D3+F3+A3+C4:64"
#define NC_PADS  "D3+A3+C4+E4:64"
#define NC_LEAD  "A4:8 ~C5:4 D5:4 | F5:12 E5:4 | D5:8 C5:4 A4:4 | ~C5:16 |" \
                 "D5:4 F5:4 A5:8 | G5:8 F5:4 E5:4 | F5:8 E5:4 C5:4 | D5:16"
#define NC_FX    {P_DLY_MIX, 0.2f}, {P_DLY_TIME, 0.375f}, {P_DLY_FB, 0.4f}, {P_REV_MIX, 0.1f}, {P_REV_SIZE, 0.6f}, \
                 {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.25f}
#define NC_SEQA  ENG_VA, "Pluck", {{P_VOLUME, 1.0f}, {P_CUTOFF, 400}, {P_RESO, 0.55f}, {P_FLT_ENV, 3.0f}, {P_FENV_D, 0.18f}, \
                 {P_AENV_D, 0.35f}, {P_AENV_R, 0.25f}, NC_FX, DEND}
/* Abschnitte zu 4 Takten: Sequenz, Gegensequenz und Fläche parallel transponiert (d, c, b, c bzw. d, f, c, d) */
#define NC_Q(s1, s2, pd, t, c0, c1) {.bars = 4, .scene = -1, .p = {s1, s2, pd}, .tr = {t, t, t}, .au = {{P_CUTOFF, c0, c1}}}

static const dscene_t s_nc_scenes[] = {
    {NC_SEQA, ENG_STR, "Ensemble Pad", {{ST_ATTACK, 1.5f}, {ST_RELEASE, 2.5f}, {ST_PHASER, 0.5f}, {ST_TONE, 2400}, DEND}, 34, 3, 0.85f},
    {NC_SEQA, ENG_MONO, "Vibrato Lead", {DEND}, 34, 4, 1.0f},
};
static const dsect_t s_nc_sects[] = {
    {.bars = 8, .scene = 0, .p = {NC_SEQ1, NULL, NC_PAD}, .au = {{P_CUTOFF, 150, 600}, {P_RESO, 0.45f, 0.6f}}},
    NC_Q(NC_SEQ1, NULL, NC_PAD, 0, 600, 750),   NC_Q(NC_SEQ1, NULL, NC_PAD, -2, 750, 900),
    NC_Q(NC_SEQ1, NULL, NC_PAD, -4, 900, 1100), NC_Q(NC_SEQ1, NULL, NC_PAD, -2, 1100, 1300),
    NC_Q(NC_SEQ1, NC_SEQ2, NC_PADS, 0, 1300, 1500), NC_Q(NC_SEQ1, NC_SEQ2, NC_PADS, 3, 1500, 1300),
    NC_Q(NC_SEQ1, NC_SEQ2, NC_PADS, -2, 1300, 1100), NC_Q(NC_SEQ1, NC_SEQ2, NC_PADS, 0, 1100, 900),
    {.bars = 8, .scene = 1, .p = {NC_SEQ1, NC_SEQ2, NULL, NC_LEAD}, .au = {{P_CUTOFF, 900, 1300}, {P_FENV_D, 0.18f, 0.3f}}},
    {.bars = 8, .scene = -1, .p = {NC_SEQ1B, NC_SEQ2, NULL, NC_LEAD}, .au = {{P_CUTOFF, 1300, 1800}, {P_FENV_D, 0.3f, 0.18f}}},
    {.bars = 8, .scene = 0, .p = {NC_SEQ1B, NULL, NC_PAD}, .au = {{P_CUTOFF, 1800, 260}, {P_RESO, 0.55f, 0.82f}}},
    NC_Q(NC_SEQ1, NC_SEQ2, NC_PADS, 0, 260, 700),  NC_Q(NC_SEQ1, NC_SEQ2, NC_PADS, -2, 700, 1100),
    NC_Q(NC_SEQ1B, NC_SEQ2, NC_PADS, -4, 1100, 1600), NC_Q(NC_SEQ1B, NC_SEQ2, NC_PADS, -2, 1600, 2200),
    {.bars = 4, .scene = -1, .p = {NC_SEQ1, NULL, NC_PAD}, .au = {{P_CUTOFF, 2200, 300}, {P_VOLUME, 1.0f, 0.f}}},
};

/* ================================================================== */
/* 2  Mandala – Progressive Goa/Trance, 138 BPM, e-Moll (phrygisch)    */
/*    Sound A Poly VA für rollenden Bass und Linien, Sound B Drums.    */
/* ================================================================== */
#define MD_BASS  R4(". E2 E2 E2")
#define MD_BASSF ". E2 E2 E2 . E2 E2 E2 . E2 E2 E2 . F2 E2 D2"
#define MD_BASS4 MD_BASS " " MD_BASS " " MD_BASS " " MD_BASSF
#define MD_ARP1  "E4 B4 E5 B4 F5 B4 E5 B4 E4 B4 E5 B4 G5 F5 E5 B4"
#define MD_ARP2  "E5 G5 B5 G5 E5 F5 B5 F5 E5 G5 C6 G5 B5 F5 E5 D5"
#define MD_THEME "E5:4 G5:4 B5:6 A5:2 | G5:4 F5:4 E5:8 | C5:4 E5:4 G5:6 F5:2 | E5:4 D5:4 B4:8 |" \
                 "E5:4 G5:4 B5:6 C6:2 | B5:4 A5:4 G5:8 | A5:4 G5:4 F5:4 D5:4 | E5:16"
#define MD_PADS  "E3+B3+E4+G4:32 C3+G3+C4+E4:16 D3+A3+D4+F#4:16 E3+B3+E4+G4:32 C3+G3+C4+E4:16 B2+F#3+B3+D#4:16"
#define MD_K     "K X...X...X...X..."
#define MD_INTRO "#" MD_K ";O ..x...x...x...x."
#define MD_BEAT  "#" MD_K ";O ..x...x...x...x.;H x.oxx.oxx.oxx.ox;C ....o.......o..."
#define MD_BEATC MD_BEAT ";Y X" DOT64 DOT64 DOT64 DOT64 DOT64 DOT64 DOT64 "..............................................................."
#define MD_FILL  "#K X...X...X.......;S ........o.o.xxXX;O ..x...x........."
#define MD_BRK   "#H " DOT64 DOT64 DOT64 DOT32 "x.x.x.x.x.x.x.x.xxxxxxxxxxxxxxxx;" \
                 "S " DOT64 DOT64 DOT64 DOT32 "o...o...o...o...o.o.o.o.xxxxXXXX"
#define MD_VA    ENG_VA, "Saw Bass"
#define MD_FX    {P_DLY_MIX, 0.14f}, {P_DLY_TIME, 0.326f}, {P_DLY_FB, 0.35f}, {P_REV_MIX, 0.06f}, {P_REV_SIZE, 0.5f}
#define MD_KIT   ENG_DRUM, "Kit 909", {{D_KICK_DECAY, 0.35f}, {D_KICK_PUNCH, 0.7f}, {D_OH_DECAY, 0.25f}, DEND}, 24, 3, 1.0f

static const dscene_t s_md_scenes[] = {
    {MD_VA, {{P_VOLUME, 1.0f}, {P_OSC2_SEMI, 12}, {P_OSC_MIX, 0.35f}, {P_CUTOFF, 400}, {P_RESO, 0.45f}, {P_FLT_ENV, 2.5f},
             {P_FENV_D, 0.12f}, {P_FENV_S, 0}, {P_AENV_D, 0.18f}, {P_AENV_S, 0.2f}, {P_AENV_R, 0.06f}, {P_DRIVE, 0.2f}, MD_FX, DEND}, MD_KIT},
    {ENG_VA, "Trance Saw", {{P_VOLUME, 0.6f}, {P_CUTOFF, 800}, {P_AENV_A, 0.4f}, {P_AENV_R, 0.9f}, {P_DLY_MIX, 0.2f}, {P_DLY_TIME, 0.326f},
                            {P_DLY_FB, 0.4f}, {P_REV_MIX, 0.12f}, {P_REV_SIZE, 0.6f}, DEND}, MD_KIT},
};
static const dsect_t s_md_sects[] = {
    {.bars = 4, .scene = 0, .p = {"#" MD_K}},
    {.bars = 4, .scene = -1, .p = {MD_INTRO, MD_BASS4}, .au = {{P_CUTOFF, 150, 400}}},
    {.bars = 8, .scene = -1, .p = {MD_BEATC, MD_BASS4}, .au = {{P_CUTOFF, 400, 700}}},
    {.bars = 16, .scene = -1, .p = {MD_BEAT, MD_BASS4, MD_ARP1}, .au = {{P_CUTOFF, 700, 1400}, {P_RESO, 0.45f, 0.7f}}},
    {.bars = 7, .scene = -1, .p = {MD_BEATC, MD_BASS4, MD_ARP2}, .au = {{P_CUTOFF, 1400, 2000}}},
    {.bars = 1, .scene = -1, .p = {MD_FILL, MD_BASSF, MD_ARP2}, .au = {{P_CUTOFF, 2000, 600}}},
    {.bars = 16, .scene = 1, .p = {MD_BRK, NULL, NULL, MD_THEME, MD_PADS}, .au = {{P_CUTOFF, 500, 3000}}},
    {.bars = 16, .scene = 0, .p = {MD_BEATC, MD_BASS4, MD_ARP1, MD_THEME}, .au = {{P_CUTOFF, 900, 1600}, {P_RESO, 0.6f, 0.75f}}},
    {.bars = 16, .scene = -1, .p = {MD_BEATC, MD_BASS4, MD_ARP2, MD_THEME}, .au = {{P_CUTOFF, 1600, 2400}}},
    {.bars = 8, .scene = -1, .p = {MD_BEAT, MD_BASS4, MD_ARP1}, .au = {{P_CUTOFF, 2400, 300}, {P_VOLUME, 1.0f, 0.45f}}},
};

/* ================================================================== */
/* 3  Basalt Echo – Electro-Dub, 116 BPM, f-Moll                        */
/*    Sound A Akkord-Stabs (Poly DCO bzw. FM-Piano) mit Dub-Echo,      */
/*    Sound B Drums (Electro-Beat, lange Bassdrum als Bass).             */
/* ================================================================== */
#define BE_STAB(c)  ".. " c " ......... " c " ... "
#define BE_FM9  "F2+Ab3+C4+Eb4+G4"
#define BE_DB9  "Db2+F3+Ab3+C4+Eb4"
#define BE_EB6  "Eb2+G3+Bb3+C4+F4"
#define BE_CHORDS BE_STAB(BE_FM9) BE_STAB(BE_FM9) BE_STAB(BE_FM9) BE_STAB(BE_FM9) \
                  BE_STAB(BE_DB9) BE_STAB(BE_DB9) BE_STAB(BE_EB6) BE_STAB(BE_EB6)
#define BE_MEL   ".:8 C5:2 Eb5:2 F5:4 | .:4 Ab5:2 G5:2 F5:4 Eb5:4 | .:8 C5:2 Eb5:2 F5:2 G5:2 | Eb5:8 C5:8 |" \
                 ".:8 F5:2 Ab5:2 C6:4 | .:4 Bb5:2 Ab5:2 F5:4 Eb5:4 | .:4 G5:4 F5:4 Eb5:4 | F5:16"
#define BE_EP    "F3+Ab3+C4+Eb4:16 F3+Ab3+C4+Eb4:16 F3+Ab3+C4+Eb4:16 F3+Ab3+C4+Eb4:16 " \
                 "Db3+F3+Ab3+C4:16 Db3+F3+Ab3+C4:16 Eb3+G3+Bb3+D4:16 Eb3+G3+Bb3+D4:16"
#define BE_K     "K X.....X...X.......X...X.....X."
#define BE_BEAT  "#" BE_K ";C ....X.......X...;H x.xox.xox.xox.xo;R ......o.......o.....o.........o."
#define BE_BEATC BE_BEAT ";Y X" DOT64 DOT64 DOT64 DOT64 DOT64 DOT64 DOT64 "..............................................................."
#define BE_BEATB BE_BEAT ";B ..........o...........o.....o."
#define BE_INTRO "#H x.xox.xox.xox.xo;R ......o.......o."
#define BE_DUB   "#K X.......X.......;R ......x.......x.....x........o.."
#define BE_FX(fb) {P_DLY_MIX, 0.3f}, {P_DLY_TIME, 0.388f}, {P_DLY_FB, fb}, {P_REV_MIX, 0.1f}, {P_REV_SIZE, 0.55f}, {P_REV_DAMP, 0.6f}
#define BE_KIT   ENG_DRUM, "Kit 808", {{D_KICK_TUNE, 44}, {D_KICK_DECAY, 0.75f}, {D_KICK_LVL, 0.7f}, {D_HH_TONE, 8000}, {D_HH_LVL, 0.55f}, {D_RIM_LVL, 0.8f}, DEND}, 24, 3, 0.85f

static const dscene_t s_be_scenes[] = {
    {ENG_DCO, "DCO Stab", {{P_VOLUME, 1.0f}, {J_CUTOFF, 700}, {J_ENV, 0.45f}, {J_RESO, 0.35f}, {J_D, 0.28f}, {J_R, 0.2f},
                           {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.4f}, BE_FX(0.5f), DEND}, BE_KIT},
    {ENG_FM, "E-Piano", {{P_VOLUME, 1.0f}, {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.4f}, BE_FX(0.45f), DEND}, BE_KIT},
};
static const dsect_t s_be_sects[] = {
    {.bars = 8, .scene = 0, .p = {BE_INTRO, BE_CHORDS}, .au = {{J_CUTOFF, 300, 700}}},
    {.bars = 16, .scene = -1, .p = {BE_BEATC, BE_CHORDS}, .au = {{J_CUTOFF, 700, 1400}}},
    {.bars = 8, .scene = -1, .p = {BE_DUB, BE_CHORDS}, .au = {{P_DLY_FB, 0.5f, 0.78f}, {J_CUTOFF, 1400, 500}, {P_DLY_MIX, 0.3f, 0.42f}}},
    {.bars = 16, .scene = -1, .p = {BE_BEATC, BE_CHORDS, BE_MEL}, .au = {{J_CUTOFF, 600, 1300}, {P_DLY_FB, 0.6f, 0.5f}, {P_DLY_MIX, 0.36f, 0.3f}}},
    {.bars = 16, .scene = 1, .p = {BE_BEATB, NULL, BE_EP, BE_MEL}},
    {.bars = 12, .scene = 0, .p = {BE_BEATC, BE_CHORDS}, .au = {{J_CUTOFF, 900, 1800}, {P_DLY_FB, 0.5f, 0.7f}}},
    {.bars = 4, .scene = -1, .p = {NULL, BE_STAB(BE_FM9) ".:16"}, .au = {{J_CUTOFF, 1200, 400}}},
};

/* ================================================================== */
/* 4  Glass Garden – Ambient, 72 BPM, D-Dur                            */
/*    Sound A Mallets (über dem Split), Sound B Streicher (darunter, +2 Oktaven) */
/* ================================================================== */
#define GG_PADA  "D3+A3+C#4+F#4:16 B2+F#3+A3+D4:16 G2+D3+B3+F#4:16 A2+E3+B3+D4:16"
#define GG_DRONE "D2:16 B1:16 G1:16 A1:16"
#define GG_ARPA  "D4:2 A4:2 C#5:2 F#5:2 E5:2 C#5:2 A4:2 F#4:2 | B3:2 F#4:2 A4:2 D5:2 C#5:2 A4:2 F#4:2 D4:2 |" \
                 "G3:2 D4:2 F#4:2 B4:2 A4:2 F#4:2 D4:2 B3:2 | A3:2 E4:2 B4:2 D5:2 E5:2 D5:2 B4:2 E4:2"
#define GG_MELA  "F#5:6 E5:2 C#5:4 A4:4 | B4:6 C#5:2 D5:4 F#5:4 | E5:8 D5:4 B4:4 | A4:12 .:4 |" \
                 "F#5:6 A5:2 F#5:4 E5:4 | D5:6 E5:2 F#5:4 A5:4 | B5:8 A5:4 F#5:4 | E5:16"
#define GG_PADB  "G2+D3+B3+F#4:16 A2+E3+F#3+C#4:16 F#2+C#3+A3+E4:16 B2+F#3+A3+D4:16 " \
                 "E2+B2+G3+F#4:16 G2+D3+B3+F#4:16 A2+E3+A3+D4:16 A2+E3+A3+C#4:16"
#define GG_ARPB  ".:2 G4:2 B4:2 D5:2 .:2 F#5:2 D5:2 B4:2 | .:2 A4:2 C#5:2 E5:2 .:2 F#5:2 E5:2 C#5:2 |" \
                 ".:2 F#4:2 A4:2 C#5:2 .:2 E5:2 C#5:2 A4:2 | .:2 F#4:2 B4:2 D5:2 .:2 F#5:2 D5:2 B4:2 |" \
                 ".:2 E4:2 G4:2 B4:2 .:2 F#5:2 B4:2 G4:2 | .:2 G4:2 B4:2 D5:2 .:2 F#5:2 D5:2 B4:2 |" \
                 ".:2 A4:2 D5:2 E5:2 .:2 A5:2 E5:2 D5:2 | .:2 A4:2 C#5:2 E5:2 .:2 A5:2 E5:2 C#5:2"
#define GG_MELB  "B4:2 D5:2 F#5:4 E5:2 D5:2 B4:4 | C#5:2 E5:2 F#5:4 E5:4 C#5:4 | A4:2 C#5:2 E5:4 F#5:2 E5:2 C#5:4 |" \
                 "D5:8 C#5:4 B4:4 | G5:2 F#5:2 E5:4 B4:4 F#5:4 | D5:2 B4:2 G4:4 A4:2 B4:2 D5:4 |" \
                 "E5:4 D5:4 B4:4 A4:4 | C#5:8 E5:4 A5:4"
#define GG_PADO  "D3+A3+C#4+F#4:32 G2+D3+B3+F#4:16 D3+A3+E4+F#4:16"
#define GG_ARPO  "D4:4 A4:4 C#5:4 F#5:4 | D4:4 A4:4 C#5:4 E5:4 | G3:4 D4:4 F#4:4 B4:4 | D4:4 A4:4 E5:4 .:4"
#define GG_MELO  "A5:8 F#5:8 | E5:8 D5:8 | B4:8 A4:8 | D5:16"
#define GG_FX    {P_DLY_MIX, 0.2f}, {P_DLY_TIME, 0.625f}, {P_DLY_FB, 0.4f}, {P_REV_MIX, 0.14f}, {P_REV_SIZE, 0.7f}, \
                 {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.3f}
#define GG_STR   ENG_STR, "Ensemble Strings", {{ST_ATTACK, 1.2f}, {ST_RELEASE, 2.5f}, {ST_PHASER, 0.4f}, {ST_TONE, 2500}, DEND}, 51, 2, 1.0f

static const dscene_t s_gg_scenes[] = {
    {ENG_PLUCK, "Vibraphone", {{P_VOLUME, 1.0f}, {PL_TREMOLO, 0.35f}, GG_FX, DEND}, GG_STR},
    {ENG_PLUCK, "Kalimba",    {{P_VOLUME, 1.0f}, GG_FX, DEND}, GG_STR},
    {ENG_PLUCK, "Harp",       {{P_VOLUME, 1.0f}, GG_FX, DEND}, GG_STR},
};
static const dsect_t s_gg_sects[] = {
    {.bars = 4, .scene = 0, .p = {NULL, GG_PADA, GG_DRONE}, .au = {{P_VOLUME, 0.3f, 1.0f}}},
    {.bars = 8, .scene = -1, .p = {GG_ARPA, GG_PADA, GG_DRONE}},
    {.bars = 8, .scene = -1, .p = {GG_ARPA, GG_PADA, GG_DRONE, GG_MELA}},
    {.bars = 8, .scene = 1, .p = {GG_ARPB, GG_PADB, NULL, GG_MELB}},
    {.bars = 8, .scene = 2, .p = {GG_ARPA, GG_PADA, GG_DRONE, GG_MELA}},
    {.bars = 4, .scene = 0, .p = {GG_ARPO, GG_PADO, "D2:64", GG_MELO}},
};

/* ================================================================== */
static const dsong_t s_songs[] = {
    {"Night Circuit", "Berlin School", "Poly VA + String Machine + Mono 3-OSC", 120, 0.f, 6.f, s_nc_scenes, COUNT(s_nc_scenes),
     {{TA, 100, 60}, {TA, 62, 45}, {TB, 85, 100}, {TB, 100, 95}, {TA, 100, 90}}, s_nc_sects, COUNT(s_nc_sects)},
    {"Mandala", "Progressive Goa", "Poly VA + Drums", 138, 0.f, 4.f, s_md_scenes, COUNT(s_md_scenes),
     {{TB, 100, 50}, {TA, 118, 55}, {TA, 66, 50}, {TA, 84, 100}, {TA, 80, 95}}, s_md_sects, COUNT(s_md_sects)},
    {"Basalt Echo", "Electro-Dub", "Poly DCO + FM 4-OP + Drums", 116, 0.08f, 6.f, s_be_scenes, COUNT(s_be_scenes),
     {{TB, 100, 50}, {TA, 90, 60}, {TA, 80, 100}, {TA, 85, 80}, {TA, 100, 90}}, s_be_sects, COUNT(s_be_sects)},
    {"Glass Garden", "Ambient", "Saiten & Mallets + String Machine", 72, 0.f, 8.f, s_gg_scenes, COUNT(s_gg_scenes),
     {{TA, 84, 100}, {TB, 112, 100}, {TB, 88, 100}, {TA, 124, 100}, {TA, 100, 100}}, s_gg_sects, COUNT(s_gg_sects)},
};
