# ENDEGELÄNDE

A hybrid drum machine plugin in the spirit of the Polyend Drums: eight tracks - four analog-style voices (kick,
snare, tom, perc) and four digital ones (two hats, a cymbal, a sample track for your own WAVs) - every track with its
knobs right on the panel, a 64-step sequencer with chance, repeats, micromove and parameter locks, the X0Y fader
between two scenes, delay, reverb, an EQ tilt and a compressor on the master.

Unofficial and independent - not affiliated with Polyend. No samples or code of anybody else's: the machines are
built from scratch, and there is no factory sample library (you bring your own sounds).

Formats: Windows VST3; Mac VST3, AU and Standalone (with an installer); Linux VST3, LV2 and Standalone.

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build
    cmake -S tests -B build-tests -DCMAKE_BUILD_TYPE=Release && cmake --build build-tests && build-tests/engine_tests

The engine (`dsp/`) has its own tests (`tests/`); the panel's checks and its picture: `-DHZ_SNAPSHOT=ON`,
`EndegelaendeShot panel.png`.
