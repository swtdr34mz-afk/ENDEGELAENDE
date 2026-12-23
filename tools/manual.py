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
 ('R', "MODEL", "Turn it: the track's next machine (its picture and name show on the OLED; \"A\" in a box: an analog voice). Right click: your DAW's menu (MIDI learn)."),
 ('R', "OLED", "Click: the track plays (AUDITION off: it is only selected). Double click: load a sample. Right click: the track's menu (machine list, samples, copy and paste, clear, its length, playmode, generate). While a knob turns it shows that knob's value."),
 ('R', "A B C", "The machine's own three knobs - what they are depends on the machine (the OLED says)."),
 ('R', "PITCH / DECAY", "The machine's tuning and its decay (the amp's decay where the machine has none)."),
 ('R', "LFO / FX1 / FX2", "The LFO's depth, the send to the delay (FX1) and to the reverb (FX2)."),
 ('R', "PAN / VOLUME", "Where it sits and how loud."),
 ('R', "KNOBS", "Drag up and down, Shift: fine. Double click: default. Right click: your DAW's menu (MIDI learn, automation). The deep stuff (filter envelope, second LFO, sample start ...) is in SOUND."),
 ('H', "The grid and the keys", ""),
 ('R', "GRID", "4 x 16 keys: four tracks at a time, 16 steps. Click: a trig on or off. Alt (or Shift) + click: a trigless lock. Gold: where the sequence is. A small second dash: the step has a lock, a chance or a repeat."),
 ('R', "HOLD A STEP", "Right click a key (or press it long): it lights red. Every track knob you turn now writes a lock for that step only; double click a knob: that lock goes. Shift + right click holds more steps. Click anywhere on the grid or ESC: let go."),
 ('R', "CHANCE / REPEAT / MICROMOVE", "Turn them with a step held: how likely it plays (100 % down to 1 %; past 100 %: FILL, plays only in a fill, then !FILL, only outside one), a roll of repeats on it (faster and faster), early or late by 1/24 step."),
 ('R', "PAGE", "Turn it: which 16 steps the grid shows (1-16 up to 49-64; the yellow bar under the meters). Push it: the grid shows one track's 64 steps, push again: four tracks. A trig past a track's end makes the track that long."),
 ('R', "TRACK KEYS", "Right of the grid: the eight tracks. A click selects the track, plays it and shows its four rows in the grid (tracks 1-4 or 5-8). White: on the grid (the selected one brightest), red: silent (muted, or another track is solo). With MUTE lit they mute tracks (ALT: solo) and the grid follows to their four rows - no unmuting to switch."),
 ('R', "METERS", "Every track's level, the top bar red."),
 ('R', "ALT", "Lit: the second functions - Alt + Clear clears the pattern, Alt + Pattern shows the patterns 65-128, Alt + a step: a trigless lock."),
 ('R', "CLEAR", "The held steps, or the selected track's steps. ALT + double click a knob: only that knob's locks off the whole track."),
 ('R', "PLAYMODE", "Right click a track's OLED (or the track's name in SEQ): Playmode. How the track runs through its steps: FORWARD, REVERSE, PENDULUM, MIRROR, FIRST STEPS, DOUBLESTEP, STEPPER, REPEATER, BREAKER, SWAP, SKIPPER, RANDOM. The steps stay as they are - only the order changes. Every track has its own."),
 ('R', "GENERATE", "The same menu, Generate: EUCLIDEAN spreads 1 to 16 hits evenly over the track's length; RANDOM fills it at a density from 10 to 90 %; BEAT puts in one track of a style (techno, house, electro, breakbeat, half-time, drum & bass, dembow, minimal) - or the whole style on all 8 tracks. Ctrl+Z (Cmd+Z) takes it back."),
 ('R', "CHORDS", "Two chord voices on every track (MODEL, or the machine list in the OLED's menu): CHORDS (digital: TIMBRE from saw to square, CUTOFF, CUTOFF ENV) and CHORDS H (analog-style: CUTOFF, CUTOFF ENV, RESONANCE). Knob A picks the chord - MAJ, MIN, 7, MIN7, MAJ7, SUS2, SUS4, POWER, MIN9, ADD9, DIM, AUG; the OLED names it. Lock A per step and the drum machine plays a progression."),
 ('R', "DAWLESS | DAW", "The switch in the top bar: who plays the pattern. DAWLESS: this machine. DAW: its sequencer is quiet and your DAW's notes play the tracks. In D4WN you don't need to touch it: BEAT shows the same steps, plays your song and this machine adds its locks, retrigs, conditions, slides and swing."),
 ('R', "PATTERN TO YOUR DAW", "Drag MIDI from the top bar into your DAW: the current pattern lands there as a MIDI clip. Build a few patterns, drag each one where it belongs in the song. Only what you hear goes along: muted tracks stay out, with a solo only those tracks."),
 ('R', "ANY SOUND ANYWHERE", "Every track can play every machine: a closed hat on track 3, a kick on the cymbal track, chords on the snare. MODEL goes through the track's own machines first, then all the others."),
 ('R', "ANALOG CHARACTER", "SETTINGS > Analog character: OFF, LIGHT, WARM (the default), HOT, WRECKED. It sets how old the circuits are (drift, a lopsided VCA, supply sag, crosstalk, hiss, every hit a little different) and the summing: the mix through an output transformer - rounder peaks, more weight down low, the top a little softer. Both are parameters in your DAW (Circuit Age, Analog Summing)."),
 ('R', "COPY TRACKS", "Right click a track's OLED: copy the track (its steps and its sound), paste both onto another track, or only the sound."),
 ('R', "SONG / PATTERN / KIT", "SONG: play the patterns 1-4 in turn, or no chain (any other chain: Shift + click the patterns in SEQ). It is lit while a chain runs. PATTERN: the grid shows the patterns 1-64 - click one. KIT: the presets."),
 ('R', "REC / PLAY", "REC: the pads (and MIDI notes) you play are recorded. PLAY: start, stop; twice quickly: every tail off at once."),
 ('H', "The master row", ""),
 ('R', "X / Y and X0Y", "Click X (it lights): every track knob you turn now goes into state X, the sound stays as it is. Click X again: done. The same with Y. The fader: in the middle the kit as it is, left state X, right state Y, every knob morphing at once. X + MODEL: a random state for that track. X + CLEAR (or ALT + X): state X cleared. The fader is a parameter: automate it in your DAW or MIDI-learn it (right click)."),
 ('R', "FILL", "Hold it: the fill plays - the steps marked FILL come in, the ones marked !FILL drop out. A short click: FILL EDIT - each step you click turns FILL, then !FILL, then normal again; fill steps light gold. Click FILL again to leave."),
 ('R', "FX1 / FX2", "The delay's and the reverb's return."),
 ('R', "EQUALIZER", "A tilt on the whole mix: left darker, right brighter, the middle flat."),
 ('R', "COMPRESSOR", "How much of the compressed mix you hear."),
 ('R', "SETTINGS", "A click: split voices (the hats don't choke), quantised live recording, metronome, separate outputs, MIDI channel per track, FREE RUN (the tracks keep counting across DAW loops and restarts)."),
 ('R', "SWING / TEMPO", "The groove and the tempo (while the DAW plays, its tempo leads)."),
 ('H', "Sound and sequence views", ""),
 ('R', "SOUND", "SOUND in the top bar: one track's whole sound on one screen - the machine, the sample layer, the filter and its envelope, the amp, two LFOs and the effects. A dark knob waits for another one and says which: the filter envelope for ENV, the LFO for DEPTH, the second sample for a sample. Amp DECAY works on its own: turn it down and the whole sound gets shorter, sample included. With a sample on a track, the panel's DECAY knob is that amp decay."),
 ('R', "SEQ", "SEQ in the top bar: all eight tracks at once with velocities, conditions, micro timing, the pattern banks, the groove, kit morph and mutate. Click a step and swipe sideways: every step you pass goes on (or off, if the first one was set) - a whole hat row cleared in one move. Up and down: velocity. A whole track empty: right click its name, Clear the track. The step you just set shows in the STEP panel at the bottom right: drag a field up or down, click COND for the list of conditions (chance, 1:4, FILL ...). SEL picks many steps and sets them all at once. A step switched off keeps its locks and condition (a faint ring): click it again and they are back. Top right: the tempo - drag it, double click for 120. The panel prints it under TEMPO too."),
 ('R', "SAMPLES", "Drop a WAV on a track's column: on the SAMPLE track it plays alone, on the others it lies under the machine. Your own sounds only - no factory library."),
 ('H', "DAW", ""),
 ('R', "MIDI NOTES", "General MIDI: 36 kick, 38 snare, 45 tom, 39 perc, 42 / 46 the hats, 49 cymbal, 54 sample. From 60 up the selected track plays chromatically."),
 ('R', "OUTPUTS", "Main plus seven stereo outs (the hats share one)."),
 ('R', "CC 16-23", "Turn the selected track's A, Pitch, B, Decay, C, LFO, FX1, FX2."),
 ('P', "ENDEGEL\u00c4NDE by swtdr34mz. Unofficial and independent: not made, endorsed or supported by Polyend. No samples or code of theirs inside.", ""),
]
TIPS = [
 ("Model", "The track's machine. Right click: MIDI learn."), ("Display", "Click: play. Double click: load a sample. Right click: the track's menu - playmode, generate."),
 ("A", "The machine's first own knob."), ("B", "The machine's second own knob."), ("C", "The machine's third own knob."),
 ("Pitch", "The machine's tuning."), ("Decay", "How long it rings."), ("LFO", "The LFO's depth."),
 ("FX1", "Send to the delay."), ("FX2", "Send to the reverb."), ("Pan", "Left to right."), ("Volume", "The track's level."),
 ("X", "Click: the track knobs write state X. Again: done."), ("Y", "Click: the track knobs write state Y. Again: done."),
 ("X0Y", "Middle: the kit. Left: state X. Right: state Y."), ("Fill", "Hold: the fill plays. A click: FILL EDIT, click steps to mark them."),
 ("Settings", "Voices, recording, metronome, outputs, MIDI, FREE RUN."), ("Chance", "With a step held: how likely it plays. Past 100 %: FILL, !FILL."),
 ("Repeat", "With a step held: a roll of repeats."), ("Micromove", "With a step held: early or late."), ("Page", "Turn: which 16 steps. Push: one track's 64 steps."),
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
