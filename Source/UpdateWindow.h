// Shifted v0.0.2.5 · Build 8 · 2026-12-30 · Pre-Alpha (aus Drummed übernommen)
// Update-Fenster (Einstellung "automatisch pruefen", Knopf "Update suchen") und Download-Fenster.
// Aus RoutedMidi uebernommen. Regelwerk: neuestes GitHub-Release, nie automatisch laden oder installieren,
// SHA-256-Pruefung, "Installieren" erst nach geprueftem Download. Benutzerdaten in %APPDATA% bleiben.
// Ab v0.0.2.5 laedt Shifted das Setup wieder selbst (Housi 30.12.2026), der Browser ist nur noch Ausweg bei einer Sperre.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_cryptography/juce_cryptography.h>
#include <atomic>
#include "Dialogs.h"
#include "Settings.h"
#include "UpdateChecker.h"
#include "Umlaut.h"

namespace Shifted
{
    // Download-Ordner des Benutzers (auch wenn verschoben): Registry "User Shell Folders", sonst %USERPROFILE%\Downloads
    inline juce::File downloadsFolder()
    {
        const auto home = juce::File::getSpecialLocation (juce::File::userHomeDirectory);
       #if JUCE_WINDOWS
        auto v = juce::WindowsRegistry::getValue ("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\"
                                                  "User Shell Folders\\{374DE290-123F-4565-9164-39C4925E467B}");
        if (v.isNotEmpty())
        {
            v = v.replace ("%USERPROFILE%", home.getFullPathName(), true);
            const juce::File f (v);
            if (f.isDirectory())
                return f;
        }
       #endif
        return home.getChildFile ("Downloads");
    }

    // Update im Plugin herunterladen (Housi, 30.12.2026, P29; Vorbild RoutedMidi\Source\DownloadWindow.h):
    // Download mit Fortschritt und Abbruch nach %TEMP%\Shifted-Update, danach Groesse und SHA-256 pruefen, erst dann
    // "Installieren" freigeben, vor dem Start nochmals pruefen. Nie automatisch laden oder installieren.
    // Windows-Sicherheit kann das Setup sperren oder entfernen (Fehlalarm Contebrew.A!ml bei Drummed, 13.12.2026). Dann klare
    // Meldung und "Im Browser laden" als Ausweg, nur auf Klick. Der Schutz wird nicht umgangen.
    class Downloader : public juce::Thread
    {
    public:
        enum State { idle, running, done, failed, cancelled };

        Downloader() : juce::Thread ("Shifted Download") {}
        ~Downloader() override { stopThread (10000); }

        void begin (const UpdateInfo& i, const juce::File& t)
        {
            info = i;
            target = t;
            received = 0;
            total = info.size;
            state = running;
            startThread();
        }

        std::atomic<juce::int64> received { 0 }, total { 0 };
        std::atomic<int> state { idle };
        juce::String error;                                       // nur lesen, wenn state == failed

    private:
        void fail (const juce::String& e)
        {
            error = e;
            state = failed;
        }

        void run() override
        {
            auto options = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                               .withConnectionTimeoutMs (15000)
                               .withNumRedirectsToFollow (8)
                               .withExtraHeaders ("User-Agent: Shifted\n");

            std::unique_ptr<juce::InputStream> in (juce::URL (info.downloadUrl).createInputStream (options));
            if (in == nullptr)
                return fail ("Keine Verbindung zu GitHub");

            const auto len = in->getTotalLength();
            if (len > 0)
                total = len;

            target.deleteFile();
            {
                juce::FileOutputStream out (target);
                if (out.failedToOpen())
                    return fail (de ("Setup konnte nicht gespeichert werden (gesperrt?)"));

                std::vector<char> buf (64 * 1024);
                while (! threadShouldExit())
                {
                    const int n = in->read (buf.data(), (int) buf.size());
                    if (n < 0)
                        return fail ("Download unterbrochen");
                    if (n == 0)
                        break;
                    if (! out.write (buf.data(), (size_t) n))
                        return fail ("Schreiben fehlgeschlagen (Speicher voll?)");
                    received += n;
                }
                out.flush();
            }

            if (threadShouldExit())
            {
                target.deleteFile();                              // abgebrochen: halbe Datei weg
                state = cancelled;
                return;
            }
            state = done;
        }

        UpdateInfo info;
        juce::File target;
    };

    class DownloadPanel : public DialogPanel, private juce::Timer
    {
    public:
        explicit DownloadPanel (const UpdateInfo& i) : info (i), bar (progress)
        {
            setSize (480, 300);
            styleTitle (title, "UPDATE " + info.latest + " HERUNTERLADEN");

            state.setFont (displayFont (28.0f));
            state.setColour (juce::Label::textColourId, accent);
            state.setJustificationType (juce::Justification::centred);

            status.setFont (interFont (13.0f));
            status.setColour (juce::Label::textColourId, dimCol);
            status.setJustificationType (juce::Justification::centred);

            bar.setPercentageDisplay (false);
            bar.setColour (juce::ProgressBar::foregroundColourId, accent);
            bar.setColour (juce::ProgressBar::backgroundColourId, juce::Colour (0xff0e1116));

            closeButton.onClick = [this]
            {
                if (downloader.state.load() == Downloader::running)
                {
                    downloader.stopThread (10000);                // Abbruch: Thread loescht die halbe Datei
                    stopTimer();
                    state.setText ("ABGEBROCHEN", juce::dontSendNotification);
                    setStatus ("Download abgebrochen, nichts installiert.", false);
                    closeButton.setButtonText ("Schliessen");
                    return;
                }
                if (auto* w = findParentComponentOfClass<juce::DialogWindow>())
                    w->exitModalState (0);
            };
            installButton.onClick = [this]
            {
                if (! check (target))                                  // kurz vor dem Start nochmals pruefen
                    return;
                setStatus ("Installation gestartet - folge dem Installationsfenster", false);
                installButton.setEnabled (false);
                if (! target.startAsProcess())
                    blocked (de ("Setup l\xc3\xa4sst sich nicht starten (Windows-Sicherheit?)."));
            };
            installButton.setEnabled (false);   // erst klickbar, wenn die Datei geladen und geprueft ist
            browserButton.onClick = [this] { openBrowser(); };
            chooseButton.onClick = [this] { chooseFile(); };

            browserButton.setTooltip ("Ausweg, falls Windows-Sicherheit das Setup sperrt: Download im Standard-Browser");
            chooseButton.setTooltip (de ("Setup von Hand w\xc3\xa4hlen, z. B. aus dem Download-Ordner"));
            installButton.setTooltip (de ("Startet das gepr\xc3\xbc" "fte Setup. Vorher Reaper speichern und schliessen."));

            for (auto* c : std::initializer_list<juce::Component*> { &title, &state, &bar, &status, &browserButton, &chooseButton, &installButton, &closeButton })
                addAndMakeVisible (c);
            browserButton.setVisible (false);   // Ausweg nur nach einem Fehler
            chooseButton.setVisible (false);

            if (info.sha256.isEmpty())
            {
                state.setText ("FEHLER", juce::dontSendNotification);
                setStatus (de ("Keine Pr\xc3\xbc" "fsumme im Release - Update auf GitHub von Hand laden."), true);
                closeButton.setButtonText ("Schliessen");
                return;
            }

            target = juce::File::getSpecialLocation (juce::File::tempDirectory)
                         .getChildFile ("Shifted-Update").getChildFile (info.assetName);
            target.getParentDirectory().createDirectory();
            state.setText ("0 %", juce::dontSendNotification);
            setStatus ("Lade " + info.assetName + " von GitHub ...", false);
            downloader.begin (info, target);
            startTimerHz (20);
        }

        ~DownloadPanel() override
        {
            stopTimer();
            downloader.stopThread (10000);
        }

        void resized() override
        {
            auto a = getLocalBounds().reduced (20);
            title.setBounds (a.removeFromTop (30));
            state.setBounds (a.removeFromTop (40));
            bar.setBounds (a.removeFromTop (14).reduced (10, 0));
            a.removeFromTop (6);
            status.setBounds (a.removeFromTop (46));
            auto row2 = a.removeFromBottom (38);
            a.removeFromBottom (8);
            auto row1 = a.removeFromBottom (38);
            browserButton.setBounds (row1.removeFromLeft (row1.getWidth() / 2 - 4));
            row1.removeFromLeft (8);
            chooseButton.setBounds (row1);
            closeButton.setBounds (row2.removeFromRight (130));
            row2.removeFromRight (8);
            installButton.setBounds (row2);
        }

    private:
        void setStatus (const juce::String& text, bool error)
        {
            status.setColour (juce::Label::textColourId, error ? juce::Colour (0xffff4a4a) : dimCol);
            status.setText (text, juce::dontSendNotification);
        }

        // Fehler: Meldung zeigen und den Ausweg ueber den Browser anbieten (nur auf Klick)
        void blocked (const juce::String& why)
        {
            state.setText ("BLOCKIERT", juce::dontSendNotification);
            setStatus (why + de (" Schutzverlauf pr\xc3\xbc" "fen oder \xc2\xabIm Browser laden\xc2\xbb w\xc3\xa4hlen."), true);
            installButton.setEnabled (false);
            browserButton.setVisible (true);
            chooseButton.setVisible (true);
            closeButton.setButtonText ("Schliessen");
        }

        void openBrowser()
        {
            juce::URL (info.downloadUrl).launchInDefaultBrowser();
            browserMode = true;
            state.setText ("BROWSER", juce::dontSendNotification);
            setStatus (de ("Der Browser l\xc3\xa4" "dt ") + info.assetName
                         + de (" in den Download-Ordner. Shifted findet die Datei dort und pr\xc3\xbc" "ft sie."), false);
            startTimerHz (2);
        }

        void chooseFile()
        {
            chooser = std::make_unique<juce::FileChooser> (de ("Setup w\xc3\xa4hlen"), downloadsFolder(), "*.exe");
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                  [safe = juce::Component::SafePointer<DownloadPanel> (this)] (const juce::FileChooser& fc)
                                  {
                                      if (safe != nullptr && fc.getResult().existsAsFile())
                                          safe->check (fc.getResult());
                                  });
        }

        // Datei pruefen: Groesse und SHA-256 wie im Release. Gibt true zurueck, wenn sie passt (dann Installieren frei)
        bool check (const juce::File& f)
        {
            juce::FileInputStream fis (f);
            if (! f.existsAsFile() || ! fis.openedOk())
            {
                blocked (de ("Setup ist weg oder l\xc3\xa4sst sich nicht lesen (Windows-Sicherheit?)."));
                return false;
            }
            if (info.size > 0 && f.getSize() != info.size)
            {
                state.setText ("FALSCH", juce::dontSendNotification);
                setStatus (de ("Gr\xc3\xb6sse stimmt nicht: ") + f.getFileName() + de (" - nicht installieren."), true);
                installButton.setEnabled (false);
                closeButton.setButtonText ("Schliessen");
                return false;
            }
            const auto hash = juce::SHA256 (fis).toHexString();
            if (! hash.equalsIgnoreCase (info.sha256.trim()))
            {
                state.setText ("FALSCH", juce::dontSendNotification);
                setStatus (de ("Pr\xc3\xbc" "fsumme stimmt nicht: ") + f.getFileName() + de (" - nicht installieren."), true);
                installButton.setEnabled (false);
                closeButton.setButtonText ("Schliessen");
                return false;
            }
            stopTimer();
            target = f;
            progress = 1.0;
            state.setText (de ("GEPR\xc3\x9c" "FT"), juce::dontSendNotification);
            setStatus (f.getFileName() + de (" ist gepr\xc3\xbc" "ft. Vor der Installation Reaper speichern und schliessen."), false);
            installButton.setEnabled (true);
            closeButton.setButtonText ("Schliessen");
            return true;
        }

        void timerCallback() override
        {
            if (browserMode)
            {
                watchDownloads();
                return;
            }

            const auto rec = downloader.received.load();
            const auto tot = downloader.total.load();
            const int st = downloader.state.load();

            if (st == Downloader::failed)
            {
                stopTimer();
                blocked (downloader.error + ".");
                return;
            }

            progress = tot > 0 ? juce::jlimit (0.0, 1.0, (double) rec / (double) tot) : -1.0;
            state.setText (juce::String (tot > 0 ? (int) (progress * 100.0) : 0) + " %", juce::dontSendNotification);
            setStatus (juce::String ((double) rec / 1048576.0, 1) + " von " + juce::String ((double) tot / 1048576.0, 1) + " MB", false);

            if (st == Downloader::done)
            {
                stopTimer();
                if (! check (target) && target.existsAsFile())
                    target.deleteFile();                          // falsche Datei aus dem eigenen Temp-Ordner verwerfen
            }
        }

        // Browser-Weg: Download-Ordner beobachten (auch "Name (1).exe"), fertig geladen (Groesse passt)
        void watchDownloads()
        {
            const auto base = info.assetName.upToLastOccurrenceOf (".", false, true);
            for (const auto& f : downloadsFolder().findChildFiles (juce::File::findFiles, false, base + "*.exe"))
            {
                if (info.size > 0 && f.getSize() != info.size)
                    continue;
                const auto key = f.getFullPathName() + "|" + juce::String (f.getLastModificationTime().toMilliseconds());
                if (key == lastChecked)
                    continue;
                lastChecked = key;
                if (check (f))
                    return;
            }
        }

        UpdateInfo info;
        juce::File target;
        juce::String lastChecked;
        bool browserMode = false;
        double progress = 0.0;
        std::unique_ptr<juce::FileChooser> chooser;
        juce::Label title, state, status;
        juce::ProgressBar bar;
        DisplayButton browserButton { "Im Browser laden", colAusgabe };
        DisplayButton chooseButton { de ("Datei w\xc3\xa4hlen"), colInfo };
        DisplayButton installButton { "Installieren", colTransport };
        DisplayButton closeButton { "Abbrechen", colPinsel };
        Downloader downloader;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DownloadPanel)
    };

    // Ohne passende Setup-Datei im Release wird die Release-Seite im Browser geoeffnet
    inline void openDownloadWindow (const UpdateInfo& info)
    {
        static juce::Component::SafePointer<juce::DialogWindow> window;
        if (info.downloadUrl.isEmpty())
        {
            juce::URL (info.url.isNotEmpty() ? info.url : releasesPage()).launchInDefaultBrowser();
            return;
        }
        openDialog (window, new DownloadPanel (info), "Update herunterladen", false, false);
    }

    // Update-Fenster: automatische Pruefung ein/aus, Update suchen, Herunterladen
    class UpdatePanel : public DialogPanel
    {
    public:
        UpdatePanel()
        {
            setSize (420, 330);
            styleTitle (title, "UPDATE");

            autoToggle.setClickingTogglesState (true);
            autoToggle.setToggleState (autoUpdateEnabled(), juce::dontSendNotification);
            refreshToggleText();
            autoToggle.onClick = [this]
            {
                setAutoUpdateEnabled (autoToggle.getToggleState());
                refreshToggleText();
            };

            hint.setText (de ("Automatisch: beim \xc3\x96" "ffnen wird nur gepr\xc3\xbc" "ft und unten links ein Hinweis gezeigt. "
                              "Es wird nie automatisch heruntergeladen oder installiert. Deine Einstellungen bleiben beim Update erhalten."),
                          juce::dontSendNotification);
            styleText (hint);

            current.setText ("Installiert: Version " + juce::String (SHIFTED_VERSION) + "  " + middot() + "  Build " + SHIFTED_BUILD,
                             juce::dontSendNotification);
            styleText (current);
            current.setColour (juce::Label::textColourId, textCol);

            result.setFont (interFont (13.0f, true));
            result.setColour (juce::Label::textColourId, textCol);

            checkButton.onClick = [this]
            {
                result.setText (de ("Pr\xc3\xbc" "fe auf Updates ..."), juce::dontSendNotification);
                downloadButton.setVisible (false);
                checker.start();
            };
            downloadButton.onClick = [this] { openDownloadWindow (lastInfo); };
            downloadButton.setVisible (false);

            checker.onResult = [safe = juce::Component::SafePointer<UpdatePanel> (this)] (UpdateInfo info)
            {
                if (safe == nullptr)
                    return;
                if (! info.ok)
                    safe->result.setText (info.error, juce::dontSendNotification);
                else if (info.newer)
                {
                    safe->lastInfo = info;
                    safe->result.setText ("Neue Version " + info.latest + de (" verf\xc3\xbcgbar"), juce::dontSendNotification);
                    safe->downloadButton.setVisible (true);
                }
                else
                    safe->result.setText ("Version " + juce::String (SHIFTED_VERSION) + " ist die neueste", juce::dontSendNotification);
            };

            for (auto* c : std::initializer_list<juce::Component*> { &title, &current, &autoToggle, &hint, &checkButton, &result, &downloadButton })
                addAndMakeVisible (c);
        }

        void resized() override
        {
            auto a = getLocalBounds().reduced (20);
            title.setBounds (a.removeFromTop (30));
            current.setBounds (a.removeFromTop (22));
            a.removeFromTop (8);
            autoToggle.setBounds (a.removeFromTop (38));
            a.removeFromTop (6);
            hint.setBounds (a.removeFromTop (66));
            auto row = a.removeFromTop (38);
            checkButton.setBounds (row.removeFromLeft (180));
            row.removeFromLeft (8);
            downloadButton.setBounds (row.removeFromLeft (180));
            a.removeFromTop (8);
            result.setBounds (a.removeFromTop (24));
        }

    private:
        void refreshToggleText()
        {
            autoToggle.setButtonText (autoToggle.getToggleState() ? de ("Automatisch pr\xc3\xbc" "fen: ein")
                                                                  : de ("Automatisch pr\xc3\xbc" "fen: aus"));
        }

        juce::Label title, current, hint, result;
        DisplayButton autoToggle { "", colInfo };
        DisplayButton checkButton { "Update suchen", colAnsicht };
        DisplayButton downloadButton { "Herunterladen", colAusgabe };
        UpdateInfo lastInfo;
        UpdateChecker checker;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UpdatePanel)
    };

    inline void openUpdateWindow()
    {
        static juce::Component::SafePointer<juce::DialogWindow> window;
        openDialog (window, new UpdatePanel(), "Update", false);
    }
}
