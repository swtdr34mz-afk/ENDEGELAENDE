#!/usr/bin/env python3
"""ENDEGELAENDE's manual: the offline manual (src/ManualText.h) and the tooltips (src/TipsText.h) made from MAN and TIPS.
   python3 tools/manual.py"""
import os
MAN = [
 ('P', "An eight-track hybrid drum machine in the spirit of the Polyend Drums: four analog-style voices (kick, snare, tom, perc) and four digital ones (two hats, a cymbal, a sample track for your own WAVs), every track with its own knobs right on the panel - no menus. A 64-step sequencer with chance, repeats, micromove and parameter locks, the X0Y fader between two scenes, delay, reverb, an EQ tilt and a compressor on the master.", ""),
 ('H', "A beat in 10 seconds", ""),
 ('R', "STEP 1", "Load ENDEGEL\u00c4NDE on an instrument track and press PLAY (bottom right) or play in your DAW."),
 ('R', "STEP 2", "Pick SIG ENDSTATION in the bar on top. It plays."),
 ('R', "STEP 3", "Click the keys of the grid: each row is a track, each key a step. White light: a trig."),
 ('H', "The track columns", ""),
 ('R', "MODEL", "Turn it: the track's next machine (its picture and name show on the OLED; \"A\" in a box: an analog voice). Right click: the list, load a sample, clear the track."),
 ('R', "OLED", "Click: the track plays. Double click: load a sample. While a knob turns it shows that knob's value."),
 ('R', "A B C", "The machine's own three knobs - what they are depends on the machine (the OLED says)."),
 ('R', "PITCH / DECAY", "The machine's tuning and its decay (the amp's decay where the machine has none)."),
 ('R', "LFO / FX1 / FX2", "The LFO's depth, the send to the delay (FX1) and to the reverb (FX2)."),
 ('R', "PAN / VOLUME", "Where it sits and how loud."),
 ('R', "KNOBS", "Drag up and down, Shift: fine. Double click: default. Right click: your DAW's menu (MIDI learn, automation). The deep stuff (filter envelope, second LFO, sample start ...) is in SOUND."),
 ('H', "The grid and the keys", ""),
 ('R', "GRID", "4 x 16 keys: four tracks at a time, 16 steps. Click: a trig on or off. Alt (or Shift) + click: a trigless lock. Gold: where the sequence is. A small second dash: the step has a lock, a chance or a repeat."),
 ('R', "HOLD A STEP", "Right click a key (or press it long): it lights red. Every track knob you turn now writes a lock for that step only; double click a knob: that lock goes. Shift + right click holds more steps. Click anywhere on the grid or ESC: let go."),
 ('R', "CHANCE / REPEAT / MICROMOVE", "Turn them with a step held: how likely it plays (100 % down to 1 %), a roll of repeats on it (faster and faster), early or late by 1/24 step."),
 ('R', "PAGE", "Which 16 steps the grid shows: 1-16 up to 49-64. A trig past a track's end makes the track that long."),
 ('R', "TRACK KEYS", "Right of the grid: the eight tracks. A click selects the track, plays it and shows its four rows in the grid (tracks 1-4 or 5-8). Gold: the selected one. With MUTE lit: they mute tracks (Alt: solo)."),
 ('R', "METERS", "Every track's level, the top bar red."),
 ('R', "ALT", "Lit: the second functions - Alt + Clear clears the pattern, Alt + Pattern shows the patterns 65-128, Alt + a step: a trigless lock."),
 ('R', "CLEAR", "The held steps, or the selected track's steps."),
 ('R', "SONG / PATTERN / KIT", "SONG: song mode and chains. PATTERN: the grid shows the patterns 1-64 - click one. KIT: the presets."),
 ('R', "REC / PLAY", "REC: the pads (and MIDI notes) you play are recorded. PLAY: start, stop; twice quickly: every tail off at once."),
 ('H', "The master row", ""),
 ('R', "X / Y and X0Y", "X and Y choose two scenes (KIT: the knobs as they are), the fader fades between them, every knob at once. Store scenes in SEQ / SOUND."),
 ('R', "FILL", "Hold it: the FILL conditions play."),
 ('R', "FX1 / FX2", "The delay's and the reverb's return."),
 ('R', "EQUALIZER", "A tilt on the whole mix: left darker, right brighter, the middle flat."),
 ('R', "COMPRESSOR", "How much of the compressed mix you hear."),
 ('R', "SETTINGS", "A click: split voices (the hats don't choke), quantised live recording, metronome, separate outputs, MIDI channel per track."),
 ('R', "SWING / TEMPO", "The groove and the tempo (while the DAW plays, its tempo leads)."),
 ('H', "Sound and sequence views", ""),
 ('R', "SOUND", "SOUND in the top bar: one track's whole sound on one screen - the machine, the sample layer, the filter and its envelope, the amp, two LFOs and the effects."),
 ('R', "SEQ", "SEQ in the top bar: all eight tracks at once with velocities, conditions, micro timing, the pattern banks, the groove, kit morph and mutate."),
 ('R', "SAMPLES", "Drop a WAV on a track's column: on the SAMPLE track it plays alone, on the others it lies under the machine. Your own sounds only - no factory library."),
 ('H', "DAW", ""),
 ('R', "MIDI NOTES", "General MIDI: 36 kick, 38 snare, 45 tom, 39 perc, 42 / 46 the hats, 49 cymbal, 54 sample. From 60 up the selected track plays chromatically."),
 ('R', "OUTPUTS", "Main plus seven stereo outs (the hats share one)."),
 ('R', "CC 16-23", "Turn the selected track's A, Pitch, B, Decay, C, LFO, FX1, FX2."),
 ('P', "ENDEGEL\u00c4NDE by swtdr34mz. Unofficial and independent: not made, endorsed or supported by Polyend. No samples or code of theirs inside.", ""),
]
TIPS = [
 ("Model", "The track's machine. Right click: the list, load a sample."), ("Display", "Click: play the track. Double click: load a sample."),
 ("A", "The machine's first own knob."), ("B", "The machine's second own knob."), ("C", "The machine's third own knob."),
 ("Pitch", "The machine's tuning."), ("Decay", "How long it rings."), ("LFO", "The LFO's depth."),
 ("FX1", "Send to the delay."), ("FX2", "Send to the reverb."), ("Pan", "Left to right."), ("Volume", "The track's level."),
 ("X scene", "The scene at the fader's X end (KIT: as it is)."), ("Y scene", "The scene at the fader's Y end."),
 ("X0Y", "Fades every knob from scene X to scene Y."), ("Fill", "Hold: the FILL conditions play."),
 ("Settings", "Voices, recording, metronome, outputs, MIDI."), ("Chance", "With a step held: how likely it plays."),
 ("Repeat", "With a step held: a roll of repeats."), ("Micromove", "With a step held: early or late."), ("Page", "Which 16 steps the grid shows."),
 ("Step", "Click: trig. Right click: hold it (knobs lock it)."), ("Alt", "Second functions."), ("Clear", "The held steps or the track's steps. Alt: the pattern."),
 ("Song", "Song mode and chains."), ("Pattern", "The grid picks patterns."), ("Kit", "The presets."), ("Mute", "Track keys mute. Alt: solo."),
 ("Rec", "Record what you play."), ("Play", "Start and stop. Twice: all tails off."),
]
def esc(s): return s.replace('\\', '\\\\').replace('"', '\\"')
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
with open(os.path.join(root, 'src/ManualText.h'), 'w') as f:
    f.write('/* The offline manual of ENDEGELAENDE: made by tools/manual.py - do not edit. */\n#pragma once\n#include "SwtdHelp.h"\n\nstatic const swtd::ManLine kManual[] = {\n')
    for k, a, b in MAN: f.write(f'    {{ \'{k}\', "{esc(a)}", "{esc(b)}" }},\n')
    f.write('    { 0, nullptr, nullptr }\n};\n')
with open(os.path.join(root, 'src/TipsText.h'), 'w') as f:
    f.write('/* the tooltips\' words: made by tools/manual.py - do not edit. */\n#pragma once\n#include "SwtdHelp.h"\n\nstatic const swtd::TipText kTips[] = {\n')
    for k, t in TIPS: f.write(f'    {{ "{esc(k)}", u8"{esc(t)}" }},\n')
    f.write('};\n')
