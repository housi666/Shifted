Shifted v0.0.2.7 · Build 10 · 2026-12-30 · CLAUDE.md

# Shifted

Pitch Shifter als VST3 + Standalone (Windows, Reaper). Ersatz für ReaPitch im Alltag: Tonhöhe in Cent, Halbtönen und Oktaven,
Mix, Ausgang (Formant am 13.12.2026 entfernt). Im Carbon-Design mit allen Regelwerk-Elementen.
Gemeinsame Regeln: Repo Claude-Rules (C:\Users\Admin\Documents\GitHub\Claude-Rules), CLAUDE.md und Plugins\CLAUDE.md

## Stand
- Pre-Alpha (Freigabe 13.12.2026). v0.0.2.7 · Build 10 (Karte Mixer, farbige Fader-LEDs). Update im Plugin seit v0.0.2.5, von Housi geprüft. Installer mit Abschlussfenster «Wie weiter?». Tonhöhe mit drei Potis (Cent, Halbtöne, Oktaven), Formant und Modus-Wahl entfernt (immer Qualität). Läuft in Reaper, v0.0.2.4 von Housi getestet (Update, Potis, Fenster), Klang und Latenz offen.
- Alles Inhaltliche steht in RoadMap.txt: zuerst lesen. Machbarkeitsanalyse.md = Phase-0-Konzept.

## Dateien
- RoadMap.txt, Changelog.txt, Machbarkeitsanalyse.md, README.md (GitHub, mit Quellenhinweisen nach P59)
- CMakeLists.txt (Version, Build, Phase von Hand), build.bat, veroeffentlichen.ps1, alte_setups.ps1 (alte Setups in den Papierkorb),
  installer\Shifted.iss (AppId nie ändern)
- Source\: PluginProcessor (Signalsmith Stretch, eine Engine in Qualität, Latenz, Mix, Bypass, Parameter-Kennungen nie ändern),
  PluginEditor (Hauptfenster, Entwurfsfläche „Desk“ wird als Ganzes skaliert), Controls.h (Poti aus Shuttered, Fader neu, Wertefeld),
  aus Drummed übernommen: DisplayStyle.h (Farben Shifted, windowSweep mit designRoot), CarbonLookAndFeel.h, ButtonPopup.h, Dialogs.h,
  InfoWindows.h, UpdateChecker.h, UpdateWindow.h, Settings.h (%APPDATA%\Shifted), Umlaut.h (Umlaute als UTF-8-Escape mit de())
- Tipps.txt, ChangelogProgramm.txt, Rechtstexte.txt: Texte der Fenster (UTF-8, eingebettet). Bei jeder Version für Benutzer
  einen Eintrag in ChangelogProgramm.txt ergänzen; Tipps nur zu Funktionen, die es wirklich gibt.
- „Shifted Schriftzug und Icon.svg“ (Kopie aus ..\Logos\Shifted.svg, Pfad path2 = Schriftzug), Shifted-Icon.svg = Programm-Icon „SD“ (path3)

## Versionsregel
- Vierstellig vX.Y.Z.R (wie Drummed, neue Projekte ab 23.11.2026): die letzten beiden Zahlen erhöht Claude automatisch, die ersten beiden bestimmt Housi.
- Jede Änderung: neuer Eintrag in Changelog.txt, Build +1, Kopfzeilen aller geänderten Dateien nachführen.

## Wichtig zu wissen
- Produktakzent Lime-Grün #8cff3c. Knopffarben: Tonhöhe Lime, Mix/Ausgang Cyan, Bypass Gelb, 0-Taste Rot.
- Mausrad: freie Fläche zoomt, über Reglern dreht es den Wert, dort zoomt Strg + Mausrad (wie Shuttered).
- Signalsmith Stretch 1.4.0 und Signalsmith Linear (MIT) werden mit CMake FetchContent geladen. Lizenztext steht in Rechtstexte.txt (Pflicht).
- GitHub-Repo: https://github.com/housi666/Shifted (öffentlich, seit 30.12.2026).
- Releases: Claude darf bauen, committen, pushen und Releases selbst anlegen (Housi, 30.12.2026; P25 aufgehoben).
  Ablauf: build.bat, committen und pushen, dann veroeffentlichen.ps1 (zuerst mit -Probelauf). Das Skript prüft Git, Version und
  Defender, legt das Release an, vergleicht SHA-256 und räumt nach P60 auf: neuestes und vorletztes Release bleiben, Tags bleiben.
