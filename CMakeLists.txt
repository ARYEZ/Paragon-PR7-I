cmake_minimum_required(VERSION 3.24)

# macOS: build one universal binary for Apple Silicon and Intel Macs.
# These must be set before project().
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures")

project(ParagonX1 VERSION 0.9.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(PARAGON_BUILD_TESTS "Build the unit tests" ON)

include(cmake/Dependencies.cmake)

juce_add_plugin(ParagonX1
    PRODUCT_NAME             "Paragon PR7-I" # the guitar instrument of the PR7 family (seeded from PR7-D 0.60.0): its own name, bundle ID and plugin code, so it installs beside the others
    COMPANY_NAME             "Paragon"
    BUNDLE_ID                "com.paragon.paragonpr7i"
    PLUGIN_MANUFACTURER_CODE Prgn     # four characters, at least one upper case
    PLUGIN_CODE              Pr7i     # four characters, exactly one upper case; never PR7-G's Px1a, PR7-B's Pr7b, PR7-V's Pr7v, PR7-C's Pr7c, PR7-X's (was PR7-E) Pr7e, PR7-K's Pr7k, PR7-D's Pr7d or PR7-M's Pr7m
    FORMATS                  VST3
    IS_SYNTH                 TRUE     # an instrument: MIDI in, sound out
    NEEDS_MIDI_INPUT         TRUE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    VST3_CATEGORIES          Instrument Sampler
    NEEDS_CURL               TRUE     # (0.7.8) CHECK FOR UPDATES: HTTPS on Linux through libcurl (libcurl4-openssl-dev; JUCE_USE_CURL=1 there). Windows uses WinINet
    COPY_PLUGIN_AFTER_BUILD  FALSE)

# Inter (SIL Open Font License, see resources/fonts/OFL-LICENSE.txt), built
# into the plugin so it looks the same on every computer, as in the mockup.
# THE GUITAR page's picture (PR7-I 0.4.0): our own 3D guitar (resources/guitar) and where its strings and frets land.
juce_add_binary_data(ParagonX1GuitarPicture
    HEADER_NAME GuitarPicture.h
    NAMESPACE   GuitarPicture
    SOURCES     resources/guitar/guitar.jpg
                resources/guitar/guitar-geometry.json
                resources/guitar/art/comic.jpg          # (0.9.0) ART STYLE: COMIC, and each style's guitar alone
                resources/guitar/art/comic-layer.jpg    # over a background picture of your own (colour + mask)
                resources/guitar/art/comic-layer.png
                resources/guitar/art/tron-layer.jpg
                resources/guitar/art/tron-layer.png)

juce_add_binary_data(ParagonX1Fonts
    HEADER_NAME ParagonFonts.h
    NAMESPACE   ParagonFonts
    SOURCES
        resources/fonts/Inter-Regular.ttf
        resources/fonts/Inter-SemiBold.ttf
        resources/fonts/InterDisplay-BlackItalic.ttf)

target_sources(ParagonX1
    PRIVATE
        source/Parameters.cpp
        source/PluginProcessor.cpp
        source/PluginEditor.cpp
        source/dsp/DiskStreamer.cpp
        # CHECK FOR UPDATES (0.7.8): the studio's updater (PR7-S 0.299.1's engine/Updates.*, copied unchanged) and its panel.
        source/engine/Updates.cpp
        source/ui/UpdatePanel.cpp
        # THE GUITAR (0.2.0): fretting, the render list and its import, the takes, the playing engine.
        source/guitar/Fretting.cpp
        source/guitar/RenderList.cpp
        source/guitar/NoiseLists.cpp
        source/guitar/NoiseImport.cpp
        source/guitar/RenderImport.cpp
        source/guitar/PlayerGuide.cpp
        source/guitar/RoundRobinCheck.cpp
        source/guitar/GuitarLibrary.cpp
        source/guitar/Guitar.cpp
        source/guitar/PolyWindow.cpp
        source/rigs/Rig.cpp
        source/rigs/FactoryRigs.cpp
        source/rigs/RigLibrary.cpp
        source/ui/LevelMeter.cpp
        source/ui/Logo.cpp
        source/ui/RigBrowser.cpp
        source/ui/Icons.cpp
        source/ui/DockPanels.cpp
        source/ui/SynthControls.cpp
        source/ui/ProgressBox.cpp
        source/ui/Fretboard.cpp
        source/ui/RendersPage.cpp
        source/ui/GuitarView.cpp
        source/ui/GuitarRack.cpp
        source/ui/PedalBody.cpp
        source/ui/LedDisplay.cpp
        source/ui/MainView.cpp
        source/ui/ParagonLookAndFeel.cpp
        source/ui/Finish.cpp
        source/ui/ArtStyle.cpp)

target_include_directories(ParagonX1 PUBLIC source)

target_compile_definitions(ParagonX1
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_USE_MP3AUDIOFORMAT=0)

target_link_libraries(ParagonX1
    PRIVATE
        ParagonX1Fonts
        ParagonX1GuitarPicture
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_warning_flags   # strict warnings for our code only
    PUBLIC
        juce::juce_recommended_config_flags)
# Link-time optimisation for the plugin that ships (CI and releases); -DPARAGON_LTO=OFF links much faster while working.
option(PARAGON_LTO "Link-time optimisation" ON)
if(PARAGON_LTO)
    target_link_libraries(ParagonX1 PUBLIC juce::juce_recommended_lto_flags)
endif()

if(PARAGON_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
