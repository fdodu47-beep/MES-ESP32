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
/* 1  Neon Drive – Synthwave, 100 BPM, a-Moll (Am F C G)               */
/* ================================================================== */
#define ND_PAD   "A3+C4+E4:16 A3+C4+F4:16 G3+C4+E4:16 G3+B3+D4:16"
#define ND_B(r, o) r " . " r " . " o " . " r " . " r " . " r " . " o " . " r " ."
#define ND_BASS  ND_B("A1", "A2") " " ND_B("F1", "F2") " " ND_B("C2", "C3") " " ND_B("G1", "G2")
#define ND_A(a, b, c, d, e) R2(a " " b " " c " " d " " e " " d " " c " " b)
#define ND_ARP_G ND_A("G3", "B3", "D4", "G4", "B4")
#define ND_ARP   ND_A("A3", "C4", "E4", "A4", "C5") " " ND_A("A3", "C4", "F4", "A4", "C5") " " \
                 ND_A("G3", "C4", "E4", "G4", "C5") " " ND_ARP_G
#define ND_STAB(c) c ":6 " c ":6 " c ":4"
#define ND_STABS ND_STAB("A3+C4+E4") " " ND_STAB("A3+C4+F4") " " ND_STAB("G3+C4+E4") " " ND_STAB("G3+B3+D4")
#define ND_LEAD  "A4:3 C5:3 E5:2 D5:4 C5:2 B4:2 | C5:6 A4:2 F4:4 A4:4 | G4:3 C5:3 E5:2 G5:4 E5:4 | D5:8 B4:4 D5:4 |" \
                 "E5:3 A5:3 G5:2 E5:4 C5:2 D5:2 | C5:6 A4:2 C5:4 F5:4 | E5:3 G5:3 E5:2 C5:4 G4:4 | D5:6 B4:2 G4:8"
#define ND_KICK4 "K X...x...X...x..."
#define ND_BEAT  "#" ND_KICK4 ";S ....X.......X...;C ....o.......o...;H xoxoxoxoxoxoxoxo"
#define ND_BEATC ND_BEAT ";Y X" DOT64 DOT32 DOT16 "..............."
#define ND_FILL  "#K X...x...X.......;S ....X...x.x.xXXX;T ........o.o.....;H xoxoxoxo........"
#define ND_INTRO "#" ND_KICK4 ";H ..o...o...o...x."
#define ND_HATS  "#H ..o...o...o...o.;R ............g..."

static const dscene_t s_nd_scenes[] = {
    {ENG_DCO, "PWM Pad", {{P_VOLUME, 0.40f}, {P_REV_MIX, 0.32f}, {P_REV_SIZE, 0.8f}, {P_DLY_MIX, 0.14f}, {P_DLY_TIME, 0.45f},
                          {P_DLY_FB, 0.35f}, {J_CUTOFF, 1200}, DEND},
     ENG_DRUM, "Electro Punch", {{D_SN_DECAY, 0.2f}, {D_HH_LVL, 0.45f}, DEND}, 24, 3, 0.85f},
    {ENG_DCO, "Poly Brass", {{P_VOLUME, 1.0f}, {J_CUTOFF, 800}, {J_ENV, 0.45f}, {J_R, 0.3f}, {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.4f},
                             {P_DLY_MIX, 0.13f}, {P_DLY_TIME, 0.45f}, {P_DLY_FB, 0.3f}, {P_REV_MIX, 0.2f}, {P_REV_SIZE, 0.75f},
                             {P_VEL_SENS, 0.6f}, DEND},
     ENG_DRUM, "Electro Punch", {{D_SN_DECAY, 0.2f}, {D_HH_LVL, 0.45f}, DEND}, 24, 3, 0.85f},
};
static const dsect_t s_nd_sects[] = {
    {.bars = 4, .scene = 0, .p = {NULL, NULL, ND_PAD}, .au = {{J_CUTOFF, 500, 1600}}},
    {.bars = 4, .scene = -1, .p = {ND_INTRO, NULL, ND_PAD}, .au = {{J_CUTOFF, 1600, 2600}}},
    {.bars = 7, .scene = 1, .p = {ND_BEAT, ND_BASS, NULL, NULL, ND_ARP}},
    {.bars = 1, .scene = -1, .p = {ND_FILL, ND_B("G1", "G2"), NULL, NULL, ND_ARP_G}},
    {.bars = 16, .scene = -1, .p = {ND_BEATC, ND_BASS, ND_STABS, ND_LEAD}},
    {.bars = 4, .scene = 0, .p = {ND_HATS, NULL, ND_PAD}, .au = {{J_CUTOFF, 2600, 700}}},
    {.bars = 4, .scene = -1, .p = {ND_INTRO, NULL, ND_PAD}, .au = {{J_CUTOFF, 700, 2600}}},
    {.bars = 7, .scene = 1, .p = {ND_BEAT, ND_BASS, NULL, NULL, ND_ARP}},
    {.bars = 1, .scene = -1, .p = {ND_FILL, ND_B("G1", "G2"), NULL, NULL, ND_ARP_G}},
    {.bars = 16, .scene = -1, .p = {ND_BEATC, ND_BASS, ND_STABS, ND_LEAD}},
    {.bars = 4, .scene = 0, .p = {"#Y X" DOT32 DOT16 "...............", NULL, "A2+A3+C4+E4:64"}, .au = {{J_CUTOFF, 2600, 400}}},
};

/* ================================================================== */
/* 2  Acid Rain – Acid House, 124 BPM, a-Moll                          */
/* ================================================================== */
#define AR_LINE1 "A1 . A2! A1 C2 A1 ~A2 G1 A1! . A1 D2 ~E2 A1 G2! A1 |" \
                 "A1 . A2! A1 C2 A1 ~C3 A2 G1! . A1 D#2 ~E2 G1 A2! ~A1"
#define AR_LINE2 "A1 A2 ~A1 C3! A1 . G2 A1 ~E2 A1 A2! . D2 ~D#2 E2 G2 |" \
                 "A1 . A2! A1 C3 A1 ~G2 A2 A1! . E2 ~G2 A2 ~C3 A1 G1"
#define AR_KICK  "K X...X...X...X..."
#define AR_INTRO "#" AR_KICK ";H ..x...x...x...x."
#define AR_FULL  "#" AR_KICK ";C ....X.......X...;H x..gx..gx..gx..g;O ..x...x...x...x.;R " DOT64 DOT32 DOT16 "...........o..o."
#define AR_FULLC AR_FULL ";Y X" DOT64 DOT32 DOT16 "..............."
#define AR_ROLL  "#" AR_KICK ";S o...o...o.o.o.o.oooooooxxxxxXXXX;H ..x...x...x...x."
#define AR_BREAK "#H ..x...x...x...x.;R ........o......o"
#define AR_PADS  "A2+E3+A3+C4:32 F2+C3+F3+A3:16 G2+D3+G3+B3:16"

static const dscene_t s_ar_scenes[] = {
    {ENG_ACID, "Acid Classic", {{P_VOLUME, 0.8f}, {A_CUTOFF, 300}, {P_DLY_MIX, 0.12f}, {P_DLY_TIME, 0.363f}, {P_DLY_FB, 0.35f},
                                {P_REV_MIX, 0.07f}, DEND},
     ENG_DRUM, "Kit 909", {DEND}, 24, 3, 1.3f},
    {ENG_STR, "Space Strings", {{P_VOLUME, 0.78f}, {P_DLY_MIX, 0.25f}, {P_DLY_TIME, 0.363f}, {P_REV_MIX, 0.4f}, DEND},
     ENG_DRUM, "Kit 909", {DEND}, 24, 3, 1.3f},
};
static const dsect_t s_ar_sects[] = {
    {.bars = 8, .scene = 0, .p = {AR_INTRO}},
    {.bars = 8, .scene = -1, .p = {AR_INTRO, AR_LINE1}, .au = {{A_CUTOFF, 150, 350}, {A_RESO, 0.7f, 0.8f}}},
    {.bars = 8, .scene = -1, .p = {AR_FULL, AR_LINE1}, .au = {{A_CUTOFF, 350, 700}, {A_ENVMOD, 0.4f, 0.7f}}},
    {.bars = 8, .scene = -1, .p = {AR_FULL, AR_LINE1}, .au = {{A_CUTOFF, 700, 1500}, {A_RESO, 0.8f, 0.9f}}},
    {.bars = 8, .scene = -1, .p = {AR_FULL, AR_LINE2}, .au = {{A_CUTOFF, 1500, 900}}},
    {.bars = 8, .scene = 1, .p = {AR_BREAK, NULL, AR_PADS}},
    {.bars = 6, .scene = 0, .p = {AR_INTRO, AR_LINE1}, .au = {{A_CUTOFF, 200, 1200}, {A_RESO, 0.75f, 0.92f}}},
    {.bars = 2, .scene = -1, .p = {AR_ROLL, AR_LINE1}, .au = {{A_CUTOFF, 1200, 2500}}},
    {.bars = 8, .scene = -1, .p = {AR_FULLC, AR_LINE2}, .au = {{A_CUTOFF, 2500, 1200}, {A_ENVMOD, 0.9f, 0.6f}}},
    {.bars = 8, .scene = -1, .p = {AR_FULL, AR_LINE1}, .au = {{A_CUTOFF, 1200, 2200}, {A_DECAY, 0.5f, 0.3f}}},
    {.bars = 8, .scene = -1, .p = {AR_INTRO, AR_LINE1}, .au = {{A_CUTOFF, 900, 200}, {P_VOLUME, 0.8f, 0.3f}}},
};

/* ================================================================== */
/* 3  Pixel Quest – Chiptune, 140 BPM, C-Dur, am Ende D-Dur           */
/* ================================================================== */
#define PQ_O(a, b)  a " . " b " . " a " . " b " . "
#define PQ_OCT(a, b) PQ_O(a, b) PQ_O(a, b)
#define PQ_C  "C5/E5/G5"
#define PQ_AM "A4/C5/E5"
#define PQ_F  "F4/A4/C5"
#define PQ_G  "G4/B4/D5"
#define PQ_E  "G#4/B4/E5"
#define PQ_A  "A4/C#5/E5"
#define PQ_A_BASS PQ_OCT("C2", "C3") PQ_OCT("A1", "A2") PQ_OCT("F1", "F2") PQ_OCT("G1", "G2") \
                  PQ_OCT("C2", "C3") PQ_OCT("A1", "A2") PQ_O("F1", "F2") PQ_O("G1", "G2") PQ_OCT("C2", "C3")
#define PQ_A_ARP  R16(PQ_C) " " R16(PQ_AM) " " R16(PQ_F) " " R16(PQ_G) " " R16(PQ_C) " " R16(PQ_AM) " " \
                  R8(PQ_F) " " R8(PQ_G) " " R16(PQ_C)
#define PQ_A_LEAD "E5:2 G5:2 C6:4 B5:2 G5:2 E5:4 | A5:4 G5:2 E5:2 C5:4 E5:4 | F5:2 A5:2 C6:4 A5:2 F5:2 A5:4 |" \
                  "G5:6 F5:2 E5:2 D5:2 B4:4 | E5:2 G5:2 C6:4 D6:2 C6:2 G5:4 | A5:2 C6:2 E6:4 D6:2 C6:2 A5:4 |" \
                  "F5:2 A5:2 C6:4 B5:2 A5:2 G5:2 D5:2 | C6:8 .:4 G5:2 E5:2"
#define PQ_B_BASS PQ_OCT("A1", "A2") PQ_OCT("F1", "F2") PQ_OCT("C2", "C3") PQ_OCT("G1", "G2")
#define PQ_B_ARP  R16(PQ_AM) " " R16(PQ_F) " " R16(PQ_C) " " R16(PQ_G)
#define PQ_B_LEAD "A5 . A5 . C6 . A5 . E5:4 G5:4 | F5 . F5 . A5 . F5 . C5:4 F5:4 | E5 . G5 . C6 . E6 . D6:4 C6:4 |" \
                  "B5:4 A5:4 G5:4 D5:4 | A5 . A5 . C6 . A5 . E6:4 D6:4 | C6 . A5 . F5 . A5 . C6:4 F6:4 |" \
                  "E6:4 D6:4 C6:4 G5:4 | B5:2 C6:2 D6:4 G5:8"
#define PQ_16(a, b) R4(a " " a " " b " " a)
#define PQ_BR_BASS PQ_16("A1", "A2") " " PQ_16("E1", "E2") " " PQ_16("A1", "A2") " " PQ_16("E1", "E2") " " \
                   PQ_16("F1", "F2") " " PQ_16("G1", "G2") " " PQ_16("A1", "A2") " " PQ_16("A1", "A2")
#define PQ_BR_ARP  R16(PQ_AM) " " R16(PQ_E) " " R16(PQ_AM) " " R16(PQ_E) " " R16(PQ_F) " " R16(PQ_G) " " R16(PQ_A) " " R16(PQ_A)
#define PQ_BR_LEAD "E5:16 G#5:16 A5:16 B5:16 C6:16 D6:16 C#6:16 E6:16"
#define PQ_END_BASS PQ_OCT("F1", "F2") PQ_OCT("G1", "G2") "C2:8 .:8 C2!:2 .:14"
#define PQ_END_ARP  R16(PQ_F) " " R16(PQ_G) " " R16("C5/E5/G5/C6") " .:16"
#define PQ_END_LEAD "A5:4 B5:4 C6:4 D6:4 | E6:8 D6:4 B5:4 | C6:16 | C5+E5+G5+C6!:2 .:14"
#define PQ_SN7  "....X.......X..."
#define PQ_BEAT "#K X.....x.X.......;S " PQ_SN7 PQ_SN7 PQ_SN7 PQ_SN7 PQ_SN7 PQ_SN7 PQ_SN7 "....X...x.x.XXXX;H x.x.x.x.x.x.x.x."
#define PQ_BEATC PQ_BEAT ";Y X" DOT64 DOT32 DOT16 "..............."
#define PQ_INTRO "#H " DOT32 "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.;S " DOT32 DOT16 "........x.x.XXXX"
#define PQ_BRIDGE "#K X..X..X.X..X..X.;S ....X.......X...;U ............x.x.;H x.x.x.x.x.x.x.x."
#define PQ_ENDDR "#K X.....x.X.......X.....x.X.......X..............." DOT16 ";S ....X.......X.......X.......X..." DOT16 DOT16 \
                 ";H x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x..............." DOT16 ";Y X" DOT32 "..............." "X..............."

static const dscene_t s_pq_scenes[] = {
    {ENG_CHIP, "Chip Lead", {{P_VOLUME, 0.56f}, {CH_R, 0.04f}, {CH_VIB, 0.3f}, {P_DLY_MIX, 0.16f}, {P_DLY_TIME, 0.321f},
                             {P_DLY_FB, 0.3f}, {P_REV_MIX, 0.1f}, DEND},
     ENG_DRUM, "Tight Kit", {DEND}, 24, 3, 1.5f},
};
static const dsect_t s_pq_sects[] = {
    {.bars = 4, .scene = 0, .p = {PQ_INTRO, NULL, R16(PQ_C) " " R16(PQ_AM) " " R16(PQ_F) " " R16(PQ_G)}},
    {.bars = 8, .scene = -1, .p = {PQ_BEATC, PQ_A_BASS, PQ_A_ARP, PQ_A_LEAD}},
    {.bars = 8, .scene = -1, .p = {PQ_BEAT, PQ_A_BASS, PQ_A_ARP, PQ_A_LEAD}},
    {.bars = 8, .scene = -1, .p = {PQ_BEATC, PQ_B_BASS, PQ_B_ARP, PQ_B_LEAD}},
    {.bars = 8, .scene = -1, .p = {PQ_BEAT, PQ_B_BASS, PQ_B_ARP, PQ_B_LEAD}},
    {.bars = 8, .scene = -1, .p = {PQ_BRIDGE, PQ_BR_BASS, PQ_BR_ARP, PQ_BR_LEAD}},
    {.bars = 8, .scene = -1, .p = {PQ_BEATC, PQ_A_BASS, PQ_A_ARP, PQ_A_LEAD}, .tr = {0, 2, 2, 2}},
    {.bars = 8, .scene = -1, .p = {PQ_BEAT, PQ_A_BASS, PQ_A_ARP, PQ_A_LEAD}, .tr = {0, 2, 2, 2}},
    {.bars = 8, .scene = -1, .p = {PQ_BEATC, PQ_B_BASS, PQ_B_ARP, PQ_B_LEAD}, .tr = {0, 2, 2, 2}},
    {.bars = 4, .scene = -1, .p = {PQ_ENDDR, PQ_END_BASS, PQ_END_ARP, PQ_END_LEAD}, .tr = {0, 2, 2, 2}},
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
#define GG_FX    {P_DLY_MIX, 0.28f}, {P_DLY_TIME, 0.625f}, {P_DLY_FB, 0.45f}, {P_REV_MIX, 0.45f}, {P_REV_SIZE, 0.9f}, \
                 {P_CHORUS_MODE, 1}, {P_CHORUS_MIX, 0.3f}
#define GG_STR   ENG_STR, "Ensemble Strings", {{ST_ATTACK, 1.2f}, {ST_RELEASE, 2.5f}, {ST_PHASER, 0.4f}, {ST_TONE, 2500}, DEND}, 51, 2, 0.7f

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
    {"Neon Drive", "Synthwave", "Poly DCO + Drums", 100, 0.f, 5.f, s_nd_scenes, COUNT(s_nd_scenes),
     {{TB, 100, 50}, {TA, 92, 55}, {TA, 76, 92}, {TA, 104, 95}, {TA, 70, 60}}, s_nd_sects, COUNT(s_nd_sects)},
    {"Acid Rain", "Acid House", "Acid Bass + String Machine + Drums", 124, 0.06f, 4.f, s_ar_scenes, COUNT(s_ar_scenes),
     {{TB, 100, 50}, {TA, 100, 55}, {TA, 85, 95}, {TA, 100, 90}, {TA, 100, 90}}, s_ar_sects, COUNT(s_ar_sects)},
    {"Pixel Quest", "Chiptune", "Chiptune + Drums", 140, 0.f, 3.f, s_pq_scenes, COUNT(s_pq_scenes),
     {{TB, 95, 50}, {TA, 88, 50}, {TA, 58, 100}, {TA, 100, 90}, {TA, 100, 90}}, s_pq_sects, COUNT(s_pq_sects)},
    {"Glass Garden", "Ambient", "Saiten & Mallets + String Machine", 72, 0.f, 8.f, s_gg_scenes, COUNT(s_gg_scenes),
     {{TA, 66, 100}, {TB, 90, 100}, {TB, 70, 100}, {TA, 100, 100}, {TA, 100, 100}}, s_gg_sects, COUNT(s_gg_sects)},
};
