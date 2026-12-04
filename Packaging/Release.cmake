cmake_minimum_required(VERSION 3.24)

file(MAKE_DIRECTORY "${release_dir}")
file(LOCK "${release_dir}/.release.lock" GUARD PROCESS TIMEOUT 120)
set(staging "${release_dir}/.staging-${release_name}")
file(REMOVE_RECURSE "${staging}")
file(MAKE_DIRECTORY "${staging}")

if(DEFINED source_app)
  cmake_path(GET source_app FILENAME package)
  execute_process(COMMAND /usr/bin/ditto "${source_app}" "${staging}/${package}"
                  COMMAND_ERROR_IS_FATAL ANY)
  execute_process(COMMAND /usr/bin/codesign --verify --deep --strict "${staging}/${package}"
                  COMMAND_ERROR_IS_FATAL ANY)
  execute_process(COMMAND /usr/bin/ditto -c -k --sequesterRsrc --keepParent
                          "${staging}/${package}" "${staging}/${release_name}.zip"
                  COMMAND_ERROR_IS_FATAL ANY)
else()
  set(package "${release_name}")
  execute_process(COMMAND "${CMAKE_COMMAND}" --install "${build_dir}" --config "${configuration}"
                          --component game --prefix "${staging}/${package}"
                  COMMAND_ERROR_IS_FATAL ANY)
  execute_process(COMMAND "${CMAKE_COMMAND}" -E tar cf "${release_name}.zip" --format=zip "${package}"
                  WORKING_DIRECTORY "${staging}" COMMAND_ERROR_IS_FATAL ANY)
endif()

set(previous "${release_dir}/.previous-${release_name}")
if(EXISTS "${previous}" AND NOT EXISTS "${release_dir}/${package}")
  file(RENAME "${previous}" "${release_dir}/${package}")
endif()
file(REMOVE_RECURSE "${previous}")
if(EXISTS "${release_dir}/${package}")
  file(RENAME "${release_dir}/${package}" "${previous}")
endif()
file(RENAME "${staging}/${package}" "${release_dir}/${package}" RESULT publish_result)
if(NOT publish_result STREQUAL "0")
  if(EXISTS "${previous}")
    file(RENAME "${previous}" "${release_dir}/${package}")
  endif()
  message(FATAL_ERROR "Unable to publish ${package}: ${publish_result}")
endif()
file(RENAME "${staging}/${release_name}.zip" "${release_dir}/${release_name}.zip" RESULT archive_result)
if(NOT archive_result STREQUAL "0")
  file(REMOVE_RECURSE "${release_dir}/${package}")
  if(EXISTS "${previous}")
    file(RENAME "${previous}" "${release_dir}/${package}")
  endif()
  message(FATAL_ERROR "Unable to publish ${release_name}.zip: ${archive_result}")
endif()
file(REMOVE_RECURSE "${previous}" "${staging}")
message(STATUS "Release: ${release_dir}/${release_name}.zip")
