cmake_minimum_required(VERSION 3.24)
project(LockedVN2027 VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(VZ_BUILD_TESTS "Build tests for the mansion" ON)
option(VZ_WERROR "Treat warnings as errors" OFF)
option(VZ_SOURCE_ASSET_FALLBACK "Load development assets directly from the source checkout" ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

find_package(SDL3 CONFIG QUIET)
find_package(SDL3_ttf CONFIG QUIET)

if(NOT SDL3_FOUND OR NOT SDL3_ttf_FOUND)
  include(FetchContent)
  message(STATUS "SDL3 not found in system paths, building it from source")

  if(NOT SDL3_FOUND)
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON CACHE BOOL "" FORCE)
    set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
    set(SDL_TESTS OFF CACHE BOOL "" FORCE)
    set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(SDL3
      GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
      GIT_TAG release-3.4.20
      GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(SDL3)
  endif()

  if(NOT SDL3_ttf_FOUND)
    # SDL3's build tree exports SDL3::SDL3 but not SDL3::Headers, which
    # SDL_ttf looks for before falling back to find_package(SDL3).
    if(TARGET SDL3::SDL3 AND NOT TARGET SDL3::Headers)
      add_library(sdl3_headers_bridge INTERFACE)
      target_link_libraries(sdl3_headers_bridge INTERFACE SDL3::SDL3)
      add_library(SDL3::Headers ALIAS sdl3_headers_bridge)
    endif()
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    set(SDLTTF_VENDORED ON CACHE BOOL "" FORCE)
    set(SDLTTF_INSTALL OFF CACHE BOOL "" FORCE)
    set(SDLTTF_SAMPLES OFF CACHE BOOL "" FORCE)
    set(SDLTTF_TESTS OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(SDL3_ttf
      GIT_REPOSITORY https://github.com/libsdl-org/SDL_ttf.git
      GIT_TAG release-3.2.2
      GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(SDL3_ttf)
  endif()
endif()

add_library(vzcore STATIC
  src/engine/app.cpp
  src/engine/assets.cpp
  src/engine/audio.cpp
  src/engine/core.cpp
  src/engine/text.cpp
  src/engine/ui.cpp
  src/exploration/exploration.cpp
  src/exploration/hoshi_repairs.cpp
  src/exploration/pixel_ui.cpp
)
target_include_directories(vzcore PUBLIC src PRIVATE third_party)
target_link_libraries(vzcore PUBLIC SDL3::SDL3 SDL3_ttf::SDL3_ttf)
if(VZ_SOURCE_ASSET_FALLBACK)
  set_source_files_properties(src/engine/assets.cpp PROPERTIES
    COMPILE_DEFINITIONS "VZ_SOURCE_ASSET_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/assets\"")
endif()

if(APPLE)
  target_link_libraries(vzcore PRIVATE
    "-framework CoreFoundation" "-framework CoreAudio" "-framework AudioToolbox"
    "-framework CoreVideo" "-framework IOKit" "-framework Cocoa")
elseif(WIN32)
  target_link_libraries(vzcore PRIVATE ole32 winmm)
else()
  find_package(Threads REQUIRED)
  target_link_libraries(vzcore PRIVATE Threads::Threads ${CMAKE_DL_LIBS})
endif()

add_executable(locked src/main.cpp)
target_link_libraries(locked PRIVATE vzcore)
target_compile_definitions(locked PRIVATE VZ_VERSION="${PROJECT_VERSION}")
if(MSVC)
  target_compile_options(vzcore PRIVATE /W4 /permissive- /utf-8)
  target_compile_options(locked PRIVATE /utf-8)
else()
  target_compile_options(vzcore PRIVATE -Wall -Wextra -Wno-unused-parameter)
  if(VZ_WERROR)
    target_compile_options(vzcore PRIVATE -Werror)
  endif()
endif()

if(APPLE)
  set(bundle_display_name "Взаперти — кухня Мари и чулан Хоши")
  set(bundle_identifier "com.lockedvn.mansion.mari-wing")
  set(bundle_dir "${CMAKE_CURRENT_BINARY_DIR}/${bundle_display_name}.app")
  set(bundle_minimum_macos "12.0")
  if(CMAKE_OSX_DEPLOYMENT_TARGET)
    set(bundle_minimum_macos "${CMAKE_OSX_DEPLOYMENT_TARGET}")
  endif()
  configure_file(packaging/macos/Info.plist Info.plist @ONLY)
  add_custom_target(bundle
    COMMAND ${CMAKE_COMMAND} -E rm -rf "${bundle_dir}"
    COMMAND ${CMAKE_COMMAND} -E make_directory
            "${bundle_dir}/Contents/MacOS" "${bundle_dir}/Contents/Resources/assets"
    COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:locked>" "${bundle_dir}/Contents/MacOS/locked"
    COMMAND /usr/bin/rsync -a --exclude=.DS_Store "${CMAKE_CURRENT_SOURCE_DIR}/assets/"
            "${bundle_dir}/Contents/Resources/assets/"
    COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/packaging/macos/locked.icns"
            "${bundle_dir}/Contents/Resources/locked.icns"
    COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_BINARY_DIR}/Info.plist" "${bundle_dir}/Contents/Info.plist"
    COMMAND /usr/bin/codesign --force --deep --sign - "${bundle_dir}"
    COMMAND /usr/bin/codesign --verify --deep --strict "${bundle_dir}"
    DEPENDS locked
    COMMENT "Bundling ${bundle_display_name}.app"
    VERBATIM)
endif()

if(VZ_BUILD_TESTS)
  enable_testing()
  foreach(test IN ITEMS camera mana_animation proximity_fade)
    add_executable(vz_${test}_tests tests/test_${test}.cpp)
    target_include_directories(vz_${test}_tests PRIVATE src)
    add_test(NAME ${test} COMMAND vz_${test}_tests)
  endforeach()

  add_test(NAME mansion_start COMMAND locked --frames 2)
  add_test(NAME mansion_pixel_ui COMMAND locked --pixel-ui --frames 2)
  add_test(NAME hoshi_room_start COMMAND locked --hoshi-room --frames 2)
  add_test(NAME mari_wing_repairs COMMAND locked --mari-wing-test)
  add_test(NAME mansion_walkthrough COMMAND locked --spawn start --mansion-walk-test)
  add_test(NAME mansion_strike COMMAND locked --spawn start --strike-test)
  set_tests_properties(mansion_start mansion_pixel_ui hoshi_room_start mari_wing_repairs
                       mansion_walkthrough mansion_strike PROPERTIES
    ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/assets;VZ_HOSHI_REPAIR_SAVE=${CMAKE_CURRENT_BINARY_DIR}/test-repairs.json;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIODRIVER=dummy"
    TIMEOUT 60)
endif()
