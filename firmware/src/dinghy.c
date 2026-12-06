/* SPDX-License-Identifier: GPL-3.0-only */
/* ARP WAV (light): a minimal, instinctive synth for the FM-1, built on Dinghy. No presets, no saves: switch on, turn the knobs.
 * This is ARP WAV without its third voice (DFX): nothing else has changed.
 *
 *   PRESETS             two voices, left to right: ARP, WAV (the keys, the knobs and the volume act on that voice)
 *   KEYS (all 27)       ARP: the keys you hold are arpeggiated; with REC on, the chord you play latches.
 *                       WAV: a bass played by hand; with REC on, 64 steps are recorded and loop.
 *   KNOB 1..4           ARP  delay, range, cutoff, rush
 *                       WAV  env mod, decay, reso, cutoff
 *   ALGORITHM           volume of the voice     MASTER  the original master volume     SELECT  the tempo (BPM)
 *   REC / PLAY / EDIT   record the voice / play-stop / delete the last record      OCT- / OCT+  the octave of ARP and WAV
 *   HOME                delete the whole track, every knob back to its start (the echoes die away)
 *
 * Integers only (no FPU, no libgcc). The tables are in acid_tables.h. */
#define APP_NAME "ARP WAV"
static void app_idle(void) {}
#define LCD_IDLE app_idle
#include "platform.c"
#include "acid_tables.h"
#define KEY0 53u                                /* key 0 = F3 */
#define NP 64u                                  /* parameters: ARP 0..11, WAV 12..23, SEQ 48..59 (the other slots are free) */

/* ---- tables for the final voices (made once, by script): tanh, drive gain, drive loudness */
static const int16_t TANHQ[257] = {0,512,1024,1535,2045,2555,3063,3570,4075,4578,5079,5577,6073,6566,7056,7542,8025,8505,8980,9452,9919,10382,10840,11294,11742,12186,12625,13058,13486,13908,14325,14737,15142,15542,15936,16324,16706,17081,17451,17815,18173,18524,18869,19208,19541,19868,20189,20503,20812,21114,21411,21701,21986,22264,22537,22804,23065,23320,23570,23815,24053,24287,24515,24738,24955,25168,25375,25578,25775,25968,26156,26339,26518,26693,26863,27029,27190,27348,27501,27650,27796,27937,28075,28210,28340,28468,28592,28712,28829,28943,29054,29162,29267,29369,29469,29565,29659,29750,29839,29925,30009,30090,30169,30246,30321,30393,30464,30532,30599,30663,30726,30787,30846,30903,30959,31013,31066,31117,31166,31215,31261,31306,31350,31393,31435,31475,31514,31552,31588,31624,31658,31692,31725,31756,31787,31817,31845,31873,31900,31927,31952,31977,32001,32024,32047,32069,32090,32111,32131,32150,32169,32187,32205,32222,32239,32255,32270,32286,32300,32315,32328,32342,32355,32367,32380,32391,32403,32414,32425,32435,32446,32455,32465,32474,32483,32492,32500,32508,32516,32524,32531,32539,32546,32553,32559,32565,32572,32578,32583,32589,32595,32600,32605,32610,32615,32619,32624,32628,32633,32637,32641,32645,32648,32652,32656,32659,32662,32666,32669,32672,32675,32677,32680,32683,32685,32688,32690,32693,32695,32697,32699,32701,32703,32705,32707,32709,32711,32713,32714,32716,32717,32719,32720,32722,32723,32725,32726,32727,32728,32730,32731,32732,32733,32734,32735,32736,32737,32738,32739,32740,32740,32741,32742,32743,32744,32744,32745};
static const uint16_t DRVG[128] = {159,164,173,184,196,210,225,241,258,276,294,314,334,355,376,398,421,444,468,492,517,542,568,594,621,648,676,704,732,761,790,820,850,880,911,942,974,1006,1038,1071,1103,1137,1170,1204,1238,1273,1308,1343,1378,1414,1450,1486,1523,1560,1597,1634,1672,1710,1748,1787,1825,1864,1904,1943,1983,2023,2063,2104,2145,2186,2227,2268,2310,2352,2394,2437,2479,2522,2565,2608,2652,2696,2740,2784,2828,2873,2918,2963,3008,3053,3099,3145,3191,3237,3283,3330,3377,3424,3471,3519,3566,3614,3662,3710,3758,3807,3856,3905,3954,4003,4053,4102,4152,4202,4252,4303,4353,4404,4455,4506,4557,4608,4660,4712,4764,4816,4868,4920};
static const uint16_t CMPDG[128] = {594,575,555,535,516,496,476,457,437,418,398,378,359,339,319,300,280,276,272,268,264,259,255,251,247,243,239,235,231,227,222,218,214,213,213,212,211,210,209,208,207,206,206,205,204,203,202,201,200,200,200,200,200,200,200,200,200,200,200,200,200,200,200,200,200,200,200,200,200,199,199,199,199,199,198,198,198,198,197,197,197,197,198,198,199,199,200,200,200,201,201,202,202,203,203,203,204,204,204,205,205,205,205,205,206,206,206,206,206,207,207,207,207,208,209,209,210,211,211,212,213,213,214,214,215,216,216,217};
static const uint16_t RUSHQ[128] = {256,256,256,256,256,256,257,257,257,257,258,258,259,259,260,260,261,262,262,263,264,265,266,267,268,269,270,271,273,274,275,277,278,280,281,283,285,287,288,290,292,294,296,299,301,303,305,308,310,313,315,318,321,323,326,329,332,335,338,341,345,348,351,355,358,362,365,369,373,376,380,384,388,392,396,401,405,409,414,418,423,427,432,437,442,447,452,457,462,467,472,477,483,488,494,499,505,511,517,523,528,535,541,547,553,559,566,572,579,585,592,599,606,613,620,627,634,641,648,656,663,670,678,686,693,701,709,717};   /* the soft RUSH: the ARP's 16th gets shorter, very slowly at first, up to 2.8 times faster */

/* ---- shared with the audio ISR: one writer each (docs/RULES.md) */
static volatile uint32_t a_mask;                /* latched ARP keys: bit k = key k */
static volatile uint32_t seq_cur = 255u;        /* the key the arpeggiator plays now (for the LEDs) */
static volatile uint32_t a_run = 1, a_mode;
static volatile uint32_t step_len = 6014u, gate_len = 3608u;   /* frames per 16th, frames the ARP gate stays open */
static volatile int32_t octv[7];                /* octave of each voice, -1..1 */
static volatile uint32_t P[NP] = {50, 0, 30, 45, 0, 0, 0, 0, 0, 0, 0, 0, 80, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 127, 0, 0, 0, 0, 0, 0, 0,
                                  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 50, 0, 30, 45, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
static volatile uint32_t VOL[7] = {127, 127, 127, 127, 127, 127, 127};   /* ARP, WAV, (5 unused), SEQ */
static volatile uint32_t h_evt;                 /* HOME was pressed: the echoes are left to die away slowly */
static volatile uint32_t a_restart;             /* a chord began from nothing: restart the bar */
static volatile uint32_t b_inc, b_trig;
static volatile int32_t b_gate;
static volatile uint32_t b_lit_ms[16], a_lit_ms[16];   /* the screen: when a bass square / an arp square last sounded (fm1_ms) */
/* SEQ: the notes are written by the main loop, played by the ISR */
static volatile uint8_t sq[16], sqk[16];        /* note (with octave), key (for the LED) */
static volatile uint32_t sqn, sqc, sqrun;       /* steps written, the box under the cursor, playing */
static volatile uint32_t q_evt, q_inc, q_hold, q_restart;   /* a key was heard in EDIT, its pitch, still held, PLAY pressed */
static volatile uint32_t q_cur = 255u, q_idx = 255u;   /* (and q_pend: the key heard last, main loop only) */        /* the key / the box playing now */
static volatile uint32_t q_gate = 3608u;        /* frames the SEQ gate stays open (STRETCH) */

static const uint32_t INC_C9[12] = {            /* MIDI 120..131 (C9..B9); lower octaves shift right */
    815363807u, 863847862u, 915214929u, 969636441u, 1027294024u, 1088380105u,
    1153098554u, 1221665363u, 1294309365u, 1371273005u, 1452813141u, 1539201906u};
static uint32_t note_inc(uint32_t note) { return INC_C9[note % 12u] >> (10u - note / 12u); }

/* ---- the sound */
typedef struct { int32_t low, band; } svf_t;

static int32_t svf(svf_t *s, int32_t in, int32_t f, int32_t q)   /* Chamberlin state-variable low-pass */
{
    int32_t high;
    s->low += (int32_t)(((int64_t)f * s->band) >> 15);
    high = in - s->low - (int32_t)(((int64_t)q * s->band) >> 15);
    s->band += (int32_t)(((int64_t)f * high) >> 15);
    if (s->band > 262143) s->band = 262143; else if (s->band < -262143) s->band = -262143;
    if (s->low > 262143) s->low = 262143; else if (s->low < -262143) s->low = -262143;
    return s->low;
}

static int32_t soft(int32_t x)                  /* cubic soft clip: x - x^3 / 3 */
{
    int32_t t;
    if (x > 32767) x = 32767; else if (x < -32767) x = -32767;
    t = (int32_t)(((int64_t)x * x) >> 15);
    t = (int32_t)(((int64_t)t * x) >> 15);
    return x - ((t * 10923) >> 15);
}

static int32_t resq(uint32_t r)                 /* damping: nearly flat up to the middle, then it squeals */
{
    int32_t r2 = (int32_t)((r * r) >> 7);       /* 0..126 */
    return 52000 - r2 * 388;
}
static int32_t env2(int32_t e)                  /* a sharper pluck: the envelope squared, 0..126 */
{
    int32_t x = e >> 8;
    return (x * x) >> 7;
}
static int32_t vlim(int32_t x)                  /* clean up to 12000; only the rare peaks above are rounded off (a tanh, no distortion below) */
{
    int32_t a = x < 0 ? -x : x, uq, u2, th;
    if (a < 12000) return x;
    uq = (a - 12000) * 4096 / 14000; if (uq > 12288) uq = 12288;
    u2 = (uq * uq) >> 12;
    th = uq * ((27 * 4096 + u2) >> 3) / ((27 * 4096 + 9 * u2) >> 3);
    if (th > 4096) th = 4096;
    a = 12000 + ((14000 * th) >> 12);
    return x < 0 ? -a : a;
}
static int32_t ez(uint32_t v) { return EZ[v > 127u ? 127u : v]; }   /* every effect knob starts gently and takes over little by little */

/* ---- CLEAN: the ARP is never saturated. Its level is set so that it never reaches the limiter; the limiter (instant attack, slow release: a gain, not a distortion) only catches the rare peak.
 * tclip: the delay lines are linear up to 24000, past that they round off smoothly, so the echoes ring without a trace of distortion. */
#define FOLDC(f) ((f) < 32u ? 16970 + (int32_t)(9230u * (32u - (f)) * (32u - (f)) / 961u) : 16970)   /* the level kept equal as the fold grows (measured) */
#define PULSEC(d) 46500                         /* and as the throb takes the level down (measured) */
#define ARP_K0 1600                             /* the ARP's level at the lowest cutoff (x 1/262144, with the voice volume) */
#define ARP_K1 576                              /* how much quieter it is made as the cutoff opens: as loud open as closed */
#define ARP_LIM 19000                           /* the ARP's ceiling, before the mix */
#define DLY_LIM 16000                           /* the echoes' ceiling, inside the delay loop */
static int32_t lim_g = 32768, lim_l = 32768, lim_r = 32768;
static int32_t limit(int32_t *g, int32_t x, int32_t top)   /* a gain, not a distortion: it drops at once when a peak comes, and creeps back */
{
    int32_t y = (int32_t)(((int64_t)x * *g) >> 15), a = y < 0 ? -y : y;
    if (a > top) { uint32_t ax = (uint32_t)(x < 0 ? -x : x); *g = (int32_t)(((uint32_t)top << 15) / ax); y = x < 0 ? -top : top; }
    else if (*g < 32768) *g += ((32768 - *g) >> 12) + 1;               /* back to unity in about a tenth of a second */
    return y;
}
static int32_t arp_limit(int32_t x) { return limit(&lim_g, x, ARP_LIM); }
static int32_t tclip(int32_t x)
{
    int32_t a = x < 0 ? -x : x;
    if (a > 24000) { uint32_t o = (uint32_t)(a - 24000); a = 24000 + (int32_t)(o * 8767u / (o + 8767u)); }
    return x < 0 ? -a : a;
}

#define DMASK 32767u                            /* a ping-pong delay: a left and a right line of 0.74 s, shared by every voice (the pool) */
static int16_t dl[32768] __attribute__((section(".pool")));
static int16_t dr[32768] __attribute__((section(".pool")));
static uint32_t dpos, dlen = 18042u, dq = 18042u << 8;   /* the wanted delay time; the time now, in 1/256 sample (it glides, like a tape) */
static int32_t dlpl, dlpr, wph;

/* ---- effects per voice, integers only. CRUSH: from zero up, fewer bits and a lower sample rate together. */
typedef struct { int32_t hold; uint32_t cnt, bass; } fx_t;
static int32_t fx_run(fx_t *f, int32_t x, int32_t crush)
{
    crush = ez((uint32_t)crush);
    if (crush) {
        uint32_t sh = 6u + (((uint32_t)crush * 6u) >> 7), n = 1u + (((uint32_t)crush * (uint32_t)crush) >> (f->bass ? 10u : 8u));   /* the bass: a gentler sample-rate drop, it stays deep */
        x = (x >> sh) * (int32_t)(1u << sh);    /* fewer bits (8 bits at once, 3 at the end) */
        if (++f->cnt >= n) { f->cnt = 0; f->hold = x; }          /* and a lower sample rate: hold every n-th sample */
        x = f->hold;
    }
    return x;
}

static volatile uint32_t load_peak;             /* the longest app_audio call, in timer ticks */

/* ---- the lead voice, shared by ARP and SEQ: o = where its knobs live in P (0 for ARP, 48 for SEQ) */
typedef struct {
    uint32_t ph, mp, inc, incb, inc_t, tick, pos;
    int32_t gate, amp, tgt, env_f, env_a, f, q;
    svf_t sv, sv2;
    fx_t fx;
} lead_t;
static lead_t LA, LQ;

static void lead_block(lead_t *l, uint32_t o)   /* every 32 frames: envelopes and filter */
{
    int32_t dec = (int32_t)P[o + 3] + (int32_t)(P[o + 1] >> 1), k, idx;
    if (dec > 127) dec = 127;
    l->env_f = (int32_t)(((int64_t)l->env_f * DEC_K[dec]) >> 15);
    k = dec + 25; if (k > 127) k = 127;
    l->env_a = (int32_t)(((int64_t)l->env_a * DEC_K[k]) >> 15);
    if (!l->gate) l->env_a = (l->env_a * 24000) >> 15;                /* the gate closed: quick release */
    idx = (o ? (int32_t)P[o] : 30 + (int32_t)(P[0] * 76u / 100u)) + ((env2(l->env_f) * (int32_t)P[o + 2]) >> 7);
    if (idx > 127) idx = 127;
    l->f = CUT_F[idx];
    l->q = resq(25u + ((uint32_t)ez(P[o + 4]) * 70u >> 7) );           /* RESO: gentle at first, then it squeals */
    l->tgt = l->env_a;
}

static int32_t lead_sample(lead_t *l, uint32_t o, uint32_t vol)
{
    uint32_t c, fmv;
    int32_t la, ya;
    if (l->amp < 16 && l->tgt < 16) return 0;                       /* silent: nothing to compute */
    l->ph += l->incb; c = l->ph;
    fmv = o ? P[56] : P[11];                                        /* ARP: FM is P[11], CRUSH P[8]; SEQ: FM P[56], CRUSH P[59] */
    if (fmv) {                                                       /* FM: an inharmonic triangle (x1.41) bends the phase */
        int32_t x;
        l->mp += l->incb + (uint32_t)(((uint64_t)l->incb * 106u) >> 8);
        x = (int32_t)l->mp >> 16; x = (x < 0 ? -x : x) - 16384;
        c += (uint32_t)(x * ez(fmv)) << 11;
    }
    la = svf(&l->sv2, svf(&l->sv, o ? (int32_t)c >> 16 : ((int32_t)c >> 16) * 3 >> 2, l->f, 36000), l->f, l->q);   /* two stages: 24 dB/oct, the resonance on the second (the ARP's saw has headroom: nothing is ever clipped) */
    if (la > 32767) la = 32767; else if (la < -32767) la = -32767;
    if (o && P[55]) {                                                /* FOLD (SEQ): the wave is folded back on itself */
        int32_t fz = (la * (8 + (int32_t)((P[55] * 56u) >> 7))) >> 3;
        la = (((fz - 16384) & 65535) - 32768); la = (la < 0 ? -la : la) - 16384;
    }
    l->amp += (l->tgt - l->amp) >> 4;
    ya = (int32_t)(((int64_t)la * l->amp) >> 15);                    /* no saturation: the ARP is clean, its level is only ever turned down */
    if (o) return (soft(ya) * (int32_t)(vol + 1u) * 13) >> 10;
    ya = fx_run(&l->fx, ya, (int32_t)P[8]);
    return (int32_t)(((int64_t)ya * (int32_t)(vol + 1u) * (ARP_K0 - (int32_t)(ARP_K1 * P[0] / 127u))) >> 18);   /* the ARP: as loud open as closed */
}

static void arp_fire(uint32_t key, uint32_t up)
{
    LA.inc_t = note_inc((uint32_t)((int32_t)(KEY0 + key) - 12 + 12 * octv[0]) + up);
    LA.inc = LA.inc_t; LA.incb = LA.inc_t;
    LA.gate = 1;
    LA.env_f = 32767;
    LA.env_a = 32767;
}

static void arp_step(void)                      /* the next step of the latched chord: up through it and back down; RANGE sets how many octaves */
{
    uint32_t m = a_mask, n = 0, t = m, up, j, k, s, R, M, per, q, i;
    if (!m) return;
    while (t) { n += t & 1u; t >>= 1; }
    s = LA.pos++;
    a_lit_ms[s & 15u] = fm1_ms;
    R = 2u + ((P[5] * 3u) >> 7); M = R * n; per = 2u * M - 2u; q = s % per; i = q < M ? q : per - q;
    if (a_mode) i = M - 1u - i;
    j = i % n; up = 12u * (i / n);
    for (k = 0; k < 27u; k++)                   /* the j-th key of the chord, from the lowest */
        if (m >> k & 1u) { if (j == 0) break; j--; }
    seq_cur = k;
    arp_fire(k, up);
}

static void seq_step(void)                      /* the next box of the loop */
{
    uint32_t i = LQ.pos % sqn;
    LQ.pos++; q_cur = sqk[i]; q_idx = i;
    LQ.inc_t = note_inc((uint32_t)((int32_t)(KEY0 + (uint32_t)sq[i]) - 12 + 12 * octv[5])); LQ.inc = LQ.inc_t; LQ.incb = LQ.inc_t;
    LQ.gate = 1; LQ.env_f = 32767; LQ.env_a = 32767;
}

/* ---- WAV: saw + detuned saw + sub square, low-pass, then fold / ring, saturation */
static struct {
    uint32_t ph1, ph2, ph3, ph5, mp, seen, incb, inc2;
    int32_t amp, f, q;
    svf_t sv, sv2;
    fx_t fx;
    int32_t dlp, clp, flp;
    uint32_t ph8, inc3, pp;
    int32_t jit, rl, sag;                       /* PULSE: the throb's unsteady rate, the rumble (low noise), the pitch sag on every boom */
} B;

/* ---- shared tools of the WAV and the ARP: RT(ms) gives the per-sample decay rate for a time constant, sn() a sine, pw2() a power of two in cents.
 * Everything is integers: phases are 32-bit turns, levels Q15, decays are "e -= e * rate >> 24". */
#define RT(ms) (380449u / (ms))                 /* 2^24 / (44.1 * ms): the per-sample decay rate for a time constant in ms */
static int32_t sn(uint32_t ph)                  /* a sine of a 32-bit phase, Q15 */
{
    uint32_t i = ph >> 24, f = (ph >> 16) & 255u;
    int32_t a = SIN256[i], b = SIN256[(i + 1u) & 255u];
    return a + (((b - a) * (int32_t)f) >> 8);
}
static uint32_t pw2(int32_t x100)               /* 2^(x/1200), Q16, x in cents of a semitone x100 = 100 per semitone */
{
    int32_t o = 0, s, f;
    while (x100 < 0) { x100 += 1200; o--; }
    while (x100 >= 1200) { x100 -= 1200; o++; }
    s = x100 / 100; f = x100 % 100;
    {
        uint32_t v = PW2[s] + (uint32_t)(((int32_t)(PW2[s + 1] - PW2[s]) * f) / 100);
        return o >= 0 ? v << o : v >> -o;
    }
}
#define E30 1073741824


/* ================================================================================================================
 * ARP WAV, the two voices as in the emulator: ARP (above) and WAV: a bass played by hand and recorded.
 * The keys and REC / PLAY / EDIT / HOME reach the ISR as
 * events (the main loop is the only writer of the ring, the ISR the only reader): the ISR owns the clock.
 * ============================================================================================================ */
#define EV_PLAY 64u
#define EV_EDIT 65u
#define EV_REC 66u
#define EV_HOME 67u
#define EV_REL 68u
static volatile uint32_t ev_q[32], ev_w, ev_r;
static volatile uint32_t cur_tg;                /* the voice on the screen: 0 ARP, 1 WAV (the main loop writes it) */
static volatile int32_t boct = -1;              /* WAV's octave, -2..0 (the main loop writes it) */
static volatile uint32_t ui_T, ui_rk, ui_rt0, ui_rlen, ui_done, ui_pos, ui_play = 1u, ui_has, ui_arm, ui_cap;   /* for the screen: the ISR writes them */
static void ev_post(uint32_t e)
{
    uint32_t w = ev_w;
    if (w - ev_r >= 31u) return;
    ev_q[w & 31u] = e;
    ev_w = w + 1u;
}

static int32_t tanhq(int32_t x)                 /* tanh of a Q15 number (up to 4.0 and beyond: it is 1), Q15 */
{
    uint32_t at = (uint32_t)(x < 0 ? -x : x), ti;
    int32_t th;
    if (at >= 131072u) th = 32767; else { ti = at >> 9; th = TANHQ[ti] + (((TANHQ[ti + 1u] - TANHQ[ti]) * (int32_t)(at & 511u)) >> 9); }
    return x < 0 ? -th : th;
}

/* ---- WAV: the bass. Three oscillators (two saws, a sub square), a 4-pole ladder filter with its envelope, a plucky amp. */
static const uint16_t BK8[128] = {0,22,38,52,66,79,91,103,115,126,137,148,159,169,180,190,200,210,220,230,239,249,258,268,277,286,295,304,313,322,331,340,348,357,366,374,383,391,400,408,417,425,433,441,450,458,466,474,482,490,498,506,514,522,530,537,545,553,561,568,576,584,591,599,607,614,622,629,637,644,652,659,667,674,681,689,696,703,711,718,725,732,740,747,754,761,768,776,783,790,797,804,811,818,825,832,839,846,853,860,867,874,881,888,895,901,908,915,922,929,936,942,949,956,963,969,976,983,990,996,1003,1010,1016,1023,1030,1036,1043,1050};   /* the resonance: 4.1 (x/127)^0.8 in Q8 */
typedef struct {
    uint32_t ph1, ph2, ph3, inc, id;
    int32_t a, fe, s1, s2, s3, s4, vel8, gc, gcnt, live, gain8, k8, drv8, vg8, sus, rA, rF, rR, base_c, eo8, pf[4];
    uint8_t on, gate, atk, lng, frz, cc;
} bv_t;
static bv_t BV[3];
static uint32_t bv_id;
static bv_t *bv_trig(uint32_t note, int32_t vel8, int32_t gcnt, int32_t live)
{
    bv_t *v = 0, *b = 0, *g = 0;
    uint32_t i;
    for (i = 0; i < 3u; i++) {
        bv_t *c = &BV[i];
        if (!c->on) { v = c; break; }
        if (!c->gate) { if (!b || c->a < b->a) b = c; } else if (!g || c->a < g->a) g = c;
    }
    if (!v) v = b ? b : g;
    if (!v->on) { v->s1 = v->s2 = v->s3 = v->s4 = 0; v->a = 0; }
    v->frz = 0; v->lng = 0; v->on = 1; v->inc = note_inc(note);
    v->fe = (13107 + ((vel8 * 19661) >> 8)) << 15;                  /* 0.4 + 0.6 vel, Q30 */
    v->atk = 1; v->gate = 1; v->gcnt = gcnt; v->live = live; v->vel8 = vel8; v->id = ++bv_id; v->cc = 0;
    return v;
}
static void bv_block(void)                      /* every 32 frames: the times and the filter of each sounding note */
{
    uint32_t i;
    for (i = 0; i < 3u; i++) {
        bv_t *v = &BV[i];
        uint32_t em, dc, rs, cu, ms, sm;
        if (!v->on) continue;
        if (v->frz) { em = (uint32_t)v->pf[0]; dc = (uint32_t)v->pf[1]; rs = (uint32_t)v->pf[2]; cu = (uint32_t)v->pf[3]; }
        else { em = P[12]; dc = P[13]; rs = P[14]; cu = P[15]; }
        if (em > 127u) em = 127u;
        if (dc > 127u) dc = 127u;
        if (rs > 127u) rs = 127u;
        if (cu > 127u) cu = 127u;
        ms = 50u + 1600u * dc * dc / 16129u;                         /* the amp's time: 50 ms .. 1.65 s */
        v->rA = (int32_t)RT(ms); v->rF = (int32_t)RT(ms * 4u / 5u);
        ms = v->lng ? 1100u : 30u + 350u * dc / 127u;                /* the release (HOME: a long fade) */
        v->rR = (int32_t)RT(ms);
        sm = dc * 8u / 5u; if (sm > 127u) sm = 127u;                 /* the sustain: 1.6 d, at most 1 */
        v->sus = (int32_t)((uint32_t)(E30 / 127) * sm);
        v->base_c = (int32_t)(9625u * cu / 127u);                    /* 50 Hz * 260^(x/127), in cents */
        v->eo8 = (int32_t)(77u + 1152u * em / 127u);                 /* the filter's envelope: 0.3 .. 4.8 octaves, Q8 */
        v->k8 = (int32_t)BK8[rs];
        v->gain8 = (int32_t)((256u + ((uint32_t)v->k8 * 90u >> 8)) * 410u >> 8);   /* (1 + 0.35 k) 1.6 */
        v->drv8 = (int32_t)(307u + 128u * cu * cu / 16129u);
        v->vg8 = 256 + (int32_t)(((em + dc + rs + cu) * 310u) >> 10) - 103;   /* louder or softer as the four knobs go away from where they start */
        if (v->vg8 < 90) v->vg8 = 90;
    }
}
static int32_t bv_sample(void)                  /* the sum of the bass notes, Q15 (1.0 = 32768) */
{
    int32_t sum = 0;
    uint32_t i;
    for (i = 0; i < 3u; i++) {
        bv_t *v = &BV[i];
        int32_t x, u, vo;
        if (!v->on) continue;
        if (v->gcnt > 0 && --v->gcnt == 0) v->gate = 0;
        if (v->gate) {
            if (v->atk) { v->a += 12174000; if (v->a >= E30) { v->a = E30; v->atk = 0; } }      /* 2 ms attack */
            else v->a += (int32_t)(((int64_t)(v->sus - v->a) * v->rA) >> 24);
        } else {
            v->atk = 0;
            v->a -= (int32_t)(((int64_t)v->a * v->rR) >> 24);
            if (v->a < 429497) { v->on = 0; continue; }
        }
        v->fe -= (int32_t)(((int64_t)v->fe * v->rF) >> 24);
        v->ph1 += v->inc; v->ph2 += v->inc + ((v->inc * 21u) >> 12); v->ph3 += v->inc >> 1;
        x = ((((int32_t)v->ph1 >> 16) * 14746) + (((int32_t)v->ph2 >> 16) * 14746) + (((int32_t)v->ph3 < 0 ? -32767 : 32767) * 11469)) >> 15;
        if ((v->cc++ & 7u) == 0u) {                                   /* the filter's cutoff, every 8 frames */
            int32_t cents = v->base_c + (int32_t)(((int64_t)(v->fe >> 15) * v->eo8 * 1200) >> 23);
            uint32_t fc = (uint32_t)(((uint64_t)pw2(cents) * 50u) >> 16), X, den;
            if (fc > 14000u) fc = 14000u;
            X = fc * 9338u / 1000u;                                  /* 2 pi fc / 44100, Q16 */
            den = 12u * 65536u + 6u * X + (uint32_t)(((uint64_t)X * X) >> 16);
            v->gc = (int32_t)((12u * X * 256u) / (den >> 7));        /* 1 - e^-x, as 12x / (12 + 6x + x^2): Q15 */
            if (v->gc > 24576) v->gc = 24576;
        }
        u = tanhq(((x * v->drv8) >> 8) - ((v->k8 * v->s4) >> 8));
        v->s1 += (v->gc * (u - v->s1)) >> 15;
        v->s2 += (v->gc * (v->s1 - v->s2)) >> 15;
        v->s3 += (v->gc * (v->s2 - v->s3)) >> 15;
        v->s4 += (v->gc * (v->s3 - v->s4)) >> 15;
        vo = tanhq(((((v->s4 * (v->a >> 15)) >> 15) * v->gain8) >> 8));
        vo = (vo * v->vel8) >> 8;
        sum += (vo * v->vg8) >> 8;
    }
    return sum;
}

/* ---- the clock, the loop and the keys (ISR only) */
typedef struct { uint8_t u, n, d, v, k; } bev_t;
static bev_t bev[64];
static uint32_t bev_n, bi_u[27], bi_from[27];   /* the notes of the bass loop (64 steps); a key still held: its step + 1, when it went down */
static uint32_t T_now, st_cnt, gstep, pos16, step64, playing = 1u, rec_state, rec_arm, rec_ticks, rec_t0, a_live, a_cap_mask, a_cap, a_cap_t0;
static bv_t *bp_v;
static uint32_t bp_id;
static uint32_t bgrp(uint32_t u) { return ((u + 64u - (bev_n ? bev[0].u : 0u)) & 63u) >> 2; }
static void bev_ui(void)
{
    uint32_t i, m = 0;
    for (i = 0; i < bev_n; i++) m |= 1u << (bgrp(bev[i].u));
    ui_has = m;
}
static void bp_end(void)
{
    if (bp_v && bp_v->on && bp_v->id == bp_id) { bp_v->gate = 0; bp_v->gcnt = 0; bp_v->live = -1; }
}
static void bass_play(const bev_t *e)
{
    int32_t g = (int32_t)((uint32_t)e->d * step_len) - (int32_t)(step_len * 3u / 25u);
    bv_t *v = bv_trig(e->n, e->v, g < 1 ? 1 : g, -1);
    if (bp_v != v) bp_end();
    bp_v = v; bp_id = v->id;
    b_lit_ms[bgrp(e->u)] = fm1_ms;
}
static void step_action(void)
{
    uint32_t i;
    pos16 = gstep & 15u; step64 = gstep & 63u; gstep++;
    if (playing) {
        if (rec_state != 2u) for (i = 0; i < bev_n; i++) if (bev[i].u == step64) bass_play(&bev[i]);   /* the bass notes start on their step, exactly */
    }
}
static void tick(void)
{
    if (rec_state == 2u && ++rec_ticks >= 64u) { rec_state = 0; ui_done = T_now + 24255u; }   /* 64 steps are written: the loop starts again */
    step_action();
}
static uint32_t idle_all(void) { return !a_live && !a_cap_mask && !bev_n && !rec_state && !a_cap; }
static void restart_clock(void) { gstep = 1; pos16 = 0; step64 = 0; st_cnt = 0; }   /* when nothing else plays, your first note is the first step of everything */
static void key_down(uint32_t k)
{
    uint32_t tg = cur_tg, i;
    if (tg == 1u) {                              /* the bass: played by hand, one note at a time */
        for (i = 0; i < 3u; i++) if (BV[i].live >= 0) { BV[i].gate = 0; BV[i].live = -1; }
        bv_trig((uint32_t)((int32_t)(KEY0 + k) - 12 + 12 * boct), 217, -1, (int32_t)k);
        b_lit_ms[bgrp(step64)] = fm1_ms;
        if (rec_arm && rec_state == 0u) {        /* REC is on: this first key starts 64 steps of recording */
            if (!playing || idle_all()) { playing = 1u; restart_clock(); }
            rec_arm = 0; rec_state = 2u; bev_n = 0; rec_t0 = T_now; rec_ticks = 0; bev_ui();
        }
        if (rec_state == 2u) {                   /* clean: the note goes to the nearest step, and lasts a whole number of steps */
            uint32_t uq = (step64 + (st_cnt * 2u >= step_len ? 1u : 0u)) & 63u, j;
            for (j = bev_n; j > 0u; j--) if (bev[j - 1u].u == uq) { for (i = j; i < bev_n; i++) bev[i - 1u] = bev[i]; bev_n--; }
            if (bev_n < 64u) {
                bev[bev_n].u = (uint8_t)uq; bev[bev_n].n = (uint8_t)((int32_t)(KEY0 + k) - 12 + 12 * boct); bev[bev_n].d = 1; bev[bev_n].v = 217; bev[bev_n].k = (uint8_t)k;
                bev_n++;
            }
            bi_u[k] = uq + 1u; bi_from[k] = T_now; bev_ui();
        }
    } else if (tg == 0u) {                       /* the arp: it plays the keys you hold; with REC on, the chord you play now latches and keeps running */
        if (rec_arm && !a_cap) {
            if (!playing || idle_all()) { playing = 1u; restart_clock(); }
            a_cap = 1u; a_cap_t0 = T_now; a_cap_mask = 0u;
        }
        if (a_cap) a_cap_mask |= 1u << k;
        a_live |= 1u << k;
        a_mask = a_live | a_cap_mask;
    }
}
static void key_end_note(uint32_t k)             /* a recorded note: as long as the key was held, in whole steps */
{
    uint32_t i, d;
    if (!bi_u[k]) return;
    d = (T_now - bi_from[k] + step_len / 2u) / step_len;
    if (d < 1u) d = 1u;
    if (d > 64u) d = 64u;
    for (i = 0; i < bev_n; i++) if (bev[i].u + 1u == bi_u[k]) bev[i].d = (uint8_t)d;
    bi_u[k] = 0;
}
static void key_up(uint32_t k)
{
    uint32_t i;
    a_live &= ~(1u << k);
    a_mask = a_live | a_cap_mask;
    key_end_note(k);
    for (i = 0; i < 3u; i++) if (BV[i].live == (int32_t)k) { BV[i].gate = 0; BV[i].live = -1; }
}
static void press_play(void)                     /* stops what was recorded, and starts it again from the top */
{
    uint32_t i;
    if (playing) {
        playing = 0; rec_state = 0; a_cap = 0; rec_arm = 0;
        for (i = 0; i < 3u; i++) if (BV[i].on && BV[i].live < 0) { BV[i].gate = 0; BV[i].gcnt = 0; }
    } else { playing = 1u; gstep = 0; st_cnt = 0; step_action(); }
}
static void press_edit(void)                     /* erases the track you are on */
{
    uint32_t i;
    if (cur_tg == 1u) { bev_n = 0; rec_state = 0; for (i = 0; i < 27u; i++) bi_u[i] = 0; bev_ui(); bp_end(); }
    else if (cur_tg == 0u) { a_cap_mask = 0; a_cap = 0; a_mask = a_live; }
    rec_arm = 0;
}
static void press_rec(void)
{
    if (rec_state == 2u) { rec_state = 0; rec_arm = 0; }
    else if (!a_cap) rec_arm ^= 1u;
}
static void press_home(void)                     /* what is sounding keeps its own sound and fades out; the loops go */
{
    uint32_t i;
    for (i = 0; i < 3u; i++) {
        bv_t *v = &BV[i];
        if (!v->on) continue;
        v->pf[0] = (int32_t)P[12]; v->pf[1] = (int32_t)P[13]; v->pf[2] = (int32_t)P[14]; v->pf[3] = (int32_t)P[15];   /* (the main loop waits: the knobs are still where they were) */
        v->frz = 1; v->lng = 1; v->gate = 0; v->gcnt = 0; v->live = -1;
    }
    bev_n = 0; rec_state = 0; rec_arm = 0; playing = 1u; ui_done = 0; bev_ui();
    for (i = 0; i < 27u; i++) bi_u[i] = 0;
    a_live = 0; a_cap_mask = 0; a_cap = 0; a_mask = 0;
}
static void press_release(void)                  /* the voice changed: the keys held on the old one let go */
{
    uint32_t i;
    for (i = 0; i < 27u; i++) key_end_note(i);
    for (i = 0; i < 3u; i++) if (BV[i].live >= 0) { BV[i].gate = 0; BV[i].live = -1; }
    a_live = 0; a_mask = a_cap_mask;
}
static void ev_drain(void)
{
    while (ev_r != ev_w) {
        uint32_t e = ev_q[ev_r & 31u];
        ev_r++;
        if (e < 27u) key_down(e);
        else if (e >= 32u && e < 59u) key_up(e - 32u);
        else if (e == EV_PLAY) press_play();
        else if (e == EV_EDIT) press_edit();
        else if (e == EV_REC) press_rec();
        else if (e == EV_HOME) press_home();
        else if (e == EV_REL) press_release();
    }
}

static void app_audio(int32_t *out, uint32_t n)
{
    static uint32_t blk, dfb = 14746u, q_seen, qr_seen, h_seen, h_tail, elen = 6014u, eglen = 3608u;
    static int32_t ds0, ds1, ds3, dwet = 256;
    uint32_t i, t0 = fm1_ticks();
    for (i = 0; i < n; i++) {
        int32_t ya, yb, yq;
        if (blk == 0) {                         /* every 32 frames: envelopes, filter coefficients */
            int32_t mx;
            lead_block(&LA, 0); lead_block(&LQ, 48);
            q_gate = ((uint32_t)step_len * (762u + 14u * P[49])) / 1270u;           /* SEQ STRETCH */
            gate_len = ((uint32_t)step_len * (762u + 14u * P[1])) / 1270u;          /* ARP STRETCH: the gate stays open 0.6 .. 2 steps */
            LA.incb = LA.inc_t;
            LQ.incb = LQ.inc_t;
            ev_drain();
            bv_block();
            if (a_cap && T_now - a_cap_t0 >= 16u * step_len) { a_cap = 0; rec_arm = 0; ui_done = T_now + 24255u; }     /* 16 steps are written: the arp stays on by itself */
            ui_T = T_now; ui_pos = pos16; ui_play = playing; ui_cap = a_cap; ui_arm = rec_arm;
            ui_rk = rec_state == 2u ? 1u : a_cap ? 2u : 0u;
            ui_rt0 = rec_state == 2u ? rec_t0 : a_cap_t0; ui_rlen = (rec_state == 2u ? 64u : 16u) * step_len;
            dlen = 3u * step_len;                                          /* the delay: a dotted eighth (halved until it fits, at very slow tempi) */
            while (dlen > 32000u) dlen >>= 1;
            {
                int32_t dk = (int32_t)(P[6] > 127u ? 127u : P[6]);
                uint32_t t;
                ds0 = (ez((uint32_t)(dk + (int32_t)(P[31] > 127u ? 127u : P[31]) * 25 / 100 > 127 ? 127 : dk + (int32_t)(P[31] > 127u ? 127u : P[31]) * 25 / 100)) * (256 + (dk * dk * 77) / 16129)) >> 8;       /* the ARP delay: sent more and more as the knob goes up */
                ds1 = 0; ds3 = 0;
                mx = ds0 > ds1 ? ds0 : ds1; if (ds3 > mx) mx = ds3;
                t = (uint32_t)dk * 4500u / 127u; t = t * (uint32_t)(870 + dk * 154 / 127) >> 10;
                dfb = 11000u + 190u * (uint32_t)mx + t;                    /* the more you send, the longer it rings (The Edge at the top of the knob) */
                if (dfb > 28000u) dfb = 28000u;
                dwet = 256 + dk * 64 / 127;                                  /* and the echoes get louder too */
                {
                    uint32_t rq = RUSHQ[P[31] > 127u ? 127u : P[31]];             /* RUSH: the ARP's 16th gets shorter, softly */
                    elen = step_len * 256u / rq; eglen = gate_len * 256u / rq;
                }
                if (h_seen != h_evt) { h_seen = h_evt; h_tail = 5u * 44100u; }
                if (h_tail) { h_tail = h_tail > 32u ? h_tail - 32u : 0u; if (dfb < 25000u) dfb = 25000u; if (dwet < 358) dwet = 358; }   /* after HOME the echoes die away slowly */
            }
            blk = 32;
        }
        blk--;
        if (++wph >= (int32_t)(16u * step_len)) wph = 0;

        T_now++;
        if (++st_cnt >= step_len) { st_cnt -= step_len; tick(); }      /* the loop's clock: a 16th */

        /* ARP: the line's clock, a 16th, sample-accurate */
        if (a_run && a_mask) {
            if (LA.tick == 0) arp_step();
            else if (LA.tick == eglen) LA.gate = 0;
            if (++LA.tick >= elen) LA.tick = 0;
        } else {
            LA.tick = 0; LA.gate = 0; LA.pos = 0; seq_cur = 255u;
        }
        /* SEQ: heard in EDIT, a loop in PLAY */
        if (q_seen != q_evt) { q_seen = q_evt; LQ.inc_t = q_inc; LQ.inc = q_inc; LQ.incb = q_inc; LQ.gate = 1; LQ.env_f = 32767; LQ.env_a = 32767; }
        if (qr_seen != q_restart) { qr_seen = q_restart; LQ.tick = 0; LQ.pos = 0; }
        if (sqrun && sqn) {
            if (LQ.tick == 0) seq_step();
            else if (LQ.tick == q_gate) LQ.gate = 0;
            if (++LQ.tick >= step_len) LQ.tick = 0;
        } else {
            LQ.tick = 0; if (!q_hold) LQ.gate = 0; LQ.pos = 0; q_cur = 255u; q_idx = 255u;
        }

        ya = arp_limit(lead_sample(&LA, 0, VOL[0]));
        yq = lead_sample(&LQ, 48, VOL[5]);

        /* WAV: the bass (calculated) */
        yb = (int32_t)((((int64_t)bv_sample() * 480) >> 8) * (int32_t)(VOL[1] + 1u) >> 7);

        {
            int32_t wl, wr, vl, vr, a0, a1, ml, mr, dry = ((ya * 243 + yq * 179) >> 7) + yb;
            uint32_t dt = dlen << 8, di, df;
            if (dq < dt) { dq += 64u; if (dq > dt) dq = dt; }              /* a new tempo: the echo slides to its new time (up to 25% pitch bend) */
            else if (dq > dt) { dq -= 64u; if (dq < dt) dq = dt; }
            di = dq >> 8; df = dq & 255u;
            a0 = dl[(dpos - di) & DMASK]; a1 = dl[(dpos - di - 1u) & DMASK];
            wl = a0 + (((a1 - a0) * (int32_t)df) >> 8);
            a0 = dr[(dpos - di) & DMASK]; a1 = dr[(dpos - di - 1u) & DMASK];
            wr = a0 + (((a1 - a0) * (int32_t)df) >> 8);
            dlpl += ((wl - dlpl) * 3) >> 2;                               /* a light low-pass in the loop: the echoes stay bright */
            dlpr += ((wr - dlpr) * 3) >> 2;
            vl = ((ya * ds0 + yb * ds1 + yq * ds3) >> 7) + ((dlpr * (int32_t)dfb) >> 15);
            vr = (dlpl * (int32_t)dfb) >> 15;
            dl[dpos & DMASK] = (int16_t)tclip(limit(&lim_l, vl, DLY_LIM));        /* the echoes are held under their ceiling by a gain, then (never reached) rounded off past 24000 */
            dr[dpos & DMASK] = (int16_t)tclip(limit(&lim_r, vr, DLY_LIM));
            dpos++;
            ml = ((dry + (((wl + (wl >> 1)) * dwet) >> 8)) * 16) >> 5;
            mr = ((dry + (((wr + (wr >> 1)) * dwet) >> 8)) * 16) >> 5;
            if (ml > 22000) ml = 22000 + ((ml - 22000) >> 2); else if (ml < -22000) ml = -22000 - ((-22000 - ml) >> 2);   /* a soft knee above 22000 */
            if (mr > 22000) mr = 22000 + ((mr - 22000) >> 2); else if (mr < -22000) mr = -22000 - ((-22000 - mr) >> 2);
            if (ml > 32767) ml = 32767; else if (ml < -32767) ml = -32767;
            if (mr > 32767) mr = 32767; else if (mr < -32767) mr = -32767;
            out[2u * i] += ml;
            out[2u * i + 1u] += mr;
        }
    }
    t0 = fm1_ticks() - t0;
    if (t0 > load_peak) load_peak = t0;
}

/* ---- the screen: night blue, soft pink / violet / blue type, nothing else */
#define C_BG RGB(9, 11, 32)
#define C_LEAD RGB(255, 125, 205)
#define C_BASS RGB(112, 170, 255)
#define C_LAB RGB(176, 152, 255)
#define C_TRK RGB(30, 29, 68)
#define C_CPU RGB(96, 90, 160)
#define C_ARP RGB(255, 125, 205)
#define C_WAV RGB(112, 170, 255)
#define C_SEQ RGB(255, 184, 112)

static void box(uint32_t y, const felucca_font_t *f, const char *s, uint16_t c)    /* centred text on the night blue */
{
    cv_begin(240, f->h, C_BG);
    cv_text(((int32_t)240 - text_w(f, s)) / 2, 0, f, s, c);
    cv_blit(0, y);
    lcd_sync();
}

/* ---- the start screen and the titles: an oscilloscope (night blue, a faint grid) and the name in dot-matrix letters,
   lit one letter after the other (the same picture as the emulator and the web page). The screen is black until it starts. */
#define SB 60                                   /* the screen is drawn in bands of 60 rows: the canvas holds 64 at most on the Wave */
#define C_GRID RGB(19, 23, 54)
#define C_AXIS RGB(32, 37, 81)
static const char DM_CH[] = "ARPWV09";
static const uint8_t DM_F[sizeof DM_CH - 1u][7] = {              /* the rows of a letter, bit 4 the left dot */
    {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}, {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11},   /* A R */
    {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}, {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11},   /* P W */
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}, {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E},   /* V 0 */
    {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}};                                              /* 9 */

static uint16_t dm_mix(uint16_t c, uint32_t a)  /* the colour c at a/256 over the night blue */
{
    uint32_t bg = C_BG, r = c >> 11, g = (c >> 5) & 63u, b = c & 31u;
    r = (bg >> 11) + (uint32_t)(((int32_t)r - (int32_t)(bg >> 11)) * (int32_t)a >> 8);
    g = ((bg >> 5) & 63u) + (uint32_t)(((int32_t)g - (int32_t)((bg >> 5) & 63u)) * (int32_t)a >> 8);
    b = (bg & 31u) + (uint32_t)(((int32_t)b - (int32_t)(bg & 31u)) * (int32_t)a >> 8);
    return (uint16_t)(r << 11 | g << 5 | b);
}

static const uint8_t *dm_rows(char ch)
{
    uint32_t k;
    for (k = 0; DM_CH[k]; k++) if (DM_CH[k] == ch) return DM_F[k];
    return DM_F[0];
}

/* how lit the letter i is at t ms: 0..256. It comes on softly (a smooth ramp over 2 s) with a slow flutter on the way up */
#define SP_ON0 500u
#define SP_STEP 330u
#define SP_FL 2000u
#define SP_END 6200u
static uint32_t dm_level(uint32_t i, uint32_t t)
{
    uint32_t st = SP_ON0 + i * SP_STEP, u, e, s, d;
    if (t < st) return 0;
    u = t - st >= SP_FL ? 256u : (t - st) * 256u / SP_FL;
    e = u * u * (768u - 2u * u) >> 16;
    s = (uint32_t)(32768 + sn(u * 29371945u + i * 1162060969u));       /* 0.5 + 0.5 sin(u * 11 + i * 1.7), in Q16 */
    d = (256u - u) * s >> 17;
    return e * (256u - d) >> 8;
}

static void splash_draw(uint32_t t)
{
    uint32_t band, g, r, q, l, w;
    const uint32_t X0 = (240u - 17u * 11u) / 2u, Y0 = (240u - 15u * 11u) / 2u;
    for (band = 0; band < 4u; band++) {
        int32_t by = (int32_t)band * SB;
        cv_begin(240, SB, C_BG);
        for (g = 1; g < 8u; g++) {                                         /* the grid, and the two axes brighter */
            cv_rect((int32_t)(g * 30u), 0, 1, SB, g == 4u ? C_AXIS : C_GRID);
            cv_rect(0, (int32_t)(g * 30u) - by, 240, 1, g == 4u ? C_AXIS : C_GRID);
        }
        for (g = 0; g <= 240u; g += 12u) {                                 /* ticks on the axes */
            cv_rect((int32_t)g, 118 - by, 1, 5, C_AXIS);
            cv_rect(118, (int32_t)g - by, 5, 1, C_AXIS);
        }
        for (w = 0; w < 2u; w++)
            for (l = 0; l < 3u; l++) {
                const uint8_t *rows = dm_rows("ARPWAV"[w * 3u + l]);
                uint16_t c = dm_mix(w ? C_WAV : C_ARP, 256u);
                uint32_t lv = dm_level(w * 3u + l, t);
                uint16_t cl = dm_mix(c, 18u + (238u * lv >> 8));           /* .07 + .93 * level */
                for (r = 0; r < 7u; r++)
                    for (q = 0; q < 5u; q++)
                        if (rows[r] >> (4u - q) & 1u)
                            cv_rect((int32_t)(X0 + (l * 6u + q) * 11u), (int32_t)(Y0 + (w * 8u + r) * 11u) - by, 9, 9, cl);
            }
        cv_blit(0, (uint32_t)by);
        lcd_sync();
    }
}

static void splash(void)                        /* black, then the scope and the name, letter by letter (6.2 s) */
{
    uint32_t t0 = fm1_ms, t, tl = 0, lq = ~0u, q, i;
    lcd_fill(0, 0, 240, 240, C_BLACK);
    do {
        t = fm1_ms - t0;
        platform_poll();
        if (lq == ~0u || t - tl >= 40u) {       /* the picture follows every 40 ms, only when a letter changed */
            tl = t;
            q = 0;
            for (i = 0; i < 6u; i++) q = q * 31u + (dm_level(i, t) >> 2);
            if (q != lq) { lq = q; splash_draw(t); }
        }
    } while (t < SP_END);
    lcd_fill(0, 0, 240, 240, C_BG);
}

static char *put(char *p, const char *s) { while (*s) *p++ = *s++; return p; }
static char *put_num(char *p, uint32_t v)
{
    if (v >= 100u) *p++ = (char)('0' + v / 100u);
    if (v >= 10u) *p++ = (char)('0' + v / 10u % 10u);
    *p++ = (char)('0' + v % 10u);
    return p;
}

#define BAT_LO 505u                             /* ADC reading of an empty / a full battery: an estimate (to be set from two real readings) */
#define BAT_HI 630u
static uint32_t bat_pct(uint32_t raw) { return raw <= BAT_LO ? 0u : raw >= BAT_HI ? 100u : (raw - BAT_LO) * 100u / (BAT_HI - BAT_LO); }   /* like a phone: 0..100 % */
static void draw_battery(uint32_t raw)          /* top right: a battery with four bars, and its percentage under it (the font of the knob names) */
{
    uint32_t pct = bat_pct(raw), lv = (pct + 12u) / 25u, i;
    uint16_t c = lv == 0u ? RGB(255, 80, 90) : C_LAB;
    char s[6], *p = put_num(s, pct);
    *p++ = '%'; *p = 0;
    cv_begin(48, 38, C_BG);
    cv_rect(8, 2, 30, 10, c);
    cv_rect(9, 3, 28, 8, C_BG);
    cv_rect(38, 5, 3, 4, c);
    for (i = 0; i < lv; i++) cv_rect((int32_t)(11u + 6u * i), 5, 5, 4, c);
    cv_text(24 - (int32_t)text_w(&FONT_S, s) / 2, 18, &FONT_S, s, C_LAB);
    cv_blit(192, 0);
    lcd_sync();
}

static const uint16_t VCOL[2] = {C_ARP, C_WAV};
static void draw_title(uint32_t tg)             /* the voice's name in dot-matrix letters: ARP, WAV (the same as the emulator) */
{
    static const char *const NM[2] = {"ARP", "WAV"};
    uint32_t l, r, q;
    cv_begin(68, 28, C_BG);
    for (l = 0; l < 3u; l++) {
        const uint8_t *rows = dm_rows(NM[tg][l]);
        for (r = 0; r < 7u; r++)
            for (q = 0; q < 5u; q++)
                if (rows[r] >> (4u - q) & 1u) cv_rect((int32_t)((l * 6u + q) * 4u), (int32_t)(r * 4u), 3, 3, VCOL[tg]);
    }
    cv_blit(86, 8);
    lcd_sync();
}
static const uint8_t VORD[2] = {0, 1};                          /* the PRESETS knob, left to right: ARP WAV */
static const uint8_t UIMAP[2][2][4] = {{{6, 5, 0, 31}}, {{12, 13, 14, 15}}};
static const char *const UINAME[2][2][4] = {
    {{"DELAY", "RANGE", "CUTOFF", "RUSH"}, {"", "", "", ""}},
    {{"ENV MOD", "DECAY", "RESO", "CUTOFF"}, {"", "", "", ""}}};

static void draw_load(uint32_t cpu, uint32_t bat)       /* the foot: the audio load and the battery */
{
    char s[44], *p;
    p = put(s, "CPU "); p = put_num(p, cpu); p = put(p, "%   BAT "); p = put_num(p, bat_pct(bat)); p = put(p, "%"); *p = 0;
    box(222, &FONT_S, s, C_CPU);
}

static void draw_knob(uint32_t y, uint32_t v, uint16_t col, const char *name)
{
    cv_begin(240, 22, C_BG);
    cv_text(12, 3, &FONT_S, name, C_LAB);
    cv_rect(104, 9, 124, 4, C_TRK);
    cv_rect(104, 9, (int32_t)(v * 124u / 127u), 4, col);
    cv_blit(0, y);
}
static uint32_t row_y(uint32_t tgt, uint32_t row) { (void)tgt; return 46u + 26u * row; }   /* five rows, then the strip (y 176) */

static const char *const NOTE_NAME[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static void draw_grid(uint32_t n, uint32_t cur, uint32_t run, uint32_t play, uint32_t pend)     /* the 16 boxes: notes written, the cursor (EDIT) or the box playing */
{
    uint32_t q, r;
    for (r = 0; r < 2u; r++) {
        cv_begin(240, 20, C_BG);
        for (q = 8u * r; q < 8u * r + 8u; q++) {
            uint32_t on = q < n, here = run ? (play == q) : (cur == q), pd = !run && cur == q && pend != 255u;
            int32_t x = (int32_t)(8u + 28u * (q - 8u * r));
            uint16_t bd = here && !run ? RGB(255, 255, 255) : on ? RGB(120, 78, 106) : RGB(64, 40, 58);
            uint16_t bg = here && run ? C_SEQ : on ? RGB(58, 32, 52) : C_BG;
            cv_rect(x, 0, 26, 20, bd);
            cv_rect(x + 1, 1, 24, 18, bg);
            if (on || pd) {
                char s[5], *p = s;
                uint32_t nt = (uint32_t)((int32_t)(KEY0 + (pd ? pend : (uint32_t)sq[q])) - 12 + 12 * octv[5]);
                p = put(p, NOTE_NAME[nt % 12u]); *p++ = (char)('0' + (nt / 12u - 1u)); *p = 0;
                cv_text(x + (26 - text_w(&FONT_S, s)) / 2, 3, &FONT_S, s, here && run ? RGB(42, 15, 34) : pd ? RGB(190, 190, 190) : C_SEQ);
            }
        }
        cv_blit(0, 160u + 22u * r);
    }
    lcd_sync();
}

/* ---- the main loop: no settings are kept; every start is the same */
static struct { uint8_t v[NP], vol[7], bpm, dbpm, pos, tgt, page; } set;
static uint32_t q_rec;                          /* SEQ: REC is armed, every key is heard and written */
static const uint8_t DEF[NP] = {42, 0, 30, 45, 0, 34, 50, 0, 0, 0, 0, 0, 48, 60, 42, 54, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 127, 0, 0, 0,
                                0, 0, 0, 0, 0, 0, 0, 0, 0, 64, 0, 20, 0, 0, 0, 0, 50, 0, 30, 45, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

static void set_defaults(void)
{
    uint32_t i;
    for (i = 0; i < NP; i++) set.v[i] = DEF[i];
    for (i = 0; i < 7u; i++) set.vol[i] = 127;
    set.bpm = 90; set.dbpm = 90; set.pos = 0; set.tgt = 0; set.page = 0;
}

static void apply_tempo(uint32_t bpm)
{
    uint32_t len = 661500u / bpm;               /* 44100 * 60 / (4 * bpm) */
    gate_len = len * 3u / 5u;
    step_len = len;
}

static uint32_t lowest(uint32_t m, uint32_t *k)
{
    uint32_t i;
    for (i = 0; i < 27u; i++) if (m >> i & 1u) { *k = i; return 1; }
    return 0;
}

static int32_t turn(uint32_t *t, int32_t e)     /* detents -> a step; turn fast and it gets bigger */
{
    int32_t step = (fm1_ms - *t < 90u || e > 1 || e < -1) ? 10 : 4;
    *t = fm1_ms;
    return step * e;
}

static void seq_key(uint32_t k)                 /* a key is heard; when REC is armed it is also written in the next box */
{
    q_inc = note_inc(KEY0 + k - 12u + (uint32_t)(12 * octv[5])); q_hold = 1; q_evt++;
    if (q_rec) {
        sq[sqc] = (uint8_t)k; sqk[sqc] = (uint8_t)k;
        if (sqc >= sqn) sqn = sqc + 1u;
        sqc = (sqc + 1u) % 16u;
    }
}

static void draw_status(uint32_t bpm)           /* top left: the tempo, only the number (the font of the knob names) */
{
    char s[6], *p = put_num(s, bpm);
    *p = 0;
    cv_begin(60, 16, C_BG);                     /* 60 wide from x 12: it ends well before the title (x 86) */
    cv_text(0, 0, &FONT_S, s, C_LAB);
    cv_text(1, 0, &FONT_S, s, C_LAB);           /* drawn twice, one pixel apart: a little heavier than the battery percentage */
    cv_blit(12, 8);
    lcd_sync();
}

#define STRIP_Y 176
static uint16_t am(uint16_t c, uint32_t a) { return dm_mix(c, a > 256u ? 256u : a); }
static uint32_t strip_draw(uint32_t tg)         /* under the knobs: the recording bar, the loop done, the bass squares, the arp squares */
{
    uint32_t now = fm1_ms, T = ui_T, i, rk = ui_rk, shown = 1;
    int32_t rem = (int32_t)(ui_done - T);
    cv_begin(240, 64, C_BG);
    if (rk && ui_rlen) {                        /* recording: a bar that fills (the squares of the bass, or four of the arp) */
        uint32_t pr = (T - ui_rt0) * 1000u / ui_rlen, n = 16u, w;
        if (pr > 1000u) pr = 1000u;
        w = 240u * pr / 1000u;
        cv_rect(0, 24, 240, 16, am(C_ARP, 56));
        cv_rect(0, 24, (int32_t)w, 16, am(C_ARP, 243));
        for (i = 1; i < n; i++) { uint32_t x = i * 240u / n; cv_rect((int32_t)x, 24, 1, 16, x < w ? RGB(255, 180, 224) : am(RGB(255, 255, 255), 90)); }
    } else if (rem > 0 && rem < 24256) {        /* the loop is written: a blue bar that fades in fast, then is gone */
        uint32_t lf = 1000u - (uint32_t)rem * 1000u / 24255u, a = lf < 700u ? 20u + 223u * lf / 700u : 243u * (1000u - lf) / 300u;
        cv_rect(0, 24, 240, 16, am(C_WAV, a));
    } else if (tg == 1u) {                      /* the bass: 16 squares = the 64 steps by four; faint where the loop has notes, lit when you hear them */
        for (i = 0; i < 16u; i++) {
            uint32_t age = now - b_lit_ms[i], lf = age < 450u ? 1000u - age * 1000u / 450u : 0u;
            cv_rect((int32_t)(i * 15u), 24, 12, 16, am(C_WAV, 26u + ((ui_has >> i & 1u) ? 51u : 0u) + 179u * lf / 1000u));
        }
    } else if (tg == 0u) {                      /* the arp: the same 16 squares as the bass (faint when nothing plays), one lights at each note and fades */
        for (i = 0; i < 16u; i++) {
            uint32_t age = now - a_lit_ms[i], lf = age < 450u ? 1000u - age * 1000u / 450u : 0u;
            cv_rect((int32_t)(i * 15u), 24, 12, 16, am(C_ARP, 26u + (a_mask ? 51u : 0u) + 179u * lf / 1000u));
        }
    } else shown = 0;
    if (shown) { cv_blit(0, STRIP_Y); lcd_sync(); }
    return shown;
}

static void app_main(void)
{
    uint32_t prev = 0, drawn[5] = {~0u, ~0u, ~0u, ~0u, ~0u}, view_drawn = ~0u, kt[6] = {0, 0, 0, 0, 0, 0}, k, b, rel, bat = 0, bat_t = 0, bat_drawn = ~0u, bpm_drawn = ~0u, strip_t = 0, strip_on = 0;
    int32_t e;

    set_defaults();
    for (k = 0; k < NP; k++) P[k] = set.v[k];
    for (k = 0; k < 7u; k++) VOL[k] = set.vol[k];
    apply_tempo(set.bpm);
    octv[0] = 0; boct = -1;
    fm1_led_key(BTN_FX, 0); fm1_led_key(BTN_SEL, 0); fm1_led_key(BTN_PLAY, 0);

    splash();

    for (;;) {
        uint32_t keys, down, up, tg;
        platform_poll();
        tg = set.tgt;
        cur_tg = tg;

        keys = fm1_in.notes;
        down = keys & ~prev;
        up = prev & ~keys;
        prev = keys;
        for (k = 0; k < 27u; k++) {             /* the keys go to the audio interrupt, which owns the clock and the loops */
            if (down >> k & 1u) ev_post(k);
            if (up >> k & 1u) ev_post(32u + k);
        }

        b = fm1_input_edges(&rel);
        if (b & (1u << BTN_REC)) ev_post(EV_REC);
        if (b & (1u << BTN_EDIT)) {             /* the last record of this voice goes */
            ev_post(EV_EDIT);
        }
        if (b & (1u << BTN_OCT_DOWN)) { if (tg == 0u) { if (octv[0] > -1) octv[0]--; } else if (tg == 1u) { if (boct > -2) boct--; } }
        if (b & (1u << BTN_OCT_UP)) { if (tg == 0u) { if (octv[0] < 1) octv[0]++; } else if (tg == 1u) { if (boct < 0) boct++; } }
        if (b & (1u << BTN_HOME)) {             /* the whole track goes; every knob, the volumes, the tempo and the octaves back to their start */
            uint32_t t = fm1_ms;
            ev_post(EV_HOME);
            while (ev_r != ev_w && fm1_ms - t < 40u) platform_poll();      /* (the audio interrupt takes the sounding notes' settings first) */
            for (k = 0; k < NP; k++) set.v[k] = DEF[k];
            for (k = 0; k < 7u; k++) set.vol[k] = 127;
            set.bpm = 90; apply_tempo(90);
            octv[0] = 0; boct = -1;
            h_evt++;
        }

        if ((e = fm1_enc_take(ENC_PRESETS)) != 0) {   /* left to right: ARP WAV */
            int32_t t = (int32_t)set.pos + (e > 0 ? 1 : -1);
            t = t < 0 ? 0 : t > 1 ? 1 : t;
            if ((uint8_t)t != set.pos) ev_post(EV_REL);
            set.pos = (uint8_t)t; set.tgt = VORD[t]; tg = set.tgt; cur_tg = tg;
        }
        for (k = 0; k < 4u; k++) {              /* the four knobs act on the voice */
            uint8_t *v = &set.v[UIMAP[tg][0][k]];
            if ((e = fm1_enc_take(ENC_KNOB1 + k)) != 0) {
                int32_t x;
                x = (int32_t)*v + turn(&kt[k], e);
                *v = (uint8_t)(x < 0 ? 0 : x > 127 ? 127 : x);
            }
        }
        if ((e = fm1_enc_take(ENC_ALGORITHM)) != 0) {   /* the volume of the voice */
            int32_t x = (int32_t)set.vol[tg] + turn(&kt[4], e);
            set.vol[tg] = (uint8_t)(x < 0 ? 0 : x > 127 ? 127 : x);
        }
        if ((e = fm1_enc_take(ENC_SELECT)) != 0) {      /* the tempo */
            int32_t x = (int32_t)set.bpm + ((fm1_ms - kt[5] < 90u || e > 1 || e < -1) ? 3 : 1) * e;
            kt[5] = fm1_ms;
            x = x < 40 ? 40 : x > 200 ? 200 : x;
            if (x != (int32_t)set.bpm) { set.bpm = (uint8_t)x; apply_tempo((uint32_t)x); }
        }
        for (k = 0; k < NP; k++) P[k] = set.v[k];
        for (k = 0; k < 7u; k++) VOL[k] = set.vol[k];

        for (k = 0; k < 27u; k++)               /* held keys and the latched chord */
            fm1_led_key(KEY_LED(k), (keys >> k & 1u) || (a_mask >> k & 1u));
        fm1_led_key(BTN_REC, ui_rk || (ui_arm && ((fm1_ms / 280u) & 1u)));

        if (tg != view_drawn) {
            lcd_fill(0, 44, 240, 196, C_BG);
            view_drawn = tg;
            cv_begin(190, 36, C_BG); cv_blit(0, 8); lcd_sync();               /* wipe the old title; the battery stays */
            draw_title(tg);
            for (k = 0; k < 5u; k++) drawn[k] = ~0u;
            bpm_drawn = ~0u; strip_on = 0;
        }
        for (k = 0; k < 5u; k++) {
            uint32_t v = k < 4u ? set.v[UIMAP[tg][0][k]] : set.vol[tg];
            if (v != drawn[k]) { drawn[k] = v; draw_knob(row_y(tg, k), v, VCOL[tg], k < 4u ? UINAME[tg][0][k] : "VOLUME"); }
        }
        if (set.bpm != bpm_drawn) { bpm_drawn = set.bpm; draw_status(set.bpm); }
        if (fm1_ms - strip_t >= 50u) {
            strip_t = fm1_ms;
            if (strip_draw(tg)) strip_on = 1;
            else if (strip_on) { lcd_fill(0, STRIP_Y, 240, 64, C_BG); strip_on = 0; }
        }
        if (fm1_ms - bat_t > 2000u || !bat) {            /* the battery, every 2 s, smoothed */
            int32_t r = fm1_adc_read(FM1_ADC_BATT);
            bat_t = fm1_ms;
            if (r >= 0) bat = bat ? (bat * 3u + (uint32_t)r + 2u) / 4u : (uint32_t)r + 1u;
        }
        if (bat != bat_drawn) { bat_drawn = bat; draw_battery(bat); }
    }
}
