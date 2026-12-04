cmake_minimum_required(VERSION 3.24)
project(LockedVN2027 VERSION 0.0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(VZ_BUILD_TESTS "Build tests for the mansion" ON)
option(VZ_WERROR "Treat warnings as errors" OFF)
option(VZ_SOURCE_ASSET_FALLBACK "Load development assets directly from the source checkout" ON)
set(VZ_RELEASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Output/Dist" CACHE PATH "Directory for versioned game releases")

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
  Src/Engine/app.cpp
  Src/Engine/assets.cpp
  Src/Engine/audio.cpp
  Src/Engine/core.cpp
  Src/Engine/debug_console.cpp
  Src/Engine/localization.cpp
  Src/Engine/session_log.cpp
  Src/Engine/text.cpp
  Src/Engine/ui.cpp
  Src/Exploration/courtyard_progress.cpp
  Src/Exploration/exploration.cpp
  Src/Exploration/game_menu.cpp
  Src/Exploration/hoshi_farewell.cpp
  Src/Exploration/hoshi_repairs.cpp
  Src/Exploration/inventory.cpp
  Src/Exploration/inventory_panel.cpp
  Src/Exploration/novel_scene.cpp
  Src/Exploration/pixel_ui.cpp
  Src/Exploration/scene_lighting.cpp
  Src/Exploration/story_dialogue.cpp
)
target_include_directories(vzcore PUBLIC Src PRIVATE Third-Party)
target_link_libraries(vzcore PUBLIC SDL3::SDL3 SDL3_ttf::SDL3_ttf)
if(VZ_SOURCE_ASSET_FALLBACK)
  set_source_files_properties(Src/Engine/assets.cpp PROPERTIES
    COMPILE_DEFINITIONS "VZ_SOURCE_ASSET_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/Assets\"")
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

add_executable(locked Src/main.cpp)
target_link_libraries(locked PRIVATE vzcore)
target_compile_definitions(locked PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:VZ_VERSION=\"${PROJECT_VERSION}\">")
if(WIN32)
  enable_language(RC)
  configure_file(Packaging/Windows/Version.rc.in "${CMAKE_CURRENT_BINARY_DIR}/locked-version.rc" @ONLY)
  target_sources(locked PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/locked-version.rc")
endif()
if(MSVC)
  target_compile_options(vzcore PRIVATE /W4 /permissive- /utf-8)
  target_compile_options(locked PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:/utf-8>")
else()
  target_compile_options(vzcore PRIVATE -Wall -Wextra -Wno-unused-parameter)
  if(VZ_WERROR)
    target_compile_options(vzcore PRIVATE -Werror)
  endif()
endif()

if(APPLE)
  set(bundle_display_name "Взаперти — дом со двором")
  set(bundle_identifier "com.lockedvn.mansion.courtyard")
  set(bundle_dir "${CMAKE_CURRENT_BINARY_DIR}/${bundle_display_name}.app")
  set(bundle_minimum_macos "12.0")
  if(CMAKE_OSX_DEPLOYMENT_TARGET)
    set(bundle_minimum_macos "${CMAKE_OSX_DEPLOYMENT_TARGET}")
  endif()
  set(bundle_plist "${CMAKE_CURRENT_BINARY_DIR}/bundle-info/bundle.plist")
  configure_file(Packaging/MacOS/Info.plist "${bundle_plist}" @ONLY)
  add_custom_target(bundle
    COMMAND ${CMAKE_COMMAND} -E rm -rf "${bundle_dir}"
    COMMAND ${CMAKE_COMMAND} -E make_directory
            "${bundle_dir}/Contents/MacOS" "${bundle_dir}/Contents/Resources/Assets"
    COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:locked>" "${bundle_dir}/Contents/MacOS/locked"
    COMMAND /usr/bin/rsync -a --exclude=.DS_Store "${CMAKE_CURRENT_SOURCE_DIR}/Assets/"
            "${bundle_dir}/Contents/Resources/Assets/"
    COMMAND ${CMAKE_COMMAND} -E make_directory
            "${bundle_dir}/Contents/Resources/Concepts/General-Documents"
            "${bundle_dir}/Contents/Resources/Concepts/Quests/Story"
    COMMAND /usr/bin/rsync -a --exclude=.DS_Store
            "${CMAKE_CURRENT_SOURCE_DIR}/Concepts/Characters"
            "${CMAKE_CURRENT_SOURCE_DIR}/Concepts/Locations"
            "${bundle_dir}/Contents/Resources/Concepts/"
    COMMAND /usr/bin/rsync -a --exclude=.DS_Store
            "${CMAKE_CURRENT_SOURCE_DIR}/Concepts/General-Documents/Bestiary"
            "${bundle_dir}/Contents/Resources/Concepts/General-Documents/"
    COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/Concepts/Quests/Story/STORY.txt"
            "${bundle_dir}/Contents/Resources/Concepts/Quests/Story/STORY.txt"
    COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/Packaging/MacOS/locked.icns"
            "${bundle_dir}/Contents/Resources/locked.icns"
    COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE"
            "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE-ASSETS" "${bundle_dir}/Contents/Resources/"
    COMMAND ${CMAKE_COMMAND} -E copy "${bundle_plist}" "${bundle_dir}/Contents/Info.plist"
    COMMAND /usr/bin/codesign --force --deep --sign - "${bundle_dir}"
    COMMAND /usr/bin/codesign --verify --deep --strict "${bundle_dir}"
    DEPENDS locked
    COMMENT "Bundling ${bundle_display_name}.app"
    VERBATIM)

  add_custom_target(bundle_courtyard)
  add_dependencies(bundle_courtyard bundle)

  if(CMAKE_OSX_ARCHITECTURES MATCHES "(^|;)arm64(;|$)" AND CMAKE_OSX_ARCHITECTURES MATCHES "(^|;)x86_64(;|$)")
    set(release_arch universal)
  elseif(CMAKE_OSX_ARCHITECTURES)
    set(release_arch "${CMAKE_OSX_ARCHITECTURES}")
  else()
    set(release_arch "${CMAKE_SYSTEM_PROCESSOR}")
  endif()
  add_custom_target(release
    COMMAND ${CMAKE_COMMAND}
            "-Drelease_dir=${VZ_RELEASE_DIR}/${PROJECT_VERSION}/MacOS"
            "-Drelease_name=Locked-VN-${PROJECT_VERSION}-macOS-${release_arch}"
            "-Dsource_app=${bundle_dir}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/Packaging/Release.cmake"
    DEPENDS bundle VERBATIM)
else()
  set(release_platform "${CMAKE_SYSTEM_NAME}")
  install(TARGETS locked RUNTIME DESTINATION . COMPONENT game)
  if(WIN32)
    install(FILES $<TARGET_RUNTIME_DLLS:locked> DESTINATION . COMPONENT game)
  endif()
  install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/Assets" DESTINATION . COMPONENT game
          PATTERN ".DS_Store" EXCLUDE)
  install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE" "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE-ASSETS"
          DESTINATION . COMPONENT game)
  add_custom_target(release
    COMMAND ${CMAKE_COMMAND}
            "-Drelease_dir=${VZ_RELEASE_DIR}/${PROJECT_VERSION}/${release_platform}"
            "-Drelease_name=Locked-VN-${PROJECT_VERSION}-${release_platform}-${CMAKE_SYSTEM_PROCESSOR}"
            "-Dbuild_dir=${CMAKE_CURRENT_BINARY_DIR}" "-Dconfiguration=$<CONFIG>"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/Packaging/Release.cmake"
    DEPENDS locked VERBATIM)
endif()

if(VZ_BUILD_TESTS)
  enable_testing()
  find_package(Python3 QUIET COMPONENTS Interpreter)
  if(Python3_Interpreter_FOUND)
    add_test(NAME localization_catalogs
      COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tools/check_localization.py")
  endif()
  foreach(test IN ITEMS camera mana_animation proximity_fade)
    add_executable(vz_${test}_tests Tests/test_${test}.cpp)
    target_include_directories(vz_${test}_tests PRIVATE Src)
    add_test(NAME ${test} COMMAND vz_${test}_tests)
  endforeach()

  add_executable(vz_scene_lighting_tests Tests/test_scene_lighting.cpp)
  target_link_libraries(vz_scene_lighting_tests PRIVATE vzcore)
  add_test(NAME scene_lighting COMMAND vz_scene_lighting_tests)

  add_executable(vz_ui_localization_tests Tests/test_ui_localization.cpp)
  target_link_libraries(vz_ui_localization_tests PRIVATE vzcore)
  if(MSVC)
    target_compile_options(vz_ui_localization_tests PRIVATE /utf-8)
  endif()
  add_test(NAME ui_localization COMMAND vz_ui_localization_tests)
  set_tests_properties(ui_localization PROPERTIES
    ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/Assets;VZ_LANGUAGE_SAVE=${CMAKE_CURRENT_BINARY_DIR}/test-ui-language.txt;VZ_COURTYARD_REPAIR_SAVE=${CMAKE_CURRENT_BINARY_DIR}/test-ui-courtyard.json;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software"
    TIMEOUT 20)

  add_executable(vz_game_menu_tests Tests/test_game_menu.cpp)
  target_include_directories(vz_game_menu_tests PRIVATE Third-Party)
  target_link_libraries(vz_game_menu_tests PRIVATE vzcore)
  if(MSVC)
    target_compile_options(vz_game_menu_tests PRIVATE /utf-8)
  endif()
  add_test(NAME game_menu COMMAND vz_game_menu_tests "${CMAKE_CURRENT_BINARY_DIR}/test-menu")
  set_tests_properties(game_menu PROPERTIES
    ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/Assets;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software"
    TIMEOUT 20)

  add_test(NAME mansion_start COMMAND locked --courtyard --frames 2)
  add_test(NAME mansion_pixel_ui COMMAND locked --courtyard --pixel-ui --lang de --frames 2)
  add_test(NAME main_menu_start COMMAND locked --frames 2)
  add_test(NAME hoshi_room_start COMMAND locked --hoshi-room --frames 2)
  add_test(NAME sprite_room COMMAND locked --sprite-room-test --hoshi-full-body)
  add_test(NAME mari_wing_repairs COMMAND locked --mari-wing-test)
  add_test(NAME mansion_walkthrough COMMAND locked --spawn start --mansion-walk-test)
  add_test(NAME mansion_strike COMMAND locked --spawn start --strike-test)
  add_test(NAME mansion_courtyard COMMAND locked --courtyard-test)
  add_test(NAME mansion_story COMMAND locked --story-test)
  add_test(NAME mansion_stairs COMMAND locked --stairs-test)
  set_tests_properties(main_menu_start mansion_start mansion_pixel_ui hoshi_room_start sprite_room mari_wing_repairs
                       mansion_walkthrough mansion_strike mansion_courtyard mansion_stairs mansion_story PROPERTIES
    ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/Assets;VZ_HOSHI_REPAIR_SAVE=${CMAKE_CURRENT_BINARY_DIR}/test-repairs.json;VZ_COURTYARD_REPAIR_SAVE=${CMAKE_CURRENT_BINARY_DIR}/test-courtyard.json;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIODRIVER=dummy"
    TIMEOUT 60)
  set_tests_properties(mansion_courtyard PROPERTIES TIMEOUT 120)
  set_tests_properties(mansion_story PROPERTIES TIMEOUT 120)

  set(mansion_assets "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Mansion")
  if(NOT EXISTS "${mansion_assets}/Third-Party/Mana-Seed/body.png"
     OR NOT EXISTS "${mansion_assets}/Characters/mari_idle.png"
     OR NOT EXISTS "${mansion_assets}/Characters/max_mana_strike.png")
    message(STATUS "Local Mana Seed art pack missing; disabling tests that load exploration maps")
    set_tests_properties(ui_localization game_menu mansion_start mansion_pixel_ui hoshi_room_start sprite_room
                         mari_wing_repairs mansion_walkthrough mansion_strike mansion_courtyard
                         mansion_stairs mansion_story PROPERTIES DISABLED TRUE)
  endif()
endif()

add_subdirectory(Tools/Location-Editor)

if(APPLE)
  set(dev_dir "${VZ_RELEASE_DIR}/Development")
  set(dev_game "${dev_dir}/${bundle_display_name}.app")
  set(dev_editor "${dev_dir}/Детальный редактор.app")
  file(RELATIVE_PATH dev_assets "${dev_dir}" "${CMAKE_CURRENT_SOURCE_DIR}/Assets")
  file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/bundle-info/location-assets.txt" CONTENT "${dev_assets}\n")
  add_custom_target(development_apps
    COMMAND ${CMAKE_COMMAND} -E rm -rf "${dev_game}" "${dev_editor}"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${dev_game}/Contents/MacOS" "${dev_game}/Contents/Resources"
    COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:locked>" "${dev_game}/Contents/MacOS/locked"
    COMMAND ${CMAKE_COMMAND} -E copy "${bundle_plist}" "${dev_game}/Contents/Info.plist"
    COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/Packaging/MacOS/locked.icns"
            "${dev_game}/Contents/Resources/locked.icns"
    COMMAND /usr/bin/ditto "$<TARGET_BUNDLE_DIR:locked_tile_editor>" "${dev_editor}"
    COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_BINARY_DIR}/bundle-info/location-assets.txt"
            "${dev_dir}/location-assets.txt"
    COMMAND /usr/bin/codesign --force --deep --sign - "${dev_game}"
    COMMAND /usr/bin/codesign --force --deep --sign - "${dev_editor}"
    DEPENDS locked VERBATIM)
  add_dependencies(development_apps locked_tile_editor)
endif()
