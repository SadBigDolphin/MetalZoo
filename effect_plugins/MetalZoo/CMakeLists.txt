juce_add_plugin(MetalZoo
    VERSION 0.1.3
    COMPANY_NAME "Melancholy Dolphin"
    BUNDLE_ID com.melancholydolphin.metalzoo
    PLUGIN_MANUFACTURER_CODE Mdph
    PLUGIN_CODE MzDt
    PRODUCT_NAME "Metal Zoo"
    FORMATS VST3 Standalone
    VST3_CATEGORIES Fx Distortion
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(MetalZooArt NAMESPACE ZooArt HEADER_NAME ZooArt.h
    SOURCES Assets/Band.png Assets/WarCat.png Assets/SleepingCat.png)
target_sources(MetalZoo PRIVATE Source/Processor.cpp Source/Processor.h
    Source/Circuit.h Source/Unleash.h Source/Engine.h Source/Parameters.h Source/Panel.h Source/Panel.cpp Source/Editor.cpp)
target_compile_features(MetalZoo PRIVATE cxx_std_20)
target_compile_definitions(MetalZoo PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(MetalZoo PRIVATE MetalZooArt juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags)

option(METAL_ZOO_TESTS "Build Metal Zoo VST3 and editor checks" OFF)
if(METAL_ZOO_TESTS)
    add_executable(MetalZooChecks Tests/Checks.cpp)
    target_compile_features(MetalZooChecks PRIVATE cxx_std_20)
    target_link_libraries(MetalZooChecks PRIVATE MetalZoo)
    target_include_directories(MetalZooChecks PRIVATE $<TARGET_PROPERTY:MetalZoo,INCLUDE_DIRECTORIES>)
    target_compile_definitions(MetalZooChecks PRIVATE $<TARGET_PROPERTY:MetalZoo,COMPILE_DEFINITIONS>)

    juce_add_console_app(MetalZooHost VERSION 0.1.0 PRODUCT_NAME "MetalZooHost")
    target_sources(MetalZooHost PRIVATE Tests/Host.cpp)
    target_compile_features(MetalZooHost PRIVATE cxx_std_20)
    target_compile_definitions(MetalZooHost PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(MetalZooHost PRIVATE juce::juce_audio_processors juce::juce_audio_formats
        juce::juce_recommended_config_flags)
endif()

if(MSVC)
    foreach(t MetalZoo MetalZooChecks MetalZooHost)
        if(TARGET ${t})
            target_compile_options(${t} PRIVATE /MP5 /utf-8)
        endif()
    endforeach()
endif()
