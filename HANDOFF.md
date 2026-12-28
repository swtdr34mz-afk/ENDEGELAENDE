# HANDOFF - ENDEGELÄNDE (in the spirit of the Polyend Drums)

## Stand (28.12.2026)
- Behoben: Knackser, wenn ein Schlag in den noch klingenden fällt (`trigger`: `tailOut` = letzter Ausgabewert `lastY`, auch mitten im 3-ms-Fade; Filter und Drive starten neu, sonst klingt der alte Schlag doppelt). Test in tests/engine_tests.cpp ("hit again").
- Neu: `swtd-card.json` (ohne sie bleibt jeder PR rot). Farben und Kürzel wie bisher in D4WN.

## Stand (27.12.2026)
- Behoben: die Fenstergröße lag in der Datei von T000R! (`src/WindowSize.h`, kopiert), jetzt in `ENDEGELAENDE/window.txt`. Vorlage und Test: HERZRASEN, tools/snapshot.cpp.

## Stand (23.12.2026)
- SWTD Link mit Details (wie DICHT): D4WNs BEAT führt. `daw` im Zustand: 0 DAWLESS, 1 DAW (nur Noten), 2 D4WN führt (`linked`). `writeLink()` (Patterns A01-A16 + Song; nicht abbildbar -> `extras`, die Maschine spielt selbst), `hostMessage()` (Schritte/Kopien), `hostNote()` -> `Engine::hostHit()`/`scheduleHost()`.
- Prüfung: `linkTest()` in tools/snapshot.cpp (geführt = allein, Treffer für Treffer; auch der MIDI-Drag mit Mute/Solo). D4WN-Seite: `--shot ... songlink` mit D4WN_KIT.
- Vorlage für die anderen Drum-Machines (erst nach dem Okay zu dieser hier).

## Stand (22.12.2026)
- Sequencer-Uhr neu (`processBlock`, "THE CLOCK"): Blöcke schließen nahtlos an, DAW-Sprünge/Loops werden erkannt, Pattern-Wechsel mitten im Block (`cutAt`). `Transport::end`, `Engine::rebase`.
- Prüfung: `HZ_SEQTEST=1 ...Shot x.png` (132 Läufe: fünf Uhren, Puffer, Tempi, Kette, DAW-Loop), läuft auch im normalen Snapshot mit.

## Stand (19.12.2026, abends)
- Released: 1.0 (erste Version), 1.1 (Polyrhythmus-Fix: die Engine bekam die Position ab jedem Pattern-Durchlauf, alle Spuren sprangen auf 1; jetzt ab Play-Start bzw. Pattern-Wechsel, DAW-Sprünge setzen neu an). 1.2 = PR #3 (FILL vom Panel: CHANCE über 100 % -> FILL/!FILL, kurzer Klick auf FILL = FILL EDIT, Fill-Steps gold; FREE RUN in SETTINGS).
- Homepage-Karte + Manual-Seite (Homepage PR #223), Icon-Farbe (swtd-common PR #83) erledigt.
- Prüfungen im Snapshot neu: polyrhythm 12 vs 16, fill from the panel, free run. RENDERKITS=dir rendert die SIGNATURE-Kits als WAV.
- Offen aus dem Forum: Meter im Mute weiter anzeigen, Pre-Roll-Aufnahme.
- BRUTKASTEN: ruft welcome::firstRun nie auf (eigener BRUTKASTEN-PR).
- Nächster Schritt: nichts Akutes; neue Wünsche in den Wochenplan.

## Verlauf (Bau, 19.12.2026)
- Neues Repo, Abläufe auf `main`. Erste Version auf Branch `first-version` (PR mit `hold`: die Optik wird noch geprüft).
- Basis: HERZRASEN (Engine, Sequencer, SOUND/SEQ-Ansicht) auf 8 Spuren umgebaut: KD SD TM PC (analog) / CH OH CY SP (digital), CH/OH teilen eine Stimme (7 Ausgänge).
- Neues Panel (src/ui/Panel.cpp, Materialien src/ui/Poly.cpp) exakt nach dem Original-Layout (Thomann-Fotos, Draufsicht): je Spur MODEL + OLED, A/Pitch, B/Decay, C/LFO, FX1/FX2, Pan/Volume; Master-Reihe X, Y, X0Y-Fader, Fill, FX1, FX2, Equalizer, Compressor, Settings, Master Volume; Chance, Repeat, Micromove, Swing, Tempo, Page; 4x16-Grid (4 Spuren, Page = 16er-Seite), rechts Spur-Tasten, Meter, Alt/Clear/Song/Pattern/Kit/Mute/Rec/Play. Farbe: Gunmetal (so gewünscht), Licht weiß/gold wie das Original.
- Neu in der Engine: G_EQ (Tilt am Master), X0Y im Prozessor (xoyX/xoyY/xoyPos, gespeichert), leise Stimmen enden früher (-78 dB statt -86 dB).
- Tests: engine_tests 1005/1005, Snapshot alles grün (neu: grid keys, X0Y fader).
- Offen: Homepage-Karte + Manual-Seite (content.py) nach dem Release; Mac-App-Icon-Farbe in swtd-common/tools/icon/colours.txt nachtragen (ENDEGELAENDE #ffcf5c NDGLND).
- 19.12. 08:30: mehr Fotorealismus (Regler-Reflexe, Okklusion, Griffspuren; Gehäuse mit Lampenreflex, Fettflecken; Wells mit Schatten). Nach dem offiziellen Manual: X/Y = Halten-und-Drehen-Zustände, Fader Mitte = Kit; Page drehen = Seite, drücken = 1x64; Spur-Tasten weiß/rot. Forum-Wünsche umgesetzt: Spur kopieren/einfügen, Locks eines Reglers löschen (Alt + Doppelklick), Grid folgt im Mute-Modus, Funktionstasten hinterleuchtet.
- 19.12. 09:30: Optik nach den Original-Fotos (Thomann-Draufsicht): Regler streng von oben (Lichtkante unten, langer weicher Schatten nach rechts unten, kein Kasten), Fader-Schlitz und Kappe wie Foto, mattes Sandkorn-Gehäuse mit Licht von oben links, OLED echt pixelig, Stifte zwischen den Tasten, Glas über den Metern. X0Y-Fader = Parameter. Welcome-Karte. Geprüft: BRUTKASTEN-Fehler (Tooltip-Absturz, Gesten, NaN bei schnellen Programmwechseln, schnelle Klicks), Engine-Tests 1008/1008, Snapshot unter ASan ohne Fehler.
- BRUTKASTEN selbst: ruft welcome::firstRun nie auf - die Welcome-Karte erscheint dort nie (gehört in einen BRUTKASTEN-PR).
- Aufnahme eines Freundes (PD.wav, 85 s, 10 Grooves 107-140 BPM): Kicks 42-57 Hz Körper, ~74 Hz Anschlag, Ausklang 0,3-0,9 s - unser Standard-Kick (50 Hz, 0,3 s) liegt im Bereich; Höhen über 6 kHz fehlen in der Aufnahme fast ganz, Hats/Becken daraus nicht ablesbar.
- Offen aus dem Forum: Meter im Mute weiter anzeigen (Engine spielt stummgeschaltete Spuren nicht), Pre-Roll-Aufnahme.
- Nächster Schritt: Rückmeldung zur Optik, dann `hold` weg.
