foreach(required_variable IN ITEMS
  REBOW_SOURCE_BUNDLE
  REBOW_OUTPUT_PATH
  REBOW_BUILD_NUMBER_FILE
  REBOW_VERSION)
  if(NOT DEFINED ${required_variable} OR "${${required_variable}}" STREQUAL "")
    message(FATAL_ERROR "PublishVersionedVST3: ${required_variable} is required")
  endif()
endforeach()

if(NOT EXISTS "${REBOW_SOURCE_BUNDLE}/Contents/x86_64-win/Rebow.vst3")
  message(FATAL_ERROR "PublishVersionedVST3: built module not found in ${REBOW_SOURCE_BUNDLE}")
endif()

set(build_number 0)
if(EXISTS "${REBOW_BUILD_NUMBER_FILE}")
  file(READ "${REBOW_BUILD_NUMBER_FILE}" build_number)
  string(STRIP "${build_number}" build_number)
endif()

if(NOT build_number MATCHES "^[0-9]+$")
  message(FATAL_ERROR "PublishVersionedVST3: invalid build number '${build_number}'")
endif()

set(bundle_name "Rebow-${REBOW_VERSION}-b${build_number}.vst3")
set(destination "${REBOW_OUTPUT_PATH}/${bundle_name}")
if(EXISTS "${destination}")
  message(FATAL_ERROR "PublishVersionedVST3: destination already exists: ${destination}")
endif()

set(source_module "${destination}/Contents/x86_64-win/Rebow.vst3")
set(versioned_module "${destination}/Contents/x86_64-win/${bundle_name}")

message(STATUS "Publishing ${bundle_name}")
file(MAKE_DIRECTORY "${REBOW_OUTPUT_PATH}")
file(COPY "${REBOW_SOURCE_BUNDLE}/" DESTINATION "${destination}")
file(RENAME "${source_module}" "${versioned_module}")
file(REMOVE_RECURSE "${REBOW_SOURCE_BUNDLE}")
