cm_example_project("color" ColorConversionTest      ColorConversionTest.cpp)
cm_example_project("color" ColorQuantizeTest        ColorQuantizeTest.cpp)
cm_example_project("color" ColorDitheringTest       ColorDitheringTest.cpp)
cm_example_project("color" ColorAdvancedTest        ColorAdvancedTest.cpp)

# HGL logging headers live in CMCore; color examples use GLog instead of STL streams.
foreach(_color_example ColorConversionTest ColorQuantizeTest ColorDitheringTest ColorAdvancedTest)
    target_include_directories(${_color_example} PRIVATE
        "${CMAKE_SOURCE_DIR}/CMCore/inc"
        "${CMAKE_SOURCE_DIR}/CMHash/inc")
endforeach()
