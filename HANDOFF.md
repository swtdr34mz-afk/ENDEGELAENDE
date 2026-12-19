# HANDOFF - ENDEGELÄNDE (in the spirit of the Polyend Drums)

## Stand (19.12.2026)
- Neues Repo, Abläufe auf `main`. Erste Version auf Branch `first-version` (PR mit `hold`: Tom prüft die Optik).
- Basis: HERZRASEN (Engine, Sequencer, SOUND/SEQ-Ansicht) auf 8 Spuren umgebaut: KD SD TM PC (analog) / CH OH CY SP (digital), CH/OH teilen eine Stimme (7 Ausgänge).
- Neues Panel (src/ui/Panel.cpp, Materialien src/ui/Poly.cpp) exakt nach dem Original-Layout (Thomann-Fotos, Draufsicht): je Spur MODEL + OLED, A/Pitch, B/Decay, C/LFO, FX1/FX2, Pan/Volume; Master-Reihe X, Y, X0Y-Fader, Fill, FX1, FX2, Equalizer, Compressor, Settings, Master Volume; Chance, Repeat, Micromove, Swing, Tempo, Page; 4x16-Grid (4 Spuren, Page = 16er-Seite), rechts Spur-Tasten, Meter, Alt/Clear/Song/Pattern/Kit/Mute/Rec/Play. Farbe: Gunmetal (Toms Wahl), Licht weiß/gold wie das Original.
- Neu in der Engine: G_EQ (Tilt am Master), X0Y im Prozessor (xoyX/xoyY/xoyPos, gespeichert), leise Stimmen enden früher (-78 dB statt -86 dB).
- Tests: engine_tests 1005/1005, Snapshot alles grün (neu: grid keys, X0Y fader).
- Offen: Homepage-Karte + Manual-Seite (content.py) nach dem Release; Mac-App-Icon-Farbe in swtd-common/tools/icon/colours.txt nachtragen (ENDEGELAENDE #ffcf5c NDGLND).
- 19.12. 08:30: mehr Fotorealismus (Regler-Reflexe, Okklusion, Griffspuren; Gehäuse mit Lampenreflex, Fettflecken; Wells mit Schatten). Nach dem offiziellen Manual: X/Y = Halten-und-Drehen-Zustände, Fader Mitte = Kit; Page drehen = Seite, drücken = 1x64; Spur-Tasten weiß/rot. Forum-Wünsche umgesetzt: Spur kopieren/einfügen, Locks eines Reglers löschen (Alt + Doppelklick), Grid folgt im Mute-Modus, Funktionstasten hinterleuchtet.
- Offen aus dem Forum: Meter im Mute weiter anzeigen (Engine spielt stummgeschaltete Spuren nicht), Pre-Roll-Aufnahme.
- Nächster Schritt: Toms Rückmeldung zur Optik, dann `hold` weg.
