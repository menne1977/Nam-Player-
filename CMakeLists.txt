cmake_minimum_required(VERSION 3.22)

# Vor project() setzen, sonst greift das Mindest-macOS nicht (Big Sur 11 bis aktuell)
if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
endif()

project(NamPlayer VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(MSVC)
    # Statische Runtime: kein separates VC-Redist noetig
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

option(DTM_BUILD_STANDALONE "Standalone-App bauen" ON)
# ASIO wird automatisch aktiviert, sobald das Steinberg-SDK gefunden wird (siehe unten).
set(DTM_ASIO_SDK_DIR "" CACHE PATH "Pfad zum Steinberg ASIO SDK (Ordner mit 'common'), leer = automatisch suchen")
option(DTM_DISABLE_ASIO "ASIO trotz gefundenem SDK abschalten" OFF)

# ---------------------------------------------------------------- JUCE
set(DTM_JUCE_DIR "" CACHE PATH "Lokaler JUCE-Ordner (leer = automatisch herunterladen)")
if(DTM_JUCE_DIR)
    add_subdirectory(${DTM_JUCE_DIR} ${CMAKE_BINARY_DIR}/JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.15
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()

# Windows: rpcndr.h definiert "small" als Makro (= char). JUCE benutzt "small" als
# Aufzaehlungswert in juce_PushNotifications.h -> Kompilierfehler C2144 unter MSVC.
# Wir benennen den Wert in der heruntergeladenen Kopie um (nur wenn noetig).
if(juce_SOURCE_DIR)
    set(_pn_file "${juce_SOURCE_DIR}/modules/juce_gui_extra/misc/juce_PushNotifications.h")
    if(EXISTS "${_pn_file}")
        file(READ "${_pn_file}" _pn_old)
        string(REGEX REPLACE "([^A-Za-z_])small([^A-Za-z_])" "\\1smallIcon\\2" _pn_new "${_pn_old}")
        if(NOT _pn_new STREQUAL _pn_old)
            file(WRITE "${_pn_file}" "${_pn_new}")
            message(STATUS "JUCE: juce_PushNotifications.h fuer MSVC angepasst")
        endif()
    endif()
endif()

# ---------------------------------------------------------------- NAM core
set(NAM_DIR ${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/NAM)
file(GLOB AIRWINDOWS_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/Source/Airwindows/gen/*.cpp)
file(GLOB NAM_SOURCES ${NAM_DIR}/NAM/*.cpp ${NAM_DIR}/NAM/wavenet/*.cpp)
# OBJECT-Bibliothek: statische Registrierungen der NAM-Architekturen duerfen nicht wegoptimiert werden
add_library(nam_core OBJECT ${NAM_SOURCES})
target_include_directories(nam_core PUBLIC
    ${NAM_DIR}
    ${NAM_DIR}/NAM
    ${NAM_DIR}/Dependencies/eigen
    ${NAM_DIR}/Dependencies/nlohmann
    ${NAM_DIR}/Dependencies/AudioDSPTools)
target_compile_definitions(nam_core PUBLIC NAM_SAMPLE_FLOAT=1 EIGEN_MPL2_ONLY=1)
if(MSVC)
    # /O2 nur ausserhalb von Debug (in Debug kollidiert es mit /RTC1, Fehler D8016)
    target_compile_options(nam_core PRIVATE /bigobj /W0 /utf-8 $<$<NOT:$<CONFIG:Debug>>:/O2>)
    target_compile_definitions(nam_core PUBLIC NOMINMAX=1 _USE_MATH_DEFINES=1)
else()
    target_compile_options(nam_core PRIVATE -w -O3)
endif()

# ---------------------------------------------------------------- Fonts
juce_add_binary_data(NamPlayerData SOURCES
    Resources/Fonts/BarlowCondensed-SemiBold.ttf
    Resources/Fonts/BarlowCondensed-Bold.ttf
    Resources/Fonts/Barlow-Regular.ttf
    Resources/Fonts/Barlow-SemiBold.ttf
    "Resources/Effekte/Fat Fuzz.dtmeff"
    "Resources/Effekte/Green Overdrive.dtmeff"
    "Resources/Effekte/Tape Echo.dtmeff"
    "Resources/Effekte/Vintage Tremolo.dtmeff"
    "Resources/Effekte/Funk Auto-Wah.dtmeff"
    "Resources/Effekte/Pedal-Wah (Expression).dtmeff"
    "Resources/Effekte/Oktav-Fuzz.dtmeff"
    "Resources/Effekte/Lo-Fi Radio.dtmeff"
    "Resources/Effekte/Vorlage - Mein Effekt.dtmeff")

# ---------------------------------------------------------------- Sources
set(DTM_SOURCES
    Source/Core/BlockRegistry.cpp
    Source/Core/Chain.cpp
    Source/Core/FactoryPresets.cpp
    Source/Core/PresetManager.cpp
    Source/Core/MidiMapper.cpp
    Source/Core/EffectScript.cpp
    Source/DSP/CustomBlock.cpp
    Source/DSP/AirwindowsBlock.cpp
    ${AIRWINDOWS_SOURCES}
    Source/DSP/MatchEqBlock.cpp
    Source/DSP/IrBank.cpp
    Source/Core/SplitRack.cpp
    Source/UI/SplitPanel.cpp
    Source/UI/PluginManagerWindow.cpp
    Source/UI/Tone3000Window.cpp
    Source/UI/SplitPatchBay.cpp
    Source/UI/UiSettings.cpp
    Source/UI/ColourWindow.cpp
    Source/UI/SplashScreen.cpp
    Source/DSP/StudioBlocks.cpp
    Source/DSP/DriveBlocks.cpp
    Source/DSP/PedalBlocks.cpp
    Source/DSP/NamBlock.cpp
    Source/DSP/PluginHostBlock.cpp
    Source/DSP/TimeBlocks.cpp
    Source/PluginProcessor.cpp
    Source/UI/LookAndFeel.cpp
    Source/UI/ChainView.cpp
    Source/UI/BlockEditor.cpp
    Source/UI/HeaderBar.cpp
    Source/UI/Overlays.cpp
    Source/UI/BackingWindow.cpp
    Source/UI/TracksWindow.cpp
    Source/PluginEditor.cpp
    Source/StandaloneApp.cpp)

set(DTM_DEFINES
    JUCE_USE_CURL=0
    JUCE_USE_MP3AUDIOFORMAT=1
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_PLUGINHOST_VST3=1
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_PUSH_NOTIFICATIONS=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_STRICT_REFCOUNTEDPOINTER=1)

# Eingebetteter Browser fuer YouTube: macOS = WKWebView, Windows = WebView2 (NuGet-Paket noetig)
set(DTM_NEEDS_WEBVIEW2 FALSE)
if(APPLE)
    list(APPEND DTM_DEFINES JUCE_PLUGINHOST_AU=1 JUCE_WEB_BROWSER=1)
elseif(WIN32)
    if(DEFINED JUCE_WEBVIEW2_PACKAGE_LOCATION)
        set(_wv2_root "${JUCE_WEBVIEW2_PACKAGE_LOCATION}")
    else()
        set(_wv2_root "$ENV{USERPROFILE}/AppData/Local/PackageManagement/NuGet/Packages")
    endif()
    file(GLOB _wv2_found "${_wv2_root}/Microsoft.Web.WebView2*")
    if(_wv2_found)
        message(STATUS "WebView2 gefunden: eingebettetes YouTube-Fenster aktiv")
        set(DTM_NEEDS_WEBVIEW2 TRUE)
        list(APPEND DTM_DEFINES JUCE_WEB_BROWSER=1 JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1 JUCE_USE_WINDOWS_MEDIA_FORMAT=1)
    else()
        message(STATUS "WebView2 nicht gefunden: YouTube oeffnet im Standard-Browser")
        list(APPEND DTM_DEFINES JUCE_WEB_BROWSER=0 JUCE_USE_WINDOWS_MEDIA_FORMAT=1)
    endif()
else()
    list(APPEND DTM_DEFINES JUCE_WEB_BROWSER=0)
endif()

if(UNIX AND NOT APPLE)
    # Der Linux-Build dient nur Tests; X11-Erweiterungen werden nicht benoetigt
    list(APPEND DTM_DEFINES JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0
        JUCE_USE_XSHM=0 JUCE_USE_XRENDER=0 JUCE_ALSA=0 JUCE_JACK=0 JUCE_PLUGINHOST_LADSPA=0)
endif()

set(DTM_FORMATS VST3)
if(DTM_BUILD_STANDALONE)
    list(APPEND DTM_FORMATS Standalone)
    list(APPEND DTM_DEFINES JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1)
endif()

juce_add_plugin(NamPlayer
    COMPANY_NAME "DTM"
    COMPANY_WEBSITE "https://example.invalid"
    PRODUCT_NAME "NAM Player"
    BUNDLE_ID "de.dtm.namplayer"
    PLUGIN_MANUFACTURER_CODE Dtmx
    PLUGIN_CODE NmPl
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icon/titan_icon.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icon/titan_icon_256.png"
    FORMATS ${DTM_FORMATS}
    IS_SYNTH FALSE
    NEEDS_WEBVIEW2 ${DTM_NEEDS_WEBVIEW2}
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Distortion
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "NAM Player braucht den Audioeingang fuer deine Gitarre."
    DESCRIPTION "NAM Player - NAM-Modelle laden, verdrahten, Effekte, IR-Loader")

target_sources(NamPlayer PRIVATE ${DTM_SOURCES})
target_include_directories(NamPlayer PRIVATE Source)
target_compile_definitions(NamPlayer PUBLIC ${DTM_DEFINES})

# ---------------------------------------------------------------- ASIO (nur Windows)
# Gesucht wird ein Ordner, der common/iasiodrv.h enthaelt - direkt oder eine Ebene tiefer:
# DTM_ASIO_SDK_DIR, ./asiosdk, Nachbarordner ASIO-SDK, Desktop, C:/ASIO-SDK.
if(WIN32)
    file(TO_CMAKE_PATH "$ENV{USERPROFILE}" _home)
    set(_asio_candidates
        "${DTM_ASIO_SDK_DIR}"
        "${CMAKE_CURRENT_SOURCE_DIR}/asiosdk"
        "${CMAKE_CURRENT_SOURCE_DIR}/../ASIO-SDK"
        "${CMAKE_CURRENT_SOURCE_DIR}/.."
        "${_home}/Desktop/ASIO-SDK"
        "${_home}/Desktop"
        "${_home}/Downloads/ASIO-SDK"
        "C:/ASIO-SDK"
        "C:/asiosdk")
    set(_asio_found "")
    foreach(_c IN LISTS _asio_candidates)
        if(_c AND NOT _asio_found AND IS_DIRECTORY "${_c}")
            if(EXISTS "${_c}/common/iasiodrv.h")
                set(_asio_found "${_c}")
            else()
                file(GLOB _subs LIST_DIRECTORIES true "${_c}/*")
                foreach(_s IN LISTS _subs)
                    if(NOT _asio_found AND IS_DIRECTORY "${_s}" AND EXISTS "${_s}/common/iasiodrv.h")
                        set(_asio_found "${_s}")
                    endif()
                endforeach()
            endif()
        endif()
    endforeach()
    if(_asio_found AND NOT DTM_DISABLE_ASIO)
        get_filename_component(_asio_found "${_asio_found}" ABSOLUTE)
        message(STATUS "ASIO: AKTIV (SDK gefunden in ${_asio_found})")
        target_compile_definitions(NamPlayer PUBLIC JUCE_ASIO=1)
        target_include_directories(NamPlayer PUBLIC "${_asio_found}/common")
    else()
        message(STATUS "ASIO: nicht aktiv - kein SDK gefunden. Den Steinberg-ASIO-SDK-Ordner "
                       "(mit Unterordner 'common') nach C:/ASIO-SDK legen und neu konfigurieren.")
    endif()
endif()

target_link_libraries(NamPlayer
    PRIVATE
        NamPlayerData
        nam_core
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(MSVC)
    # /utf-8: Quelltexte (Umlaute) korrekt einlesen
    target_compile_options(NamPlayer PRIVATE /bigobj /utf-8)
endif()

# Nur Entwicklung (Linux): Bildschirmfotos der Oberflaeche
option(DTM_BUILD_SHOT "Entwicklungs-Werkzeug fuer Bildschirmfotos" OFF)
if(DTM_BUILD_SHOT)
    add_executable(NamShot Tools/shot.cpp)
    target_link_libraries(NamShot PRIVATE NamPlayer NamPlayerData)
    target_include_directories(NamShot PRIVATE $<TARGET_PROPERTY:NamPlayer,INCLUDE_DIRECTORIES>)
    target_compile_definitions(NamShot PRIVATE $<TARGET_PROPERTY:NamPlayer,COMPILE_DEFINITIONS>)
    target_compile_features(NamShot PRIVATE cxx_std_17)

    # Regler-Pruefung: misst, ob jeder Regler hoerbar etwas aendert
    add_executable(NamEffCheck Tools/effcheck.cpp)
    target_link_libraries(NamEffCheck PRIVATE NamPlayer NamPlayerData)
    target_include_directories(NamEffCheck PRIVATE $<TARGET_PROPERTY:NamPlayer,INCLUDE_DIRECTORIES> Source)
    target_compile_definitions(NamEffCheck PRIVATE $<TARGET_PROPERTY:NamPlayer,COMPILE_DEFINITIONS>)
    target_compile_features(NamEffCheck PRIVATE cxx_std_17)
endif()
