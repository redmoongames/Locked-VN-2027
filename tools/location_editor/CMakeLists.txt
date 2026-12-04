add_library(vz_editor_map STATIC map.cpp)
target_include_directories(vz_editor_map PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}/third_party")
target_link_libraries(vz_editor_map PUBLIC SDL3::SDL3)

add_executable(locked_tile_editor WIN32 MACOSX_BUNDLE main.cpp)
target_link_libraries(locked_tile_editor PRIVATE vz_editor_map SDL3_ttf::SDL3_ttf)
target_include_directories(locked_tile_editor PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(locked_tile_editor PRIVATE VZ_EDITOR_ASSETS="${PROJECT_SOURCE_DIR}/assets")
set_target_properties(locked_tile_editor PROPERTIES
  MACOSX_BUNDLE_BUNDLE_NAME "Детальный редактор"
  MACOSX_BUNDLE_GUI_IDENTIFIER "com.lockedvn.detailededitor")
if(MSVC)
  target_compile_options(vz_editor_map PRIVATE /W4 /utf-8)
  target_compile_options(locked_tile_editor PRIVATE /W4 /utf-8)
else()
  target_compile_options(vz_editor_map PRIVATE -Wall -Wextra)
  target_compile_options(locked_tile_editor PRIVATE -Wall -Wextra)
endif()

set(editor_font "${PROJECT_SOURCE_DIR}/assets/fonts/Montserrat-Regular.ttf")
set(editor_font_license "${PROJECT_SOURCE_DIR}/assets/fonts/Montserrat-OFL.txt")
if(APPLE)
  target_sources(locked_tile_editor PRIVATE "${editor_font}" "${editor_font_license}")
  set_source_files_properties("${editor_font}" "${editor_font_license}"
    PROPERTIES MACOSX_PACKAGE_LOCATION "Resources/assets/fonts")
else()
  add_custom_command(TARGET locked_tile_editor POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:locked_tile_editor>/assets/fonts"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${editor_font}" "${editor_font_license}"
            "$<TARGET_FILE_DIR:locked_tile_editor>/assets/fonts"
    VERBATIM)
  if(WIN32)
    set(editor_dlls "$<TARGET_RUNTIME_DLLS:locked_tile_editor>")
    add_custom_command(TARGET locked_tile_editor POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E "$<IF:$<BOOL:${editor_dlls}>,copy,true>"
              "$<$<BOOL:${editor_dlls}>:-t;$<TARGET_FILE_DIR:locked_tile_editor>;${editor_dlls}>"
      COMMAND_EXPAND_LISTS VERBATIM)
  endif()
endif()

if(VZ_BUILD_TESTS)
  add_executable(vz_editor_tests test_map.cpp)
  target_link_libraries(vz_editor_tests PRIVATE vz_editor_map)
  if(MSVC)
    target_compile_options(vz_editor_tests PRIVATE /utf-8)
  endif()
  set(editor_test_rooms "${PROJECT_SOURCE_DIR}/assets/exploration/rooms")
  add_test(NAME tile_editor_map COMMAND vz_editor_tests
    "${editor_test_rooms}/mansion_courtyard_320.tmj"
    "${CMAKE_CURRENT_BINARY_DIR}/tile-editor-round-trip.tmj")
  add_test(NAME tile_editor_window COMMAND locked_tile_editor --frames 2
    "${editor_test_rooms}/mansion_courtyard_attic_320.tmj")
  set_tests_properties(tile_editor_map tile_editor_window PROPERTIES
    ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software"
    TIMEOUT 20)
endif()

install(TARGETS locked_tile_editor
  BUNDLE DESTINATION . COMPONENT tile_editor
  RUNTIME DESTINATION . COMPONENT tile_editor)
if(WIN32)
  install(TARGETS locked RUNTIME DESTINATION . COMPONENT tile_editor)
  install(FILES $<TARGET_RUNTIME_DLLS:locked_tile_editor>
    DESTINATION . COMPONENT tile_editor OPTIONAL)
endif()
install(DIRECTORY "${PROJECT_SOURCE_DIR}/assets" DESTINATION . COMPONENT tile_editor
  PATTERN ".DS_Store" EXCLUDE)
install(FILES "${PROJECT_SOURCE_DIR}/LICENSE" "${PROJECT_SOURCE_DIR}/LICENSE-ASSETS"
  "${PROJECT_SOURCE_DIR}/Concepts/General-Documents/TILE_EDITOR.md"
  "${CMAKE_CURRENT_SOURCE_DIR}/location-assets.txt"
  DESTINATION . COMPONENT tile_editor)
