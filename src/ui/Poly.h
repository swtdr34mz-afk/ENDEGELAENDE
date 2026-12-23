/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (ENDEGELAENDE) */
/* ENDEGELAENDE's materials, lit pixel by pixel by one studio lamp to the upper left of the machine:
 * the case of bead-blasted, gunmetal-anodised aluminium (a fine sandy grain, the lamp only a broad soft brightening in
 * it, polished a little where hands go, dust between the parts), the machined aluminium knobs (a flat bead-blasted
 * top with a soft fillet, the side showing toward the player, a grey dot sunk into the top - no two quite alike: each
 * turned a hair, its own grain, a thumb's polish, grime in the fillet), the black anodised knobs of the master row,
 * and the black rubber keys of the step grid. Every imperfection comes from a seed: the same each time. */
#pragma once
#include <juce_graphics/juce_graphics.h>

namespace poly
{
/* THE DESK LAMP: one warm lamp behind the machine to the left, its head LH units above the desk. Everything takes
   its light from here: the pool on the case, the sheen where it mirrors, the length and direction of every shadow. */
constexpr float LX = 180.0f, LY = -200.0f, LH = 600.0f;
struct LampAt {
    float dx = 0.45f, dy = 0.89f;   /* the light's way across the case at this point (unit, away from the lamp) */
    float reach = 1.0f;             /* a shadow's length per unit of height */
    float E = 0.6f;                 /* how much lamp falls here (1 under it, ~0.15 at the far corner) */
};
inline LampAt lampAt(float x, float y)
{
    LampAt a;
    const float vx = x - LX, vy = y - LY, hd = std::sqrt(vx * vx + vy * vy) + 1e-3f, d = std::sqrt(hd * hd + LH * LH);
    a.dx = vx / hd; a.dy = vy / hd;
    a.reach = hd / LH;
    a.E = std::pow(LH / d, 1.5f);
    return a;
}
/* the case face, w x h units at sc pixels a unit (its corners rounded, outside them transparent) */
juce::Image face(float w, float h, float sc, juce::uint32 seed);
/* the margin a knob's picture has around it (its shadow) */
inline float knobMargin(float d) { return d * 1.3f; }   /* (room for the long soft shadow: it fades out well inside) */
/* a knob at its angle (radians, 0 = up): picture (d + 2 * knobMargin(d)) units square, its centre the knob's.
 * dark: the black anodised one; dot: its pointer dot (the endless encoders have none) */
extern int knobRenders;
juce::Image knob(float d, bool dark, bool dot, juce::uint32 seed, float sc, float angle, juce::Point<float> at);   /* at: its centre on the case */
/* a black rubber key (w x h units, a margin of 4 units around it for its shadow), pressed 0..1 */
juce::Image key(float w, float h, juce::uint32 seed, float sc, float pressed, juce::Point<float> at);
constexpr float KEY_MARGIN = 4.0f;
/* a key's light: the bar of light under its rubber (white, gold, red ...), on 0..1; its glow stays inside `clip` */
void lightBar(juce::Graphics &g, juce::Rectangle<float> bar, juce::Colour c, float on, juce::Rectangle<float> clip);
} // namespace poly
