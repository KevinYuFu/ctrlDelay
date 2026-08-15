# Defines the ctrlDelay plugin itself: what formats it builds, what code goes
# into it, and which parts of JUCE it uses.

juce_add_plugin(ctrlDelay
    PRODUCT_NAME                "ctrlDelay"          # the name shown in the DAW
    COMPANY_NAME                "ctrl audio"
    BUNDLE_ID                   "com.ctrlaudio.ctrldelay"

    PLUGIN_MANUFACTURER_CODE    Ctrl                 # 4 characters, at least one capital
    PLUGIN_CODE                 Ctdl                 # 4 characters, unique per plugin

    FORMATS                     VST3 AU Standalone   # Standalone lets us open the UI without a DAW

    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE

    COPY_PLUGIN_AFTER_BUILD     TRUE)                # installs into ~/Library/Audio/Plug-Ins

# ---------------------------------------------------------------------------
# Fonts, built into the binary so there is nothing to install.
#
# Atkinson Hyperlegible was designed by the Braille Institute to make similar
# letters tell themselves apart. JetBrains Mono is used for numbers, so a value
# does not shuffle sideways as it changes. Both are licensed under the SIL Open
# Font License; the licences are in assets/.
# ---------------------------------------------------------------------------
juce_add_binary_data(ctrlDelayAssets
    SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/../assets/AtkinsonHyperlegible-Regular.ttf
        ${CMAKE_CURRENT_SOURCE_DIR}/../assets/AtkinsonHyperlegible-Bold.ttf
        ${CMAKE_CURRENT_SOURCE_DIR}/../assets/JetBrainsMono-Regular.ttf
        ${CMAKE_CURRENT_SOURCE_DIR}/../assets/JetBrainsMono-Medium.ttf)

# Required when a static library is linked into a shared plugin bundle.
set_target_properties(ctrlDelayAssets PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

target_sources(ctrlDelay PRIVATE
    CtrlDelayProcessor.cpp
    CtrlDelayEditor.cpp

    # model/ is plain data - the rhythm and the curve. No audio, no drawing.
    model/RhythmPattern.cpp
    model/ShapeCurve.cpp

    # ui/ is everything you can see. No audio.
    ui/CtrlDelayLookAndFeel.cpp
    ui/ControlTile.cpp
    ui/EchoBarField.cpp
    ui/GridCanvas.cpp
    ui/HeaderBar.cpp
    ui/HoverGlassLayer.cpp
    ui/PatternActionTile.cpp
    ui/ReadoutBanner.cpp
    ui/SentencePainter.cpp
    ui/StepGateRow.cpp)

# Lets any file say #include "model/EchoPlan.h" regardless of where it sits.
target_include_directories(ctrlDelay PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_compile_definitions(ctrlDelay PUBLIC
    JUCE_WEB_BROWSER=0              # we draw our own UI; no embedded browser
    JUCE_USE_CURL=0                 # no network access
    JUCE_VST3_CAN_REPLACE_VST2=0)   # this is a new plugin, not a VST2 upgrade

# Flashes every repainted area in a random colour. The fastest way to catch a
# panel that quietly redraws the whole window on every mouse move.
target_compile_definitions(ctrlDelay PUBLIC
    $<$<CONFIG:Debug>:JUCE_ENABLE_REPAINT_DEBUGGING=1>)

target_link_libraries(ctrlDelay PRIVATE
    ctrlDelayAssets
    juce::juce_audio_utils          # brings in audio_processors / audio_basics / gui_basics
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)
