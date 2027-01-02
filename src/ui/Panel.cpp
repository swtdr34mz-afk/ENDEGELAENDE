/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (ENDEGELAENDE) */
#include "Panel.h"
#include <map>
#include "../PadAudition.h"
#include "GenMenu.h"
#include "Poly.h"
#include "DotFont.h"
#include "../SwtdGesture.h"
#include "BinaryData.h"
#include <cmath>
#include "../../common/SwtdPicture.h"

using namespace hz;

namespace hzui
{
/* The fonts: held while a window is open, let go with the last one - never in statics (FL Studio hung on closing). */
Shared::Shared()
    : semi(juce::Typeface::createSystemTypefaceFor(BinaryData::FiraSansSemiBold_ttf, BinaryData::FiraSansSemiBold_ttfSize)),
      bold(juce::Typeface::createSystemTypefaceFor(BinaryData::FiraSansBold_ttf, BinaryData::FiraSansBold_ttfSize)),
      print(juce::Typeface::createSystemTypefaceFor(BinaryData::InterMedium_otf, BinaryData::InterMedium_otfSize)),
      printBold(juce::Typeface::createSystemTypefaceFor(BinaryData::InterSemiBold_otf, BinaryData::InterSemiBold_otfSize))
{
}
juce::Font font(float size, bool bold)
{
    juce::SharedResourcePointer<Shared> sh;
    return juce::Font(juce::FontOptions(bold ? sh->bold : sh->semi).withHeight(size));
}
juce::Font printFont(float size, bool bold)
{
    juce::SharedResourcePointer<Shared> sh;
    return juce::Font(juce::FontOptions(bold ? sh->printBold : sh->print).withHeight(size));
}

namespace
{
/* ---------------------------------------------------------------------------------------- the layout (units) */
namespace L
{
constexpr float COL = 199.6f;
inline float xl(int t) { return 59.0f + COL * (float)t; }     /* a column's left knobs (MODEL, A, B, C, FX1, PAN) */
inline float xr(int t) { return 146.0f + COL * (float)t; }    /* its right ones (the OLED, PITCH, DECAY, LFO, FX2, VOLUME) */
const float ROW[6] = {153.0f, 245.0f, 334.0f, 424.0f, 513.0f, 602.0f};
constexpr float KD = 46.0f;                                   /* the track knobs */
constexpr float BD = 48.0f, BY = 712.0f;                      /* the master row's black knobs */
const float BX[15] = {59.0f, 146.0f, /* fader */ 0.0f, 459.0f, 546.0f, 636.0f, 723.0f, 813.0f, 900.0f, 989.0f,
                      1111.0f, 1199.0f, 1286.0f, 1371.0f, 1458.0f};
constexpr float BX_PAGE = 1546.0f;
const juce::Rectangle<float> FADER(205.0f, 676.0f, 200.0f, 68.0f);   /* (room for the cap and its shadow) */
const juce::Rectangle<float> OLED(0.0f, 0.0f, 62.0f, 48.0f);
const juce::Rectangle<float> GRID(26.0f, 770.0f, 991.0f, 251.0f);    /* the well */
const juce::Rectangle<float> RIGHT(1078.0f, 770.0f, 496.0f, 164.0f);
const juce::Rectangle<float> FUNC(1078.0f, 958.0f, 496.0f, 63.0f);
constexpr float GK = 56.0f;                                         /* a grid key */
inline juce::Point<float> gridKey(int row, int col) { return {GRID.getX() + 6.0f + 61.2f * (float)col + GK * 0.5f, GRID.getY() + 5.0f + 61.5f * (float)row + GK * 0.5f}; }
inline float rightCol(int i) { return RIGHT.getX() + 6.0f + 60.9f * (float)i + 27.0f; }
} // namespace L

const juce::Colour PRINT(0xffd0d5da), PRINT_DIM(0xff8d949b), LIGHT_W(0xfff2f5f7), LIGHT_GOLD(0xffffcf5c), LIGHT_RED(0xffff4b3e);
float physScale(juce::Graphics &g) { return g.getInternalContext().getPhysicalPixelScaleFactor(); }
/* a picture made at the screen's density, put on whole screen pixels: JUCE copies it instead of resampling every pixel
   (4x faster - what an old laptop feels with knobs turning); made at another density (while it is resized): scaled */
void blit(juce::Graphics &g, const juce::Image &img, juce::Rectangle<float> r)
{
    const float px = r.getWidth() / (float)img.getWidth(), dens = physScale(g);
    if (std::fabs(px * dens - 1.0f) > 0.01f || std::fabs(r.getHeight() / (float)img.getHeight() - px) > 0.001f) { g.drawImage(img, r); return; }
    g.drawImageTransformed(img, juce::AffineTransform::scale(px).translated(std::round(r.getX() / px) * px, std::round(r.getY() / px) * px));
}
juce::uint32 seedOf(int a, int b) { return (juce::uint32)(a * 7919 + b * 104729 + 17); }

/* what the ten knobs of a track column do: the machine's own knobs for A, B, C, PITCH and DECAY (where it has them) */
enum Slot { K_A, K_PITCH, K_B, K_DECAY, K_C, K_LFO, K_FX1, K_FX2, K_PAN, K_VOL, NSLOTK };
const char *const SLOT_LABEL[NSLOTK] = {"A", "Pitch", "B", "Decay", "C", "LFO", "FX1", "FX2", "Pan", "Volume"};
int slotParam(int t, int machine, int s, bool sample = false)
{
    const auto kn = [&](int k) { return juce::String(MACH_KNOB[machine][k]); };
    int pitch = -1, dec = -1;
    for (int k = 0; k < 7; ++k) {
        if (pitch < 0 && (kn(k) == "TUN" || kn(k) == "T1")) pitch = k;
        if (dec < 0 && kn(k) == "DEC") dec = k;
    }
    switch (s) {
    case K_PITCH: return pidx(t, pitch >= 0 ? TP_SRC0 + pitch : TP_S_TUN);
    /* (with a sample on the track DECAY is the amp's: it shortens the sample and the machine together) */
    case K_DECAY: return pidx(t, dec >= 0 && !sample ? TP_SRC0 + dec : TP_A_DEC);
    case K_LFO: return pidx(t, TP_L_DEP);
    case K_FX1: return pidx(t, TP_A_DEL);
    case K_FX2: return pidx(t, TP_A_REV);
    case K_PAN: return pidx(t, TP_A_PAN);
    case K_VOL: return pidx(t, TP_A_VOL);
    default: break;
    }
    /* A, B, C: the machine's other knobs in their order, then the filter and the drive */
    const int want = s == K_A ? 0 : (s == K_B ? 1 : 2);
    /* (a chord voice: its CHORD shape comes first, so it sits on A, right on the panel) */
    int order[7], no = 0;
    for (int k = 0; k < 7; ++k) if (kn(k) == "CHD") order[no++] = k;
    for (int k = 0; k < 7; ++k) if (kn(k) != "CHD") order[no++] = k;
    int n = 0;
    for (int oi = 0; oi < no; ++oi) {
        const int k = order[oi];
        if (k == pitch || k == dec || kn(k).isEmpty()) continue;
        if (n++ == want) return pidx(t, TP_SRC0 + k);
    }
    static const int FALLBACK[3] = {TP_F_FRQ, TP_F_RES, TP_A_OVR};
    int spare = want - n;
    return pidx(t, FALLBACK[juce::jlimit(0, 2, spare)]);
}
juce::String paramName(int p, int machine)
{
    const auto &d = params()[(size_t)p];
    if (d.track >= 0 && d.tp >= TP_SRC0 && d.tp <= TP_SRC7) return MACH_KNOB[machine][d.tp - TP_SRC0];
    return d.label;
}

/* the print on the panel: centred, Inter, light grey on the dark metal (a thin dark edge under it: ink on a matte coat) */
void print(juce::Graphics &g, const juce::String &s, float cx, float cy, float size, juce::Colour c = PRINT, float w = 140.0f)
{
    g.setFont(printFont(size));
    const auto r = juce::Rectangle<float>(cx - w * 0.5f, cy - size, w, size * 2.0f);
    g.setColour(juce::Colours::black.withAlpha(0.35f));
    g.drawText(s, r.translated(0.0f, 0.6f), juce::Justification::centred, false);
    g.setColour(c);
    g.drawText(s, r, juce::Justification::centred, false);
}

/* "Tempo 120": the printed label under the TEMPO knob carries the tempo that runs (its own, or the host's) */
struct TempoPrint : juce::Component
{
    explicit TempoPrint(HzProcessor &p) : proc(p) { setInterceptsMouseClicks(false, false); }
    void paint(juce::Graphics &g) override
    {
        print(g, "Tempo " + juce::String(shown, 1), getWidth() * 0.5f, getHeight() * 0.5f, 13.0f, PRINT, (float)getWidth());
    }
    void poll()
    {
        const float b = std::round(proc.bpmNow.load() * 10.0f) / 10.0f;
        if (b != shown) { shown = b; repaint(); }
    }
    HzProcessor &proc;
    float shown = -1.0f;
};

/* the OLED's pictures: the machine's instrument, drawn in thin white lines like the original's icons */
enum Icon { I_KICK, I_SNARE, I_TOM, I_CLAP, I_RIM, I_HAT, I_CYM, I_BELL, I_SYNTH, I_CHIP, I_FM, I_NOISE, I_CLICK, I_WAVE };
int iconFor(int m)
{
    switch (m) {
    case M_BD_HARD: case M_BD_CLASSIC: case M_BD_PLASTIC: case M_BD_SILKY: case M_BD_SHARP: case M_BD_ACOUSTIC: case M_BD_TBRIDGE: return I_KICK;
    case M_BD_FM: case M_SD_FM: return I_FM;
    case M_SD_HARD: case M_SD_CLASSIC: case M_SD_NATURAL: case M_SD_ACOUSTIC: return I_SNARE;
    case M_RS_HARD: case M_RS_CLASSIC: return I_RIM;
    case M_CP_CLASSIC: return I_CLAP;
    case M_BT_CLASSIC: case M_XT_CLASSIC: case M_XT_TBRIDGE: return I_TOM;
    case M_CH_CLASSIC: case M_CH_METALLIC: case M_OH_CLASSIC: case M_OH_METALLIC: case M_HH_BASIC: case M_HH_LAB: return I_HAT;
    case M_CY_CLASSIC: case M_CY_METALLIC: case M_CY_RIDE: return I_CYM;
    case M_CB_CLASSIC: case M_CB_METALLIC: return I_BELL;
    case M_SY_DUAL_VCO: case M_SY_RAW: case M_SY_CHORD: case M_SY_CHORD_H: return I_SYNTH;
    case M_SY_CHIP: return I_CHIP;
    case M_UT_NOISE: return I_NOISE;
    case M_UT_IMPULSE: return I_CLICK;
    default: return I_WAVE;
    }
}
void drawIcon(juce::Graphics &g, int icon, juce::Rectangle<float> r, float lw)
{
    const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight(), cx = r.getCentreX(), cy = r.getCentreY();
    juce::Path p;
    switch (icon) {
    case I_KICK:   /* the front head, a beater on its pedal */
        p.addEllipse(cx - h * 0.46f, y + h * 0.04f, h * 0.92f, h * 0.92f);
        p.startNewSubPath(cx, cy + h * 0.32f); p.lineTo(cx, cy - h * 0.12f);
        p.addEllipse(cx - h * 0.07f, cy - h * 0.26f, h * 0.14f, h * 0.14f);
        p.startNewSubPath(cx - h * 0.42f, y + h * 0.98f); p.lineTo(cx - h * 0.3f, cy + h * 0.32f);
        p.startNewSubPath(cx + h * 0.42f, y + h * 0.98f); p.lineTo(cx + h * 0.3f, cy + h * 0.32f);
        break;
    case I_SNARE: case I_TOM: {   /* a shell seen a little from above, sticks over it */
        const float sw = icon == I_TOM ? h * 0.78f : h * 0.98f, sh = icon == I_TOM ? h * 0.6f : h * 0.42f;
        const float top = cy - sh * 0.5f;
        p.addEllipse(cx - sw * 0.5f, top - h * 0.1f, sw, h * 0.22f);
        p.startNewSubPath(cx - sw * 0.5f, top); p.lineTo(cx - sw * 0.5f, top + sh);
        p.startNewSubPath(cx + sw * 0.5f, top); p.lineTo(cx + sw * 0.5f, top + sh);
        p.addCentredArc(cx, top + sh, sw * 0.5f, h * 0.11f, 0.0f, 1.5708f, 4.7124f, true);
        for (int i = 1; i < 5; ++i) { const float lx = cx - sw * 0.5f + sw * (float)i / 5.0f; p.startNewSubPath(lx, top + h * 0.1f); p.lineTo(lx, top + sh + h * 0.08f); }
        if (icon == I_SNARE) { p.startNewSubPath(cx - sw * 0.1f, top - h * 0.3f); p.lineTo(cx + sw * 0.5f, top + h * 0.02f); }
        break;
    }
    case I_CLAP:   /* two palms meeting, the burst between them */
        p.addRoundedRectangle(cx - h * 0.5f, cy - h * 0.25f, h * 0.36f, h * 0.62f, h * 0.15f);
        p.addRoundedRectangle(cx + h * 0.14f, cy - h * 0.25f, h * 0.36f, h * 0.62f, h * 0.15f);
        for (int i = 0; i < 3; ++i) { const float a = -0.6f + 0.6f * (float)i; p.startNewSubPath(cx + std::sin(a) * h * 0.15f, cy - h * 0.32f - std::cos(a) * h * 0.04f); p.lineTo(cx + std::sin(a) * h * 0.24f, cy - h * 0.32f - std::cos(a) * h * 0.18f); }
        break;
    case I_RIM:   /* the shell and a stick across its rim */
        p.addEllipse(cx - h * 0.48f, cy - h * 0.08f, h * 0.96f, h * 0.26f);
        p.startNewSubPath(cx - h * 0.48f, cy + h * 0.05f); p.lineTo(cx - h * 0.48f, cy + h * 0.4f);
        p.startNewSubPath(cx + h * 0.48f, cy + h * 0.05f); p.lineTo(cx + h * 0.48f, cy + h * 0.4f);
        p.startNewSubPath(cx - h * 0.4f, cy - h * 0.38f); p.lineTo(cx + h * 0.55f, cy + h * 0.02f);
        break;
    case I_HAT: case I_CYM: {   /* plates on a stand */
        const bool hat = icon == I_HAT;
        p.addCentredArc(cx, cy - h * 0.18f, h * 0.5f, h * 0.1f, 0.0f, 0.0f, 6.2832f, true);
        if (hat) p.addCentredArc(cx, cy - h * 0.05f, h * 0.5f, h * 0.1f, 0.0f, 0.0f, 6.2832f, true);
        p.startNewSubPath(cx, cy - h * 0.36f); p.lineTo(cx, cy + h * 0.44f);
        p.startNewSubPath(cx, cy + h * 0.44f); p.lineTo(cx - h * 0.3f, y + h * 0.98f);
        p.startNewSubPath(cx, cy + h * 0.44f); p.lineTo(cx + h * 0.3f, y + h * 0.98f);
        if (!hat) { p.startNewSubPath(cx - h * 0.2f, cy - h * 0.42f); p.lineTo(cx + h * 0.35f, cy - h * 0.3f); }
        break;
    }
    case I_BELL:
        p.startNewSubPath(cx - h * 0.25f, y + h * 0.1f); p.lineTo(cx + h * 0.25f, y + h * 0.1f);
        p.lineTo(cx + h * 0.42f, y + h * 0.85f); p.lineTo(cx - h * 0.42f, y + h * 0.85f); p.closeSubPath();
        p.startNewSubPath(cx - h * 0.1f, y + h * 0.1f); p.lineTo(cx - h * 0.1f, y); p.lineTo(cx + h * 0.1f, y); p.lineTo(cx + h * 0.1f, y + h * 0.1f);
        break;
    case I_SYNTH: case I_CHIP: case I_FM: case I_NOISE: case I_CLICK: case I_WAVE: {   /* a waveform in a frame */
        p.addRoundedRectangle(x + w * 0.1f, y + h * 0.05f, w * 0.8f, h * 0.9f, h * 0.08f);
        const int N = 40;
        juce::Random rnd(7);
        for (int i = 0; i <= N; ++i) {
            const float u = (float)i / (float)N, px = x + w * 0.16f + w * 0.68f * u;
            float v = 0.0f;
            switch (icon) {
            case I_SYNTH: v = 2.0f * (u * 2.0f - std::floor(u * 2.0f)) - 1.0f; break;                 /* two saws */
            case I_CHIP: v = std::fmod(u * 3.0f, 1.0f) < 0.5f ? 0.8f : -0.8f; break;                      /* a square */
            case I_FM: v = std::sin(6.2832f * u * 2.0f + 2.5f * std::sin(6.2832f * u * 5.0f)); break;
            case I_NOISE: v = rnd.nextFloat() * 2.0f - 1.0f; break;
            case I_CLICK: v = (u > 0.45f && u < 0.5f) ? 1.0f : 0.0f; break;
            default: v = std::sin(6.2832f * u * 3.0f) * std::exp(-u * 2.5f); break;                    /* a struck sample */
            }
            const float py = cy - v * h * 0.3f;
            if (i == 0) p.startNewSubPath(px, py); else p.lineTo(px, py);
        }
        break;
    }
    default: break;
    }
    g.strokePath(p, juce::PathStrokeType(lw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
/* the OLED's small type: the 5 x 7 dot font */
void dotText(juce::Graphics &g, const juce::String &s, float x, float y, float dot, juce::Colour c, bool centreAt = false, float cx = 0.0f)
{
    const float adv = dot * 6.0f;
    if (centreAt) x = cx - (float)s.length() * adv * 0.5f + dot * 0.5f;
    g.setColour(c);
    for (int i = 0; i < s.length(); ++i) {
        int ch = (int)juce::CharacterFunctions::toUpperCase(s[i]);
        if (ch == 0xc4 || ch == 0xe4) ch = 'A';
        if (ch < 32 || ch > 95) ch = '?';
        const auto *glyph = trui::DOTFONT[ch - 32];
        for (int ry = 0; ry < 7; ++ry)
            for (int rx = 0; rx < 5; ++rx)
                if (glyph[ry] & (0x10 >> rx)) g.fillRect(x + adv * (float)i + dot * (float)rx, y + dot * (float)ry, dot * 0.86f, dot * 0.86f);
    }
}
} // namespace

/* ========================================================================================== Knob === */
/* a knob bound to a parameter: a track's (it follows the machine) or a global one; dark: the master row's */
struct Panel::Knob : juce::Component
{
    Panel &panel;
    int track = -1, slotK = -1;   /* a track knob: which column and which of its ten */
    int pidx = -1;
    juce::RangedAudioParameter *param = nullptr;
    std::unique_ptr<juce::ParameterAttachment> att;
    float d, value = 0.0f, dragStart = 0.0f;
    bool dark, dot;
    juce::uint32 seed;
    int dragY = 0;
    bool gesture = false;
    juce::Image cache;
    float cacheAngle = -100.0f, cacheScale = 0.0f;
    std::map<int, juce::Image> angles;   /* the knob drawn at 96 angles, each when first needed */
    std::function<void(float)> onTurn;   /* (a control that isn't a parameter: X0Y's scene pickers) */
    std::function<float()> getVal;
    std::function<void(int)> onStep;                  /* an endless knob: whole steps (CHANCE, REPEAT, MICROMOVE) */
    std::function<void()> onPress, onRelease;         /* a knob that is a key (FILL: held, SETTINGS: a click) */
    std::function<void()> onClick;                    /* a push/turn knob pushed (PAGE: the grid's view) */
    float acc = 0.0f, wheelStep = 0.04f;
    bool astray = false;                              /* shows a lock or an X / Y value, not its own (poll brings it back) */
    Knob(Panel &pn, float cx, float cy, float dia, bool dk, bool dt, juce::uint32 sd) : panel(pn), d(dia), dark(dk), dot(dt), seed(sd)
    {
        const float m = poly::knobMargin(d);
        setBounds(juce::Rectangle<float>(cx - d * 0.5f - m, cy - d * 0.5f - m, d + 2 * m, d + 2 * m).getSmallestIntegerContainer());
    }
    void rebind(int p)
    {
        if (p == pidx) return;
        if (gesture && param != nullptr) { swtd::gestureEnd(param); gesture = false; }
        pidx = p;
        att.reset();
        param = panel.proc.param(p);
        if (param != nullptr) {
            att = std::make_unique<juce::ParameterAttachment>(*param, [this](float v) { value = param->convertTo0to1(v); repaint(); });
            att->sendInitialUpdate();
        }
    }
    float angle() const { return (value * 2.0f - 1.0f) * 2.618f; }
    void paint(juce::Graphics &g) override
    {
        if (getVal) value = getVal();
        const float density = physScale(g);
        const float a = angle();
        /* The knob is lit pixel by pixel (2-3 ms at 2x, its shadow included): drawn again for every new angle, that
           cost a whole core on an old laptop while locks or automation turned the knobs. Now the whole picture (with
           its shadow, which turning doesn't change) is made once per size; for the angle only the cap is needed, and
           each knob keeps its cap at 96 angles around the circle, each made once when first needed. The cap nearest
           the angle is turned by the rest (under 2 degrees: the light on it doesn't visibly move). */
        if (dfui::stale(cache, cacheScale, density)) {
            const float sc = dfui::madeAt(cache, cacheScale, density);
            angles.clear();
            cacheScale = sc;
            cache = poly::knob(d, dark, dot, seed, sc, a, getBounds().toFloat().getCentre());
            cacheAngle = a;
        }
        const float m = poly::knobMargin(d);
        const auto box = juce::Rectangle<float>(0, 0, d + 2 * m, d + 2 * m).withCentre(getLocalBounds().toFloat().getCentre());
        const float px = box.getWidth() / (float)cache.getWidth();   /* (one picture pixel on the case) */
        const int capN = juce::jmin(cache.getWidth(), 2 * (int)std::ceil((d * 0.5f + 3.0f) / px));
        const juce::Rectangle<int> capR((cache.getWidth() - capN) / 2, (cache.getHeight() - capN) / 2, capN, capN);
        constexpr float STEP = 6.2831853f / 96.0f;
        const int q = (int)std::lround(a / STEP);
        auto it = angles.find(q);
        if (it == angles.end()) {
            if (angles.size() >= 96) angles.clear();
            const auto full = poly::knob(d, dark, dot, seed, cacheScale, (float)q * STEP, getBounds().toFloat().getCentre());
            it = angles.emplace(q, full.getClippedImage(capR).createCopy()).first;
        }
        blit(g, cache, box);   /* (1:1 on the screen's pixels: JUCE's fast copy, not a resampling of the whole shadow) */
        const auto cap = capR.toFloat().transformedBy(juce::AffineTransform::scale(px)).translated(box.getX(), box.getY());
        const float rest = a - (float)q * STEP;
        juce::Graphics::ScopedSaveState keep(g);
        juce::Path disc;   /* (only the cap itself: the shadow around it is in the picture under it already) */
        disc.addEllipse(juce::Rectangle<float>(d + 1.0f, d + 1.0f).withCentre(box.getCentre()));
        g.reduceClipRegion(disc);
        g.drawImageTransformed(it->second, juce::AffineTransform::scale(cap.getWidth() / (float)capN)
                                               .translated(cap.getX(), cap.getY())
                                               .rotated(rest, cap.getCentreX(), cap.getCentreY()));

    }
    bool hitTest(int x, int y) override { return getLocalBounds().toFloat().getCentre().getDistanceFrom({(float)x, (float)y}) < d * 0.6f; }
    void showValue()
    {
        if (param == nullptr) return;
        if (track < 0) {   /* the master row: on the selected track's OLED */
            if (pidx != gidx(G_TEMPO)) panel.message(panel.sel(), juce::String(params()[(size_t)pidx].name).toUpperCase(), juce::String(paramText(pidx, value, -1)));
            return;
        }
        const int t = track;
        const int m = panel.proc.machineOf(t);
        const bool lock = !panel.held.empty();
        panel.message(t, (lock ? "LOCK " : "") + paramName(pidx, m), juce::String(paramText(pidx, value, m)));
    }
    void set(float v)
    {
        v = juce::jlimit(0.0f, 1.0f, v);
        if (onTurn) { onTurn(v); value = v; repaint(); return; }
        if (param == nullptr) return;
        const auto &def = params()[(size_t)pidx];
        /* X or Y held: the knob writes that X0Y state, the kit stays as it is */
        if (track >= 0 && def.tp < NLOCKABLE && panel.xyRec >= 0) {
            panel.proc.xoy[panel.xyRec][track][def.tp] = v;
            value = v;
            astray = true;
            repaint();
            panel.message(track, juce::String(panel.xyRec == 0 ? "X " : "Y ") + paramName(pidx, panel.proc.machineOf(track)), juce::String(paramText(pidx, v, panel.proc.machineOf(track))));
            return;
        }
        /* a held step (of this track): the knob writes a parameter lock there, the sound stays as it is */
        if (track >= 0 && def.tp < NLOCKABLE && !panel.held.empty()) {
            const int t = track;
            bool any = false;
            panel.proc.editCurrent([&](Pattern &p) {
                for (auto &[ht, hs] : panel.held) {
                    if (ht != t) continue;
                    Step &st = p.t[t].s[hs];
                    if (!st.setLock(def.tp, v)) continue;
                    if (st.type == TRIG_NONE) st.type = TRIG_LOCK;
                    any = true;
                }
            }, "LOCK");
            if (any) { value = v; astray = true; repaint(); panel.message(t, "LOCK " + paramName(pidx, panel.proc.machineOf(t)), juce::String(paramText(pidx, v, panel.proc.machineOf(t)))); }
            return;
        }
        if (!gesture) { swtd::gestureBegin(param); gesture = true; }
        param->setValueNotifyingHost(v);
        if (pidx == gidx(G_TEMPO)) panel.proc.ownTempo.store(true);
        showValue();
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu()) {
            if (param != nullptr)
                if (auto *ed = findParentComponentOfClass<juce::AudioProcessorEditor>())
                    if (auto *ctx = ed->getHostContext())
                        if (auto menu = ctx->getContextMenuForParameter(param)) menu->showNativeMenu(ed->getMouseXYRelative());
            return;
        }
        if (onPress) { onPress(); return; }
        if (getVal) value = getVal();
        dragStart = value;
        dragY = e.getScreenY();
        acc = 0.0f;
        if (track >= 0) panel.select(track);
        showValue();
    }
    void mouseDrag(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu() || onPress) return;
        if (onStep) {
            acc += (float)(dragY - e.getScreenY());
            dragY = e.getScreenY();
            const int n = (int)(acc / 12.0f);
            if (n != 0) { acc -= (float)n * 12.0f; onStep(n); value = std::fmod(value + 0.03f * (float)n + 10.0f, 1.0f); repaint(); }
            return;
        }
        set(dragStart + (float)(dragY - e.getScreenY()) / (e.mods.isShiftDown() ? 900.0f : 220.0f));
    }
    void mouseUp(const juce::MouseEvent &e) override
    {   /* the gesture always ends here (also after a right click) */
        if (onRelease) onRelease();
        if (onClick && !e.mods.isPopupMenu() && e.getDistanceFromDragStart() < 3) onClick();
        if (gesture && param != nullptr) swtd::gestureEnd(param);
        gesture = false;
    }
    void mouseDoubleClick(const juce::MouseEvent &) override
    {
        if (onPress || onStep) return;
        if (onTurn) { set(0.0f); return; }
        if (param == nullptr) return;
        if (track >= 0 && panel.alt && params()[(size_t)pidx].tp < NLOCKABLE) {   /* ALT + double click: this knob's locks off the whole track */
            const int tp = params()[(size_t)pidx].tp, t = track;
            panel.proc.editCurrent([&](Pattern &p) { for (auto &st : p.t[t].s) st.clearLock(tp); }, "LOCKS");
            panel.message(t, "LOCKS OFF", paramName(pidx, panel.proc.machineOf(t)));
            panel.alt = false;
            return;
        }
        if (track >= 0 && !panel.held.empty()) {   /* a held step: the lock goes */
            const int tp = params()[(size_t)pidx].tp, t = track;
            panel.proc.editCurrent([&](Pattern &p) { for (auto &[ht, hs] : panel.held) if (ht == t) p.t[t].s[hs].clearLock(tp); }, "LOCK");
            return;
        }
        if (track >= 0 && panel.xyRec >= 0 && params()[(size_t)pidx].tp < NLOCKABLE) {   /* X or Y: that state lets this knob go */
            panel.proc.xoy[panel.xyRec][track][params()[(size_t)pidx].tp] = std::numeric_limits<float>::quiet_NaN();
            panel.message(track, panel.xyRec == 0 ? "X STATE" : "Y STATE", "OFF");
            astray = true;
            return;
        }
        swtd::gestureTouch(this, param);
        param->setValueNotifyingHost(param->getDefaultValue());
    }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) override
    {
        const int n = swtd::wheelSteps(this, w);
        if (n == 0 || onPress) return;
        if (onStep) { onStep(n); value = std::fmod(value + 0.03f * (float)n + 10.0f, 1.0f); repaint(); return; }
        if (getVal) value = getVal();
        if (onTurn) { set(value + (float)n * wheelStep); return; }
        if (param == nullptr) return;
        if (track >= 0 && params()[(size_t)pidx].tp < NLOCKABLE && (!panel.held.empty() || panel.xyRec >= 0)) { set(value + (float)n * 0.02f); return; }
        swtd::gestureTouch(this, param);
        const float v = juce::jlimit(0.0f, 1.0f, value + (float)n * 0.02f);
        param->setValueNotifyingHost(v);
        if (pidx == gidx(G_TEMPO)) panel.proc.ownTempo.store(true);
        value = v;
        showValue();
    }
};

/* ========================================================================================= Model === */
/* MODEL: an endless knob, no dot - it steps through the track's machines */
struct Panel::Model : juce::Component
{
    Panel &panel;
    int track;
    float d, angle;
    juce::uint32 seed;
    int lastY = 0;
    float acc = 0.0f;
    juce::Image cache;
    float cacheAngle = -100.0f, cacheScale = 0.0f;
    Model(Panel &pn, int t, float cx, float cy, float dia) : panel(pn), track(t), d(dia), angle(0.4f * (float)t), seed(seedOf(t, 99))
    {
        const float m = poly::knobMargin(d);
        setBounds(juce::Rectangle<float>(cx - d * 0.5f - m, cy - d * 0.5f - m, d + 2 * m, d + 2 * m).getSmallestIntegerContainer());
    }
    void paint(juce::Graphics &g) override
    {
        const float density = physScale(g);
        if (dfui::stale(cache, cacheScale, density) || std::fabs(angle - cacheAngle) > 0.02f) {
            const float sc = dfui::madeAt(cache, cacheScale, density);
            cache = poly::knob(d, false, false, seed, sc, angle, getBounds().toFloat().getCentre());
            cacheAngle = angle;
            cacheScale = sc;
        }
        const float m = poly::knobMargin(d);
        blit(g, cache, juce::Rectangle<float>(0, 0, d + 2 * m, d + 2 * m).withCentre(getLocalBounds().toFloat().getCentre()));
    }
    bool hitTest(int x, int y) override { return getLocalBounds().toFloat().getCentre().getDistanceFrom({(float)x, (float)y}) < d * 0.6f; }
    void step(int n)
    {
        if (n == 0) return;
        const auto &ml = machinesFor(track);
        int i = 0;
        for (size_t q = 0; q < ml.size(); ++q) if (ml[q] == panel.proc.machineOf(track)) i = (int)q;
        const int ni = juce::jlimit(0, (int)ml.size() - 1, i + n);
        if (ni != i) {
            auto *p = panel.proc.param(pidx(track, TP_MACH));
            swtd::gestureTouch(this, p);
            panel.proc.setMachine(track, ml[(size_t)ni]);
        }
        angle += 0.35f * (float)n;
        repaint();
        panel.message(track, "MODEL " + juce::String(ni + 1) + "/" + juce::String((int)ml.size()), MACH_NAME[ml[(size_t)ni]]);
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        panel.select(track);
        if (e.mods.isPopupMenu()) {   /* right click: the host's menu (MIDI learn) - the track's own menu is on its OLED */
            if (auto *ed = findParentComponentOfClass<juce::AudioProcessorEditor>())
                if (auto *ctx = ed->getHostContext())
                    if (auto menu = ctx->getContextMenuForParameter(panel.proc.param(pidx(track, TP_MACH)))) { menu->showNativeMenu(ed->getMouseXYRelative()); return; }
            panel.trackMenu(track);   /* (no host menu, e.g. standalone: the track's menu) */
            return;
        }
        lastY = e.getScreenY();
        acc = 0.0f;
    }
    void mouseUp(const juce::MouseEvent &e) override
    {   /* X or Y held + MODEL pushed: a random state for this track */
        if (panel.xyRec >= 0 && !e.mods.isPopupMenu() && e.getDistanceFromDragStart() < 3) panel.randomXY(track);
    }
    void mouseDrag(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu()) return;
        acc += (float)(lastY - e.getScreenY());
        lastY = e.getScreenY();
        const int n = (int)(acc / 14.0f);
        if (n != 0) { acc -= (float)n * 14.0f; step(n); }
    }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) override { step(swtd::wheelSteps(this, w)); }
};

/* ========================================================================================== Oled === */
/* a track's OLED behind its glass: the machine's picture and name ("A" in a box: an analog track), or a value */
struct Panel::Oled : juce::Component
{
    Panel &panel;
    int track;
    juce::String a, b;
    juce::uint32 until = 0;
    bool flash = false, selected = false;
    Oled(Panel &pn, int t, juce::Point<float> c) : panel(pn), track(t)
    {
        setBounds(L::OLED.withCentre(c).expanded(3.0f).getSmallestIntegerContainer());
    }
    void paint(juce::Graphics &g) override
    {
        auto r = getLocalBounds().toFloat().reduced(3.0f);
        /* the bezel: the glass sits in a black frame, a hair proud of the metal */
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.fillRoundedRectangle(r.translated(0.6f, 1.2f).expanded(1.0f), 6.0f);
        g.setColour(juce::Colour(0xff050506));
        g.fillRoundedRectangle(r, 5.5f);
        const auto scr = r.reduced(4.0f, 3.5f);
        const juce::Colour ink(0xffeef3f6);
        /* the OLED's own pixels: everything is drawn into a 72 x 54 grid, then shown pixel for pixel (crisp squares
           with a hair of gap between them), as on the original's little screens */
        constexpr int PW = 72, PH = 54;
        juce::Image lo(juce::Image::ARGB, PW, PH, true, juce::SoftwareImageType());
        int badgeX = -1, badgeY = 0;
        {
            juce::Graphics lg(lo);
            const bool msg = until > juce::Time::getMillisecondCounter();
            if (msg) {
                dotText(lg, a.substring(0, 12), 0, 6.0f, 1.0f, ink, true, PW * 0.5f);
                if (b.length() <= 6) dotText(lg, b, 0, 22.0f, 2.0f, ink, true, PW * 0.5f);   /* (big, or - a longer word - small, but whole) */
                else dotText(lg, b.substring(0, 12), 0, 26.0f, 1.0f, ink, true, PW * 0.5f);
            } else {
                const int m = panel.proc.machineOf(track);
                lg.setColour(ink);
                drawIcon(lg, iconFor(m), juce::Rectangle<float>(16.0f, 4.0f, 40.0f, 34.0f), 1.0f);
                juce::String name = MACH_NAME[m];
                if (m == M_DISABLE && panel.proc.value(pidx(track, TP_S_SMP)) > 0.0f) name = panel.proc.slotName(choiceIndex(panel.proc.value(pidx(track, TP_S_SMP)), NSLOT));
                const bool an = analogTrack(track) && m != M_DISABLE;
                if (an && name.length() > 10) name = name.removeCharacters("-");   /* (BD T-BRIDGE beside the A box) */
                name = name.substring(0, an ? 10 : 11);
                const float wtxt = (float)name.length() * 6.0f + (an ? 9.0f : 0.0f);
                float x0 = std::floor(PW * 0.5f - wtxt * 0.5f);
                const float ty = 44.0f;
                if (an) { lg.setColour(ink); lg.fillRect(x0, ty - 1.0f, 7.0f, 9.0f); badgeX = (int)x0; badgeY = (int)ty; x0 += 9.0f; }
                dotText(lg, name, x0, ty, 1.0f, ink);
            }
        }
        {   /* (thresholded: a pixel is on or off) */
            juce::Image::BitmapData bd(lo, juce::Image::BitmapData::readWrite);
            for (int y = 0; y < PH; ++y)
                for (int x = 0; x < PW; ++x) {
                    const auto c = bd.getPixelColour(x, y);
                    bd.setPixelColour(x, y, c.getAlpha() > 90 ? ink.withAlpha(flash ? 1.0f : 0.93f) : juce::Colours::transparentBlack);
                }
            if (badgeX >= 0) {   /* the "A" cut out of its box: dark letter on a lit square */
                const auto *glyph = trui::DOTFONT['A' - 32];
                for (int ry = 0; ry < 7; ++ry)
                    for (int rx = 0; rx < 5; ++rx)
                        if (glyph[ry] & (0x10 >> rx)) bd.setPixelColour(badgeX + 1 + rx, badgeY + ry, juce::Colours::transparentBlack);
            }
        }
        const float px = scr.getWidth() / (float)PW, pyh = scr.getHeight() / (float)PH;
        {
            juce::Image::BitmapData bd(lo, juce::Image::BitmapData::readOnly);
            for (int y = 0; y < PH; ++y)
                for (int x = 0; x < PW; ++x) {
                    const auto c = bd.getPixelColour(x, y);
                    if (c.getAlpha() == 0) continue;
                    g.setColour(c);
                    g.fillRect(scr.getX() + px * (float)x, scr.getY() + pyh * (float)y, px * 0.86f, pyh * 0.86f);
                }
        }
        if (selected) {   /* the selected track: a thin line under its picture */
            g.setColour(ink.withAlpha(0.7f));
            g.fillRect(scr.getCentreX() - 8.0f, scr.getY() - 1.6f, 16.0f, 0.9f);
        }
        /* the glass: a soft, blurred reflection of the lamp, a little brighter at the top, the frame's shadow below */
        juce::ColourGradient gl(juce::Colours::white.withAlpha(0.10f), r.getX(), r.getY(), juce::Colours::transparentWhite, r.getX() + r.getWidth() * 0.55f, r.getBottom(), false);
        g.setGradientFill(gl);
        g.fillRoundedRectangle(r.reduced(1.0f), 5.0f);
        juce::ColourGradient sh(juce::Colours::transparentBlack, r.getX(), r.getBottom() - 6.0f, juce::Colours::black.withAlpha(0.35f), r.getX(), r.getBottom(), false);
        g.setGradientFill(sh);
        g.fillRoundedRectangle(r.reduced(1.0f), 5.0f);
        g.setColour(juce::Colours::white.withAlpha(0.07f));
        g.drawRoundedRectangle(r.reduced(0.5f), 5.5f, 0.7f);
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        panel.select(track);
        if (e.mods.isPopupMenu()) { panel.trackMenu(track); return; }
        if (padaudition::on()) panel.proc.hit(track, 0.85f);   /* the OLED: a click plays the track (AUDITION off: it only selects) */
    }
    void mouseDoubleClick(const juce::MouseEvent &) override { panel.loadSampleFor(track); }
};

/* ========================================================================================= Fader === */
/* the X0Y fader: from scene X to scene Y */
struct Panel::Fader : juce::Component
{
    Panel &panel;
    float pos = 0.0f, shown = -9.0f;
    static constexpr float PAD = 16.0f;   /* room for the cap's shadow: it fades out inside (no box) */
    Fader(Panel &pn) : panel(pn) { setBounds(L::FADER.expanded(PAD).getSmallestIntegerContainer()); }
    /* as the photos: a long slot with round ends cut into the case, black inside with the rail running along its
       floor; the cap an upright black rounded block (about 2.7 times as tall as wide), matte and sandy, its top rim
       and left edge catching the light, its soft shadow falling down and to the right */
    juce::Rectangle<float> slot() const { return {6.0f + PAD, (float)getHeight() * 0.5f - 5.0f, (float)getWidth() - 12.0f - 2.0f * PAD, 10.0f}; }
    static constexpr float CW = 25.0f, CH = 51.0f;
    void paint(juce::Graphics &g) override
    {
        pos = (panel.proc.xoyPos() + 1.0f) * 0.5f;
        const auto s = slot();
        g.setColour(juce::Colour(0xff050506));
        g.fillRoundedRectangle(s, 5.0f);
        g.setColour(juce::Colours::black.withAlpha(0.8f));   /* the upper inner wall in shadow */
        g.drawLine(s.getX() + 5.0f, s.getY() + 1.0f, s.getRight() - 5.0f, s.getY() + 1.0f, 1.4f);
        g.setColour(juce::Colours::white.withAlpha(0.06f));   /* the lower lip of the cut catching the light */
        g.drawLine(s.getX() + 5.0f, s.getBottom() + 0.4f, s.getRight() - 5.0f, s.getBottom() + 0.4f, 0.8f);
        /* the rail on the floor: a fine ribbed line */
        g.setColour(juce::Colour(0xff141516));
        g.fillRect(s.getX() + 5.0f, s.getCentreY() - 0.6f, s.getWidth() - 10.0f, 1.4f);
        g.setColour(juce::Colour(0xff222326));
        for (float x = s.getX() + 6.0f; x < s.getRight() - 6.0f; x += 1.6f) g.fillRect(x, s.getCentreY() - 0.5f, 0.5f, 1.2f);
        const float cx = s.getX() + CW * 0.5f + (s.getWidth() - CW) * pos;
        const auto cap = juce::Rectangle<float>(CW, CH).withCentre({cx, s.getCentreY()});
        const float rr = CW * 0.46f;
        {   /* the shadow: soft, away from the desk lamp, rounded all the way out */
            const auto la = poly::lampAt((float)getX() + cap.getCentreX(), (float)getY() + cap.getCentreY());
            const float off = juce::jmin(8.0f, 2.0f + 2.2f * la.reach);
            for (int i = 8; i >= 1; --i) {
                const float e = (float)i * 1.1f;
                g.setColour(juce::Colours::black.withAlpha(0.03f + 0.03f * la.E));
                g.fillRoundedRectangle(cap.translated(la.dx * off, la.dy * off).expanded(e), rr + e);
            }
        }
        g.setColour(juce::Colour(0xff0f1011));
        g.fillRoundedRectangle(cap, rr);
        juce::ColourGradient body(juce::Colour(0xff1d1e20), cap.getX(), cap.getY(), juce::Colour(0xff0b0b0c), cap.getRight(), cap.getBottom(), false);
        g.setGradientFill(body);
        g.fillRoundedRectangle(cap.reduced(1.2f), rr - 1.2f);
        juce::Random rnd(31);
        for (int i = 0; i < 160; ++i) {   /* the sandy grain */
            const float gx = cap.getX() + 2.5f + rnd.nextFloat() * (CW - 5.0f), gy = cap.getY() + 2.5f + rnd.nextFloat() * (CH - 5.0f);
            g.setColour((rnd.nextFloat() < 0.6f ? juce::Colours::white : juce::Colours::black).withAlpha(0.07f));
            g.fillRect(gx, gy, 0.6f, 0.6f);
        }
        /* the rounded top's rim and the left edge catching the light; the outline a hair lighter than the body */
        juce::Path rim;
        rim.addCentredArc(cap.getCentreX(), cap.getY() + rr, CW * 0.5f - 0.9f, rr - 0.9f, 0.0f, -1.45f, 1.45f, true);
        g.setColour(juce::Colours::white.withAlpha(0.20f));
        g.strokePath(rim, juce::PathStrokeType(1.1f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(juce::Colours::white.withAlpha(0.08f));
        g.drawLine(cap.getX() + 1.0f, cap.getY() + rr, cap.getX() + 1.0f, cap.getBottom() - rr, 0.9f);
        g.setColour(juce::Colour(0xff2a2b2e));
        g.drawRoundedRectangle(cap.reduced(0.4f), rr, 0.7f);
    }
    void setFrom(float x)
    {
        const auto s = slot();
        float v = juce::jlimit(0.0f, 1.0f, (x - s.getX() - CW * 0.5f) / (s.getWidth() - CW)) * 2.0f - 1.0f;
        if (std::fabs(v) < 0.04f) v = 0.0f;   /* the middle catches: the kit as it is */
        if (auto *p = panel.proc.param(gidx(G_XOY))) { if (!gesture) { swtd::gestureBegin(p); gesture = true; } p->setValueNotifyingHost(v * 0.5f + 0.5f); }
        repaint();
        const int px = (int)std::lround(std::fabs(v) * 100.0f);
        panel.message(panel.sel(), "X0Y", v == 0.0f ? juce::String("0") : juce::String(v < 0.0f ? "X " : "Y ") + juce::String(px) + "%");
    }
    bool gesture = false;
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu()) {   /* right click: the host's menu (MIDI learn, automation) */
            if (auto *ed = findParentComponentOfClass<juce::AudioProcessorEditor>())
                if (auto *ctx = ed->getHostContext())
                    if (auto menu = ctx->getContextMenuForParameter(panel.proc.param(gidx(G_XOY)))) menu->showNativeMenu(ed->getMouseXYRelative());
            return;
        }
        setFrom(e.position.x);
    }
    void mouseDrag(const juce::MouseEvent &e) override { if (!e.mods.isPopupMenu()) setFrom(e.position.x); }
    void mouseUp(const juce::MouseEvent &) override { if (gesture) swtd::gestureEnd(panel.proc.param(gidx(G_XOY))); gesture = false; }
    void mouseDoubleClick(const juce::MouseEvent &) override { auto *p = panel.proc.param(gidx(G_XOY)); swtd::gestureTouch(this, p); p->setValueNotifyingHost(0.5f); repaint(); }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) override
    {
        const int n = swtd::wheelSteps(this, w);
        if (n == 0) return;
        auto *p = panel.proc.param(gidx(G_XOY));
        swtd::gestureTouch(this, p);
        p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, p->getValue() + 0.025f * (float)n));
        repaint();
    }
};

/* ======================================================================================= GridKey === */
/* a step of the grid: a black rubber key, its bar of light white with a trig, gold where the sequence is */
struct Panel::GridKey : juce::Component
{
    Panel &panel;
    int row, col;
    float w = L::GK, h = L::GK;
    juce::Image cache;
    float cacheScale = 0.0f, cachePressed = -1.0f;
    int state = 0;           /* 0 off, 1 trig, 2 a trig with locks or a condition, 3 a trigless lock */
    bool play = false, held = false, dim = false, beat = false;
    double downAt = 0.0;
    bool longDone = false;
    GridKey(Panel &pn, int r, int c) : panel(pn), row(r), col(c)
    {
        const auto ctr = L::gridKey(r, c);
        setBounds(juce::Rectangle<float>(w, h).withCentre(ctr).expanded(poly::KEY_MARGIN).getSmallestIntegerContainer());
        beat = c % 4 == 0;
    }
    juce::Rectangle<float> body() const { return juce::Rectangle<float>(w, h).withCentre(getLocalBounds().toFloat().getCentre()); }
    void paint(juce::Graphics &g) override
    {
        const float density = physScale(g);
        const float pr = isMouseButtonDown() ? 1.0f : 0.0f;
        if (dfui::stale(cache, cacheScale, density) || pr != cachePressed) {
            const float sc = dfui::madeAt(cache, cacheScale, density);
            cache = poly::key(w, h, seedOf(row * 16 + col, 5), sc, pr, getBounds().toFloat().getCentre());
            cacheScale = sc;
            cachePressed = pr;
        }
        const auto b = body();
        blit(g, cache, b.expanded(poly::KEY_MARGIN));
        const auto bar = juce::Rectangle<float>(b.getX() + w * 0.24f, b.getY() + h * 0.2f + pr * 0.6f, w * 0.52f, 5.0f);
        juce::Colour c = LIGHT_W;
        float on = 0.0f;
        if (state == 1) on = 0.95f;
        if (state == 2) on = 0.95f, c = juce::Colour(0xffd7ecff);
        if (state == 3) on = 0.45f;
        if (state == 4) on = 0.95f, c = juce::Colour(0xffffcf5c);   /* FILL EDIT: plays in a fill */
        if (state == 5) on = 0.40f, c = juce::Colour(0xffffcf5c);   /* FILL EDIT: plays outside one */
        if (dim && on > 0.0f) on *= 0.35f;
        if (play) c = LIGHT_GOLD, on = juce::jmax(on, 0.9f);
        if (held) c = LIGHT_RED, on = 1.0f;
        poly::lightBar(g, bar, c, on, b.reduced(1.5f));
        if (state == 2 && !play && !held) {   /* a lock or a condition: a small second dash */
            g.setColour(juce::Colour(0xffd7ecff).withAlpha(0.8f));
            g.fillRoundedRectangle(bar.getRight() - 6.0f, bar.getBottom() + 3.0f, 6.0f, 1.6f, 0.8f);
        }
        if (beat) {   /* the beat mark: a printed "=" low on every fourth key */
            g.setColour(juce::Colour(0xff5d6166));
            g.fillRoundedRectangle(b.getCentreX() - 6.0f, b.getBottom() - 11.6f, 12.0f, 1.1f, 0.55f);
            g.fillRoundedRectangle(b.getCentreX() - 6.0f, b.getBottom() - 9.2f, 12.0f, 1.1f, 0.55f);
        }
    }
    bool hitTest(int x, int y) override { return body().contains((float)x, (float)y); }
    void mouseDown(const juce::MouseEvent &e) override
    {
        downAt = juce::Time::getMillisecondCounterHiRes();
        longDone = false;
        if (e.mods.isPopupMenu()) { panel.gridClick(row, col, e.mods, true); longDone = true; }
        repaint();
    }
    void mouseUp(const juce::MouseEvent &e) override
    {
        if (!longDone && !e.mods.isPopupMenu()) {
            if (juce::Time::getMillisecondCounterHiRes() - downAt > 450.0) panel.gridClick(row, col, e.mods, true);
            else panel.gridClick(row, col, e.mods, false);
        }
        repaint();
    }
};

/* =========================================================================================== Key === */
/* a black rubber key of the right block: a track key (a bar of light) or a function key (its name printed on it) */
struct Panel::Key : juce::Component
{
    Panel &panel;
    float w, h;
    juce::uint32 seed;
    juce::String legend, tip;
    int icon = 0;        /* 0 text, 1 REC (a red dot), 2 PLAY (a triangle) */
    bool bar = false;
    std::function<float()> lit;
    std::function<juce::Colour()> colour;
    std::function<void(const juce::MouseEvent &)> onDown, onUp;
    juce::Image cache;
    float cacheScale = 0.0f, cachePressed = -1.0f, shown = -1.0f;
    Key(Panel &pn, juce::Point<float> c, float ww, float hh, juce::uint32 sd) : panel(pn), w(ww), h(hh), seed(sd)
    {
        setBounds(juce::Rectangle<float>(w, h).withCentre(c).expanded(poly::KEY_MARGIN).getSmallestIntegerContainer());
    }
    juce::Rectangle<float> body() const { return juce::Rectangle<float>(w, h).withCentre(getLocalBounds().toFloat().getCentre()); }
    void update()
    {
        const float v = lit ? lit() : 0.0f;
        if (std::fabs(v - shown) > 0.01f) { shown = v; repaint(); }
    }
    void paint(juce::Graphics &g) override
    {
        const float density = physScale(g);
        const float pr = isMouseButtonDown() ? 1.0f : 0.0f;
        if (dfui::stale(cache, cacheScale, density) || pr != cachePressed) {
            const float sc = dfui::madeAt(cache, cacheScale, density);
            cache = poly::key(w, h, seed, sc, pr, getBounds().toFloat().getCentre());
            cacheScale = sc;
            cachePressed = pr;
        }
        const auto b = body();
        blit(g, cache, b.expanded(poly::KEY_MARGIN));
        const float on = lit ? lit() : 0.0f;
        if (bar) {
            const auto r = juce::Rectangle<float>(b.getX() + w * 0.2f, b.getCentreY() - 2.6f + pr * 0.6f, w * 0.6f, 5.2f);
            poly::lightBar(g, r, colour ? colour() : LIGHT_W, on, b.reduced(1.5f));
            return;
        }
        /* a function key: its name top left in grey, brighter while it is on */
        const auto t = b.reduced(7.0f, 6.0f).translated(0.0f, pr * 0.6f);
        if (icon == 1) {
            const auto d = juce::Rectangle<float>(9.0f, 9.0f).withCentre({b.getCentreX(), b.getCentreY() + pr * 0.6f});
            g.setColour(LIGHT_RED.withAlpha(0.18f + 0.3f * on));
            g.fillEllipse(d.expanded(3.0f + 3.0f * on));
            g.setColour(LIGHT_RED.withMultipliedBrightness(0.75f + 0.25f * on));
            g.fillEllipse(d);
        } else if (icon == 2) {
            juce::Path p;
            const float cx = b.getCentreX(), cy = b.getCentreY() + pr * 0.6f;
            p.addTriangle(cx - 5.0f, cy - 7.0f, cx - 5.0f, cy + 7.0f, cx + 7.0f, cy);
            if (on > 0.0f) { g.setColour(LIGHT_W.withAlpha(0.25f * on)); g.strokePath(p, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
            g.setColour(LIGHT_W.withAlpha(0.75f + 0.25f * on));
            g.fillPath(p);
        } else {
            g.setFont(printFont(13.0f));
            /* backlit legends: a faint glow always (they read in a dark room), bright while the key is on */
            g.setColour(LIGHT_W.withAlpha(on > 0.5f ? 0.22f : 0.06f));
            for (auto d : {juce::Point<float>(-0.6f, 0.0f), juce::Point<float>(0.6f, 0.0f), juce::Point<float>(0.0f, -0.6f), juce::Point<float>(0.0f, 0.6f)})
                g.drawText(legend, t.translated(d.x, d.y), juce::Justification::topLeft, false);
            g.setColour(on > 0.5f ? LIGHT_W : juce::Colour(0xffa9b0b6));
            g.drawText(legend, t, juce::Justification::topLeft, false);
        }
    }
    bool hitTest(int x, int y) override { return body().contains((float)x, (float)y); }
    void mouseDown(const juce::MouseEvent &e) override { if (onDown) onDown(e); repaint(); }
    void mouseUp(const juce::MouseEvent &e) override { if (onUp) onUp(e); repaint(); }
};

/* ========================================================================================= Meter === */
/* the meters: eight columns of nine bars, the top one red */
struct Panel::Meter : juce::Component
{
    Panel &panel;
    float lv[NTR] = {};
    int shownPage = -1;
    Meter(Panel &pn) : panel(pn)
    {
        setBounds(juce::Rectangle<float>(L::RIGHT.getX() + 4.0f, L::RIGHT.getY() + 54.0f, L::RIGHT.getWidth() - 8.0f, L::RIGHT.getHeight() - 58.0f).getSmallestIntegerContainer());
        setInterceptsMouseClicks(false, false);
    }
    /* the four looks of a bar (off, lit, the red top, the gold page bar), each made once at the screen's density:
       the meter is drawn 30 times a second while anything plays, 72 bars with their glow cost an old laptop dearly */
    juce::Image bars[4];
    float barsAt = 0.0f;
    void drawBar(juce::Graphics &g, juce::Rectangle<float> bar, int look)
    {
        const float dens = physScale(g);
        const auto box = bar.expanded(5.0f, 4.0f);
        if (std::fabs(dens - barsAt) > 0.01f || bars[look].isNull()) {
            barsAt = dens;
            for (int k = 0; k < 4; ++k) {
                bars[k] = juce::Image(juce::Image::ARGB, (int)std::ceil(box.getWidth() * dens), (int)std::ceil(box.getHeight() * dens), true, juce::SoftwareImageType());
                juce::Graphics bg(bars[k]);
                bg.addTransform(juce::AffineTransform::scale(dens));
                const auto r = bar.withPosition(5.0f, 4.0f);
                const juce::Colour c[4] = {LIGHT_W, LIGHT_W, LIGHT_RED, LIGHT_GOLD};
                const float on[4] = {0.0f, 0.92f, 1.0f, 1.0f};
                poly::lightBar(bg, r, c[k], on[k], r.expanded(5.0f, 4.0f));
            }
        }
        blit(g, bars[look], box.withSize((float)bars[look].getWidth() / dens, (float)bars[look].getHeight() / dens));
    }
    void paint(juce::Graphics &g) override
    {
        const int NB = 9;
        const float rowH = ((float)getHeight() - 6.0f) / (float)NB;
        for (int t = 0; t < NTR; ++t) {
            const float cx = L::rightCol(t) - (float)getX();
            const float l = lv[t];
            for (int i = 0; i < NB; ++i) {
                const float y = (float)getHeight() - 5.0f - rowH * ((float)i + 0.5f);
                const auto bar = juce::Rectangle<float>(38.0f, 4.2f).withCentre({cx, y});
                const float th = (float)i / (float)(NB - 1);
                const bool top = i == NB - 1;
                const float on = l > th * 0.95f + 0.02f ? 1.0f : 0.0f;
                /* the bottom bar under columns 1-4: yellow on the page the grid shows (when the track is longer than 16) */
                if (i == 0 && t == panel.page && !panel.single && panel.cur.t[panel.sel()].length > 16) {
                    drawBar(g, bar, 3);
                    continue;
                }
                drawBar(g, bar, on > 0.0f ? (top ? 2 : 1) : 0);
                if (t < NTR - 1) {   /* the little dark separators between the columns */
                    g.setColour(juce::Colour(0xff17181a));
                    g.fillRoundedRectangle(cx + 27.0f, y - 2.0f, 6.0f, 4.0f, 2.0f);
                }
            }
        }
        /* the glass over it: a smoked cover with a long diagonal reflection of the room */
        juce::Path refl;
        const float W2 = (float)getWidth(), H2 = (float)getHeight();
        refl.startNewSubPath(0.0f, 0.0f); refl.lineTo(W2, 0.0f); refl.lineTo(W2, H2 * 0.30f); refl.lineTo(0.0f, H2 * 0.62f); refl.closeSubPath();
        juce::ColourGradient rg(juce::Colours::white.withAlpha(0.07f), 0.0f, 0.0f, juce::Colours::white.withAlpha(0.02f), 0.0f, H2 * 0.6f, false);
        g.setGradientFill(rg);
        g.fillPath(refl);
    }
};

/* ========================================================================================== Panel === */
Panel::Panel(HzProcessor &p) : proc(p)
{
    setSize(W, H);
    build();
    setWantsKeyboardFocus(true);
    startTimerHz(30);
}
Panel::~Panel() { stopTimer(); }

void Panel::build()
{
    /* the eight track columns */
    for (int t = 0; t < NTR; ++t) {
        auto *md = add<Model>(*this, t, L::xl(t), L::ROW[0], L::KD);
        models.push_back(md);
        oleds.push_back(add<Oled>(*this, t, juce::Point<float>(L::xr(t), L::ROW[0])));
        for (int s = 0; s < NSLOTK; ++s) {
            const int r = 1 + s / 2;
            const float x = s % 2 == 0 ? L::xl(t) : L::xr(t);
            auto *k = add<Knob>(*this, x, L::ROW[r], L::KD, false, true, seedOf(t, s + 1));
            k->track = t;
            k->slotK = s;
            k->rebind(slotParam(t, proc.machineOf(t), s, hasSample(t)));
            knobs.push_back(k);
        }
    }
    /* the master row: X, Y (the scenes), the X0Y fader, FILL, the returns, EQ, the compressor, SETTINGS, MASTER VOLUME */
    auto dark = [&](int i, float x) { auto *k = add<Knob>(*this, x, L::BY, L::BD, true, false, seedOf(40 + i, 3)); knobs.push_back(k); return k; };
    for (int xy = 0; xy < 2; ++xy) {   /* X and Y: held (one click latches, the next lets go), the track knobs write that state */
        auto *k = dark(xy, L::BX[xy]);
        k->onPress = [this, xy] {
            if (alt) {
                for (auto &t : proc.xoy[xy]) for (float &x : t) x = std::numeric_limits<float>::quiet_NaN();
                message(sel(), xy == 0 ? "X STATE" : "Y STATE", "CLEARED");
                alt = false;
                return;
            }
            xyRec = xyRec == xy ? -1 : xy;
            message(sel(), xy == 0 ? "X STATE" : "Y STATE", xyRec == xy ? "RECORD" : "DONE");
            repaint();
        };
    }
    fader = add<Fader>(*this);
    {   /* FILL: held, the FILL conditions play */
        auto *k = dark(2, L::BX[3]);
        k->onPress = [this] { proc.fillHeld.store(true); fillDownAt = juce::Time::getMillisecondCounterHiRes(); message(sel(), "FILL", "ON"); };
        k->onRelease = [this] {
            proc.fillHeld.store(false);
            if (juce::Time::getMillisecondCounterHiRes() - fillDownAt < 250.0) {   /* a short click: FILL EDIT - steps clicked now play only in a fill */
                fillEdit = !fillEdit;
                message(sel(), "FILL EDIT", fillEdit ? "ON" : "OFF");
            }
        };
    }
    dark(3, L::BX[4])->rebind(gidx(G_DLY_VOL));
    dark(4, L::BX[5])->rebind(gidx(G_REV_VOL));
    dark(5, L::BX[6])->rebind(gidx(G_EQ));
    dark(6, L::BX[7])->rebind(gidx(G_CMP_MIX));
    {   /* SETTINGS: a click opens its menu */
        auto *k = dark(7, L::BX[8]);
        k->onPress = [this] { settingsMenu(); };
    }
    auto *mv = add<Knob>(*this, L::BX[9], L::BY, L::BD, true, true, seedOf(48, 3));   /* MASTER VOLUME: the only black one with a dot */
    mv->rebind(gidx(G_VOLUME));
    knobs.push_back(mv);
    /* the step edit knobs: CHANCE, REPEAT, MICROMOVE (on the held steps), SWING, TEMPO, PAGE */
    for (int i = 0; i < 3; ++i) {
        auto *k = dark(10 + i, L::BX[10 + i]);
        k->value = 0.15f * (float)i + 0.3f;
        k->onStep = [this, i](int n) { stepEdit(i, n); };
    }
    dark(13, L::BX[13])->rebind(gidx(G_SWING));
    dark(14, L::BX[14])->rebind(gidx(G_TEMPO));
    {
        auto tp = std::make_unique<TempoPrint>(proc);
        tp->setBounds((int)(L::BX[14] - 60.0f), (int)(L::BY + 35.0f - 13.0f), 120, 26);
        addAndMakeVisible(*tp);
        tempoPrint = std::move(tp);
    }
    {
        auto *k = dark(15, L::BX_PAGE);
        k->onClick = [this] { single = !single; message(sel(), single ? "1 X 64" : "4 X 16", single ? TR_SHORT[sel()] : juce::String("TRACK ") + juce::String(group * 4 + 1) + "-" + juce::String(group * 4 + 4)); };
        k->getVal = [this] { return (float)page / 3.0f; };
        k->wheelStep = 1.0f / 3.0f;   /* (the wheel: a page a notch) */
        k->onTurn = [this](float v) {
            const int pg = juce::jlimit(0, 3, (int)std::lround(v * 3.0f));
            if (pg != page) { page = pg; message(sel(), "PAGE", juce::String(pg * 16 + 1) + "-" + juce::String(pg * 16 + 16)); }
        };
    }
    /* the grid */
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 16; ++c) grid.push_back(add<GridKey>(*this, r, c));
    /* the right block: the track keys, the meters, the function keys */
    for (int t = 0; t < NTR; ++t) {
        auto *k = add<Key>(*this, juce::Point<float>(L::rightCol(t), L::RIGHT.getY() + 27.0f), 54.0f, 40.0f, seedOf(t, 60));
        k->bar = true;
        k->tip = juce::String("Track ") + juce::String(t + 1) + " " + TR_NAME[t];
        k->lit = [this, t] {   /* white: shown on the grid (the selected one brightest), red: muted */
            if (silent(t)) return 0.95f;
            if (proc.flashUntil[t].load() > juce::Time::getMillisecondCounter()) return 1.0f;
            if (t == sel()) return 1.0f;
            return (!single && t / 4 == group) ? 0.7f : 0.0f;
        };
        k->colour = [this, t] { return silent(t) ? LIGHT_RED : LIGHT_W; };
        k->onDown = [this, t](const juce::MouseEvent &e) { trackKey(t, e.mods); };
        keys.push_back(k);
    }
    meter = add<Meter>(*this);
    static const char *const FN[8] = {"Alt", "Clear", "Song", "Pattern", "Kit", "Mute", "", ""};
    for (int i = 0; i < 8; ++i) {
        auto *k = add<Key>(*this, juce::Point<float>(L::rightCol(i), L::FUNC.getCentreY()), 54.0f, 52.0f, seedOf(i, 80));
        k->legend = FN[i];
        k->icon = i == 6 ? 1 : (i == 7 ? 2 : 0);
        k->tip = i == 6 ? juce::String("Rec") : (i == 7 ? juce::String("Play") : juce::String(FN[i]));
        k->lit = [this, i] {
            switch (i) {
            case 0: return alt ? 1.0f : 0.0f;
            case 2: return proc.songMode.load() || proc.chain.size() > 1 ? 1.0f : 0.0f;
            case 3: return patMode ? 1.0f : 0.0f;
            case 5: return muteMode ? 1.0f : 0.0f;
            case 6: return proc.liveRec.load() ? 1.0f : 0.0f;
            case 7: return proc.playing() ? 1.0f : 0.0f;
            default: return 0.0f;
            }
        };
        k->onDown = [this, i](const juce::MouseEvent &e) { funcKey(i, e.mods); };
        keys.push_back(k);
    }
}

/* ---------------------------------------------------------------------------------------- what the keys do */
void Panel::select(int t)
{
    t = juce::jlimit(0, NTR - 1, t);
    proc.selTrack.store(t);
    group = t / 4;
}

void Panel::message(int track, const juce::String &a, const juce::String &b)
{
    if (track < 0 || track >= (int)oleds.size()) return;
    auto *o = oleds[(size_t)track];
    o->a = a;
    o->b = b;
    o->until = juce::Time::getMillisecondCounter() + 1400;
    o->repaint();
}

void Panel::randomXY(int t)
{   /* X or Y held + MODEL: a random state for the track's ten knobs */
    juce::Random r;
    for (int k = 0; k < NSLOTK; ++k) {
        const int p = slotParam(t, proc.machineOf(t), k, hasSample(t));
        const int tp = params()[(size_t)p].tp;
        if (tp < NLOCKABLE) proc.xoy[xyRec][t][tp] = (k == K_VOL) ? 0.5f + 0.5f * r.nextFloat() : r.nextFloat();
    }
    message(t, xyRec == 0 ? "X STATE" : "Y STATE", "RANDOM");
}

void Panel::clearMessages()
{
    for (auto *o : oleds) { o->until = 0; o->repaint(); }
}

void Panel::gridClick(int row, int col, const juce::ModifierKeys &m, bool hold)
{
    const int t = single ? sel() : group * 4 + row, s = single ? row * 16 + col : page * 16 + col;
    if (patMode) {   /* PATTERN: the 64 keys are the patterns 1-64 (ALT: 65-128) */
        const int pi = (alt ? 64 : 0) + row * 16 + col;
        proc.selectPattern(pi);
        patMode = false;
        message(sel(), "PATTERN", juce::String(pi + 1));
        return;
    }
    select(t);
    if (hold) {   /* a held step: the knobs lock it, CHANCE / REPEAT / MICROMOVE edit it; again: let go */
        auto it = std::find(held.begin(), held.end(), std::make_pair(t, s));
        if (it != held.end()) held.erase(it);
        else {
            if (!m.isShiftDown() && !m.isCommandDown()) held.clear();
            held.push_back({t, s});
            message(t, "STEP " + juce::String(s + 1), "HELD");
        }
        return;
    }
    if (!held.empty()) { held.clear(); return; }
    if (fillEdit) {   /* FILL EDIT: a step plays only in a fill; again: only outside one; again: always */
        juce::String b;
        proc.editCurrent([&](Pattern &p) {
            Step &st = p.t[t].s[s];
            if (st.type != TRIG_NOTE) { st.type = TRIG_NOTE; st.cond = C_FILL; }
            else if (st.cond == C_FILL) st.cond = C_NFILL;
            else if (st.cond == C_NFILL) st.cond = C_NONE;
            else st.cond = C_FILL;
            st.condA = 0;
            b = st.cond == C_FILL ? "FILL" : st.cond == C_NFILL ? "!FILL" : "ALWAYS";
            if (!single && p.t[t].length < s + 1 && s >= 16) p.t[t].length = (uint8_t)juce::jmin(NSTEP, ((s / 16) + 1) * 16);
        });
        message(t, "STEP " + juce::String(s + 1), b);
        return;
    }
    if (m.isShiftDown() || alt) {   /* ALT (or Shift) + a step: a trigless lock */
        proc.editCurrent([&](Pattern &p) { Step &st = p.t[t].s[s]; st.type = st.type == TRIG_LOCK ? TRIG_NONE : TRIG_LOCK; });
        return;
    }
    proc.editCurrent([&](Pattern &p) {
        Step &st = p.t[t].s[s];
        if (st.type == TRIG_NOTE) st.type = TRIG_NONE;   /* off: its locks and condition wait for it (CLEAR wipes them) */
        else st.type = TRIG_NOTE;
        if (!single && p.t[t].length < s + 1 && s >= 16) p.t[t].length = (uint8_t)juce::jmin(NSTEP, ((s / 16) + 1) * 16);   /* a step past the end: the track grows to its page */
    });
}

void Panel::trackKey(int t, const juce::ModifierKeys &m)
{
    if (muteMode) {   /* (the grid follows: tracks 1-4 or 5-8, no unmuting to switch) */
        if (alt || m.isShiftDown()) proc.solos.store(proc.solos.load() ^ (1u << t));
        else proc.mutes.store(proc.mutes.load() ^ (1u << t));
        group = t / 4;
        return;
    }
    if (m.isPopupMenu()) { select(t); trackMenu(t); return; }
    select(t);
    if (padaudition::on()) proc.hit(t, 0.85f);
}

void Panel::funcKey(int k, const juce::ModifierKeys &m)
{
    const int t = sel();
    switch (k) {
    case 0: alt = !alt; return;
    case 1: {   /* CLEAR: X / Y held: that state; the held steps; else the selected track's steps (ALT: the pattern) */
        if (xyRec >= 0) {
            for (auto &tr : proc.xoy[xyRec]) for (float &x : tr) x = std::numeric_limits<float>::quiet_NaN();
            message(t, xyRec == 0 ? "X STATE" : "Y STATE", "CLEARED");
            xyRec = -1;
            repaint();
        } else if (!held.empty()) {
            proc.editCurrent([&](Pattern &p) { for (auto &[ht, hs] : held) p.t[ht].s[hs].clear(); }, "CLEAR");
            message(t, "CLEARED", juce::String((int)held.size()) + " STEPS");
            held.clear();
        } else if (alt) { proc.editCurrent([&](Pattern &p) { p.clear(); }, "CLEAR"); message(t, "CLEARED", "PATTERN"); alt = false; }
        else { proc.editCurrent([&](Pattern &p) { for (auto &st : p.t[t].s) st.clear(); }, "CLEAR"); message(t, "CLEARED", TR_SHORT[t]); }
        return;
    }
    case 2: songMenu(); return;
    case 3: patMode = !patMode; if (patMode) message(t, "PATTERN", "PICK ONE"); return;
    case 4: kitMenu(); return;
    case 5: muteMode = !muteMode; return;
    case 6: proc.liveRec.store(!proc.liveRec.load()); if (proc.liveRec.load() && !proc.playing()) proc.setInternalPlay(true); return;
    case 7: {
        const auto now = juce::Time::getMillisecondCounter();
        if (proc.playing()) {
            const bool again = now - lastStop < 450;   /* (the DAW runs: a stop can't stop it, but twice still kills the tails) */
            proc.setInternalPlay(false);
            proc.liveRec.store(false);
            if (again) { proc.panic(); message(t, "ALL", "OFF"); }
            lastStop = again ? 0 : now;
        } else if (now - lastStop < 450) { proc.panic(); message(t, "ALL", "OFF"); lastStop = 0; }   /* stopped twice quickly: every tail silent at once */
        else proc.setInternalPlay(true);
        return;
    }
    default: break;
    }
    juce::ignoreUnused(m);
}

void Panel::stepEdit(int what, int n)
{
    if (held.empty()) { message(sel(), "HOLD A STEP", "R-CLICK"); return; }
    juce::String a, b;
    proc.editCurrent([&](Pattern &p) {
        for (auto &[t, s] : held) {
            Step &st = p.t[t].s[s];
            if (st.type == TRIG_NONE) st.type = TRIG_NOTE;
            if (what == 0) {   /* CHANCE: 1 % up to 100 %, then FILL and !FILL (the conditions FILL plays) */
                int i = st.cond == C_PCT ? st.condA : st.cond == C_FILL ? 22 : st.cond == C_NFILL ? 23 : 21;
                i = juce::jlimit(0, 23, i + n);
                if (i == 22) { st.cond = C_FILL; st.condA = 0; b = "FILL"; }
                else if (i == 23) { st.cond = C_NFILL; st.condA = 0; b = "!FILL"; }
                else if (i >= 21) { st.cond = C_NONE; st.condA = 0; b = "100%"; }
                else { st.cond = C_PCT; st.condA = (uint8_t)i; b = juce::String(PCT_VALUES[i]) + "%"; }
                a = "CHANCE";
            } else if (what == 1) {   /* REPEAT: off, then faster and faster retrigs */
                if (!st.retrig && n > 0) { st.retrig = 1; st.rtrRate = 3; }
                else if (st.retrig) { const int r = st.rtrRate + n; if (r < 0) st.retrig = 0; else st.rtrRate = (uint8_t)juce::jmin(16, r); }
                a = "REPEAT";
                b = st.retrig ? "1/" + juce::String(RTR_RATES[st.rtrRate]) : juce::String("OFF");
            } else {   /* MICROMOVE: a 24th of a step at a time, early or late */
                st.micro = (int8_t)juce::jlimit(-23, 23, st.micro + n);
                a = "MICRO";
                b = (st.micro > 0 ? "+" : "") + juce::String(st.micro);
            }
        }
    }, "STEP");
    message(held.front().first, a, b);
}

void Panel::trackMenu(int t)
{
    juce::PopupMenu m, mach;
    const auto &ml = machinesFor(t);
    for (size_t i = 0; i < ml.size(); ++i) mach.addItem(100 + (int)i, MACH_NAME[ml[i]], true, ml[i] == proc.machineOf(t));
    m.addSectionHeader(juce::String(t + 1) + " " + TR_NAME[t]);
    m.addSubMenu("Model", mach);
    m.addItem(1, "Load sample...");
    m.addItem(2, "Remove sample", proc.value(pidx(t, TP_S_SMP)) > 0.0f);
    m.addSeparator();
    m.addItem(3, "Clear the track's steps");
    m.addItem(5, "Copy the track (steps and sound)");
    m.addItem(6, "Paste the steps and the sound here", clipMachine >= 0);
    m.addItem(7, "Paste only the sound here", clipMachine >= 0);
    {
        const int len = (int)proc.current().t[t].length;
        juce::PopupMenu ln;
        for (int n = 1; n <= NSTEP; ++n) ln.addItem(5000 + n, juce::String(n) + (n == 1 ? " step" : " steps"), true, n == len);
        m.addSubMenu("Track length: " + juce::String(len), ln);
    }
    m.addSeparator();
    genmenu::add(m, proc, t);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(oleds[(size_t)t]), [this, t, ml, here = juce::Component::SafePointer<juce::Component>(this)](int r) {
        if (r == 0 || here == nullptr) return;   /* (nothing chosen, or the window was closed under the open menu: this is gone) */
        juce::String ga, gb;
        if (genmenu::handle(proc, t, r, ga, gb)) { message(t, ga, gb); return; }
        if (r >= 100 && r < 1000) { proc.setMachine(t, ml[(size_t)(r - 100)]); message(t, "MODEL", MACH_NAME[ml[(size_t)(r - 100)]]); }
        else if (r > 5000 && r <= 5000 + NSTEP) { proc.editCurrent([&](Pattern &p) { p.t[t].length = (uint8_t)(r - 5000); }, "LENGTH"); message(t, "LENGTH", juce::String(r - 5000)); }
        else if (r == 1) loadSampleFor(t);
        else if (r == 2) proc.setValue(pidx(t, TP_S_SMP), 0.0f);
        else if (r == 3) proc.editCurrent([&](Pattern &p) { for (auto &st : p.t[t].s) st.clear(); }, "CLEAR");
        else if (r == 5) {
            clipSeq = proc.current().t[t];
            clipMachine = proc.machineOf(t);
            clipSound.assign(NTP, 0.0f);
            for (int q = 0; q < NTP; ++q) clipSound[(size_t)q] = proc.value(pidx(t, q));
            message(t, "COPIED", TR_SHORT[t]);
        } else if ((r == 6 || r == 7) && clipMachine >= 0) {
            /* the machine first (it may not be one this track has: then the track keeps its own) */
            const auto &ml = machinesFor(t);
            if (std::find(ml.begin(), ml.end(), clipMachine) != ml.end()) proc.setMachine(t, clipMachine);
            for (int q = 0; q < NTP; ++q) if (q != TP_MACH) proc.setValue(pidx(t, q), clipSound[(size_t)q]);
            if (r == 6) { const TrackSeq ts = clipSeq; proc.editCurrent([&](Pattern &p) { p.t[t] = ts; }, "PASTE"); }
            message(t, "PASTED", r == 6 ? "ALL" : "SOUND");
        }
    });
}

void Panel::kitMenu()
{
    juce::PopupMenu m;
    const int n = proc.getNumPrograms();
    for (int i = 0; i < n; ++i) m.addItem(1 + i, proc.getProgramName(i), true, i == proc.getCurrentProgram());
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(keys[(size_t)NTR + 4]), [this](int r) {
        if (r > 0) { proc.setCurrentProgram(r - 1); message(sel(), "KIT", proc.getProgramName(r - 1).substring(0, 6)); }
    });
}

void Panel::songMenu()
{
    juce::PopupMenu m;
    if (proc.songRows.load() > 0 || proc.songMode.load()) m.addItem(1, "Song mode", true, proc.songMode.load());   /* (a project that has a song) */
    m.addItem(2, "Chain: the patterns 1-4", true, proc.chain == std::vector<int>{0, 1, 2, 3});
    m.addItem(3, "No chain", true, proc.chain.size() < 2);
    m.addItem(-1, "Any other chain: Shift + click the patterns in SEQ", false);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(keys[(size_t)NTR + 2]), [this](int r) {
        if (r == 1) proc.songMode.store(!proc.songMode.load());
        if (r == 2) proc.setChain({0, 1, 2, 3});
        if (r == 3) proc.setChain({});
    });
}

void Panel::settingsMenu()
{
    juce::PopupMenu m;
    auto toggle = [&](int id, const juce::String &name, int g) { m.addItem(id, name, true, proc.value(gidx(g)) > 0.5f); };
    toggle(1, "Voices: SPLIT (the hats don't choke)", G_VOICES);
    toggle(2, "Live recording: quantised", G_QUANT);
    toggle(3, "Metronome", G_CLICK);
    m.addItem(4, "Separate outputs", true, proc.separateOuts() != nullptr && proc.separateOuts()->getValue() > 0.5f);
    m.addItem(5, "MIDI: channel 1-8 plays track 1-8", true, proc.multiMap.load());
    m.addItem(7, "FREE RUN: tracks keep counting across DAW loops and restarts", true, proc.freeRun.load());
    {   /* the analog character: the circuits' age and the summing stage together */
        juce::PopupMenu an;
        static const char *const AN[5] = {"OFF: clean", "LIGHT", "WARM (default)", "HOT", "WRECKED"};
        static const float AGE[5] = {0.0f, 0.2f, 0.35f, 0.6f, 0.9f}, SUM[5] = {0.0f, 0.3f, 0.55f, 0.8f, 1.0f};
        const float a = proc.value(gidx(G_AGE)), sm = proc.value(gidx(G_ANALOG));
        for (int i = 0; i < 5; ++i) an.addItem(20 + i, AN[i], true, std::fabs(a - AGE[i]) < 0.01f && std::fabs(sm - SUM[i]) < 0.01f);
        m.addSubMenu("Analog character", an);
    }
    m.addSeparator();
    m.addItem(6, "Clear both X0Y states");
    m.showMenuAsync(juce::PopupMenu::Options(), [this, here = juce::Component::SafePointer<juce::Component>(this)](int r) {
        if (r == 0 || here == nullptr) return;   /* (nothing chosen, or the window was closed under the open menu: this is gone) */
        auto flip = [&](int g) { proc.setValue(gidx(g), proc.value(gidx(g)) > 0.5f ? 0.0f : 1.0f); };
        if (r == 1) flip(G_VOICES);
        if (r == 2) flip(G_QUANT);
        if (r == 3) flip(G_CLICK);
        if (r == 4 && proc.separateOuts() != nullptr) proc.separateOuts()->setValueNotifyingHost(proc.separateOuts()->getValue() > 0.5f ? 0.0f : 1.0f);
        if (r == 5) proc.multiMap.store(!proc.multiMap.load());
        if (r == 7) { proc.freeRun.store(!proc.freeRun.load()); message(sel(), "FREE RUN", proc.freeRun.load() ? "ON" : "OFF"); }
        if (r >= 20 && r < 25) {
            static const char *const AN[5] = {"OFF", "LIGHT", "WARM", "HOT", "WRECKED"};
            static const float AGE[5] = {0.0f, 0.2f, 0.35f, 0.6f, 0.9f}, SUM[5] = {0.0f, 0.3f, 0.55f, 0.8f, 1.0f};
            proc.setValue(gidx(G_AGE), AGE[r - 20]);
            proc.setValue(gidx(G_ANALOG), SUM[r - 20]);
            message(sel(), "ANALOG", AN[r - 20]);
        }
        if (r == 6) for (auto &st : proc.xoy) for (auto &tr : st) for (float &x : tr) x = std::numeric_limits<float>::quiet_NaN();
    });
}

void Panel::loadSampleFor(int t)
{
    chooser = std::make_unique<juce::FileChooser>("Load a sample", juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, t](const juce::FileChooser &fc) {
        const auto f = fc.getResult();
        if (f != juce::File()) loadSampleFile(t, f);
    });
}

void Panel::loadSampleFile(int t, const juce::File &f)
{
    const int slotI = proc.loadSample(f);
    if (slotI < 0) { message(t, f.existsAsFile() ? "CAN'T READ" : "NOT FOUND", f.getFileExtension().toUpperCase().substring(1)); return; }
    proc.setValue(pidx(t, TP_S_SMP), choiceValue(slotI, NSLOT));
    /* the sample track plays the sample alone; on the others it lies under the machine */
    if (t == T_SP) { proc.setMachine(t, M_DISABLE); proc.setValue(pidx(t, TP_S_LEV), 1.0f); }
    else if (proc.value(pidx(t, TP_S_LEV)) < 0.05f) proc.setValue(pidx(t, TP_S_LEV), 0.7f);
    message(t, "SAMPLE", proc.slotName(slotI).substring(0, 6));
}

bool Panel::isInterestedInFileDrag(const juce::StringArray &files)
{
    for (auto &f : files) if (juce::File(f).hasFileExtension("wav;aif;aiff;flac;mp3;ogg")) return true;
    return false;
}
juce::Rectangle<int> Panel::padBounds(int t) const
{
    t = juce::jlimit(0, NTR - 1, t);
    return juce::Rectangle<float>(L::xl(t) - 40.0f, 110.0f, L::COL - 10.0f, 530.0f).getSmallestIntegerContainer();
}
void Panel::filesDropped(const juce::StringArray &files, int x, int y)
{
    /* dropped anywhere on the machine: the column under it, else the track that is selected (it used to do nothing
       outside the columns - that looked like loading did not work) */
    int t = -1;
    for (int i = 0; i < NTR && t < 0; ++i)
        if (padBounds(i).contains(x, y)) t = i;
    if (t < 0) t = sel();
    juce::File f;
    for (auto &s : files) if (juce::File(s).hasFileExtension("wav;aif;aiff;flac;mp3;ogg")) { f = juce::File(s); break; }
    if (f == juce::File()) { message(t, "NOT A", "SOUND"); return; }
    loadSampleFile(t, f);
    select(t);
}

bool Panel::keyPressed(const juce::KeyPress &k)
{
    if (k == juce::KeyPress::spaceKey) { funcKey(7, {}); return true; }
    if (k.getModifiers().isCommandDown() && k.getKeyCode() == 'Z') { proc.undo(); return true; }
    const int c = juce::CharacterFunctions::toLowerCase(k.getTextCharacter());
    const char *row = "12345678";
    for (int t = 0; t < NTR; ++t) if (c == row[t]) { select(t); proc.hit(t, 0.85f); return true; }
    if (k == juce::KeyPress::escapeKey) { held.clear(); patMode = false; return true; }
    return false;
}

/* ---------------------------------------------------------------------------------------- the clock */
void Panel::poll()
{
    if (tempoPrint) static_cast<TempoPrint *>(tempoPrint.get())->poll();
    const auto now = juce::Time::getMillisecondCounter();
    cur = proc.current();
    /* the knobs follow their track's machine (A, B, C, PITCH and DECAY are its own knobs) */
    for (auto *k : knobs)
        if (k->track >= 0) k->rebind(slotParam(k->track, proc.machineOf(k->track), k->slotK, hasSample(k->track)));
    for (auto *k : knobs)   /* a lock or an X / Y value shown long enough: back to the knob's own */
        if (k->astray && held.empty() && xyRec < 0 && k->param != nullptr && !k->isMouseButtonDown()) { k->astray = false; k->value = k->param->getValue(); k->repaint(); }
    /* MIDI CC 16-23 turn the selected track's first eight knobs */
    for (int i = 0; i < 8; ++i) proc.encParam[(size_t)i].store(slotParam(sel(), proc.machineOf(sel()), i, hasSample(sel())));
    /* the OLEDs */
    for (int t = 0; t < NTR; ++t) {
        auto *o = oleds[(size_t)t];
        const bool fl = proc.flashUntil[t].load() > now, se = t == sel();
        const bool msg = o->until > now;
        if (fl != o->flash || se != o->selected || msg || o->until + 100 > now) { o->flash = fl; o->selected = se; o->repaint(); }
    }
    /* the grid */
    for (auto *gk : grid) {
        const int t = single ? sel() : group * 4 + gk->row, s = single ? gk->row * 16 + gk->col : page * 16 + gk->col;
        int st = 0;
        bool play = false, hl = false, dm = false;
        if (patMode) {
            const int pi = (alt ? 64 : 0) + gk->row * 16 + gk->col;
            st = proc.patternEmpty(pi) ? 0 : 1;
            play = proc.curPat.load() == pi;
        } else {
            const auto &ts = cur.t[t];
            const auto &step = ts.s[s];
            bool locks = false;
            for (const auto &l : step.lock) locks = locks || l.p != 255;
            st = step.type == TRIG_NOTE ? ((locks || step.cond != C_NONE || step.retrig) ? 2 : 1) : (step.type == TRIG_LOCK ? 3 : 0);
            if (fillEdit && step.type == TRIG_NOTE && (step.cond == C_FILL || step.cond == C_NFILL)) st = step.cond == C_FILL ? 4 : 5;   /* FILL EDIT: the fill steps in gold */
            dm = s >= ts.length || (st != 0 && step.mute) || silent(t);
            play = proc.showsPlay() && proc.stepNow[t].load() == s;
            hl = std::find(held.begin(), held.end(), std::make_pair(t, s)) != held.end();
        }
        if (gk->state != st || gk->play != play || gk->held != hl || gk->dim != dm) {
            gk->state = st; gk->play = play; gk->held = hl; gk->dim = dm;
            gk->repaint();
        }
    }
    for (auto *k : keys) k->update();
    /* the meters: each track's output, falling back slowly */
    float before = 0.0f;
    for (float l : meter->lv) before += l;
    for (int t = 0; t < NTR; ++t) {
        const float l = proc.level[TR_VOICE[t]].load();
        const float dbn = l > 1.0e-4f ? juce::jlimit(0.0f, 1.0f, 1.0f + std::log10(l) / 2.4f) : 0.0f;   /* -48 dB .. 0 dB */
        const bool hat = t == T_CH || t == T_OH;
        const float mine = hat && proc.flashUntil[t].load() <= now && proc.flashUntil[t == T_CH ? T_OH : T_CH].load() > now ? 0.0f : dbn;
        meter->lv[t] = juce::jmax(mine, meter->lv[t] - 0.035f);
    }
    /* (only what changed is drawn again: nothing playing, nothing drawn - no GUI load when idle) */
    float after = 0.0f;
    for (float l : meter->lv) after += l;
    const int pageKey = page * 2 + (single ? 1 : 0) + (cur.t[sel()].length > 16 ? 8 : 0);
    if (after > 0.0f || before > 0.0f || pageKey != meter->shownPage) { meter->shownPage = pageKey; meter->repaint(); }
    if (std::fabs(proc.xoyPos() - fader->shown) > 1e-4f) { fader->shown = proc.xoyPos(); fader->repaint(); }
}

/* ---------------------------------------------------------------------------------------- the picture */
juce::Image Panel::makeBackground(float sc)
{
    auto img = poly::face((float)W, (float)H, sc, 0x51u);
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(sc));
    /* the print */
    for (int t = 0; t < NTR; ++t) {
        print(g, "Model", L::xl(t), L::ROW[0] + 35.0f, 13.0f);
        for (int s = 0; s < NSLOTK; ++s) {
            const int r = 1 + s / 2;
            print(g, SLOT_LABEL[s], s % 2 == 0 ? L::xl(t) : L::xr(t), L::ROW[r] + 35.0f, 13.0f);
        }
    }
    static const char *const BL[15] = {"X", "Y", "", "Fill", "FX1", "FX2", "Equalizer", "Compressor", "Settings", "Master Volume",
                                       "Chance", "Repeat", "Micromove", "Swing", ""};   /* (Tempo: printed live, with its BPM) */
    for (int i = 0; i < 15; ++i) if (i != 2) print(g, BL[i], L::BX[i], L::BY + 35.0f, 13.0f, PRINT, 120.0f);
    print(g, "Page", L::BX_PAGE, L::BY + 35.0f, 13.0f);
    /* the fader's scale as on the photo: X, four ticks, the long middle one, four ticks, Y - under the slot */
    {
        const float x0 = L::FADER.getX() + 6.0f, w = L::FADER.getWidth() - 12.0f;
        const float y = L::BY + 35.0f;
        print(g, "X", x0 + w * 0.077f, y, 12.0f);
        print(g, "Y", x0 + w * 0.923f, y, 12.0f);
        g.setColour(PRINT.withAlpha(0.8f));
        for (int i = -4; i <= 4; ++i) {
            const float x = x0 + w * (0.5f + 0.0845f * (float)i);
            const bool mid = i == 0;
            const float hh = mid ? 15.0f : 9.0f;
            g.fillRect(x - (mid ? 0.85f : 0.6f), y - 4.5f - (mid ? 4.0f : 0.0f), mid ? 1.7f : 1.2f, hh);
        }
    }
    /* the wells: the grid and the right block sit in black frames, a hair below the face */
    auto well = [&](juce::Rectangle<float> r) {
        g.setColour(juce::Colours::black.withAlpha(0.5f));
        g.fillRoundedRectangle(r.expanded(2.0f).translated(0.0f, 1.5f), 11.0f);
        g.setColour(juce::Colour(0xff08090a));
        g.fillRoundedRectangle(r, 10.0f);
        /* the recess: its upper and left walls in shadow, the lower and right ones catching the lamp */
        {
            juce::Graphics::ScopedSaveState ss2(g);
            juce::Path clip;
            clip.addRoundedRectangle(r, 10.0f);
            g.reduceClipRegion(clip);
            for (int i = 0; i < 6; ++i) {
                const float e = (float)i * 1.4f;
                g.setColour(juce::Colours::black.withAlpha(0.10f));
                g.drawRoundedRectangle(r.reduced(e).translated(e * 0.5f, e * 0.7f), 10.0f, 1.6f);
            }
            juce::ColourGradient wl(juce::Colours::transparentWhite, r.getCentreX(), r.getBottom() - 6.0f, juce::Colours::white.withAlpha(0.07f), r.getCentreX(), r.getBottom(), false);
            g.setGradientFill(wl);
            g.fillRect(r.withTop(r.getBottom() - 6.0f));
        }
        g.setColour(juce::Colours::white.withAlpha(0.09f));
        g.drawRoundedRectangle(r.expanded(0.8f), 10.8f, 1.0f);   /* the face's machined edge catching the lamp */
        g.setColour(juce::Colours::black.withAlpha(0.25f));
        g.drawRoundedRectangle(r.expanded(2.0f), 12.0f, 1.2f);
    };
    well(L::GRID);
    well(L::RIGHT);
    well(L::FUNC);
    /* the little pins between the keys (the frame's spacers), as on the original */
    g.setColour(juce::Colour(0xff222427));
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 15; ++c) {
            const auto k = L::gridKey(r, c);
            for (int i = -1; i <= 1; ++i) g.fillEllipse(k.x + L::GK * 0.5f + 1.7f, k.y + (float)i * 9.0f - 0.9f, 1.8f, 1.8f);
        }
    for (int i = 0; i < 7; ++i)
        for (float yy : {L::RIGHT.getY() + 27.0f, L::FUNC.getCentreY()})
            for (int j = -1; j <= 1; j += 2) g.fillEllipse(L::rightCol(i) + 29.0f, yy + (float)j * 6.0f - 0.9f, 1.8f, 1.8f);
    /* the meter field: a dark diffuser behind the bars, split from the track keys by a fine line */
    g.setColour(juce::Colour(0xff0d0e10));
    g.fillRoundedRectangle(L::RIGHT.reduced(5.0f).withTrimmedTop(50.0f), 6.0f);
    /* the name, printed on the case like a maker's: big, spaced, white; a fine gold rule and the kind of machine beside it */
    {
        const juce::String name = juce::String::fromUTF8("ENDEGEL\xc3\x84NDE");
        const auto f = printFont(62.0f, true).withExtraKerningFactor(0.11f);
        juce::GlyphArrangement ga;
        ga.addLineOfText(f, name, 46.0f, 70.0f);   /* (the baseline) */
        juce::Path p;
        ga.createPath(p);
        g.setColour(juce::Colour(0xffe1e4e7).withAlpha(0.93f));
        g.fillPath(p);
        const float right = ga.getBoundingBox(0, -1, false).getRight();
        /* worn: the print rubbed thin here and there, pin holes (the case shows through) */
        {
            juce::Graphics::ScopedSaveState ss(g);
            g.reduceClipRegion(p);
            juce::Random rnd(51);
            const auto b = p.getBounds();
            for (int i = 0; i < 260; ++i) {
                const float x = b.getX() + rnd.nextFloat() * b.getWidth(), y = b.getY() + rnd.nextFloat() * b.getHeight();
                const float sz = 0.5f + rnd.nextFloat() * (i < 30 ? 2.4f : 1.1f);
                g.setColour(juce::Colour(0xff3a3d42).withAlpha(0.55f + 0.4f * rnd.nextFloat()));
                g.fillEllipse(x, y, sz, sz * (0.6f + 0.6f * rnd.nextFloat()));
            }
        }
        const float rx = right + 30.0f;
        g.setColour(LIGHT_GOLD.withAlpha(0.9f));
        g.fillRect(rx, 51.0f, 2.0f, 19.0f);
        g.setFont(printFont(15.0f, true).withExtraKerningFactor(0.2f));
        g.setColour(PRINT_DIM);
        g.drawText("8-TRACK HYBRID DRUM MACHINE", juce::Rectangle<float>(rx + 14.0f, 49.0f, 420.0f, 22.0f), juce::Justification::centredLeft, false);
    }
    /* the maker's tag, bottom right */
    {
        auto tag = swtd::soft(juce::ImageCache::getFromMemory(BinaryData::swtdr34mztag_png, BinaryData::swtdr34mztag_pngSize));
        if (tag.isValid()) {
            const float th = 14.0f, tw = th * (float)tag.getWidth() / (float)tag.getHeight();
            g.setOpacity(0.75f);
            g.drawImage(tag, juce::Rectangle<float>(L::FUNC.getRight() - tw, L::FUNC.getBottom() + 7.0f, tw, th), juce::RectanglePlacement::centred);
            g.setOpacity(1.0f);
        }
    }
    /* dust between the parts and a few fine scratches (never over the controls: they are drawn over this) */
    dfui::drawDust(g, juce::Rectangle<float>(0, 0, (float)W, (float)H), 110, 0x77u, sc);
    dfui::drawScratches(g, juce::Rectangle<float>(30.0f, 650.0f, 1000.0f, 100.0f), 3, 0x88u, false);
    return img;
}

void Panel::paint(juce::Graphics &g)
{
    const float density = physScale(g);
    if (sharp.moving || (lastDensity > 0.0f && std::fabs(density - lastDensity) > 0.001f)) dfui::markMotion();
    lastDensity = density;
    const float full = dfui::bucket(juce::jlimit(0.5f, 3.0f, sharp.full(density)));
    if (bg.isNull() || (!dfui::inMotion() && std::fabs(full - bgScale) > 0.01f)) {
        bgScale = full;
        bg = makeBackground(full);
    }
    blit(g, bg, getLocalBounds().toFloat());
    /* X or Y held: a thin white light around it (the button lit) */
    if (xyRec >= 0) {
        const auto c = juce::Point<float>(L::BX[xyRec], L::BY);
        for (int i = 3; i >= 1; --i) {
            g.setColour(LIGHT_W.withAlpha(0.10f * (float)(4 - i)));
            g.drawEllipse(juce::Rectangle<float>(L::BD + 4.0f + 2.5f * (float)i, L::BD + 4.0f + 2.5f * (float)i).withCentre(c), 1.6f);
        }
    }
}

std::vector<szoom::Section> Panel::zoomSections() const
{
    std::vector<szoom::Section> v;
    /* each track column (its tab: the MODEL print), the master row, the grid with the right block */
    for (int t = 0; t < NTR; ++t)
        v.push_back({juce::Rectangle<float>(L::xl(t) - 36.0f, 110.0f, L::COL - 8.0f, 540.0f), juce::Rectangle<float>(40.0f, 16.0f).withCentre({L::xl(t), L::ROW[0] + 33.0f})});
    v.push_back({juce::Rectangle<float>(20.0f, 670.0f, 1030.0f, 80.0f), juce::Rectangle<float>(110.0f, 16.0f).withCentre({L::BX[9], L::BY + 35.0f})});
    v.push_back({juce::Rectangle<float>(1060.0f, 670.0f, 530.0f, 80.0f), juce::Rectangle<float>(50.0f, 16.0f).withCentre({L::BX[14], L::BY + 35.0f})});
    v.push_back({juce::Rectangle<float>(16.0f, 760.0f, 1570.0f, 285.0f), juce::Rectangle<float>(40.0f, 16.0f).withCentre({L::BX_PAGE, L::BY + 35.0f})});
    return v;
}

uint8_t Panel::lockPagesOf(const hz::TrackSeq &ts)
{   /* bit 1 the machine, 2 the sample, 3 the filter, 4 the amp, 5 the LFOs */
    uint8_t m = 0;
    for (const auto &st : ts.s)
        for (const auto &l : st.lock) {
            if (l.p == 255) continue;
            const int p = l.p;
            if (p < TP_S_TUN) m |= 1u << 1;
            else if (p < TP_F_ATK || (p >= TP_X_SMP && p <= TP_X_SRR) || p == TP_X_SLC || p == TP_X_SLI) m |= 1u << 2;
            else if (p < TP_A_ATK || (p >= TP_X_BWH && p <= TP_X_BWP)) m |= 1u << 3;
            else if (p < TP_X_SMP) m |= 1u << 4;
            else if (p >= TP_L_SPD && p < TP_MACH) m |= 1u << 5;
        }
    return m;
}

juce::AudioProcessorParameter *Panel::tipParam(juce::Component &c, juce::String &lbl)
{
    if (auto *k = dynamic_cast<Knob *>(&c)) {
        if (k->param != nullptr) return k->param;
        const float x = k->getBounds().toFloat().getCentreX();
        static const char *const NM[15] = {"X", "Y", "", "Fill", "", "", "", "", "Settings", "", "", "", "", "", ""};
        for (int i = 0; i < 15; ++i) if (std::fabs(x - L::BX[i]) < 1.0f && NM[i][0] != 0) lbl = NM[i];
        if (std::fabs(x - L::BX[10]) < 1.0f) lbl = "Chance";
        if (std::fabs(x - L::BX[11]) < 1.0f) lbl = "Repeat";
        if (std::fabs(x - L::BX[12]) < 1.0f) lbl = "Micromove";
        if (std::fabs(x - L::BX_PAGE) < 1.0f) lbl = "Page";
        return nullptr;
    }
    if (auto *m = dynamic_cast<Model *>(&c)) { lbl = "Model"; return m->panel.proc.param(pidx(m->track, TP_MACH)); }
    if (dynamic_cast<Oled *>(&c) != nullptr) { lbl = "Display"; return nullptr; }
    if (dynamic_cast<Fader *>(&c) != nullptr) { lbl = "X0Y"; return nullptr; }
    if (dynamic_cast<GridKey *>(&c) != nullptr) { lbl = "Step"; return nullptr; }
    if (auto *b = dynamic_cast<Key *>(&c)) lbl = b->tip;
    return nullptr;
}

std::vector<juce::Rectangle<float>> Panel::controlBounds() const
{
    std::vector<juce::Rectangle<float>> v;
    for (auto &p : parts) v.push_back(p->getBounds().toFloat());
    return v;
}

std::vector<juce::String> Panel::overlaps() const
{
    /* the real outlines (knobs by their diameter, keys by their size, not their boxes with the shadow) must not touch */
    std::vector<std::pair<juce::String, juce::Rectangle<float>>> r;
    for (auto *k : knobs) r.push_back({"knob", juce::Rectangle<float>(k->d, k->d).withCentre(k->getBounds().toFloat().getCentre())});
    for (auto *m : models) r.push_back({"model", juce::Rectangle<float>(m->d, m->d).withCentre(m->getBounds().toFloat().getCentre())});
    for (auto *o : oleds) r.push_back({"oled", o->getBounds().toFloat().reduced(3.0f)});
    for (auto *gk : grid) r.push_back({"step", gk->body().translated((float)gk->getX(), (float)gk->getY())});
    for (auto *k : keys) r.push_back({k->tip, k->body().translated((float)k->getX(), (float)k->getY())});
    r.push_back({"fader", fader->getBounds().toFloat().reduced(4.0f + 16.0f, 8.0f + 16.0f)});
    std::vector<juce::String> out;
    for (size_t i = 0; i < r.size(); ++i)
        for (size_t j = i + 1; j < r.size(); ++j)
            if (r[i].second.intersects(r[j].second)) out.push_back(r[i].first + " x " + r[j].first);
    /* the click targets: a point 2 units inside each key's edge reaches that key and no neighbour */
    auto check = [&](juce::Component *c, const juce::String &name, juce::Rectangle<float> b) {
        const auto ctr = b.getCentre();
        for (auto d : {juce::Point<float>(b.getWidth() * 0.5f - 2.0f, 0.0f), juce::Point<float>(-b.getWidth() * 0.5f + 2.0f, 0.0f),
                       juce::Point<float>(0.0f, b.getHeight() * 0.5f - 2.0f), juce::Point<float>(0.0f, -b.getHeight() * 0.5f + 2.0f)}) {
            const auto q = (ctr + d).roundToInt();
            if (const_cast<Panel *>(this)->getComponentAt(q) != c) out.push_back(name + " edge goes elsewhere");
        }
    };
    for (size_t i = 0; i < grid.size(); ++i) check(grid[i], "step " + juce::String((int)i + 1), grid[i]->body().translated((float)grid[i]->getX(), (float)grid[i]->getY()));
    for (auto *k : keys) check(k, k->tip, k->body().translated((float)k->getX(), (float)k->getY()));
    /* every print fits its place: no label wider than the space to its neighbour */
    for (int s = 0; s < NSLOTK; ++s) {
        const float w = juce::GlyphArrangement::getStringWidth(printFont(13.0f), SLOT_LABEL[s]);
        if (w > L::xr(0) - L::xl(0) - 8.0f) out.push_back(juce::String("label too wide: ") + SLOT_LABEL[s]);
    }
    for (const char *s : {"Equalizer", "Compressor", "Master Volume", "Micromove"}) {
        const float w = juce::GlyphArrangement::getStringWidth(printFont(13.0f), s);
        if (w > 86.0f) out.push_back(juce::String("label too wide: ") + s);
    }
    return out;
}
} // namespace hzui
