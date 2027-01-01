# Batuta 0.2: MIDI to orchestra.
#   Batuta        the instrument on its own track
# Logic first (Audio Units). The other DAWs come in step 7.
cmake_minimum_required(VERSION 3.22)
project(Batuta VERSION 1.86.0 LANGUAGES C CXX)
add_compile_definitions(BATUTA_VERSION="${PROJECT_VERSION}")   # 1.4.9: shown in both windows
if(WIN32)
  add_compile_definitions(_USE_MATH_DEFINES)   # 1.85: M_PI on Windows
  set(BATUTA_WIN_DEFS JUCE_USE_WEBP=0)        # 1.85: Batuta has no WebP images; JUCE's WebP SSE code trips Visual Studio's clang
endif()
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")   # 1.85: Windows: the C++ runtime inside the plugin and the app (every library the same)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_subdirectory(engine)

# Batuta's music engine (no JUCE): tested on its own
add_library(batutacore STATIC Source/core/Model.cpp Source/core/Ideas.cpp Source/core/IdeasWritten.cpp Source/core/Effects.cpp Source/core/Harmony.cpp
  Source/core/MidiIn.cpp Source/core/Arrange.cpp Source/core/Score.cpp Source/core/Shapes.cpp Source/core/MidiOut.cpp Source/core/Checks.cpp Source/core/Demos.cpp Source/core/More.cpp Source/core/Perc.cpp Source/core/Voices.cpp Source/core/Rhythm.cpp Source/core/Magic.cpp)
target_include_directories(batutacore PUBLIC Source)
target_link_libraries(batutacore PUBLIC orchmusic)
set_target_properties(batutacore PROPERTIES POSITION_INDEPENDENT_CODE ON)

add_executable(coretests Tests/coretests.cpp)
target_link_libraries(coretests batutacore)
if(MSVC)
  target_link_options(coretests PRIVATE /STACK:33554432)   # 1.86: the test's main() keeps thousands of checks' data on the stack; Windows gives 1 MB by default
endif()
add_executable(launchtests Tests/launchtests.cpp)   # 1.16: thousands of combinations
target_link_libraries(launchtests batutacore)
add_executable(playertests Tests/playertests.cpp)
target_include_directories(playertests PRIVATE Source)
if(UNIX AND NOT APPLE)
  target_link_libraries(playertests PRIVATE rt pthread)
endif()

option(BATUTA_PLUGINS "Build the plugins (needs JUCE)" ON)
if(NOT BATUTA_PLUGINS)
  return()
endif()
set(JUCE_DIR "" CACHE PATH "Path to a JUCE 9 checkout")
if(NOT JUCE_DIR)
  message(FATAL_ERROR "Set JUCE_DIR (build_mac.sh does this for you)")
endif()
add_subdirectory(${JUCE_DIR} ${CMAKE_BINARY_DIR}/JUCE)

if(APPLE)
  set(BATUTA_FORMATS AU VST3 Standalone)   # VST3 too: Komplete Kontrol (and NKS) hosts VST plug-ins. 1.11: and an app of its own
  set(BATUTA_COPY FALSE)
elseif(WIN32)
  set(BATUTA_FORMATS VST3 Standalone)   # 1.73: Windows (the installer puts the VST3 in place)
  set(BATUTA_COPY FALSE)
  set(BATUTA_VST3_MANIFEST FALSE)        # built on Linux: the manifest helper can't run here (hosts don't need it)
else()
  set(BATUTA_FORMATS VST3 Standalone)  # Linux: development checks only
  set(BATUTA_COPY TRUE)
endif()
if(NOT DEFINED BATUTA_VST3_MANIFEST)
  set(BATUTA_VST3_MANIFEST TRUE)
endif()
set(COMMON_DEFS JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0 ${BATUTA_WIN_DEFS})
if(UNIX AND NOT APPLE)
  list(APPEND COMMON_DEFS JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_ALSA=0 JUCE_JACK=0)
endif()
if(WIN32)
  list(APPEND COMMON_DEFS WINVER=0x0A00 _WIN32_WINNT=0x0A00)   # 1.73: Windows 10 and 11
endif()
set(BATUTA_EXTRA_INCLUDE "" CACHE STRING "Linux only: extra X11 headers")

set(FONTS Resources/Inter-Regular.ttf Resources/Inter-Medium.ttf Resources/Inter-SemiBold.ttf
          Resources/JetBrainsMono-Medium.ttf Resources/LexendZetta-200.ttf Resources/LexendZetta-300.ttf)
juce_add_binary_data(BatutaData NAMESPACE BinaryData HEADER_NAME BinaryData.h SOURCES ${FONTS} Resources/stage.jpg Resources/showroom.jpg Resources/logo_floor.jpg Resources/topbar_logo.png)

function(batuta_finish target data)
  target_compile_definitions(${target} PUBLIC ${COMMON_DEFS})
  if(WIN32)   # 1.73: the Windows libraries MSVC would link by itself; everything else inside Batuta (no extra DLLs to ship)
    target_link_libraries(${target} PRIVATE ws2_32 winmm dbghelp shlwapi version wininet imm32 comdlg32 ole32 oleaut32 uuid
      gdi32 user32 shell32 advapi32 dwmapi d2d1 dwrite d3d11 dxgi dxguid windowscodecs crypt32 setupapi cfgmgr32 runtimeobject
      mfplat mfreadwrite mfuuid propsys usp10 uxtheme comctl32 opengl32 iphlpapi psapi wtsapi32 netapi32 rpcrt4 hid ksuser avrt mf
      sapi dcomp shcore)
    target_link_options(${target} PRIVATE -static -static-libgcc -Wl,--error-limit=0)
  endif()
  target_include_directories(${target} PRIVATE Source ${BATUTA_EXTRA_INCLUDE})
  target_link_libraries(${target}
    PRIVATE ${data} batutacore juce::juce_audio_utils juce::juce_cryptography
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
endfunction()

set(BATUTA_UI Source/Processor.cpp Source/Editor.cpp Source/SketchView.cpp Source/IdeasView.cpp Source/SectionsView.cpp
  Source/OrchestraView.cpp Source/ExpressionView.cpp Source/OutputsView.cpp Source/MixerView.cpp Source/ClashCard.cpp Source/Feel.cpp Source/CloseUp.cpp Source/Variations.cpp Source/Features.cpp Source/Cards173.cpp Source/Cards179.cpp Source/Cards181.cpp
    Source/Cards175.cpp Source/Theme.cpp Source/Licence.cpp Source/LicenceCard.cpp Source/licence/monocypher.c Source/licence/monocypher-ed25519.c
  Source/host/HostRack.cpp Source/TransportWin.cpp)
# 1.5: instruments inside Batuta (from Sonotation): Audio Units on a Mac, VST3 elsewhere
if(APPLE)
  set(BATUTA_HOST_DEFS JUCE_PLUGINHOST_AU=1)
  set(BATUTA_HOST_MAC Source/host/InstrumentsMac.cpp)
else()
  set(BATUTA_HOST_DEFS JUCE_PLUGINHOST_VST3=1)
  set(BATUTA_HOST_MAC)
endif()

juce_add_plugin(Batuta
  COMPANY_NAME "Score Design Lab"   # 1.44: the maker in every DAW's plug-in menu (like Synthfonia); the codes stay, so old projects still find it
  BUNDLE_ID "com.batuta.batuta"
  PLUGIN_MANUFACTURER_CODE Btut
  PLUGIN_CODE Bta1
  FORMATS ${BATUTA_FORMATS}
  PRODUCT_NAME "Batuta"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT TRUE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  VST3_CATEGORIES Instrument Tools
  COPY_PLUGIN_AFTER_BUILD ${BATUTA_COPY}
  VST3_AUTO_MANIFEST ${BATUTA_VST3_MANIFEST}
  ICON_BIG Resources/icon.png
  VERSION ${PROJECT_VERSION})   # 1.52: was 1.9.0 since the summer: Logic only reads a plug-in's maker and name again when this changes
target_sources(Batuta PRIVATE ${BATUTA_UI} ${BATUTA_HOST_MAC} Source/StandaloneApp.cpp)
target_compile_definitions(Batuta PUBLIC ${BATUTA_HOST_DEFS} JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1)   # 1.14: the app asks to save the song before closing
batuta_finish(Batuta BatutaData)
if(WIN32 AND NOT MSVC)   # 1.73: the C++ runtime inside the plugin and the app (MinGW/clang cross builds; MSVC and clang-cl link it statically below) (no libc++.dll / libunwind.dll next to them)
  foreach(t Batuta_VST3 Batuta_Standalone)
    target_link_options(${t} PRIVATE -static)
  endforeach()
endif()

# 1.71.2: Batuta Link is gone: Batuta plays your instruments inside it, and Drag MIDI gives every track

# development only (Linux): pictures of every window, without a DAW
if(UNIX AND NOT APPLE)
  juce_add_console_app(BatutaShot PRODUCT_NAME "BatutaShot")
  target_sources(BatutaShot PRIVATE Tools/shot.cpp ${BATUTA_UI})
  target_compile_definitions(BatutaShot PRIVATE ${COMMON_DEFS} BATUTA_SHOTBUILD=1 JucePlugin_Name="Batuta" JucePlugin_IsSynth=1
    JucePlugin_WantsMidiInput=1 JucePlugin_ProducesMidiOutput=1 JucePlugin_IsMidiEffect=0 BATUTA_SHOT=1 JUCE_MODAL_LOOPS_PERMITTED=1 ${BATUTA_HOST_DEFS})
  target_include_directories(BatutaShot PRIVATE Source ${BATUTA_EXTRA_INCLUDE})
  target_link_libraries(BatutaShot PRIVATE BatutaData batutacore juce::juce_audio_utils juce::juce_cryptography PUBLIC juce::juce_recommended_config_flags)
endif()
