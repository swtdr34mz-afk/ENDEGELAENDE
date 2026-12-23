#include <map>
#include <typeinfo>
#include <set>
#include <typeinfo>
/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (ENDEGELAENDE) */
/* A picture of the editor without a window, and the checks a human would make looking at it: no control overlaps
 * another, the window's first size is sane, the panel survives being opened and closed, the state comes back.
 *   EndegelaendeShot out.png [scale] [preset] [crop x y w h] */
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "ui/Poly.h"
#include "SwtdLink.h"
#include <cstdio>

#include "../src/SwtdWelcome.h"
#include "../src/ui/GenMenu.h"
/* PLAYBACK with a DAW's clock as DAWs really tell it (exact, rounded to ticks, a float, jittering) and with the own
 * PLAY: every step plays once, and in a chain every pattern starts exactly on its beat, never one block late. */
struct FakeHost : juce::AudioPlayHead {
    double ppq = 0.0, bpm = 125.0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo i;
        i.setIsPlaying(true), i.setBpm(bpm), i.setPpqPosition(ppq);
        return i;
    }
};
static int playbackTest()
{
    int bad = 0, runs = 0;
    static const char *const HOST[5] = { "DAW exact", "DAW ticks", "DAW float", "DAW jitter", "own PLAY" };
    for (int host = 0; host < 5; ++host)
        for (int blk : { 64, 441, 512, 1024 })
            for (double bpm : { 120.0, 125.0, 133.7 })
                for (int chained = 0; chained < 2; ++chained) {
                    auto p = std::make_unique<HzProcessor>();
                    p->setPlayConfigDetails(0, 2 * (1 + hz::NVOICE), 48000.0, blk);
                    p->prepareToPlay(48000.0, blk);
                    hz::Pattern a = p->pattern(0), b;
                    for (auto &t : a.t) for (auto &s : t.s) s = hz::Step();
                    for (auto &t : a.t) t.length = 16, t.speed = 4;
                    b = a;
                    for (int s = 0; s < 16; s += chained ? 4 : 1) a.t[0].s[s].type = b.t[1].s[s].type = hz::TRIG_NOTE;
                    if (!chained) { auto &c = a.t[2].s[0]; c.type = hz::TRIG_NOTE, c.cond = hz::C_AB, c.condA = 1, c.condB = 2; }   /* every other pass */
                    p->setPattern(0, a), p->setPattern(1, b);
                    p->curPat.store(0);
                    if (chained) p->setChain({ 0, 1 });
                    FakeHost h;
                    h.bpm = bpm;
                    if (host < 4) p->setPlayHead(&h);
                    else { auto *q = p->apvts.getParameter("tempo"); juce::ignoreUnused(q); p->setInternalPlay(true); }
                    juce::AudioBuffer<float> buf(2 * (1 + hz::NVOICE), blk);
                    juce::MidiBuffer m;
                    juce::Random rnd(3);
                    uint32_t n0 = 0, n1 = 0;
                    int hits = 0, wrong = 0;
                    double pos = 0.0;
                    const double grid = chained ? 1.0 : 0.25;
                    while (pos < 63.6) {
                        h.ppq = host == 1 ? std::round(pos * 960.0) / 960.0 : host == 2 ? (double)(float)pos : host == 3 ? std::max(0.0, pos + (rnd.nextDouble() - 0.5) * 0.002) : pos;
                        p->processBlock(buf, m);
                        const double len = (host < 4 ? bpm : p->bpmNow.load()) / 60.0 * blk / 48000.0;
                        const int d0 = (int)(p->firedNum(0) - n0), d1 = (int)(p->firedNum(1) - n1);
                        n0 += (uint32_t)d0, n1 += (uint32_t)d1;
                        if (d0 + d1 > 0) {
                            hits += d0 + d1;
                            const double g = std::ceil((pos - 0.004) / grid) * grid;   /* the step due in this block */
                            if (g > pos + len + 0.004) ++wrong;
                            const int bar = (int)std::floor(g / 4.0 + 1.0e-6);
                            if (chained && (bar % 2 == 0 ? d1 : d0) > 0) ++wrong;
                        }
                        pos += len;
                    }
                    const int want = (int)std::ceil(pos / grid - 1.0e-9);
                    ++runs;
                    const int ab = (int)p->firedNum(2);
                    if (hits != want || wrong > 0 || (!chained && ab != 8)) {
                        ++bad;
                        if (std::getenv("HZ_SEQTEST")) std::printf("  %-10s block %4d bpm %.1f %s: %d hits for %d, %d in the wrong place, A:B %d of 8\n", HOST[host], blk, bpm, chained ? "chain  " : "pattern", hits, want, wrong, chained ? 8 : ab);
                    }
                    p->setPlayHead(nullptr);
                }
    /* a loop of one bar in the DAW, going round in the middle of a block: sixteen steps a lap, none twice, none lost */
    for (int blk : { 64, 441, 512, 1024 })
        for (double bpm : { 120.0, 125.0, 133.7 }) {
            auto p = std::make_unique<HzProcessor>();
            p->setPlayConfigDetails(0, 2 * (1 + hz::NVOICE), 48000.0, blk);
            p->prepareToPlay(48000.0, blk);
            hz::Pattern a = p->pattern(0);
            for (auto &t : a.t) for (auto &s : t.s) s = hz::Step();
            for (auto &t : a.t) t.length = 16, t.speed = 4;
            for (int s = 0; s < 16; ++s) a.t[0].s[s].type = hz::TRIG_NOTE;
            a.t[1].s[0].type = hz::TRIG_NOTE;
            p->setPattern(0, a), p->curPat.store(0);
            FakeHost h;
            h.bpm = bpm;
            p->setPlayHead(&h);
            juce::AudioBuffer<float> buf(2 * (1 + hz::NVOICE), blk);
            juce::MidiBuffer m;
            double pos = 0.0, all = 0.0;
            while (all < 159.6) {
                h.ppq = pos;
                p->processBlock(buf, m);
                const double len = bpm / 60.0 * blk / 48000.0;
                pos += len, all += len;
                if (pos >= 4.0 - 1.0e-9) pos = std::max(0.0, pos - 4.0);
            }
            const int hits = (int)p->firedNum(0), ones = (int)p->firedNum(1), want = (int)std::ceil(all / 0.25 - 1.0e-9);
            ++runs;
            if (hits != want || ones != 40) {
                ++bad;
                if (std::getenv("HZ_SEQTEST")) std::printf("  DAW loop   block %4d bpm %.1f: %d hits for %d, step 1 %d for 40\n", blk, bpm, hits, want, ones);
            }
            p->setPlayHead(nullptr);
        }
    std::printf("playback clock: %s (%d of %d runs wrong)\n", bad == 0 ? "passed" : "FAILED", bad, runs);
    return bad == 0 ? 0 : 1;
}

/* SWTD LINK, D4WN's BEAT leads: what it plays by notes is hit for hit what the machine plays by itself, and steps, copies
   and lengths go over both ways */
static int linkTest()
{
    int fails = 0;
    auto say = [&](const char *what, bool ok, juce::String more = {}) { std::printf("link, %s: %s %s\n", what, ok ? "passed" : "FAILED", more.toRawUTF8()); fails += ok ? 0 : 1; };
    auto stateOf = [](HzProcessor &p) { juce::MemoryBlock mb; p.getStateInformation(mb); auto x = juce::AudioProcessor::getXmlFromBinary(mb.getData(), (int)mb.getSize()); return x != nullptr ? juce::ValueTree::fromXml(*x) : juce::ValueTree(); };
    auto put = [](HzProcessor &p, const juce::ValueTree &t) { juce::MemoryBlock mb; if (auto x = t.createXml()) juce::AudioProcessor::copyXmlToBinary(*x, mb); p.setStateInformation(mb.getData(), (int)mb.getSize()); };
    hz::Pattern a;
    for (auto &t : a.t) t.length = 16, t.speed = 4;
    for (int s = 0; s < 16; s += 4) a.t[0].s[s].type = hz::TRIG_NOTE;
    a.t[0].s[14].type = hz::TRIG_NOTE; a.t[0].s[14].retrig = 1; a.t[0].s[14].rtrRate = 8; a.t[0].s[14].rtrLen = 4;
    for (int s = 0; s < 16; ++s) { a.t[1].s[s].type = hz::TRIG_NOTE; a.t[1].s[s].swing = 1; }
    a.t[2].s[4].type = hz::TRIG_NOTE; a.t[2].s[4].micro = 9; a.t[2].s[4].cond = hz::C_AB; a.t[2].s[4].condA = 1; a.t[2].s[4].condB = 2;
    a.t[3].length = 12; a.t[3].s[0].type = a.t[3].s[7].type = hz::TRIG_NOTE; a.t[3].s[5].type = hz::TRIG_LOCK;
    for (int blk : { 64, 512, 1024 }) {
        std::unique_ptr<HzProcessor> m[2];
        FakeHost h;
        h.bpm = 125.0;
        for (auto &p : m) {
            p = std::make_unique<HzProcessor>();
            p->setPlayConfigDetails(0, 2 * (1 + hz::NVOICE), 48000.0, blk);
            p->prepareToPlay(48000.0, blk);
            p->setPattern(0, a); p->curPat.store(0);
            p->setPlayHead(&h);
        }
        auto st = stateOf(*m[0]);
        const auto pats = swtd::link::readPatterns(st);
        say("the pattern goes out whole", swtd::link::hasDetails(st) && !pats.empty() && pats[0].n == 0 && pats[0].length == 48 && swtd::link::dawValue(st) == "2");
        if (pats.empty()) return fails;
        st.setProperty("daw", "2", nullptr);
        put(*m[0], st);
        say("the host leads", m[0]->linked.load() && m[0]->dawMode.load() && (int)stateOf(*m[0])["daw"] == 2);
        juce::AudioBuffer<float> buf(2 * (1 + hz::NVOICE), blk);
        const double len = h.bpm / 60.0 * blk / 48000.0;
        double pos = 0.0;
        long nextStep = 0;
        uint32_t f0[2][hz::NTR] = {};
        for (int k = 0; k < 2; ++k) for (int t = 0; t < hz::NTR; ++t) f0[k][t] = m[k]->firedNum(t);
        double loud[2] = {};
        int off = 0, light = 0;
        while (pos < 47.9) {
            h.ppq = pos;
            juce::MidiBuffer notes, none;
            for (; nextStep * 0.25 < pos + len; ++nextStep)
                for (auto &r : pats[0].rows)
                    if (const int v = r.steps[(size_t)(nextStep % pats[0].length)]; v > 0)
                        notes.addEvent(juce::MidiMessage::noteOn(1, r.note, (juce::uint8)v), juce::jlimit(0, blk - 1, (int)((nextStep * 0.25 - pos) / len * blk)));
            for (int k = 0; k < 2; ++k) { m[k]->processBlock(buf, k == 0 ? notes : none); loud[k] += std::pow((double)buf.getRMSLevel(0, 0, blk), 2.0); }
            pos += len;
            for (int t = 0; t < hz::NTR; ++t) {
                const int d = (int)(m[0]->firedNum(t) - f0[0][t]) - (int)(m[1]->firedNum(t) - f0[1][t]);
                off = juce::jmax(off, std::abs(d));
                if (m[0]->stepNow[t].load() != m[1]->stepNow[t].load()) ++light;
            }
        }
        juce::String c;
        bool same = true;
        for (int t = 0; t < 4; ++t) { const int x = (int)(m[0]->firedNum(t) - f0[0][t]), y = (int)(m[1]->firedNum(t) - f0[1][t]); same = same && x == y && y > 0; c << x << "/" << y << " "; }
        say("led = alone, hit for hit", same && off <= 1 && (blk != 64 || light < 5) && std::fabs(loud[0] / loud[1] - 1.0) < 0.05, "block " + juce::String(blk) + ": " + c + "apart " + juce::String(off) + " light " + juce::String(light) + " loud " + juce::String(loud[0] / loud[1], 3));
        if (blk != 512) continue;
        /* steps from BEAT */
        swtd::link::Row r;
        r.note = hz::TR_NOTE[2]; r.steps.assign(48, 0); r.chance.assign(48, 100);
        for (int i = 4; i < 48; i += 16) r.steps[(size_t)i] = 100;
        r.steps[10] = 70; r.chance[10] = 50;
        juce::MidiBuffer mb;
        mb.addEvent(swtd::link::hostRow(0, r), 0);
        mb.addEvent(swtd::link::hostCopy(0, 5), 1);
        m[0]->processBlock(buf, mb);
        const auto p0 = m[0]->pattern(0), p5 = m[0]->pattern(5);
        const auto &x = p0.t[2];
        say("a step from the host", x.length == 48 && x.s[10].type == hz::TRIG_NOTE && x.s[10].vel == 70 && x.s[10].cond == hz::C_PCT && x.s[4].micro == 9 && x.s[20].micro == 9 && x.s[36].type == hz::TRIG_NOTE);
        say("a pattern copied", p5.t[2].s[10].type == hz::TRIG_NOTE && p5.t[0].s[14].retrig == 1);
        const auto back = swtd::link::readPatterns(stateOf(*m[0]));
        bool eq = false;
        for (auto &q : back[0].rows) if (q.note == r.note) eq = q.steps == r.steps && q.chance[10] == 50;
        say("what came back is what was sent", eq);
        swtd::link::Row s12;   /* a 12-step track stays one as long as it goes round */
        s12.note = hz::TR_NOTE[3]; s12.steps.assign(48, 0); s12.chance.assign(48, 100);
        for (int i = 3; i < 48; i += 12) s12.steps[(size_t)i] = 100;
        juce::MidiBuffer mc; mc.addEvent(swtd::link::hostRow(0, s12), 0);
        m[0]->processBlock(buf, mc);
        const auto p1 = m[0]->pattern(0);
        say("a 12-step track stays 12", p1.t[3].length == 12 && p1.t[3].s[3].type == hz::TRIG_NOTE && p1.t[3].s[0].type == hz::TRIG_NONE && p1.t[3].s[5].type == hz::TRIG_LOCK);
        m[0]->setDaw(false);
        say("DAWLESS gives it back", !m[0]->linked.load() && !m[0]->dawMode.load());
        h.ppq = 0.0;
        for (auto &p : m) p->setPlayHead(nullptr);
        a.t[1].speed = 2;
        m[1]->setPattern(0, a);
        const auto odd = stateOf(*m[1]);
        say("half speed: the machine plays itself", !swtd::link::hasDetails(odd) && swtd::link::hasExtras(odd) && swtd::link::dawValue(odd) == "1");
        a.t[1].speed = 4;
        /* the drag as MIDI: what you hear */
        auto lanes = [&](HzProcessor &p) { std::set<int> n; juce::MidiFile mf; auto f = p.writePatternMidi(); juce::FileInputStream in(f); mf.readFrom(in);
            for (int i = 0; i < mf.getNumTracks(); ++i) for (auto *e : *mf.getTrack(i)) if (e->message.isNoteOn()) n.insert(e->message.getNoteNumber()); return n; };
        m[1]->setPattern(0, a);
        m[1]->mutes.store(1u << 1);
        const auto mu = lanes(*m[1]);
        m[1]->mutes.store(0); m[1]->solos.store(1u << 0);
        const auto so = lanes(*m[1]);
        m[1]->solos.store(0);
        const auto al = lanes(*m[1]);
        say("MIDI drag: mute and solo", al.size() == 4 && mu.size() == 3 && mu.count(hz::TR_NOTE[1]) == 0 && so.size() == 1 && so.count(hz::TR_NOTE[0]) == 1, juce::String((int)al.size()) + " " + juce::String((int)mu.size()) + " " + juce::String((int)so.size()));
    }
    return fails;
}

int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (const char *rk = std::getenv("RENDERKITS")) {   /* RENDERKITS=dir: each SIGNATURE kit, 8 bars, as WAV */
        for (int k = 1; k <= 3; ++k) {
            HzProcessor pr;
            pr.setCurrentProgram(k);
            if (const char *an = std::getenv("ANALOG")) { pr.setValue(hz::gidx(hz::G_ANALOG), (float)std::atof(an)); pr.setValue(hz::gidx(hz::G_AGE), std::atof(an) > 0.0 ? 0.35f : 0.0f); }
            pr.setPlayConfigDetails(0, 2 * (1 + hz::NVOICE), 48000.0, 512);
            pr.prepareToPlay(48000.0, 512);
            pr.setInternalPlay(true);
            const int total = 48000 * 18;
            juce::AudioBuffer<float> b(2 * (1 + hz::NVOICE), 512), outb(2, total);
            juce::MidiBuffer mm;
            for (int at = 0; at < total; at += 512) {
                if (at > total - 48000) pr.setInternalPlay(false);
                b.clear(); pr.processBlock(b, mm);
                const int n = std::min(512, total - at);
                for (int c = 0; c < 2; ++c) outb.copyFrom(c, at, b, c, 0, n);
            }
            juce::File f(juce::String(rk) + "/kit" + juce::String(k) + ".wav");
            f.deleteFile();
            juce::WavAudioFormat wav;
            if (auto *os = f.createOutputStream().release())
                if (auto w = std::unique_ptr<juce::AudioFormatWriter>(wav.createWriterFor(os, 48000.0, 2, 24, {}, 0)))
                    w->writeFromAudioSampleBuffer(outb, 0, total);
            std::printf("kit %d  peak %.2f\n", k, outb.getMagnitude(0, total));
        }
        return 0;
    }
    const juce::String out = argc > 1 ? argv[1] : "panel.png";
    const float scale = argc > 2 ? (float)std::atof(argv[2]) : 1.0f;
    const int preset = argc > 3 ? std::atoi(argv[3]) : 1;
    int fails = playbackTest();
    fails += linkTest();
    if (std::getenv("HZ_SEQTEST")) return fails;
    HzProcessor proc;
    proc.setCurrentProgram(preset);
    proc.setPlayConfigDetails(0, 2 * (1 + hz::NVOICE), 48000.0, 512);
    proc.prepareToPlay(48000.0, 512);
    proc.setInternalPlay(true);
    juce::AudioBuffer<float> buf(2 * (1 + hz::NVOICE), 512);
    juce::MidiBuffer midi;
    for (int i = 0; i < 120; ++i) proc.processBlock(buf, midi);
    /* RESAMPLING: armed while it plays, it takes exactly one pass of the pattern, with sound in it */
    {
        const bool armed = proc.armResample(0);
        int blocks = 0;
        while (proc.resampleState.load() != 3 && blocks < 4000) { proc.processBlock(buf, midi); ++blocks; }
        const double bpm = proc.bpmNow.load();
        const int want = (int)std::lround(proc.patSteps.load() * 0.25 * 60.0 / bpm * 48000.0);
        const bool ok = armed && proc.resampleState.load() == 3 && std::abs(proc.resampledLength() - want) <= 2 && proc.resampledPeak() > 0.01f;
        std::printf("resampling: %s (%d of %d samples, peak %.3f)\n", ok ? "passed" : "FAILED", proc.resampledLength(), want, proc.resampledPeak());
        fails += ok ? 0 : 1;
        proc.resampleState.store(0);
    }
    {   /* SAMPLING: with the side-chain input on, 4 steps of what comes in land in a track, from the pattern's start */
        const bool busOk = proc.getBus(true, 0) != nullptr && proc.getBus(true, 0)->enable(true);
        proc.sampleSteps.store(4);
        const bool armed = proc.armResample(9, 1);
        int blocks = 0, ph = 0;
        while (proc.resampleState.load() != 3 && blocks < 4000) {
            for (int i = 0; i < 512; ++i, ++ph) { const float s = 0.5f * std::sin((float)ph * 0.03f); buf.setSample(0, i, s); buf.setSample(1, i, s); }
            proc.processBlock(buf, midi); ++blocks;
        }
        const int want = (int)std::lround(4 * 0.25 * 60.0 / proc.bpmNow.load() * 48000.0);
        const bool ok = busOk && armed && proc.resampleState.load() == 3 && std::abs(proc.resampledLength() - want) <= 2 && proc.resampledPeak() > 0.3f;
        std::printf("input sampling: %s (%d of %d samples, peak %.3f; bus %d armed %d state %d blocks %d)\n", ok ? "passed" : "FAILED", proc.resampledLength(), want, proc.resampledPeak(), (int)busOk, (int)armed, proc.resampleState.load(), blocks);
        fails += ok ? 0 : 1;
        proc.resampleState.store(0);
        proc.getBus(true, 0)->enable(false);
        buf.clear();
    }
    {   /* SAMPLE CHAINS: three files (one 0.2 s, two 0.1 s, one at 44.1 kHz) -> one sample, 4 slices of 0.2 s, SLC 4 */
        juce::WavAudioFormat wav;
        juce::StringArray paths;
        const double rates[3] = { 48000.0, 48000.0, 44100.0 };
        const double secs[3] = { 0.2, 0.1, 0.1 };
        for (int k = 0; k < 3; ++k) {
            auto f = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("hzchain" + juce::String(k) + ".wav");
            f.deleteFile();
            const int n = (int)(rates[k] * secs[k]);
            juce::AudioBuffer<float> b(1, n);
            for (int i = 0; i < n; ++i) b.setSample(0, i, 0.5f * std::sin((float)i * 0.05f * (float)(k + 1)));
            std::unique_ptr<juce::OutputStream> os(f.createOutputStream().release());
            std::unique_ptr<juce::AudioFormatWriter> w(wav.createWriterFor(os.get(), rates[k], 1, 24, {}, 0));
            os.release();
            w->writeFromAudioSampleBuffer(b, 0, n);
            paths.add(f.getFullPathName());
        }
        const int got = proc.makeChain(paths, 5);
        const int slot = hz::choiceIndex(proc.value(hz::pidx(5, hz::TP_S_SMP)), hz::NSLOT);
        const int slc = hz::choiceIndex(proc.value(hz::pidx(5, hz::TP_X_SLC)), 7);
        auto made = juce::File(proc.samplePath[slot]);
        std::unique_ptr<juce::AudioFormatReader> r(made.existsAsFile() ? wav.createReaderFor(made.createInputStream().release(), true) : nullptr);
        const long len = r ? (long)r->lengthInSamples : -1;
        const bool ok = got == 3 && slc == 2 && len == 4 * 9600 && proc.slotName(slot).startsWith("CHAIN");
        std::printf("sample chain: %s (%d files, SLC %d, %ld samples)\n", ok ? "passed" : "FAILED", got, slc, len);
        fails += ok ? 0 : 1;
        made.deleteFile();
    }
    {   /* LIVE RECORDING: a pad hit while it records lands with the chosen condition; with FILL on, with FILL */
        auto countCond = [&](int t, uint8_t c) { int k = 0; for (const auto &st : proc.current().t[t].s) if (st.type == hz::TRIG_NOTE && st.cond == c) ++k; return k; };
        proc.editCurrent([](hz::Pattern &p) { p.t[6] = hz::TrackSeq(); p.t[7] = hz::TrackSeq(); }, "TEST");
        proc.liveRec.store(true);
        proc.recCond.store(3);                       /* 1:2 */
        proc.hit(6, 0.9f, 0);
        for (int k = 0; k < 4; ++k) proc.processBlock(buf, midi);
        proc.fillHeld.store(true);
        proc.hit(7, 0.9f, 0);
        for (int k = 0; k < 4; ++k) proc.processBlock(buf, midi);
        proc.fillHeld.store(false);
        for (int k = 0; k < 2; ++k) proc.processBlock(buf, midi);
        proc.liveRec.store(false);
        proc.recCond.store(0);
        const int ab = countCond(6, hz::C_AB), fl = countCond(7, hz::C_FILL);
        const bool ok = ab == 1 && fl == 1;
        std::printf("live recording condition: %s (1:2 %d, FILL %d)\n", ok ? "passed" : "FAILED", ab, fl);
        fails += ok ? 0 : 1;
    }
    {   /* SONG: a row with a length of 4 steps hands over to the next row after 4 steps */
        proc.setInternalPlay(false);
        for (int k = 0; k < 4; ++k) proc.processBlock(buf, midi);
        Song sg; sg.rows.push_back({ 0, 1, 4 }); sg.rows.push_back({ 1, 1, 0 });
        proc.setSong(sg);
        proc.songMode.store(true);
        proc.setInternalPlay(true);
        int blocks = 0, stepsSeen = 0;
        const int limit = (int)(48000.0 * 1.2 / 512.0);   /* 4 steps at 120 BPM: 0.5 s */
        while (proc.curPat.load() != 1 && blocks < limit) { proc.processBlock(buf, midi); if (blocks == 2) stepsSeen = proc.patSteps.load(); ++blocks; }
        const double sec = blocks * 512.0 / 48000.0;
        const bool ok = proc.curPat.load() == 1 && stepsSeen == 4 && sec < 0.75;
        std::printf("song row length: %s (row 1 for %.2f s, %d steps)\n", ok ? "passed" : "FAILED", sec, stepsSeen);
        fails += ok ? 0 : 1;
        proc.songMode.store(false);
        proc.setSong(Song());
    }
    {   /* MULTI MAP: channel 5 plays track 5 (and only it); off: the same note plays the selected track */
        proc.setInternalPlay(false);
        for (int k = 0; k < 40; ++k) proc.processBlock(buf, midi);
        auto flashed = [&] { juce::uint32 m = 0; for (int t = 0; t < hz::NTR; ++t) if (proc.flashUntil[t].load() != 0) m |= 1u << t; return m; };
        auto play = [&](bool on) {
            for (int t = 0; t < hz::NTR; ++t) proc.flashUntil[t].store(0);
            proc.multiMap.store(on);
            juce::MidiBuffer mb;
            mb.addEvent(juce::MidiMessage::noteOn(5, 64, (juce::uint8)100), 0);
            proc.processBlock(buf, mb);
            return flashed();
        };
        proc.selTrack.store(0);
        const juce::uint32 on = play(true), off = play(false);
        proc.multiMap.store(false);
        const bool ok = on == (1u << 4) && off == 1u;
        std::printf("multi map: %s (on %x, off %x)\n", ok ? "passed" : "FAILED", (unsigned)on, (unsigned)off);
        fails += ok ? 0 : 1;
    }
    {   /* the page keys' lock lights: a filter lock and an LFO lock light FILTER and LFO only */
        hz::TrackSeq ts;
        ts.s[3].setLock(hz::TP_F_FRQ, 0.3f);
        ts.s[9].setLock(hz::TP_M_DEP, 0.7f);
        const auto m = hzui::Panel::lockPagesOf(ts);
        const bool ok = m == ((1u << 3) | (1u << 5));
        std::printf("lock pages: %s (%x)\n", ok ? "passed" : "FAILED", (unsigned)m);
        fails += ok ? 0 : 1;
    }
    {   /* KEYS scales: major folded = the scale's notes in a row (below the root too); unfolded = gaps */
        bool ok = true;
        const int want[12] = { -8, -7, -5, -3, -1, 0, 2, 4, 5, 7, 9, 11 };
        for (int i = 0; i < 12; ++i) ok = ok && padNoteFor(i, 1, true) == want[i];
        ok = ok && padNoteFor(6, 1, false) == -999 && padNoteFor(7, 1, false) == 2 && padNoteFor(3, 0, true) == -2;
        std::printf("pad scales: %s\n", ok ? "passed" : "FAILED");
        fails += ok ? 0 : 1;
    }
    {   /* random names: two words, at most 12 letters, not always the same */
        bool ok = true; juce::StringArray seen;
        for (int k = 0; k < 200; ++k) { auto n = HzProcessor::randomName(); ok = ok && n.length() <= 12 && n.containsChar(' '); seen.addIfNotAlreadyThere(n); }
        ok = ok && seen.size() > 20;
        std::printf("random names: %s (%d different)\n", ok ? "passed" : "FAILED", seen.size());
        fails += ok ? 0 : 1;
    }
    {   /* SWTD Link: extras=1 once a step has a lock (D4WN then hands the playing back); a host's sample (hostSample)
           lands on the voice its note names, or on the selected one */
        proc.editCurrent([](hz::Pattern &p) { p.t[4] = hz::TrackSeq(); p.t[4].s[0].type = hz::TRIG_NOTE; }, "TEST");
        auto linkOf = [&] { juce::MemoryBlock mb; proc.getStateInformation(mb); auto x = juce::AudioProcessor::getXmlFromBinary(mb.getData(), (int)mb.getSize()); return juce::ValueTree::fromXml(*x); };
        bool plain = true;
        for (int tr = 0; tr < hz::NTR; ++tr) for (auto &st : proc.current().t[tr].s) if (st.type != hz::TRIG_NONE && (st.cond != hz::C_NONE || st.micro || st.retrig || st.note != 127 || st.slide)) plain = false;
        const bool before = swtd::link::hasExtras(linkOf());
        proc.editCurrent([](hz::Pattern &p) { p.t[4].s[0].setLock(hz::TP_F_FRQ, 0.2f); }, "TEST");
        auto st = linkOf();
        const bool after = swtd::link::hasExtras(st) || swtd::link::hasDetails(st);   /* (a host that leads by the details plays the lock too) */
        auto f = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("hzhost.wav");
        {
            juce::WavAudioFormat wav; juce::AudioBuffer<float> b(1, 2400);
            for (int i = 0; i < 2400; ++i) b.setSample(0, i, 0.5f * std::sin(i * 0.1f));
            std::unique_ptr<juce::OutputStream> os(f.createOutputStream().release());
            std::unique_ptr<juce::AudioFormatWriter> w(wav.createWriterFor(os.get(), 48000.0, 1, 24, {}, 0)); os.release();
            w->writeFromAudioSampleBuffer(b, 0, 2400);
        }
        st.setProperty(swtd::link::sampleInProperty(st), swtd::link::sampleInValue(hz::TR_NOTE[6], f), nullptr);
        if (auto x = st.createXml()) { juce::MemoryBlock mb; juce::AudioProcessor::copyXmlToBinary(*x, mb); proc.setStateInformation(mb.getData(), (int)mb.getSize()); }
        const int slot = hz::choiceIndex(proc.value(hz::pidx(6, hz::TP_S_SMP)), hz::NSLOT);
        const bool landed = slot > 0 && proc.samplePath[slot] == f.getFullPathName();
        const bool ok = (plain ? !before : true) && after && landed && swtd::link::sampleInProperty(st) == "hostSample";
        std::printf("swtd link: %s (extras %d -> %d, host sample on LT: %d)\n", ok ? "passed" : "FAILED", (int)before, (int)after, (int)landed);
        fails += ok ? 0 : 1;
        f.deleteFile();
    }
    {   /* pattern copy: Ctrl+C / Ctrl+V and the tile drag share one clipboard; Ctrl+Z takes a paste back */
        const int a = 3, b = 9;
        proc.editPattern(a, [](hz::Pattern &p) { p = hz::Pattern(); p.t[2].s[5].type = hz::TRIG_NOTE; p.t[2].length = 12; }, "TEST");
        proc.editPattern(b, [](hz::Pattern &p) { p = hz::Pattern(); }, "TEST");
        proc.copyPatternToClip(a);
        const bool pasted = proc.pastePatternFromClip(b);
        const auto pb = proc.pattern(b);
        const bool same = pb.t[2].s[5].type == hz::TRIG_NOTE && pb.t[2].length == 12;
        const bool undone = proc.undo() && proc.pattern(b).t[2].s[5].type == hz::TRIG_NONE;
        const bool dragged = proc.copyPattern(a, b + 1) && proc.pattern(b + 1).t[2].s[5].type == hz::TRIG_NOTE;
        const bool ok = pasted && same && undone && dragged && HzProcessor::patName(17) == "B02";
        std::printf("pattern copy: %s (paste %d, undo %d, drag %d)\n", ok ? "passed" : "FAILED", (int)same, (int)undone, (int)dragged);
        fails += ok ? 0 : 1;
    }
    /* the state: out and back in, the same */
    {
        juce::MemoryBlock mb;
        proc.mutes.store(0b101u);   /* the mutes and solos travel with the project */
        proc.solos.store(0b1000u);
        proc.sliceAuto[3].store(1);  /* and a track's transient slicing, the multi map */
        proc.multiMap.store(true);
        proc.accentGhost.store(true); proc.rndSlew.store(true); proc.sceneMute[2].store(0b10010u);
        proc.cmpKey.store(0); proc.padScale.store(2); proc.padFold.store(false);
        { hz::PoolSound ps; ps.used = true; proc.setPoolSound(5, ps); proc.poolName[5] = "DUSTY KICK"; }
        proc.getStateInformation(mb);
        HzProcessor b;
        b.setStateInformation(mb.getData(), (int)mb.getSize());
        const bool same = !b.patternEmpty(0) && std::fabs(b.value(hz::gidx(hz::G_TEMPO)) - proc.value(hz::gidx(hz::G_TEMPO))) < 1e-4f
                          && b.mutes.load() == 0b101u && b.solos.load() == 0b1000u
                          && b.sliceAuto[3].load() == 1 && b.sliceAuto[2].load() == 0 && b.multiMap.load()
                          && b.accentGhost.load() && b.rndSlew.load() && b.sceneMute[2].load() == 0b10010u && b.sceneMute[1].load() == 0u
                          && b.cmpKey.load() == 0 && b.padScale.load() == 2 && !b.padFold.load() && b.poolName[5] == "DUSTY KICK";
        proc.mutes.store(0);
        proc.solos.store(0);
        proc.sliceAuto[3].store(0);
        proc.multiMap.store(false);
        proc.accentGhost.store(false); proc.rndSlew.store(false); proc.sceneMute[2].store(0);
        proc.cmpKey.store(-1); proc.padScale.store(0); proc.padFold.store(true);
        std::printf("state round trip: %s\n", same ? "passed" : "FAILED");
        fails += same ? 0 : 1;
    }
    welcome::stateFile("ENDEGELAENDE").deleteFile();   /* a first start: the welcome card must come */
    std::unique_ptr<juce::AudioProcessorEditor> ed(proc.createEditor());
    {
        bool card = false;
        for (auto *c : ed->getChildren())
            if (dynamic_cast<welcome::Card *>(c) != nullptr && c->isVisible()) { card = true; c->setVisible(false); }
        std::printf("welcome card on the first start: %s\n", card ? "passed" : "FAILED");
        fails += card ? 0 : 1;
    }
    auto *pe = dynamic_cast<HzEditor *>(ed.get());
    std::printf("first size: %d x %d\n", ed->getWidth(), ed->getHeight());
    if (pe != nullptr) {
        auto ov = pe->getPanel().overlaps();
        for (auto &o : ov) std::printf("overlap: %s\n", o.toRawUTF8());
        std::printf("overlap check: %s (%d)\n", ov.empty() ? "passed" : "FAILED", (int)ov.size());
        fails += ov.empty() ? 0 : 1;
        pe->getPanel().poll();
        {   /* the tooltips (BRUTKASTEN crashed on a Mac with the mouse over its panel: a tooltip read past an array):
               every control's tooltip asked for, and its parameter's text at five values - under ASan in CI */
            auto &pn = pe->getPanel();
            int n = 0, named = 0;
            for (auto *c : pn.getChildren()) {
                if (dynamic_cast<szoom::Tab *>(c) != nullptr) continue;   /* (the zoom's tabs: the print under them names them) */
                bool self = false, kids = false;
                c->getInterceptsMouseClicks(self, kids);
                if (!self && !kids) continue;   /* (print that only shows something, like the live tempo: nothing to point at) */
                juce::String lbl;
                auto *pr = hzui::Panel::tipParam(*c, lbl);
                ++n;
                if (pr != nullptr || lbl.isNotEmpty()) ++named;
                else if (std::getenv("TIPDEBUG")) std::printf("  no tip: %s at %d,%d\n", typeid(*c).name(), c->getX(), c->getY());
                if (pr != nullptr) for (float v : {0.0f, 0.25f, 0.5f, 0.75f, 1.0f}) (void)pr->getText(v, 64);
            }
            const bool ok = named >= n - 1;   /* (the meter has no tooltip: it shows) */
            std::printf("tooltips: %s (%d of %d controls named)\n", ok ? "passed" : "FAILED", named, n);
            fails += ok ? 0 : 1;
        }
        {   /* the grid: a click puts a trig on the row's track at the shown page's step and takes it off again; a held
               step takes CHANCE; tracks 5-8 show after their track key */
            auto &pn = pe->getPanel();
            pn.group = 1; pn.page = 1;
            const int t = 5, s = 16 + 3;   /* row 1 of tracks 5-8, column 4 of page 2 */
            proc.editCurrent([&](hz::Pattern &p) { p.t[t].s[s].clear(); p.t[t].length = 16; }, "TEST");
            pn.gridClick(1, 3, {}, false);
            const bool on = proc.current().t[t].s[s].type == hz::TRIG_NOTE && proc.current().t[t].length == 32;
            pn.gridClick(1, 3, {}, true);
            pn.stepEdit(0, -3);
            const auto &st = proc.current().t[t].s[s];
            const bool chance = st.cond == hz::C_PCT && st.condA == 18;
            pn.held.clear();
            pn.gridClick(1, 3, {}, false);
            const bool off = proc.current().t[t].s[s].type == hz::TRIG_NONE;
            const bool ok = on && chance && off;
            std::printf("grid keys: %s (on %d, chance %d, off %d)\n", ok ? "passed" : "FAILED", on, chance, off);
            fails += ok ? 0 : 1;
            pn.group = 0; pn.page = 0;
        }
        {   /* X0Y: the middle plays the kit (no state), at Y state Y, half way half of it, at X (no X state) the kit */
            const int q = hz::TP_F_FRQ, t = 0;
            for (auto &st : proc.xoy) for (auto &tr : st) for (float &x : tr) x = std::numeric_limits<float>::quiet_NaN();
            proc.xoy[1][t][q] = 0.2f;
            proc.setValue(hz::pidx(t, q), 1.0f);
            auto at = [&](float pos) { proc.setXoy(pos); proc.processBlock(buf, midi); return proc.engineSceneVal(t, q); };
            const float y = at(1.0f), h = at(0.5f), o = at(0.0f), x = at(-1.0f);
            const bool ok = std::fabs(y - 0.2f) < 1e-4f && std::fabs(h - 0.6f) < 1e-4f && std::isnan(o) && std::isnan(x);
            std::printf("X0Y fader: %s (Y %.2f, half %.2f, middle %s, X %s)\n", ok ? "passed" : "FAILED", y, h, std::isnan(o) ? "kit" : "?", std::isnan(x) ? "kit" : "?");
            fails += ok ? 0 : 1;
            proc.setXoy(0.0f); proc.xoy[1][t][q] = std::numeric_limits<float>::quiet_NaN();
        }
        {   /* DRAG AND DROP (a file from the explorer, the finder or D4WN's sample browser): a WAV dropped on the
               HT pad becomes HT's sample; a text file is turned away */
            auto f = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("hzdrop.wav");
            f.deleteFile();
            {
                juce::WavAudioFormat wav;
                juce::AudioBuffer<float> b(2, 4800);
                for (int i = 0; i < 4800; ++i) { b.setSample(0, i, 0.5f * std::sin(i * 0.07f)); b.setSample(1, i, 0.4f * std::sin(i * 0.05f)); }
                std::unique_ptr<juce::OutputStream> os(f.createOutputStream().release());
                std::unique_ptr<juce::AudioFormatWriter> w(wav.createWriterFor(os.get(), 48000.0, 2, 24, {}, 0));
                os.release();
                w->writeFromAudioSampleBuffer(b, 0, 4800);
            }
            auto txt = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("hzdrop.txt");
            txt.replaceWithText("no sound");
            auto &pn = pe->getPanel();
            const auto c = pn.padBounds(7).getCentre();
            const bool wants = pn.isInterestedInFileDrag({ f.getFullPathName() });
            pn.filesDropped({ f.getFullPathName() }, c.x, c.y);
            const int slot = hz::choiceIndex(proc.value(hz::pidx(7, hz::TP_S_SMP)), hz::NSLOT);
            const bool landed = slot > 0 && proc.samplePath[slot] == f.getFullPathName();
            const float before = proc.value(hz::pidx(2, hz::TP_S_SMP));
            pn.filesDropped({ txt.getFullPathName() }, pn.padBounds(2).getCentre().x, pn.padBounds(2).getCentre().y);
            const bool refused = proc.value(hz::pidx(2, hz::TP_S_SMP)) == before;
            /* dropped outside the columns (on the grid): the selected track takes it - it used to do nothing */
            proc.setValue(hz::pidx(1, hz::TP_S_SMP), 0.0f);
            pn.select(1);
            pn.filesDropped({ f.getFullPathName() }, 400, 900);
            const bool anywhere = hz::choiceIndex(proc.value(hz::pidx(1, hz::TP_S_SMP)), hz::NSLOT) > 0;
            const bool ok = wants && landed && refused && anywhere;
            std::printf("drag and drop: %s (on SP: slot %d, outside the columns: %d)\n", ok ? "passed" : "FAILED", slot, anywhere);
            fails += ok ? 0 : 1;
            f.deleteFile(); txt.deleteFile();
        }
        if (std::getenv("PROCBENCH")) {   /* the whole processBlock, the SIGNATURE kit playing its pattern */
            for (int bs : {128, 512}) {
                proc.prepareToPlay(48000.0, bs);
                proc.internalPlay.store(true);
                juce::AudioBuffer<float> buf(std::max(2, proc.getTotalNumOutputChannels()), bs);
                juce::MidiBuffer mb;
                const int blocks = 48000 * 10 / bs;
                const auto t0 = juce::Time::getMillisecondCounterHiRes();
                for (int b = 0; b < blocks; ++b) { buf.clear(); proc.processBlock(buf, mb); }
                const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
                std::printf("processBlock %d: %.1f %% of one core (%d out channels)\n", bs, ms / 100.0, buf.getNumChannels());
                proc.internalPlay.store(false);
            }
        }
        if (std::getenv("PAINTBENCH")) {   /* how long each kind of part takes to paint, at 2x (a Retina screen) */
            auto &pn = pe->getPanel();
            std::map<std::string, std::pair<double, int>> cost;
            for (auto *c : pn.getChildren()) {
                if (c->getWidth() < 2 || c->getHeight() < 2) continue;
                const std::string kind = typeid(*c).name();
                if (cost[kind].second >= 6) continue;
                const auto t0 = juce::Time::getMillisecondCounterHiRes();
                for (int k = 0; k < 5; ++k) (void)c->createComponentSnapshot(c->getLocalBounds(), true, 2.0f);
                auto &e = cost[kind]; e.first += (juce::Time::getMillisecondCounterHiRes() - t0) / 5.0; e.second++;
            }
            for (auto &[k, v] : cost) std::printf("paint %-40s %6.2f ms each (%d measured)\n", k.c_str(), v.first / v.second, v.second);
            {   /* knobs turning (locks, automation): every track parameter through 60 values, every knob drawn each time */
                std::vector<juce::Component *> ks;
                for (auto *c : pn.getChildren()) if (std::string(typeid(*c).name()).find("4Knob") != std::string::npos) ks.push_back(c);
                int paints = 0;
                double paintMs = 0.0;
                poly::knobRenders = 0;
                const auto k0 = juce::Time::getMillisecondCounterHiRes();
                for (int v = 0; v < 240; ++v) {   /* (a pattern's locks come round again and again) */
                    for (int p = 0; p < hz::numParams(); ++p) proc.setValue(p, (float)((v * 37 + p) % 60) / 59.0f);
                    const auto p0 = juce::Time::getMillisecondCounterHiRes();
                    for (auto *c : ks) { (void)c->createComponentSnapshot(c->getLocalBounds(), true, 2.0f); ++paints; }
                    paintMs += juce::Time::getMillisecondCounterHiRes() - p0;
                }
                {   /* one knob drawn again and again into the same picture: the drawing alone */
                    auto *c = ks[3];
                    juce::Image img(juce::Image::ARGB, c->getWidth() * 2, c->getHeight() * 2, true, juce::SoftwareImageType());
                    const auto q0 = juce::Time::getMillisecondCounterHiRes();
                    for (int k = 0; k < 200; ++k) { juce::Graphics gg(img); gg.addTransform(juce::AffineTransform::scale(2.0f)); c->paintEntireComponent(gg, false); }
                    std::printf("paint one knob, drawing only: %.3f ms (%d x %d)\n", (juce::Time::getMillisecondCounterHiRes() - q0) / 200.0, c->getWidth(), c->getHeight());
                }
                std::printf("paint knobs turning: %.3f ms per knob (%d paints, %d knob pictures made)\n", paintMs / paints, paints, poly::knobRenders);
                (void)k0;
            }
            {   /* SEQ and SOUND: drawn whole while something plays */
                hzui::Studio st(proc); st.setBounds(0, 0, hzui::Panel::W, hzui::Panel::H);
                hzui::Edit ed(proc); ed.setBounds(0, 0, hzui::Panel::W, hzui::Panel::H);
                juce::Image img(juce::Image::ARGB, hzui::Panel::W * 2, hzui::Panel::H * 2, true, juce::SoftwareImageType());
                for (auto *c : {(juce::Component *)&st, (juce::Component *)&ed}) {
                    { juce::Graphics gg(img); gg.addTransform(juce::AffineTransform::scale(2.0f)); c->paintEntireComponent(gg, false); }
                    const auto q0 = juce::Time::getMillisecondCounterHiRes();
                    for (int k = 0; k < 10; ++k) { juce::Graphics gg(img); gg.addTransform(juce::AffineTransform::scale(2.0f)); c->paintEntireComponent(gg, false); }
                    std::printf("paint %s whole at 2x: %.1f ms\n", c == &st ? "SEQ" : "SOUND", (juce::Time::getMillisecondCounterHiRes() - q0) / 10.0);
                }
            }
            const auto t0 = juce::Time::getMillisecondCounterHiRes();
            (void)pn.createComponentSnapshot(pn.getLocalBounds(), true, 2.0f);
            std::printf("paint the whole panel: %.1f ms\n", juce::Time::getMillisecondCounterHiRes() - t0);
        }
        if (const char *sq = std::getenv("SEQSHOT")) {   /* SEQSHOT=file.png: the SEQ view */
            hzui::Studio st(proc);
            st.setBounds(0, 0, hzui::Panel::W, hzui::Panel::H);
            proc.editCurrent([&](hz::Pattern &p) { auto &x = p.t[1].s[2]; x.clear(); x.cond = hz::C_AB; x.condA = 1; x.condB = 4; });
            {   /* a click on SD step 3: it goes on, the STEP panel shows it */
                auto src = juce::Desktop::getInstance().getMainMouseSource();
                const juce::Point<float> q(166.0f + 2 * 50.0f + 25.0f, 70.0f + 1 * 90.0f + 45.0f);
                const auto t0 = juce::Time::getCurrentTime();
                juce::MouseEvent ev(src, q, juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier), 0, 0, 0, 0, 0, &st, &st, t0, q, t0, 1, false);
                st.mouseDown(ev); st.mouseUp(ev);
            }
            juce::File(sq).deleteFile();
            juce::PNGImageFormat().writeImageToStream(st.createComponentSnapshot(st.getLocalBounds()), *juce::File(sq).createOutputStream());
        }
        if (const char *sp = std::getenv("SOUNDSHOT")) {   /* SOUNDSHOT=file.png: the SOUND view of the CH track with a sample on it */
            proc.selTrack.store(4);
            proc.setValue(hz::pidx(4, hz::TP_S_SMP), hz::choiceValue(3, hz::NSLOT));
            hzui::Edit ed(proc);
            ed.setBounds(0, 0, hzui::Panel::W, hzui::Panel::H);
            juce::PNGImageFormat().writeImageToStream(ed.createComponentSnapshot(ed.getLocalBounds()), *juce::File(sp).createOutputStream());
        }
        {   /* SEQ: a click on a step and a sideways swipe paints the row on or off; up/down stays velocity */
            hzui::Studio st(proc);
            st.setSize(1400, 1100);
            const int T = 4;
            proc.editCurrent([&](hz::Pattern &p) { for (auto &x : p.t[T].s) x.clear(); p.t[T].s[5].type = hz::TRIG_NOTE; });
            auto src = juce::Desktop::getInstance().getMainMouseSource();
            const float y = 70.0f + T * 90.0f + 45.0f;
            auto px = [](int i) { return 166.0f + i * 50.0f + 25.0f; };
            auto swipe = [&](juce::Point<float> a, juce::Point<float> b) {
                const auto t0 = juce::Time::getCurrentTime();
                auto ev = [&](juce::Point<float> q) { return juce::MouseEvent(src, q, juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, &st, &st, t0, a, t0, 1, false); };
                st.mouseDown(ev(a));
                for (int k = 1; k <= 6; ++k) st.mouseDrag(ev(a + (b - a) * (k / 6.0f)));
                st.mouseUp(ev(b));
            };
            auto count = [&] { int n = 0; for (int i = 0; i < 16; ++i) n += proc.current().t[T].s[i].type == hz::TRIG_NOTE; return n; };
            swipe({ px(0), y }, { px(15), y });            /* from an empty step: all on */
            const int on = count();
            swipe({ px(3), y }, { px(15), y });            /* from a set step: 3..15 off */
            const int left = count();
            const auto v0 = proc.current().t[T].s[0].vel;
            swipe({ px(0), y }, { px(0), y - 60.0f });     /* up: only step 0, its velocity (it stays on) */
            const int after = count();
            const bool ok = on == 16 && left == 3 && after == 3 && proc.current().t[T].s[0].vel != v0;
            {   /* a click turns a step off without losing its condition and locks; the next click brings them back */
                proc.editCurrent([&](hz::Pattern &p) { auto &x = p.t[T].s[10]; x.clear(); x.type = hz::TRIG_NOTE; x.cond = hz::C_AB; x.condA = 1; x.condB = 4; x.setLock(hz::TP_F_FRQ, 0.3f); });
                swipe({ px(10), y }, { px(10), y });
                const auto off = proc.current().t[T].s[10];
                swipe({ px(10), y }, { px(10), y });
                const auto on = proc.current().t[T].s[10];
                const bool keep = off.type == hz::TRIG_NONE && off.cond == hz::C_AB && on.type == hz::TRIG_NOTE && on.cond == hz::C_AB && on.hasLock(hz::TP_F_FRQ);
                std::printf("step off keeps its locks: %s\n", keep ? "passed" : "FAILED");
                fails += keep ? 0 : 1;
            }
            std::printf("step painting: %s (all on %d, after the off swipe %d, after the velocity drag %d)\n", ok ? "passed" : "FAILED", on, left, after);
            fails += ok ? 0 : 1;
        }
        {   /* FILL from the panel: CHANCE past 100 % gives FILL and !FILL; FILL EDIT sets fill steps with a click */
            auto &pnl = pe->getPanel();
            auto condAt = [&](int st) { for (const auto &tr : proc.current().t) if (tr.s[st].type == hz::TRIG_NOTE) return (int)tr.s[st].cond; return -1; };
            proc.editCurrent([](hz::Pattern &p) { for (auto &tr : p.t) { tr.s[5] = hz::Step(); tr.s[6] = hz::Step(); } });
            pnl.gridClick(0, 5, {}, true);   /* hold step 6 of track 1 */
            pnl.stepEdit(0, 1);
            const bool f1 = condAt(5) == hz::C_FILL;
            pnl.stepEdit(0, 1);
            const bool f2 = condAt(5) == hz::C_NFILL;
            pnl.stepEdit(0, -2);
            const bool f3 = condAt(5) == hz::C_NONE;
            pnl.gridClick(0, 5, {}, true);   /* let go */
            pnl.fillEdit = true;
            pnl.gridClick(0, 6, {}, false);
            const bool f4 = condAt(6) == hz::C_FILL;
            pnl.gridClick(0, 6, {}, false);
            const bool f5 = condAt(6) == hz::C_NFILL;
            pnl.fillEdit = false;
            const bool ok = f1 && f2 && f3 && f4 && f5;
            std::printf("fill from the panel: %s (%d%d%d%d%d)\n", ok ? "passed" : "FAILED", f1, f2, f3, f4, f5);
            fails += ok ? 0 : 1;
            proc.editCurrent([](hz::Pattern &p) { for (auto &tr : p.t) { tr.s[5] = hz::Step(); tr.s[6] = hz::Step(); } });
        }
        {   /* 1.3: the track menu's PLAYMODE / GENERATE; a project saved before 1.3 keeps its machines */
            juce::String a, b;
            const bool g1 = genmenu::handle(proc, 2, genmenu::ID_EUC + 5, a, b);
            int hits = 0; for (int i = 0; i < 16; ++i) hits += proc.current().t[2].s[i].type == hz::TRIG_NOTE;
            const bool g2 = genmenu::handle(proc, 2, genmenu::ID_PLAY + hz::PM_REVERSE, a, b) && hz::playOf(proc.current().t[2]) == hz::PM_REVERSE;
            const bool g3 = genmenu::handle(proc, 0, genmenu::ID_BEATALL + 1, a, b) && proc.current().t[hz::T_KD].s[4].type == hz::TRIG_NOTE;
            HzProcessor pr;
            juce::MemoryBlock mb; pr.getStateInformation(mb);
            auto xml = juce::AudioProcessor::getXmlFromBinary(mb.getData(), (int)mb.getSize());
            auto tree = juce::ValueTree::fromXml(*xml);
            tree.removeProperty("mlv", nullptr);
            const auto &tml = hz::machinesFor(hz::T_TM);
            const int oldN = hz::machListSize(1, hz::T_TM);
            tree.getChildWithName("PARAMS").setProperty(hz::params()[(size_t)hz::pidx(hz::T_TM, hz::TP_MACH)].id, hz::choiceValue(2, oldN), nullptr);
            juce::MemoryBlock mb2; juce::AudioProcessor::copyXmlToBinary(*tree.createXml(), mb2);
            pr.setStateInformation(mb2.getData(), (int)mb2.getSize());
            const bool g4 = pr.machineOf(hz::T_TM) == tml[2];
            const bool ok = g1 && hits == 5 && g2 && g3 && g4;
            std::printf("playmode, generate, old machines: %s (%d %d %d %d %d)\n", ok ? "passed" : "FAILED", g1, hits, g2, g3, g4);
            fails += ok ? 0 : 1;
        }
        {   /* FREE RUN: stop and play again, the 12-step kick goes on from where it was */
            HzProcessor pr;
            pr.setCurrentProgram(1);
            pr.setPlayConfigDetails(0, 2 * (1 + hz::NVOICE), 48000.0, 512);
            pr.prepareToPlay(48000.0, 512);
            pr.editCurrent([](hz::Pattern &p) { p.t[hz::T_KD].length = 12; });
            pr.freeRun.store(true);
            juce::AudioBuffer<float> b(2 * (1 + hz::NVOICE), 256); juce::MidiBuffer mm;
            pr.setInternalPlay(true);
            const int blocks = (int)std::lround(48000.0 * 60.0 / pr.bpmNow.load() * 5.0 / 256.0);   /* about 20 steps */
            for (int i = 0; i < 4; ++i) { b.clear(); pr.processBlock(b, mm); }
            const double bpm = pr.bpmNow.load();
            const int n20 = (int)std::lround(48000.0 * 60.0 / bpm * 5.0 / 256.0);
            for (int i = 4; i < n20; ++i) { b.clear(); pr.processBlock(b, mm); }
            const int before = pr.stepNow[hz::T_KD].load();
            pr.setInternalPlay(false);
            for (int i = 0; i < 20; ++i) { b.clear(); pr.processBlock(b, mm); }
            pr.setInternalPlay(true);
            b.clear(); pr.processBlock(b, mm); b.clear(); pr.processBlock(b, mm);
            const int after = pr.stepNow[hz::T_KD].load();
            const bool ok = before > 0 && (after == before || after == (before + 1) % 12);
            std::printf("free run: %s (step %d, after a restart %d)\n", ok ? "passed" : "FAILED", before, after);
            fails += ok ? 0 : 1;
            (void)blocks;
        }
        {   /* polyrhythm: a 12-step kick against 16-step tracks keeps drifting (it used to restart every pass) */
            HzProcessor pr;
            pr.setCurrentProgram(1);
            pr.setPlayConfigDetails(0, 2 * (1 + hz::NVOICE), 48000.0, 512);
            pr.prepareToPlay(48000.0, 512);
            pr.editCurrent([](hz::Pattern &p) { p.t[hz::T_KD].length = 12; });
            pr.setInternalPlay(true);
            juce::AudioBuffer<float> b(2 * (1 + hz::NVOICE), 256); juce::MidiBuffer mm;
            int last = -1; juce::String seen;
            for (int i = 0; i < 48000 * 14 / 256; ++i) {
                b.clear(); pr.processBlock(b, mm);
                const int s = pr.stepNow[hz::T_KD].load();
                if (s != last && s == 0) seen << pr.stepNow[hz::T_SD].load() << " ";
                last = s;
            }
            const bool ok = seen.startsWith("0 12 8 4 0");
            std::printf("polyrhythm 12 vs 16: %s (%s)\n", ok ? "passed" : "FAILED", seen.trim().toRawUTF8());
            fails += ok ? 0 : 1;
        }
    }
    ed->setSize((int)std::lround(hzui::Panel::W * scale), (int)std::lround((hzui::Panel::H + hzui::Bar::H) * scale));
    {   /* DAW MODE (D4WN plays the pattern): the own sequencer is quiet, the running light follows the host */
        struct Head : juce::AudioPlayHead
        {
            double ppq = 0.0;
            juce::Optional<PositionInfo> getPosition() const override
            {
                PositionInfo p; p.setIsPlaying(true); p.setBpm(120.0); p.setPpqPosition(ppq); return p;
            }
        } head;
        head.ppq = 1.30;   /* beat 1.3 = the 6th 16th: step 6 */
        proc.dawMode.store(true);
        proc.setPlayHead(&head);
        proc.processBlock(buf, midi);
        const int st = proc.stepNow[0].load();
        const bool ok = proc.showsPlay() && st == 5 && !proc.playing();
        std::printf("DAW mode running light: %s (step %d)\n", ok ? "passed" : "FAILED", st + 1);
        fails += ok ? 0 : 1;
        /* the host sends what it plays (SWTD Link host steps): CP on 5 and 13, the own pattern follows */
        {
            std::vector<int> st(16, 0);
            st[4] = 100; st[12] = 90;
            juce::MidiBuffer hm;
            hm.addEvent(swtd::link::hostSteps(hz::TR_NOTE[3], st), 0);
            proc.processBlock(buf, hm);
            const auto pt = proc.pattern(proc.curPat.load());
            const auto &cp = pt.t[3];
            const bool ok2 = cp.length == 16 && cp.s[4].type == hz::TRIG_NOTE && cp.s[12].type == hz::TRIG_NOTE && cp.s[12].vel == 90
                          && cp.s[0].type != hz::TRIG_NOTE;
            std::printf("host steps: %s\n", ok2 ? "passed" : "FAILED");
            fails += ok2 ? 0 : 1;
        }
        proc.setPlayHead(nullptr);
        proc.dawMode.store(false);
        proc.processBlock(buf, midi);
    }
    /* the picture shows it playing: the running light on the step keys (PANEL view); the preset fresh, not the tests' leftovers */
    proc.setCurrentProgram(preset);
    if (pe != nullptr) { pe->getPanel().clearMessages(); pe->getPanel().select(0); pe->getPanel().held.clear(); }
    proc.setInternalPlay(true);
    for (int i = 0; i < 37; ++i) proc.processBlock(buf, midi);
    if (pe != nullptr) {
        pe->getPanel().poll();
        const int now = proc.stepNow[0].load();
        std::printf("running light: %s (step %d)\n", proc.playing() && now >= 0 ? "passed" : "FAILED", now + 1);
        fails += proc.playing() && now >= 0 ? 0 : 1;
    }
    juce::Image img(juce::Image::RGB, ed->getWidth(), ed->getHeight(), true);
    {
        juce::Graphics g(img);
        ed->paintEntireComponent(g, true);
    }
    if (argc > 7) {
        const auto r = juce::Rectangle<int>(std::atoi(argv[4]), std::atoi(argv[5]), std::atoi(argv[6]), std::atoi(argv[7]));
        img = img.getClippedImage(r.getIntersection(img.getBounds()));
    }
    juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile(out);
    f.deleteFile();
    juce::FileOutputStream os(f);
    juce::PNGImageFormat().writeImageToStream(img, os);
    std::printf("wrote %s (%d x %d)\n", out.toRawUTF8(), img.getWidth(), img.getHeight());
    ed.reset();
    std::printf("closed: passed\n");
    return fails == 0 ? 0 : 1;
}
