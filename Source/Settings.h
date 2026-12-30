// Shifted v0.0.2.5 · Build 8 · 2026-12-30 · Pre-Alpha
// Globale Einstellungen in %APPDATA%\Shifted\Shifted.settings (nicht im Projekt): Update-Pruefung, Fenstergroesse.
// Standalone-App: JUCE haelt eine eigene Kopie derselben Datei im Speicher und schreibt sie beim Beenden zurueck
// (Fenster, Audio, Zustand). Wer daneben eine zweite PropertiesFile benutzt, verliert seine Aenderungen beim Beenden
// (nachgestellt 30.12.2026: neue Fenstergroesse war nach dem Neustart weg). Darum lesen und schreiben alle Funktionen
// hier ueber sharedSettings(), in der Standalone-App also ueber die Kopie von JUCE (Vorbild Shuttered\Source\Lang.h).
// PluginEditor.cpp traegt die Funktion ein. Im Plugin (Reaper) gibt sie nullptr zurueck, dann gilt wie bisher die eigene Datei.
#pragma once

#include <juce_data_structures/juce_data_structures.h>
#include <juce_graphics/juce_graphics.h>
#include <type_traits>

namespace Shifted
{
    inline juce::PropertiesFile::Options settingsOptions()
    {
        juce::PropertiesFile::Options o;
        o.applicationName     = "Shifted";
        o.filenameSuffix      = ".settings";
        o.folderName          = "Shifted";
        o.osxLibrarySubFolder = "Application Support";
        o.storageFormat       = juce::PropertiesFile::storeAsXML;
        return o;
    }

    using SharedSettings = juce::PropertiesFile* (*)();
    inline SharedSettings& sharedSettings()
    {
        static SharedSettings f = nullptr;
        return f;
    }

    // Einstellungen lesen oder aendern (immer hierueber, nie direkt in eine eigene PropertiesFile)
    template <typename Use>
    auto useSettings (Use&& use, bool save)
    {
        if (auto get = sharedSettings())
            if (auto* shared = get())
            {
                if constexpr (std::is_void_v<decltype (use (*shared))>)
                {
                    use (*shared);
                    if (save) shared->saveIfNeeded();
                    return;
                }
                else
                {
                    auto r = use (*shared);
                    if (save) shared->saveIfNeeded();
                    return r;
                }
            }

        juce::PropertiesFile f (settingsOptions());
        if constexpr (std::is_void_v<decltype (use (f))>)
        {
            use (f);
            if (save) f.saveIfNeeded();
        }
        else
        {
            auto r = use (f);
            if (save) f.saveIfNeeded();
            return r;
        }
    }

    // Automatische Update-Pruefung beim Oeffnen: standardmaessig AUS (wie RoutedMidi und Drummed).
    // Auch eingeschaltet wird nur geprueft und ein Hinweis gezeigt, nie automatisch geladen oder installiert.
    inline bool autoUpdateEnabled()
    {
        return useSettings ([] (juce::PropertiesFile& p) { return p.getBoolValue ("autoUpdate", false); }, false);
    }

    inline void setAutoUpdateEnabled (bool enabled)
    {
        useSettings ([enabled] (juce::PropertiesFile& p) { p.setValue ("autoUpdate", enabled); }, true);
    }

    // Fenstergroesse (Mausrad-Zoom, Ziehen an der Ecke), bleibt ueber Neustarts erhalten.
    // Grenzen und Startgroesse nach Regelwerk: 420 x 320 bis 4096 x 1600, Start 1180 x 680.
    inline juce::Point<int> savedWindowSize()
    {
        return useSettings ([] (juce::PropertiesFile& p)
        {
            return juce::Point<int> (juce::jlimit (420, 4096, p.getIntValue ("windowW", 1180)),
                                     juce::jlimit (320, 1600, p.getIntValue ("windowH", 680)));
        }, false);
    }

    inline void setSavedWindowSize (int w, int h)
    {
        useSettings ([w, h] (juce::PropertiesFile& p) { p.setValue ("windowW", w); p.setValue ("windowH", h); }, true);
    }
}
