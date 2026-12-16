# TCHISKI SPLIT: separation of loops into instruments (Demucs v4 through demucs.cpp + Eigen)

# the separation library, compiled on its own with full optimisation
file(GLOB DEMUCS_SOURCES ${CMAKE_SOURCE_DIR}/ThirdParty/demucs.cpp/src/*.cpp)
add_library(tchk_demucs STATIC ${DEMUCS_SOURCES})
target_include_directories(tchk_demucs PUBLIC ${CMAKE_SOURCE_DIR}/ThirdParty/demucs.cpp/src ${EIGEN_SOURCE_DIR})
set_target_properties(tchk_demucs PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(tchk_demucs PRIVATE /O2 /arch:AVX2 /fp:fast /bigobj /utf-8 /EHsc /w)
    target_compile_definitions(tchk_demucs PUBLIC NOMINMAX _USE_MATH_DEFINES)
else()
    target_compile_options(tchk_demucs PRIVATE -O3 -fno-math-errno -freciprocal-math -fno-signed-zeros -w)
endif()
find_package(Threads REQUIRED)
target_link_libraries(tchk_demucs PUBLIC Threads::Threads)

juce_add_plugin(TchiskiSplit
    COMPANY_NAME "Tchiskibidi"
    PRODUCT_NAME "Tchiski SPLIT"
    BUNDLE_ID com.tchiskibidi.split
    PLUGIN_MANUFACTURER_CODE Tchk
    PLUGIN_CODE Tspl
    FORMATS VST3 AU Standalone
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Tools)

target_sources(TchiskiSplit PRIVATE Source/Plugin.cpp)
target_include_directories(TchiskiSplit PRIVATE ${TCHISKIBIDI_SHARED_DIR} Source ${CMAKE_SOURCE_DIR}/ThirdParty/signalsmith)
target_compile_definitions(TchiskiSplit PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_USE_MP3AUDIOFORMAT=1)
if(MSVC)
    target_compile_options(TchiskiSplit PRIVATE /utf-8 /bigobj)
endif()
target_link_libraries(TchiskiSplit
    PRIVATE juce::juce_audio_utils juce::juce_dsp tchk_demucs
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
