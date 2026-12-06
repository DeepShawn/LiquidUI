cmake_minimum_required(VERSION 3.22)
project(LiquidUI VERSION 0.1.0 LANGUAGES CXX)

option(LIQUIDUI_BUILD_APP "Build the native platform application" ON)
option(LIQUIDUI_BUILD_TESTS "Build the native renderer tests" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
  add_compile_options(/utf-8 /W4 /permissive-)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(asset_source "${CMAKE_CURRENT_BINARY_DIR}/generated/assets.cpp")
file(GLOB wallpaper_files CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/../site/src/backdrops/*.webp")
file(GLOB font_files CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/*.woff2")
add_custom_command(
  OUTPUT "${asset_source}"
  COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/prepare-assets.py" "${asset_source}"
  DEPENDS tools/prepare-assets.py assets/showcase.json assets/icons.json assets/icons.png
          assets/wordmark-light.png assets/wordmark-dark.png core/demos.cpp ${wallpaper_files} ${font_files}
  VERBATIM
)
add_library(liquidui_core STATIC
  core/showcase.cpp core/document.cpp
    core/apps.cpp core/controls.cpp core/demos.cpp core/paint.cpp "${asset_source}"
)
set_target_properties(liquidui_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(liquidui_core PUBLIC core)
target_include_directories(liquidui_core SYSTEM PRIVATE third_party)
if(ANDROID)
  # The development APK runs the same optimized raster code as release builds.
  target_compile_options(liquidui_core PRIVATE $<$<CONFIG:Debug>:-O2>)
endif()

if(LIQUIDUI_BUILD_TESTS)
  enable_testing()
  add_executable(liquidui_tests tests/showcase.cpp)
  target_link_libraries(liquidui_tests PRIVATE liquidui_core)
  add_test(NAME native-showcase COMMAND liquidui_tests)
endif()

if(LIQUIDUI_BUILD_APP)
  if(ANDROID)
    add_library(liquidui_android SHARED android/bridge.cpp)
    target_link_libraries(liquidui_android PRIVATE liquidui_core jnigraphics)
  elseif(APPLE)
    enable_language(OBJCXX)
    add_subdirectory(apple)
  elseif(WIN32)
    add_subdirectory(windows)
  elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_subdirectory(linux)
  endif()
endif()
