Shifted v0.0.1.0 · Build 2 · 2026-12-13 · Phase 0 – Machbarkeitsanalyse (abgeschlossen, Freigabe 13.12.2026)

Status: Entscheidungsgrundlage. Keine Programmierung. Implementierung erst nach ausdrücklicher Freigabe durch Housi.

Legende: [Fakt] = belegt · [Annahme] = aus Erfahrung/Wissen, noch zu prüfen · [Offen] = Information fehlt · [Entschieden] = von Housi festgelegt

--------------------------------------------------------------------
1. ZUSAMMENFASSUNG
--------------------------------------------------------------------

- [Entschieden] Name Shifted. Pitch Shifter nach Housis üblichem Stil (Regelwerk v1.2): VST3 + Standalone, Windows, Reaper, JUCE, Carbon.
- [Fakt] Housi benutzt heute ReaPitch (Screenshot 13.12.2026): Shift in Halbtönen, Cent, Oktaven, Formant-Shift, Wet/Dry, Volume.
- [Annahme] Technisch gut machbar. Die Qualität hängt fast ganz vom Algorithmus ab (F1). Gerüst, Design und Grundfunktionen
  können aus Shuttered/Drummed übernommen werden.

--------------------------------------------------------------------
2. FUNKTIONEN (VORSCHLAG VERSION 1)
--------------------------------------------------------------------

- [Entschieden] Fader und Potis ähnlich Shuttered (Housi, 13.12.2026).
  [Fakt] Potis in Shuttered: Drehknopf mit eckigem LED-Kranz, LED-Farbe je Aufgabe, bipolar möglich
  (Shuttered\Source\ConsoleLookAndFeel.h, drawRotarySlider). Wird übernommen.
  [Fakt] Shuttered hat keinen eigenen Fader (kein drawLinearSlider). Der Fader wird neu im gleichen Stil gebaut:
  LED-Kette statt Kranz, gleiche Farben und Wertefeld (F7).

Hauptregler (Potis wie Shuttered, Tasten als glänzende Display-Knöpfe, gleiche Gruppe = gleiche Farbe):
- Tonhöhe: Halbtöne (-24 bis +24), Cent (-100 bis +100), Oktaven-Tasten (-2 bis +2). Anzeige gesamt, z. B. „+3 st +12 ct“.
- Formant: getrennt verschiebbar (-12 bis +12 Halbtöne), Taste „Formant folgt“ / „Formant halten“ (Stimme klingt nicht nach Mickey Mouse).
- Mix (Dry/Wet) 0–100 %, Ausgang in dB.
- Schnelltasten für häufige Werte: -12, -5, -2, -1, +1, +2, +5, +7, +12 (F5 bestimmt die Auswahl).
- Bypass mit sanftem Übergang, Latenz-Anzeige in ms.
- Alle Werte automatisierbar in Reaper, Presets wie Shuttered.

Grundfunktionen nach Regelwerk: Zoom, Fusszeile, Phasen-Abzeichen, Update-Funktion, Tipps, Support & Social Media,
Rechtstexte, Changelog im Programm, Infos beim Darüberfahren.

Nicht in Version 1: MIDI-Harmonizer, Auto-Tune/Tonhöhenkorrektur, Time-Stretch.

--------------------------------------------------------------------
3. ALGORITHMUS (F1)
--------------------------------------------------------------------

A) Signalsmith Stretch (Empfehlung)
- [Annahme] Freie Bibliothek (MIT-Lizenz), nur Header, C++. Tonhöhe und Formanten getrennt, gute Qualität auch bei Akkorden und ganzen Mixes.
- [Annahme] Latenz etwa 50–120 ms je nach Einstellung. Reaper gleicht sie aus (Plugin meldet die Latenz), live einspielen ist damit aber unangenehm.
- [Offen] Lizenz und Funktionen vor dem Bau am Original prüfen.

B) Eigener, einfacher Shifter (Granular / zwei Lesezeiger)
- [Annahme] Sehr wenig Latenz (10–30 ms), gut für Live-Spiel und Effekte. Hörbares Flattern bei grossen Sprüngen und Akkorden, keine echten Formanten.

C) Beides als Modus-Wahl „Qualität“ / „Live“ (F3)
- [Annahme] Bester Nutzen, aber mehr Aufwand und mehr Testarbeit. Sinnvoll erst nach A.

Nicht vorgesehen: Rubber Band (GPL bzw. kostenpflichtige Lizenz), Elastique (kommerziell).

--------------------------------------------------------------------
4. RISIKEN
--------------------------------------------------------------------

- Latenz beim Live-Spiel (Modus A). Lösung später Modus C.
- Rechenlast bei vielen Instanzen: im Test messen.
- Klangqualität ist subjektiv: Housi vergleicht im Test direkt mit ReaPitch (gleiche Spur, gleiche Einstellung).

--------------------------------------------------------------------
5. OFFENE FRAGEN
--------------------------------------------------------------------

Siehe RoadMap.txt, F1 bis F6.
