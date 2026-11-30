cmake_minimum_required(VERSION 3.24)

project(LockedVN2027 VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(VZ_BUILD_GAME "Build the SDL3 game executable" ON)
option(VZ_BUILD_TESTS "Build unit tests" ON)
option(VZ_WERROR "Treat warnings as errors" OFF)
option(VZ_SOURCE_ASSET_FALLBACK "Load development assets directly from the source checkout" ON)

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
  set(exploration_assets "${CMAKE_CURRENT_SOURCE_DIR}/assets/exploration")
  set(exploration_packs "${exploration_assets}/third_party")
  add_executable(vz_tests tests/test_script.cpp)
  target_link_libraries(vz_tests PRIVATE vzscript)
  add_test(NAME script COMMAND vz_tests)
  add_executable(vz_camera_tests tests/test_camera.cpp)
  target_include_directories(vz_camera_tests PRIVATE src)
  add_test(NAME exploration_camera COMMAND vz_camera_tests)
  add_executable(vz_mana_animation_tests tests/test_mana_animation.cpp)
  target_include_directories(vz_mana_animation_tests PRIVATE src)
  add_test(NAME mana_walk_selection COMMAND vz_mana_animation_tests)
  add_executable(vz_proximity_fade_tests tests/test_proximity_fade.cpp)
  target_include_directories(vz_proximity_fade_tests PRIVATE src)
  add_test(NAME exploration_proximity_fade COMMAND vz_proximity_fade_tests)
  find_package(Python3 COMPONENTS Interpreter QUIET)
  if(Python3_Interpreter_FOUND)
    add_test(NAME exploration_walls COMMAND "${Python3_EXECUTABLE}" -X utf8 "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_exploration_walls.py")
    add_test(NAME comparison_layout COMMAND "${Python3_EXECUTABLE}" -X utf8 "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_comparison_layout.py")
    add_test(NAME comparison_640_refined COMMAND "${Python3_EXECUTABLE}" -X utf8 "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_comparison_640_refined.py")
    add_test(NAME shadow_patrols COMMAND "${Python3_EXECUTABLE}" -X utf8 "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_shadow_patrols.py")
    add_test(NAME furniture_art640 COMMAND "${Python3_EXECUTABLE}" -X utf8 "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_furniture_art640.py")
    add_test(NAME furniture_redesign320 COMMAND "${Python3_EXECUTABLE}" -X utf8 "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_furniture_redesign320.py")
    add_test(NAME furniture_redesign320_v2 COMMAND "${Python3_EXECUTABLE}" -X utf8 "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_furniture_redesign320_v2.py")
    add_test(NAME mana_walk_map_properties COMMAND "${Python3_EXECUTABLE}" -X utf8 "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_mana_walk_map_properties.py")
    add_test(NAME compact_mansion_routes COMMAND "${Python3_EXECUTABLE}" -X utf8 "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_compact_mansion.py")
    add_test(NAME moonlit_furniture_map COMMAND "${Python3_EXECUTABLE}" -X utf8 "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_moonlit_furniture.py")
    if(NOT EXISTS "${exploration_assets}/moonlit_furniture/medieval_moonlit.png" OR
       NOT EXISTS "${exploration_assets}/moonlit_furniture/modern_moonlit.png")
      set_tests_properties(moonlit_furniture_map PROPERTIES DISABLED TRUE)
    endif()
    add_test(NAME varied_mansion_routes COMMAND "${Python3_EXECUTABLE}" -X utf8 "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_varied_mansion.py")
  endif()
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
    src/exploration/exploration.cpp
    src/exploration/hoshi_repairs.cpp
    src/exploration/pixel_ui.cpp
    src/vn/stage.cpp
    src/vn/vm.cpp
    src/vn/ui.cpp
    src/vn/game.cpp
  )
  target_include_directories(vzcore PUBLIC src third_party)
  target_link_libraries(vzcore PUBLIC vzscript SDL3::SDL3 SDL3_ttf::SDL3_ttf)
  if(VZ_SOURCE_ASSET_FALLBACK)
    set_source_files_properties(src/engine/assets.cpp PROPERTIES
      COMPILE_DEFINITIONS "VZ_SOURCE_ASSET_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/assets\"")
  endif()
  target_compile_definitions(vzcore PRIVATE VZ_VERSION="${PROJECT_VERSION}")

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
    function(add_locked_bundle target bundle_name bundle_display_name bundle_identifier plist_name)
      set(bundle_dir "${CMAKE_BINARY_DIR}/${bundle_name}.app")
      set(bundle_plist "${CMAKE_BINARY_DIR}/${plist_name}")
      set(bundle_minimum_macos "11.0")
      if(CMAKE_OSX_DEPLOYMENT_TARGET)
        set(bundle_minimum_macos "${CMAKE_OSX_DEPLOYMENT_TARGET}")
      endif()
      configure_file("${CMAKE_CURRENT_SOURCE_DIR}/packaging/macos/Info.plist" "${bundle_plist}" @ONLY)
      add_custom_target(${target}
        COMMAND ${CMAKE_COMMAND} -E rm -rf "${bundle_dir}"
        COMMAND ${CMAKE_COMMAND} -E make_directory
                "${bundle_dir}/Contents/MacOS" "${bundle_dir}/Contents/Resources"
        COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:locked>" "${bundle_dir}/Contents/MacOS/locked"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets"
                "${bundle_dir}/Contents/Resources/assets"
        COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/packaging/macos/locked.icns"
                "${bundle_dir}/Contents/Resources/locked.icns"
        COMMAND ${CMAKE_COMMAND} -E copy "${bundle_plist}" "${bundle_dir}/Contents/Info.plist"
        COMMAND /usr/bin/codesign --force --deep --sign - "${bundle_dir}"
        DEPENDS locked
        COMMENT "Bundling ${bundle_name}.app"
        VERBATIM)
    endfunction()

    add_locked_bundle(bundle "Locked-VN-2027" "Взаперти" "com.redmoongames.locked-vn-2027" "Info.plist")
    add_locked_bundle(bundle-pixel-ui "Взаперти — пиксельный особняк" "Взаперти — пиксельный особняк"
                      "com.lockedvn.mansion.pixel-ui" "Info-Pixel-UI.plist")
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
  if(VZ_BUILD_TESTS)
    add_test(NAME exploration COMMAND locked --exploration-test)
    set_tests_properties(exploration PROPERTIES ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/assets;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME exploration_v2 COMMAND locked --exploration-v2-test)
    set_tests_properties(exploration_v2 PROPERTIES ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/assets;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME exploration_v3 COMMAND locked --exploration-v3-test)
    set_tests_properties(exploration_v3 PROPERTIES ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/assets;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME exploration_v4 COMMAND locked --exploration-v4-test)
    set_tests_properties(exploration_v4 PROPERTIES ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/assets;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
    foreach(tier 320 480 640)
      add_test(NAME comparison_${tier} COMMAND locked --compare-${tier}-test)
      set_tests_properties(comparison_${tier} PROPERTIES ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/assets;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
    endforeach()
    add_test(NAME comparison_640_at_320 COMMAND locked --compare-640-at-320-test)
    set_tests_properties(comparison_640_at_320 PROPERTIES ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/assets;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME comparison_redesigned_320 COMMAND locked --compare-640-pixel320-test)
    set_tests_properties(comparison_redesigned_320 PROPERTIES ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/assets;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME comparison_redesigned_320_v2 COMMAND locked --compare-640-pixel320-v2-test)
    set_tests_properties(comparison_redesigned_320_v2 PROPERTIES ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/assets;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME comparison_mana_320 COMMAND locked --compare-640-pixel320-mana-test)
    set_tests_properties(comparison_mana_320 PROPERTIES ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/assets;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME essentials_bedroom COMMAND locked --essentials-room-test)
    set_tests_properties(essentials_bedroom PROPERTIES ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/assets;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME compact_mansion_smoke COMMAND locked --compact-mansion --frames 2)
    set_tests_properties(compact_mansion_smoke PROPERTIES ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/assets;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME moonlit_mansion_smoke COMMAND locked --compact-mansion-night --frames 2)
    set_tests_properties(moonlit_mansion_smoke PROPERTIES ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/assets;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME mansion_strike COMMAND locked --mansion-props --strike-test)
    add_test(NAME exploration_legacy_strike COMMAND locked --exploration --strike-test)
    set_tests_properties(mansion_strike exploration_legacy_strike PROPERTIES ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/assets;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME mansion_props_smoke COMMAND locked --mansion-props --frames 2)
    set_tests_properties(mansion_props_smoke PROPERTIES ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/assets;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME mansion_props_walkthrough COMMAND locked --mansion-walk-test)
    set_tests_properties(mansion_props_walkthrough PROPERTIES ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/assets;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME hoshi_room_repairs COMMAND locked --hoshi-repair-test)
    set_tests_properties(hoshi_room_repairs PROPERTIES ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/assets;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME hoshi_kitchen_layout COMMAND locked --hoshi-kitchen-test)
    set_tests_properties(hoshi_kitchen_layout PROPERTIES ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/assets;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME mari_wing_repairs COMMAND locked --mari-wing-test)
    set_tests_properties(mari_wing_repairs PROPERTIES ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/assets;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME hoshi_dialogue COMMAND locked --hoshi-dialogue-test)
    set_tests_properties(hoshi_dialogue PROPERTIES ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/assets;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME mansion_props_hoshi_dialogue COMMAND locked --mansion-props --hoshi-dialogue-test)
    set_tests_properties(mansion_props_hoshi_dialogue PROPERTIES ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/assets;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME mari_dialogue COMMAND locked --mari-dialogue-test)
    set_tests_properties(mari_dialogue PROPERTIES ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/assets;VZ_FURNITURE_LAYOUT=${CMAKE_CURRENT_BINARY_DIR}/mari-test-layout-unused.json;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
    add_test(NAME varied_mansion_dialogue COMMAND locked --varied-mansion --hoshi-dialogue-test)
    set_tests_properties(varied_mansion_dialogue PROPERTIES ENVIRONMENT "VZ_ASSETS=${CMAKE_CURRENT_SOURCE_DIR}/assets;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
    if(Python3_Interpreter_FOUND)
      add_test(NAME furniture_mansion COMMAND "${Python3_EXECUTABLE}" -X utf8 "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_furniture_mansion.py" $<TARGET_FILE:locked>)
    endif()
    if(NOT EXISTS "${exploration_packs}/pixel_lands/interiors_demo.png")
      set_tests_properties(exploration_v2 exploration_v4 PROPERTIES DISABLED TRUE)
    endif()
    if(NOT EXISTS "${exploration_packs}/pixel_lands/interiors_demo.png" OR
       NOT EXISTS "${exploration_packs}/superretro/objects.png")
      set_tests_properties(comparison_640 comparison_640_at_320 comparison_redesigned_320
        comparison_redesigned_320_v2 comparison_mana_320 PROPERTIES DISABLED TRUE)
    endif()
    if(NOT EXISTS "${exploration_packs}/character48/male_walk.png")
      set_tests_properties(comparison_640 comparison_640_at_320 comparison_redesigned_320
        comparison_redesigned_320_v2 PROPERTIES DISABLED TRUE)
    endif()
    if(NOT EXISTS "${exploration_packs}/mana_seed/body.png")
      set_tests_properties(comparison_mana_320 essentials_bedroom PROPERTIES DISABLED TRUE)
    endif()
    if(NOT EXISTS "${exploration_packs}/dev_essentials/modern.png" OR
       NOT EXISTS "${exploration_packs}/dev_essentials/medieval.png")
      set_tests_properties(essentials_bedroom compact_mansion_smoke PROPERTIES DISABLED TRUE)
    endif()
    if(NOT EXISTS "${exploration_packs}/dev_essentials/modern.png" OR
       NOT EXISTS "${exploration_packs}/dev_essentials/medieval.png" OR
       NOT EXISTS "${exploration_assets}/moonlit_furniture/modern_moonlit.png" OR
       NOT EXISTS "${exploration_assets}/moonlit_furniture/medieval_moonlit.png")
      set_tests_properties(moonlit_mansion_smoke hoshi_dialogue mari_dialogue varied_mansion_dialogue
        PROPERTIES DISABLED TRUE)
      if(Python3_Interpreter_FOUND)
        set_tests_properties(furniture_mansion PROPERTIES DISABLED TRUE)
      endif()
    endif()
  endif()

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
