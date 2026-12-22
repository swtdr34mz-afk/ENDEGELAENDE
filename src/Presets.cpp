/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (ENDEGELAENDE) */
/* The factory projects: INIT (the default kit, an empty bank) and three SIGNATURE kits to learn from - parameter
 * locks, trig conditions, retrigs, micro timing, the euclidean generator, the FX track. Your own sounds you build and
 * share yourself; no factory library. */
#include "PluginProcessor.h"
#include <cstring>

using namespace hz;

int HzProcessor::numFactory() const { return 4; }

void HzProcessor::factoryProject(int idx)
{
    for (int p = 0; p < numParams(); ++p) setValue(p, hz::params()[(size_t)p].def);
    for (int i = 0; i < NPAT; ++i) setPattern(i, Pattern());
    for (int i = 0; i < NPOOL; ++i) setPoolSound(i, PoolSound());
    for (auto &s : scene) for (auto &t : s) for (float &x : t) x = std::numeric_limits<float>::quiet_NaN();
    for (auto &s : xoy) for (auto &t : s) for (float &x : t) x = std::numeric_limits<float>::quiet_NaN();   /* (X and Y belong to the kit before) */
    std::memset(perf, 0, sizeof perf);
    setChain({});
    curPat.store(0);
    auto P = [&](int t, int tp, float v) { setValue(pidx(t, tp), v); };
    auto G = [&](int g, float v) { setValue(gidx(g), v); };
    auto tempo = [&](double bpm) { G(G_TEMPO, (float)((bpm - 30.0) / 270.0)); };
    /* every project: scene 1 opens the filters wide with a little drive, scene 2 is a dark wash; macro 1 adds reverb
     * and delay to the snare and the perc, macro 2 bends the tom up */
    for (int t = 0; t < NTR; ++t) { scene[0][t][TP_F_FRQ] = 1.0f; scene[0][t][TP_A_OVR] = 0.35f; scene[1][t][TP_F_FRQ] = 0.45f; scene[1][t][TP_A_REV] = 0.5f; }
    for (int t : {T_SD, T_PC}) { perf[0][t][TP_A_REV] = 0.6f; perf[0][t][TP_A_DEL] = 0.5f; }
    perf[1][T_TM][TP_SRC0] = 0.3f;
    if (idx == 0) { tempo(120.0); return; }
    Pattern p;
    auto trig = [&](int t, int s, int vel = -1) -> Step & {
        Step &st = p.t[t].s[s];
        st.type = TRIG_NOTE;
        if (vel >= 0) st.vel = (uint8_t)vel;
        return st;
    };
    if (idx == 1) {   /* SIG ENDSTATION: warehouse techno - a long T-bridge kick, a rumble tom under it, metal hats */
        tempo(132.0);
        P(T_KD, TP_SRC1, 0.46f); P(T_KD, TP_A_OVR, 0.18f); P(T_KD, TP_A_VOL, 0.82f);
        P(T_TM, TP_A_OVR, 0.22f); P(T_TM, TP_F_FRQ, 0.32f); P(T_TM, TP_F_RES, 0.3f);
        P(T_TM, TP_A_REV, 0.18f); P(T_TM, TP_A_VOL, 0.4f); P(T_TM, TP_SRC0, 0.22f); P(T_TM, TP_SRC1, 0.45f);
        P(T_SD, TP_A_REV, 0.3f); P(T_SD, TP_A_VOL, 0.62f); P(T_SD, TP_A_OVR, 0.25f);
        P(T_PC, TP_A_REV, 0.4f); P(T_PC, TP_A_DEL, 0.35f); P(T_PC, TP_A_VOL, 0.5f); P(T_PC, TP_A_PAN, 0.38f);
        P(T_CH, TP_A_VOL, 0.5f); P(T_CH, TP_A_PAN, 0.6f); P(T_CH, TP_F_FRQ, 0.82f);
        P(T_CH, TP_L_DST, choiceValue(1 + TP_A_DEC, NLFODST + 1)); P(T_CH, TP_L_SPD, 0.55f); P(T_CH, TP_L_DEP, 0.25f);
        P(T_OH, TP_A_VOL, 0.42f); P(T_OH, TP_A_PAN, 0.42f); P(T_CY, TP_A_VOL, 0.3f); P(T_CY, TP_A_REV, 0.45f);
        P(T_SP, TP_A_VOL, 0.38f); P(T_SP, TP_A_DEL, 0.55f); P(T_SP, TP_A_PAN, 0.65f);
        G(G_DLY_TIM, 24.0f / 127.0f); G(G_DLY_X, 1.0f); G(G_DLY_FDB, 0.5f); G(G_DLY_VOL, 0.45f); G(G_DLY_HPF, 0.35f);
        G(G_REV_DEC, 0.62f); G(G_REV_VOL, 0.5f); G(G_REV_HPF, 0.3f);
        G(G_CMP_THR, 0.68f); G(G_CMP_RAT, choiceValue(1, 4)); G(G_CMP_MUP, 0.12f); G(G_CMP_SEQ, choiceValue(1, 4));
        G(G_DIS_AMT, 0.1f);
        for (int s : {0, 4, 8, 12}) trig(T_KD, s, 118);
        for (int s : {2, 6, 10, 14}) { Step &r = trig(T_TM, s, 80); r.note = -12; }
        { Step &r = trig(T_TM, 15, 60); r.note = -12; r.cond = C_PCT; r.condA = 10; }
        { Step &s4 = trig(T_SD, 12, 100); s4.cond = C_AB; s4.condA = 2; s4.condB = 2; }
        trig(T_PC, 4, 95); trig(T_PC, 12, 95);
        { Step &x = trig(T_PC, 15, 70); x.retrig = 1; x.rtrRate = 12; x.rtrLen = 4; x.rtrVel = -60; x.cond = C_AB; x.condA = 4; x.condB = 4; }
        for (int s = 0; s < 16; ++s) { Step &h = trig(T_CH, s, s % 4 == 2 ? 105 : 62); if (s % 2) h.micro = 3; }
        for (int s : {2, 6, 10, 14}) { Step &o = trig(T_OH, s, 88); o.setLock(TP_SRC1, s == 14 ? 0.8f : 0.5f); }
        { Step &c = trig(T_CY, 0, 90); c.cond = C_AB; c.condA = 1; c.condB = 4; }
        euclid(p.t[T_SP], 5, 13, 2);
        for (int s = 0; s < 13; ++s) if (p.t[T_SP].s[s].type) p.t[T_SP].s[s].note = (int8_t)((s * 7) % 12 - 5);
    } else if (idx == 2) {   /* SIG FUNKLOCH: broken electro - FM kick, chip stabs, euclidean percussion, rolls */
        tempo(128.0);
        setMachine(T_KD, M_BD_SHARP); setMachine(T_SD, M_SD_FM); setMachine(T_PC, M_RS_HARD); setMachine(T_CY, M_BD_FM);
        P(T_KD, TP_A_OVR, 0.3f); P(T_SD, TP_A_REV, 0.25f); P(T_SD, TP_A_VOL, 0.62f);
        P(T_PC, TP_A_DEL, 0.5f); P(T_PC, TP_A_PAN, 0.3f); P(T_PC, TP_A_VOL, 0.5f);
        P(T_CY, TP_A_VOL, 0.45f); P(T_CY, TP_A_PAN, 0.7f); P(T_CY, TP_SRC0, 0.7f);
        P(T_CH, TP_A_VOL, 0.48f); P(T_OH, TP_A_VOL, 0.38f);
        P(T_SP, TP_A_VOL, 0.42f); P(T_SP, TP_A_DEL, 0.45f); P(T_SP, TP_F_FRQ, 0.6f); P(T_SP, TP_F_RES, 0.35f);
        P(T_SP, TP_L_DST, choiceValue(1 + TP_F_FRQ, NLFODST + 1)); P(T_SP, TP_L_SPD, 0.4f); P(T_SP, TP_L_DEP, 0.35f);
        G(G_DLY_TIM, 18.0f / 127.0f); G(G_DLY_FDB, 0.4f); G(G_DLY_VOL, 0.5f);
        G(G_REV_DEC, 0.45f); G(G_REV_VOL, 0.4f); G(G_CMP_THR, 0.62f); G(G_CMP_RAT, choiceValue(2, 4)); G(G_CMP_MUP, 0.14f);
        G(G_SWING, 0.18f);
        for (int s : {0, 6, 10}) trig(T_KD, s, 120);
        { Step &b = trig(T_KD, 3, 85); b.cond = C_PCT; b.condA = 12; }
        trig(T_SD, 4, 108); trig(T_SD, 12, 108);
        { Step &r = trig(T_SD, 14, 45); r.retrig = 1; r.rtrRate = 12; r.rtrLen = 8; r.rtrVel = 100; r.cond = C_AB; r.condA = 2; r.condB = 2; }
        euclid(p.t[T_CH], 11, 16, 1);
        for (int s = 0; s < 16; ++s) if (p.t[T_CH].s[s].type) p.t[T_CH].s[s].vel = (uint8_t)(s % 2 ? 58 : 100);
        { Step &o = trig(T_OH, 7, 90); o.setLock(TP_SRC1, 0.7f); }
        euclid(p.t[T_PC], 3, 7, 0);
        euclid(p.t[T_CY], 2, 5, 1);
        for (int s : {0, 3, 8, 11, 14}) { Step &c = trig(T_SP, s, 100); c.note = (int8_t)(s == 8 ? 3 : (s == 14 ? -2 : 0)); }
    } else {   /* SIG ABSTELLGLEIS: dusty half-time - acoustic kick, natural snare, the clap late, a slow ride */
        tempo(88.0);
        setMachine(T_KD, M_BD_ACOUSTIC); setMachine(T_SD, M_SD_NATURAL); setMachine(T_CY, M_CY_RIDE);
        setMachine(T_CH, M_HH_BASIC); setMachine(T_OH, M_HH_BASIC); setMachine(T_SP, M_SD_NATURAL);
        P(T_KD, TP_A_OVR, 0.35f); P(T_KD, TP_F_FRQ, 0.7f);
        P(T_SD, TP_A_REV, 0.32f); P(T_SD, TP_A_OVR, 0.3f); P(T_SD, TP_F_FRQ, 0.78f);
        P(T_PC, TP_A_REV, 0.35f); P(T_PC, TP_A_VOL, 0.5f);
        P(T_CH, TP_A_VOL, 0.45f); P(T_CH, TP_F_FRQ, 0.7f); P(T_OH, TP_SRC3, 0.6f); P(T_OH, TP_A_VOL, 0.36f);
        P(T_CY, TP_A_VOL, 0.32f); P(T_CY, TP_A_PAN, 0.65f);
        P(T_SP, TP_A_VOL, 0.3f); P(T_SP, TP_A_REV, 0.5f); P(T_SP, TP_A_PAN, 0.3f);
        G(G_REV_DEC, 0.4f); G(G_REV_VOL, 0.45f); G(G_REV_LPF, 0.6f);
        G(G_CMP_THR, 0.6f); G(G_CMP_RAT, choiceValue(1, 4)); G(G_CMP_MUP, 0.15f); G(G_DIS_AMT, 0.18f);
        G(G_SWING, 0.35f); G(G_AGE, 0.45f);
        for (int s : {0, 7, 10}) trig(T_KD, s, s ? 95 : 120);
        { Step &g = trig(T_KD, 15, 70); g.cond = C_PCT; g.condA = 10; }
        { Step &s1 = trig(T_SD, 8, 112); s1.micro = 4; }
        { Step &gh = trig(T_SD, 13, 38); gh.micro = -3; gh.cond = C_PCT; gh.condA = 12; }
        { Step &c = trig(T_PC, 8, 80); c.micro = 9; }
        for (int s = 0; s < 16; s += 2) trig(T_CH, s, s % 4 ? 55 : 90);
        { Step &o = trig(T_OH, 14, 75); o.cond = C_AB; o.condA = 2; o.condB = 2; }
        for (int s : {0, 4, 8, 12}) trig(T_CY, s, 70);
        { Step &x = trig(T_SP, 11, 60); x.cond = C_AB; x.condA = 4; x.condB = 4; }
    }
    setPattern(0, p);
}
