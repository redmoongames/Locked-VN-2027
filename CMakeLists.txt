cmake_minimum_required(VERSION 3.24)

project(LockedVN2027 VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(VZ_BUILD_GAME "Build the SDL3 game executable" ON)
option(VZ_BUILD_TESTS "Build unit tests" ON)
option(VZ_WERROR "Treat warnings as errors" OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

# ---------------------------------------------------------------------- script
add_library(vzscript STATIC
  src/vn/script.cpp
)
target_include_directories(vzscript PUBLIC src)
target_compile_features(vzscript PUBLIC cxx_std_20)
target_compile_definitions(vzscript PUBLIC VZ_VERSION="${PROJECT_VERSION}")

# ------------------------------------------------------------------- tools/tests
add_executable(vncc src/tools/vncc.cpp)
target_link_libraries(vncc PRIVATE vzscript)

if(VZ_BUILD_TESTS)
  enable_testing()
  add_executable(vz_tests tests/test_script.cpp)
  target_link_libraries(vz_tests PRIVATE vzscript)
  add_test(NAME script COMMAND vz_tests)
endif()

if(VZ_BUILD_TESTS)
  add_test(NAME vncc_ru COMMAND vncc
           ${CMAKE_CURRENT_SOURCE_DIR}/assets/script/TestScript-RU.txt
           --assets ${CMAKE_CURRENT_SOURCE_DIR}/assets --quiet)
  add_test(NAME vncc_en COMMAND vncc
           ${CMAKE_CURRENT_SOURCE_DIR}/assets/script/TestScript-ENG.txt
           --assets ${CMAKE_CURRENT_SOURCE_DIR}/assets --quiet)
endif()

# ----------------------------------------------------------------------- game
if(VZ_BUILD_GAME)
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
    src/engine/core.cpp
    src/engine/assets.cpp
    src/engine/text.cpp
    src/engine/audio.cpp
    src/engine/app.cpp
    src/vn/stage.cpp
    src/vn/vm.cpp
    src/vn/ui.cpp
    src/vn/game.cpp
  )
  target_include_directories(vzcore PUBLIC src third_party)
  target_link_libraries(vzcore PUBLIC vzscript SDL3::SDL3 SDL3_ttf::SDL3_ttf)
  target_compile_definitions(vzcore PRIVATE
    VZ_SOURCE_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
    VZ_VERSION="${PROJECT_VERSION}")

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

  if(APPLE)
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/packaging/macos/Info.plist"
                   "${CMAKE_BINARY_DIR}/Info.plist" @ONLY)
    set(VZ_BUNDLE_NAME "Locked-VN-2027")
    set(VZ_BUNDLE_DIR "${CMAKE_BINARY_DIR}/${VZ_BUNDLE_NAME}.app")
    add_custom_target(bundle
      COMMAND ${CMAKE_COMMAND} -E rm -rf "${VZ_BUNDLE_DIR}"
      COMMAND ${CMAKE_COMMAND} -E make_directory
              "${VZ_BUNDLE_DIR}/Contents/MacOS"
              "${VZ_BUNDLE_DIR}/Contents/Resources"
      COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:locked>" "${VZ_BUNDLE_DIR}/Contents/MacOS/locked"
      COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets"
              "${VZ_BUNDLE_DIR}/Contents/Resources/assets"
      COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/packaging/macos/locked.icns"
              "${VZ_BUNDLE_DIR}/Contents/Resources/locked.icns"
      COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_BINARY_DIR}/Info.plist"
              "${VZ_BUNDLE_DIR}/Contents/Info.plist"
      COMMAND /usr/bin/codesign --force --deep --sign - "${VZ_BUNDLE_DIR}"
      DEPENDS locked
      COMMENT "Bundling ${VZ_BUNDLE_NAME}.app")
  endif()

  if(MSVC)
    target_compile_options(vzcore PRIVATE /W4 /permissive-)
  else()
    target_compile_options(vzcore PRIVATE -Wall -Wextra -Wno-unused-parameter)
  endif()

  if(VZ_WERROR AND NOT MSVC)
    target_compile_options(vzcore PRIVATE -Werror)
  endif()

  # Headless smoke test: parse both scripts inside the real engine.
  if(VZ_BUILD_TESTS AND APPLE)
    # Needs a window server; Linux CI runners are headless, so macOS only.
    add_test(NAME replay_ru COMMAND locked --replay --lang ru)
    add_test(NAME replay_en COMMAND locked --replay --lang en)
    add_test(NAME smoke_frames COMMAND locked --frames 90 --lang ru)
    set_tests_properties(replay_ru replay_en smoke_frames PROPERTIES
      ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/assets"
      TIMEOUT 120)
  endif()
endif()

if(NOT MSVC)
  target_compile_options(vzscript PRIVATE -Wall -Wextra)
endif()
