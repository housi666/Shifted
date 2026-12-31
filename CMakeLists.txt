# Shifted v0.0.2.7 · Build 10 · 2026-12-30 · Pre-Alpha
# Aufbau wie Drummed und Shuttered (JUCE 8.0.4, VST3 + Standalone, Windows).
cmake_minimum_required(VERSION 3.24)

# C++-Laufzeit fest einbauen -> Benutzer brauchen kein Visual C++ Redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# =====================================================================
#  VERSION: vier Zahlen X.Y.Z.R (Versionsregel Shifted):
#    - die letzten beiden Zahlen erhoeht Claude automatisch, die ersten beiden bestimmt Housi
#  BUILD: fortlaufend von Hand hochzaehlen (Regelwerk, keine Zeitstempel)
# =====================================================================
project(Shifted VERSION 0.0.2.7)
set(SHIFTED_BUILD 10)
set(SHIFTED_PHASE PreAlpha)

message(STATUS "Shifted v${PROJECT_VERSION} ${SHIFTED_PHASE} (Build ${SHIFTED_BUILD})")

configure_file(Source/Version.h.in "${CMAKE_CURRENT_BINARY_DIR}/generated/Version.h" @ONLY)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# JUCE wird beim ersten Build automatisch von GitHub geladen (wie bei den anderen Plugins)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    ON
)
FetchContent_MakeAvailable(JUCE)

# Pitch-Engine: Signalsmith Stretch (MIT-Lizenz, Geraint Luff / Signalsmith Audio), laedt signalsmith-linear selbst nach
FetchContent_Declare(
    signalsmith-stretch
    GIT_REPOSITORY https://github.com/Signalsmith-Audio/signalsmith-stretch.git
    GIT_TAG        1.4.0
    GIT_SHALLOW    ON
)
FetchContent_MakeAvailable(signalsmith-stretch)

juce_add_plugin(Shifted
    COMPANY_NAME              "Housi Guntern"
    BUNDLE_ID                 "com.housiguntern.shifted"
    COMPANY_COPYRIGHT         "(c) Housi Guntern - Instagram / TikTok @housi_666"
    COMPANY_WEBSITE           "https://github.com/housi666/Shifted"
    PLUGIN_MANUFACTURER_CODE  Hous
    PLUGIN_CODE               Shft
    FORMATS                   VST3 Standalone
    PRODUCT_NAME              "Shifted"
    ICON_BIG                  "Shifted-Icon.svg"         # Programm-Icon (SD aus "Shifted Schriftzug und Icon.svg", F4)
    VERSION                   ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}.${PROJECT_VERSION_PATCH}   # JUCE kennt nur drei Zahlen
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    IS_MIDI_EFFECT            FALSE
    COPY_PLUGIN_AFTER_BUILD   FALSE
    VST3_CATEGORIES           Fx Pitch Shift
)

# JUCE erzeugt die Dateiversion (Eigenschaften > Details) sonst nur neu, wenn sich das Icon aendert (Vorbild Shuttered, 31.12.2026).
# Hinweis: Die Dateiversion zeigt nur drei Zahlen (z. B. 0.0.2), die vierte Zahl kennt JUCE nicht.
if(WIN32)
    get_target_property(SHIFTED_INFO_FILE Shifted JUCE_INFO_FILE)
    get_target_property(SHIFTED_GEN_DIR Shifted JUCE_GENERATED_SOURCES_DIRECTORY)
    add_custom_command(OUTPUT "${SHIFTED_GEN_DIR}/Shifted_resources.rc" APPEND DEPENDS "${SHIFTED_INFO_FILE}")
endif()

# Schriften liegen gemeinsam fuer alle Plugins in "Claude Plugins\Fonts" (eine Ebene ueber dem Projektordner).
# Texte der Fenster (UTF-8, direkt im Projektordner, von Housi bearbeitbar): Tipps, Rechtstexte, Changelog im Programm.
juce_add_binary_data(ShiftedData SOURCES
    ../Fonts/Inter-Regular.ttf
    ../Fonts/Inter-Bold.ttf
    ../Fonts/RussoOne-Regular.ttf
    Tipps.txt
    Rechtstexte.txt
    ChangelogProgramm.txt
    "Shifted Schriftzug und Icon.svg"   # Schriftzug von Housi (Kopie aus ..\Logos\Shifted.svg)
)

target_sources(Shifted PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_include_directories(Shifted PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}/generated"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
)

target_compile_definitions(Shifted PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(Shifted
    PRIVATE
        ShiftedData
        signalsmith-stretch
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_cryptography
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
