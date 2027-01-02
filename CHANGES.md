# Changes

## Unreleased

## 3.1
- For the Mac again: version 3.0 had come out without its Mac files <!-- no-announce -->

## 3.0
- Closing the plugin window while a menu is open no longer risks a crash <!-- no-announce -->

## 2.9
- **STEMS**: one click and every drum is a WAV of its own, plus the whole mix, all the same length from the first beat on. They land in Documents/swtdr34mz/ENDEGELAENDE/Stems <!-- no-announce -->

## 2.8
- Fix: closing the window while the save dialog is open no longer crashes the DAW <!-- no-announce -->

## 2.7
- Fixed: a click when a track is hit again while it still sounds, most with the filter in use and on fast retrigs. The old hit now fades out from exactly where it was, and the filter starts fresh with every hit. <!-- no-announce -->
- The window keeps its own size: it was stored in the same place as T000R!'s, so resizing one also changed the other the next time it opened. The first new instance after this update opens in the standard size, your projects keep theirs. <!-- no-announce -->

## 2.6
- Windows: the open window needs less CPU while knobs move, by automation or MIDI. It looks the same as before. <!-- no-announce -->
- While you drag the window's corner one picture is stretched, and drawn sharp again the moment you stop. <!-- no-announce -->

## 2.5
- Much lighter on the CPU while it plays: the SOUND page draws its text and knob rings once and keeps them (200 ms per redraw before, under 30 now), SEQ only redraws the rows that move, panel knobs turned by locks or automation keep their pictures instead of lighting every pixel again, the meters keep their bars. Older laptops can run small buffers again.

## 2.4
- D4WN: BEAT and ENDEGELÄNDE show the same steps now. The song or the pattern lies in BEAT, a step set on one side is there on the other, and ENDEGELÄNDE adds its locks, retrigs, conditions, slides and swing itself.
- DAWLESS | DAW: a switch on top says who plays the pattern, this machine or the DAW.
- Dragging the pattern out as MIDI takes only what you hear: muted tracks stay out, and with a solo only those tracks go along.

## 2.3
- Fix: the echo no longer chirps when its TIME is thrown from one end to the other, and the first echo after a program change is in tune at once. <!-- no-announce -->

## 2.2
- Fix: SEQ, Sample the input, Length: sets the length (it changed the track's speed). <!-- no-announce -->
- Fix: PLAY twice quickly really silences every tail. <!-- no-announce -->
- Fix: in SOUND, a right click on a knob opens the DAW's menu (MIDI learn) instead of moving it, and a drag writes one clean automation move. <!-- no-announce -->
- Fix: after a step lock or an X / Y state a knob shows its own value again; the mouse wheel writes X / Y states and locks too, and turns PAGE. <!-- no-announce -->
- The track's menu sets its length, 1 to 64 steps. <!-- no-announce -->
- A solo shows on the panel: the silent tracks' keys turn red. <!-- no-announce -->
- AUDITION off counts everywhere: the OLEDs, the track keys and SOUND only select. <!-- no-announce -->
- The master knobs show their value on the selected track's OLED; machine names and messages are no longer cut off. <!-- no-announce -->
- SOUND: a step switched off keeps its locks, as on the panel and in SEQ. <!-- no-announce -->
- A preset change clears X and Y. <!-- no-announce -->

## 2.1
- Fixed: in many DAWs the sequencer played steps twice or skipped them, depending on tempo and buffer size; with a DAW loop, step 1 could play twice. Every step now plays exactly once. <!-- no-announce -->
- Fixed: in a chain, a song or a queued change, the next pattern started up to one buffer late and the old one played its first step once more. Patterns now change exactly on the beat. <!-- no-announce -->
- Fixed: a rare random click (or a crash) from the delay. <!-- no-announce -->

## 2.0
- SEQ: a STEP panel - the step you set shows at the bottom right with its condition, velocity, length; click COND for a list of all conditions. With SEL it sets many steps at once.
- A step switched off keeps its locks and condition (a faint ring shows them); switch it on again and they are back. CLEAR still wipes.
- The tempo is always in sight: in SEQ next to GROOVE (drag it, double click for 120) and printed under the TEMPO knob on the panel.
- SEQ: bigger type, conditions on the steps readable.

## 1.9
- Fixed: amp DECAY did nothing while HOLD sat at its default - turned down, it now shortens the whole sound, a loaded sample included.
- With a sample on a track, the panel's DECAY knob shortens the sample too (it is the amp decay then).
- SOUND: a knob that does nothing right now is dark and says what it waits for (ENV 0, DEPTH 0, EMPTY, DEC OFF ...).

## 1.8
- SEQ: click a step and swipe sideways to paint the row - on, or off when the first step was set. A whole hat row is gone in one move; up and down is still velocity.

## 1.7
- Manual: dragging a pattern into the DAW as MIDI is explained now. <!-- no-announce -->

## 1.6
- A desk lamp lights the panel: a warm pool and a soft sheen near it, every knob's and key's shadow falling away from it - longer the further away.
- A little dust and a few dust hairs on the case; every step key a little different - its own polish, grime, now and then a scratch.
- The name is printed big on the case now, with the kind of machine beside it.
- Fixed: a sample dropped outside the track columns did nothing - now it goes to the track under it or the selected one; SOUND and SEQ take dropped samples too; a file that can't be read says so on the display.

## 1.5
- Any sound on any track: every machine is on every track now (a track's own first, then all the others).
- Analog character: a new analog summing stage (output transformer saturation, low-end weight, softer top) and every hit on the analog tracks a little different; SETTINGS > Analog character: OFF, LIGHT, WARM, HOT, WRECKED.
- Chords easier to find: on a chord voice, knob A picks the chord and the OLED names it (MAJ, MIN7, SUS4 ...).

## 1.4
- The name is printed big on the case now, with the kind of machine beside it.

## 1.3
- Playmodes: every track runs its steps its own way - forward, reverse, pendulum, mirror, first steps, doublestep, stepper, repeater, breaker, swap, skipper, random (right click the OLED).
- Generate: euclidean (1-16 hits spread evenly), random at a density, and beats in eight styles for one track or all eight.
- Two chord voices: CHORDS (digital) and CHORDS H (analog-style with resonance), twelve chord shapes, lockable per step.

## 1.2
- FILL from the panel: CHANCE turned past 100 % gives FILL and !FILL; a short click on FILL is FILL EDIT - click steps to make them fill steps (they light gold).
- FREE RUN in SETTINGS: the tracks keep counting across DAW loops, jumps and restarts.

## 1.1
- Fixed: tracks of different lengths now run as polyrhythms - a 12-step track no longer jumps back to step 1 each time the pattern starts over.
- When the DAW jumps (a loop going round, the playhead moved), the sequencer counts from there.

## 1.0
- First release: an eight-track hybrid drum machine in the spirit of the Polyend Drums - four analog-style and four digital tracks, every knob on the panel.
- 64-step sequencer with chance, repeat, micromove and parameter locks on held steps; 4 x 16 grid, four tracks at a time.
- X0Y fader between two scenes, FILL, delay, reverb, EQ tilt and compressor on the master.
- Sample track for your own WAVs (drag one onto a track column); no factory library.
- Three SIGNATURE kits to learn from: ENDSTATION, FUNKLOCH, ABSTELLGLEIS.
- SOUND and SEQ views for the deep editing; tooltips and the manual behind the ? key.
- The X0Y fader is a parameter: automate it or MIDI-learn it. A welcome card on the first start.
- Copy and paste tracks (steps and sound), clear one knob's locks on a track, mutes that let the grid follow, backlit function keys.

