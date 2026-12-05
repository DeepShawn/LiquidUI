add_executable(LiquidUI MACOSX_BUNDLE main.mm)
set(notices "${CMAKE_CURRENT_SOURCE_DIR}/../../LICENSE" "${CMAKE_CURRENT_SOURCE_DIR}/../assets/fonts/OFL.txt")
target_sources(LiquidUI PRIVATE ${notices})
set_source_files_properties(${notices} PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")
set_target_properties(LiquidUI PROPERTIES
  OBJCXX_STANDARD 20
  OBJCXX_STANDARD_REQUIRED ON
  MACOSX_BUNDLE_GUI_IDENTIFIER io.github.deepshawn.liquidui
  MACOSX_BUNDLE_BUNDLE_NAME LiquidUI
  MACOSX_BUNDLE_BUNDLE_VERSION 1
  MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
)
target_compile_options(LiquidUI PRIVATE -fobjc-arc)
target_link_libraries(LiquidUI PRIVATE liquidui_core "-framework CoreGraphics" "-framework QuartzCore")
if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
  set_target_properties(LiquidUI PROPERTIES
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/iOS.plist"
    XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2")
  target_link_libraries(LiquidUI PRIVATE "-framework UIKit")
else()
  target_link_libraries(LiquidUI PRIVATE "-framework AppKit")
endif()
