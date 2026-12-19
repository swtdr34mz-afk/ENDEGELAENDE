/* The track menu's PLAYMODE and GENERATE parts, shared by the panel and the SEQ view. */
#pragma once
#include "../PluginProcessor.h"

namespace genmenu {
enum { ID_PLAY = 3000, ID_EUC = 3100, ID_RND = 3200, ID_BEAT = 3300, ID_BEATALL = 3400 };

inline void add(juce::PopupMenu &m, HzProcessor &proc, int t)
{
    const auto &ts = proc.current().t[t];
    juce::PopupMenu pm, gen, euc, rnd, beat, beatAll;
    for (int i = 0; i < hz::NPLAY; ++i)
        pm.addItem(ID_PLAY + i, juce::String(hz::PLAY_NAME[i]) + " - " + hz::PLAY_INFO[i], true, hz::playOf(ts) == i);
    const int len = juce::jmax(1, (int)ts.length);
    for (int n = 1; n <= len; ++n) euc.addItem(ID_EUC + n, juce::String(n) + " of " + juce::String(len) + " steps");
    for (int d = 1; d <= 9; ++d) rnd.addItem(ID_RND + d, juce::String(d * 10) + " %");
    for (int b = 0; b < hz::NBEAT; ++b) { beat.addItem(ID_BEAT + b, hz::BEAT_NAME[b]); beatAll.addItem(ID_BEATALL + b, hz::BEAT_NAME[b]); }
    gen.addSubMenu("Euclidean: hits spread evenly", euc);
    gen.addSubMenu("Random: density", rnd);
    gen.addSubMenu("Beat: this track", beat);
    gen.addSubMenu("Beat: all 8 tracks", beatAll);
    m.addSubMenu(juce::String("Playmode: ") + hz::PLAY_NAME[hz::playOf(ts)], pm);
    m.addSubMenu("Generate", gen);
}

/* true if r was ours; what it did goes into a / b for the OLED */
inline bool handle(HzProcessor &proc, int t, int r, juce::String &a, juce::String &b)
{
    using namespace hz;
    if (r >= ID_PLAY && r < ID_PLAY + NPLAY) {
        const int pm = r - ID_PLAY;
        proc.editCurrent([&](Pattern &p) { p.t[t].play = (uint8_t)pm; p.t[t].playTag = PLAY_TAG; }, juce::String(TR_SHORT[t]) + " PLAYMODE");
        a = "PLAYMODE"; b = PLAY_NAME[pm]; return true;
    }
    if (r > ID_EUC && r <= ID_EUC + NSTEP) {
        const int n = r - ID_EUC;
        proc.editCurrent([&](Pattern &p) { const int len = juce::jmax(1, (int)p.t[t].length); euclid(p.t[t], n, len, 0); }, juce::String(TR_SHORT[t]) + " EUCLIDEAN");
        a = "EUCLID"; b = juce::String(n) + "/" + juce::String((int)proc.current().t[t].length); return true;
    }
    if (r > ID_RND && r < ID_RND + 10) {
        const float d = (float)(r - ID_RND) / 10.0f;
        const uint32_t seed = (uint32_t)juce::Random::getSystemRandom().nextInt();
        proc.editCurrent([&](Pattern &p) { randomFill(p.t[t], d, seed); }, juce::String(TR_SHORT[t]) + " RANDOM");
        a = "RANDOM"; b = juce::String(r - ID_RND) + "0%"; return true;
    }
    if (r >= ID_BEAT && r < ID_BEAT + NBEAT) {
        proc.editCurrent([&](Pattern &p) { beatFill(p.t[t], t, r - ID_BEAT); }, juce::String(TR_SHORT[t]) + " BEAT");
        a = "BEAT"; b = BEAT_NAME[r - ID_BEAT]; return true;
    }
    if (r >= ID_BEATALL && r < ID_BEATALL + NBEAT) {
        proc.editCurrent([&](Pattern &p) { for (int i = 0; i < NTR; ++i) beatFill(p.t[i], i, r - ID_BEATALL); }, "BEAT");
        a = "BEAT"; b = BEAT_NAME[r - ID_BEATALL]; return true;
    }
    return false;
}
} // namespace genmenu
