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
/* the case face, w x h units at sc pixels a unit (its corners rounded, outside them transparent) */
juce::Image face(float w, float h, float sc, juce::uint32 seed);
/* the margin a knob's picture has around it (its shadow) */
inline float knobMargin(float d) { return d * 1.0f; }   /* (room for the long soft shadow: it fades out well inside) */
/* a knob at its angle (radians, 0 = up): picture (d + 2 * knobMargin(d)) units square, its centre the knob's.
 * dark: the black anodised one; dot: its pointer dot (the endless encoders have none) */
juce::Image knob(float d, bool dark, bool dot, juce::uint32 seed, float sc, float angle);
/* a black rubber key (w x h units, a margin of 4 units around it for its shadow), pressed 0..1 */
juce::Image key(float w, float h, juce::uint32 seed, float sc, float pressed);
constexpr float KEY_MARGIN = 4.0f;
/* a key's light: the bar of light under its rubber (white, gold, red ...), on 0..1; its glow stays inside `clip` */
void lightBar(juce::Graphics &g, juce::Rectangle<float> bar, juce::Colour c, float on, juce::Rectangle<float> clip);
} // namespace poly
