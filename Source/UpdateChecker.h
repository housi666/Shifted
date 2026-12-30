// Shifted v0.0.2.5 · Build 8 · 2026-12-30 · Pre-Alpha (aus Drummed übernommen)
// Update-Pruefung (aus RoutedMidi): liest das neueste GitHub-Release von housi666/Shifted.
// Version aus dem Dateinamen der Setup-Datei (Shifted-Setup-v0.0.2.0-Build18.exe), sonst aus dem Tag.
// Es wird nichts automatisch heruntergeladen oder ausgefuehrt.
#pragma once

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <array>
#include <functional>
#include "Version.h"
#include "Umlaut.h"

namespace Shifted
{
    inline juce::String releasesPage() { return "https://github.com/housi666/Shifted/releases"; }

    struct UpdateInfo
    {
        bool ok = false;      // Abfrage erfolgreich
        bool newer = false;   // neuere Version auf GitHub vorhanden
        juce::String latest;  // z. B. "0.0.3.0"
        juce::String url;     // Release-Seite
        juce::String error;   // Fehlertext, wenn ok == false
        juce::String downloadUrl, assetName, sha256;  // Setup-Datei im Release (leer, wenn keine gefunden)
        juce::int64 size = 0;
    };

    // Vergleicht Versionen X.Y.Z.R (fuehrendes "v" wird ignoriert)
    inline bool isNewerVersion (const juce::String& latest, const juce::String& current)
    {
        auto parse = [] (juce::String s)
        {
            s = s.trimCharactersAtStart ("vV").trim();
            juce::StringArray parts;
            parts.addTokens (s, ".", "");
            std::array<int, 4> v { 0, 0, 0, 0 };
            for (int i = 0; i < 4 && i < parts.size(); ++i)
                v[(size_t) i] = parts[i].getIntValue();
            return v;
        };
        return parse (latest) > parse (current);
    }

    inline UpdateInfo fetchLatestRelease()
    {
        UpdateInfo info;
        juce::URL url ("https://api.github.com/repos/housi666/Shifted/releases/latest");
        auto options = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                           .withConnectionTimeoutMs (8000)
                           .withExtraHeaders ("Accept: application/vnd.github+json\nUser-Agent: Shifted\n");

        std::unique_ptr<juce::InputStream> stream (url.createInputStream (options));
        if (stream == nullptr)
        {
            info.error = "Keine Verbindung zu GitHub";
            return info;
        }

        const auto json = juce::JSON::parse (stream->readEntireStreamAsString());
        const auto tag = json.getProperty ("tag_name", {}).toString();
        if (json.getProperty ("html_url", {}).toString().isEmpty())
        {
            info.error = "Noch kein Release auf GitHub";
            return info;
        }

        juce::String best;
        UpdateInfo asset;
        if (auto* assets = json.getProperty ("assets", {}).getArray())
            for (const auto& a : *assets)
            {
                const auto name = a.getProperty ("name", {}).toString();
                const int at = name.indexOf ("-v");
                if (! name.endsWithIgnoreCase (".exe") || at < 0)
                    continue;

                const auto ver = name.substring (at + 2).upToFirstOccurrenceOf ("-", false, false);
                if (ver.containsOnly ("0123456789.") && ver.contains (".")
                    && (best.isEmpty() || isNewerVersion (ver, best)))
                {
                    best = ver;
                    asset.assetName = name;
                    asset.downloadUrl = a.getProperty ("browser_download_url", {}).toString();
                    asset.sha256 = a.getProperty ("digest", {}).toString().fromFirstOccurrenceOf ("sha256:", false, true);
                    asset.size = (juce::int64) a.getProperty ("size", 0);
                }
            }

        info.ok = true;
        info.downloadUrl = asset.downloadUrl;
        info.assetName = asset.assetName;
        info.sha256 = asset.sha256;
        info.size = asset.size;
        info.latest = best.isNotEmpty() ? best : tag.trimCharactersAtStart ("vV");
        info.url = json.getProperty ("html_url", {}).toString();
        if (info.url.isEmpty())
            info.url = releasesPage();
        return info;
    }

    // Laeuft in einem Hintergrund-Thread. Das Ergebnis kommt im Message-Thread an.
    class UpdateChecker : private juce::Thread
    {
    public:
        std::function<void (UpdateInfo)> onResult;

        UpdateChecker() : juce::Thread ("Shifted Update-Check") {}
        ~UpdateChecker() override { stopThread (10000); }

        void start()
        {
            if (! isThreadRunning())
                startThread();
        }

    private:
        void run() override
        {
            auto info = fetchLatestRelease();
            // Testschalter (nur zum Testen, Umgebungsvariable SHIFTED_UPDATE_TEST): "alt" = tut so, als waere v0.0.0.0
            // installiert, "falsch" = erwartet eine falsche Pruefsumme. Ohne die Variable aendert sich nichts.
            const auto test = juce::SystemStats::getEnvironmentVariable ("SHIFTED_UPDATE_TEST", {});
            const juce::String installed = test.contains ("alt") ? juce::String ("0.0.0.0") : juce::String (SHIFTED_VERSION);
            if (test.contains ("falsch") && info.sha256.isNotEmpty())
                info.sha256 = juce::String::repeatedString ("0", 64);
            info.newer = info.ok && isNewerVersion (info.latest, installed);

            auto cb = onResult;
            juce::MessageManager::callAsync ([cb, info]
            {
                if (cb)
                    cb (info);
            });
        }
    };
}
