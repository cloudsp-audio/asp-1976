if(NOT TARGET juce::juce_audio_processors OR NOT TARGET juce::juce_gui_basics)
    message(FATAL_ERROR "1976_ui needs the JUCE targets; add JUCE before adding this folder.")
endif()

if(NOT DEFINED ANALOG_FRAMEWORK_DIR)
    get_filename_component(ANALOG_FRAMEWORK_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../.." ABSOLUTE)
endif()

set(LIMITER_1976_ART_DIR "${CMAKE_CURRENT_LIST_DIR}/../artwork/flat-minimal/svg")

# generated/*.svg come from tools/prepare_artwork.py, generated/loading_placeholder.* from
# tools/make_loading_placeholder.py.
juce_add_binary_data(1976_ui_art
    HEADER_NAME LimiterArtData.h
    NAMESPACE LimiterArtData
    SOURCES
        ${CMAKE_CURRENT_LIST_DIR}/generated/backplate.svg
        ${LIMITER_1976_ART_DIR}/meter_plate.svg
        ${LIMITER_1976_ART_DIR}/meter_needle.svg
        ${CMAKE_CURRENT_LIST_DIR}/generated/knob_primary.svg
        ${LIMITER_1976_ART_DIR}/knob_secondary.svg
        ${LIMITER_1976_ART_DIR}/button_pressed.svg
        ${LIMITER_1976_ART_DIR}/button_unpressed.svg
        ${CMAKE_CURRENT_LIST_DIR}/generated/loading_placeholder.png
        ${CMAKE_CURRENT_LIST_DIR}/generated/loading_placeholder.bmp)

add_subdirectory("${ANALOG_FRAMEWORK_DIR}/plugins/common/ui" analog_ui_shared)

# The faceplate reads core headers; whoever adds this folder links analog::core to the target.
add_library(1976_ui STATIC
    EarlyLoadingCover.cpp
    LoadingPlaceholder.cpp
    LimiterArt.cpp
    LimiterControls.cpp
    LimiterEditor.cpp
    LimiterFaceplate.cpp
    ParameterLink.cpp
    VuMeter.cpp)
set_target_properties(1976_ui 1976_ui_art PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(1976_ui PUBLIC
    "${CMAKE_CURRENT_LIST_DIR}"
    "${CMAKE_CURRENT_LIST_DIR}/.."
    "${ANALOG_FRAMEWORK_DIR}/plugins/common/shell")
target_compile_features(1976_ui PUBLIC cxx_std_20)
target_compile_definitions(1976_ui PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=$<PLATFORM_ID:Linux> JUCE_LOAD_CURL_SYMBOLS_LAZILY=1 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(1976_ui
    PUBLIC
        juce::juce_audio_processors
        juce::juce_gui_basics
        analog_ui_shared
    PRIVATE
        1976_ui_art
        juce::juce_recommended_config_flags)
