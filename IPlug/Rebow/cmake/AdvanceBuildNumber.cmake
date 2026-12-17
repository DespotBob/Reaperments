foreach(required_variable IN ITEMS
  REBOW_BUILD_NUMBER_FILE
  REBOW_BUILD_INFO
  REBOW_OUTPUT_PATH
  REBOW_VERSION)
  if(NOT DEFINED ${required_variable} OR "${${required_variable}}" STREQUAL "")
    message(FATAL_ERROR "AdvanceBuildNumber: ${required_variable} is required")
  endif()
endforeach()

set(build_number 0)
if(EXISTS "${REBOW_BUILD_NUMBER_FILE}")
  file(READ "${REBOW_BUILD_NUMBER_FILE}" build_number)
  string(STRIP "${build_number}" build_number)
endif()

if(NOT build_number MATCHES "^[0-9]+$")
  message(FATAL_ERROR "AdvanceBuildNumber: invalid build number '${build_number}'")
endif()

math(EXPR next_build_number "${build_number} + 1")
set(bundle_name "Rebow-${REBOW_VERSION}-b${next_build_number}.vst3")
while(EXISTS "${REBOW_OUTPUT_PATH}/${bundle_name}")
  math(EXPR next_build_number "${next_build_number} + 1")
  set(bundle_name "Rebow-${REBOW_VERSION}-b${next_build_number}.vst3")
endwhile()

file(WRITE "${REBOW_BUILD_INFO}"
  "#pragma once\n"
  "#define REBOW_BUILD_NUMBER \"${next_build_number}\"\n"
  "#define REBOW_PLUG_NAME \"Rebow ${REBOW_VERSION} b${next_build_number}\"\n")

if(NOT REBOW_INITIALIZE_ONLY)
  file(WRITE "${REBOW_BUILD_NUMBER_FILE}" "${next_build_number}\n")
  message(STATUS "Rebow build number: ${next_build_number}")
endif()
