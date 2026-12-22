/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (ENDEGELAENDE) */
/* The panel, 1600 x 1048 units (the original's 446 x 292 mm), laid out as the machine it is in the spirit of:
 *  - eight track columns: MODEL (an endless knob stepping through the track's machines) beside the track's OLED (the
 *    machine's picture and name; the value while a knob turns), then A / PITCH, B / DECAY, C / LFO, FX1 / FX2,
 *    PAN / VOLUME. A, B and C are the machine's own three knobs; a knob turned while a step is held locks it there;
 *  - the master row: X and Y (the two scenes the X0Y fader fades between), the X0Y fader, FILL (hold it), the FX1
 *    (delay) and FX2 (reverb) returns, EQUALIZER (a tilt), COMPRESSOR, SETTINGS (a menu) and MASTER VOLUME; then the
 *    step edit knobs CHANCE, REPEAT, MICROMOVE (for the held steps), SWING, TEMPO and PAGE;
 *  - the grid: 4 x 16 rubber keys, four tracks at a time, a step each, its light white with a trig, gold where the
 *    sequence is; a right click (or a long press) holds a step;
 *  - on the right: the eight track keys (which four rows the grid shows, the selected track), the meters, and ALT,
 *    CLEAR, SONG, PATTERN, KIT, MUTE, REC and PLAY.
 * The static parts (the case, the print, the wells, the sticker) are one picture, made again only when the size
 * changes; the controls are components. */
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "../PluginProcessor.h"
#include "../SectionZoom.h"
#include "Render.h"

namespace hzui
{
class Panel : public juce::Component, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    static constexpr int W = 1600, H = 1048;
    explicit Panel(HzProcessor &);
    ~Panel() override;
    void paint(juce::Graphics &) override;
    void poll();
    bool keyPressed(const juce::KeyPress &k) override;
    bool isInterestedInFileDrag(const juce::StringArray &files) override;
    void filesDropped(const juce::StringArray &files, int x, int y) override;
    juce::Rectangle<int> padBounds(int track) const;   /* a track's column: a WAV dropped there becomes its sample */
    std::vector<szoom::Section> zoomSections() const;
    szoom::Sharp sharp;
    static juce::AudioProcessorParameter *tipParam(juce::Component &c, juce::String &label);
    static uint8_t lockPagesOf(const hz::TrackSeq &ts);   /* which pages (SRC SMPL FLTR AMP LFO ...) a track locks */
    std::vector<juce::Rectangle<float>> controlBounds() const;
    std::vector<juce::String> overlaps() const;

    struct Knob;
    struct Model;
    struct Oled;
    struct Fader;
    struct GridKey;
    struct Key;
    struct Meter;

    HzProcessor &proc;
    hz::Pattern cur;                 /* the pattern as the panel last read it */
    int group = 0;                   /* the grid's four rows: tracks 1-4 (0) or 5-8 (1) */
    int page = 0;                    /* the 16 steps the grid shows: 1-16 (0) ... 49-64 (3) */
    std::vector<std::pair<int, int>> held;   /* the held steps (track, step) */
    bool alt = false, muteMode = false, patMode = false;
    bool fillEdit = false;   /* FILL EDIT: a short click on FILL; grid clicks set FILL / !FILL steps */
    double fillDownAt = 0.0;
    bool single = false;             /* PAGE pressed: the grid is one track's 64 steps */
    int xyRec = -1;                  /* X or Y held (latched): the track knobs write that X0Y state */
    void randomXY(int t);
    /* the clipboard: a track's steps and its sound (its machine and every knob) */
    hz::TrackSeq clipSeq;
    std::vector<float> clipSound;
    int clipMachine = -1;
    int sel() const { return proc.selTrack.load(); }
    bool hasSample(int t) const { return hz::choiceIndex(proc.value(hz::pidx(t, hz::TP_S_SMP)), hz::NSLOT) > 0; }
    void select(int t);
    void message(int track, const juce::String &a, const juce::String &b = {});
    void clearMessages();
    void gridClick(int row, int col, const juce::ModifierKeys &m, bool hold);
    void trackKey(int t, const juce::ModifierKeys &m);
    void funcKey(int k, const juce::ModifierKeys &m);
    void stepEdit(int what, int n);          /* CHANCE / REPEAT / MICROMOVE on the held steps */
    void settingsMenu();
    void kitMenu();
    void songMenu();
    bool silent(int t) const { const auto so = proc.solos.load(); return ((proc.mutes.load() >> t) & 1) || (so != 0 && !((so >> t) & 1)); }
    void trackMenu(int t);
    void loadSampleFor(int t);
    void loadSampleFile(int t, const juce::File &f);
    std::unique_ptr<juce::FileChooser> chooser;
    juce::uint32 lastStop = 0;

private:
    juce::SharedResourcePointer<dfui::Workers> workers;
    juce::Image bg;
    float bgScale = 0.0f, lastDensity = 0.0f;
    std::vector<std::unique_ptr<juce::Component>> parts;
    std::vector<Knob *> knobs;
    std::vector<Model *> models;
    std::vector<Oled *> oleds;
    std::unique_ptr<juce::Component> tempoPrint;   /* "Tempo 120" under the TEMPO knob */
    std::vector<GridKey *> grid;
    std::vector<Key *> keys;
    Meter *meter = nullptr;
    Fader *fader = nullptr;
    void build();
    juce::Image makeBackground(float sc);
    void timerCallback() override { poll(); }
    template <typename T, typename... A> T *add(A &&...a)
    {
        auto p = std::make_unique<T>(std::forward<A>(a)...);
        T *raw = p.get();
        addAndMakeVisible(*raw);
        parts.push_back(std::move(p));
        return raw;
    }
};
struct Shared {
    Shared();
    juce::Typeface::Ptr semi, bold, print, printBold;
};
juce::Font font(float size, bool bold = false);
juce::Font printFont(float size, bool bold = false);   /* the panel's print (Inter) */
} // namespace hzui
