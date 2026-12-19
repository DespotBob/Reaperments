cmake_minimum_required(VERSION 3.14)
project(Rebow VERSION 1.0.0)

include(CTest)

if(BUILD_TESTING)
  add_executable(RebowEngineTests
    tests/RebowEngineTests.cpp
    tests/RebowNoteTests.cpp
    tests/RebowEnvelopeTests.cpp
    tests/RebowRetriggerTests.cpp
    tests/RebowMuteTests.cpp
    tests/RebowDisplayTests.cpp
  )
  target_compile_features(RebowEngineTests PRIVATE cxx_std_17)
  add_test(NAME RebowEngineTests COMMAND RebowEngineTests)

  add_executable(RebowResolutionControlTests
    tests/RebowResolutionControlTests.cpp
  )
  target_compile_features(RebowResolutionControlTests PRIVATE cxx_std_17)
  target_compile_definitions(RebowResolutionControlTests PRIVATE
    REBOW_CONTROL_TEST=1
    IPLUG_EDITOR=1
  )
  target_include_directories(RebowResolutionControlTests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
  )
  add_test(NAME RebowResolutionControlTests COMMAND RebowResolutionControlTests)

  add_executable(RebowControlTests
    tests/RebowControlTests.cpp
  )
  target_compile_features(RebowControlTests PRIVATE cxx_std_17)
  target_compile_definitions(RebowControlTests PRIVATE
    REBOW_CONTROL_TEST=1
    IPLUG_EDITOR=1
  )
  target_include_directories(RebowControlTests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
  )
  add_test(NAME RebowControlTests COMMAND RebowControlTests)
endif()

option(REBOW_BUILD_PLUGIN "Build the iPlug2 VST3 plugin" ON)

if(REBOW_BUILD_PLUGIN)
  option(REBOW_VERSION_VST3 "Publish each VST3 build under a unique build number" ON)

  if(NOT DEFINED IPLUG2_DIR)
    set(IPLUG2_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../iPlug2" CACHE PATH "iPlug2 source directory")
  endif()

  set(IPLUG_DEPLOY_PLUGINS OFF CACHE BOOL "Deploy built plugins to system directories" FORCE)

  include("${IPLUG2_DIR}/iPlug2.cmake")
  find_package(iPlug2 REQUIRED)

  iplug_add_plugin(Rebow
    SOURCES
      RebowPlugin.cpp
      RebowPlugin.h
      RebowEngine.h
      RebowOutputParameters.h
      RebowColors.h
      IRebowColours.h
      RebowBackgroundControl.h
      RebowExpressionCurveParametersContainer.h
      RebowBehaviourContainer.h
      RebowVelocityScaleRatioControl.h
      RebowGraphControl.h
      RebowResolutionControl.h
      Controls/RebowVelocityBarControl.h
      Controls/RebowValueBoxControl.h
      Controls/RebowShapeBoxControl.h
      Controls/RebowMenuBoxControl.h
      Controls/RebowToggleButtonControl.h
      Controls/RebowTabButtonControl.h
      RebowUIControl.h
      config.h
    FORMATS VST3
  )

  if(WIN32 AND REBOW_VERSION_VST3 AND TARGET Rebow-vst3)
    set(REBOW_GENERATED_DIR "${CMAKE_BINARY_DIR}/generated")
    set(REBOW_BUILD_INFO "${REBOW_GENERATED_DIR}/RebowBuildInfo.h")
    set(REBOW_BUILD_NUMBER_FILE "${CMAKE_BINARY_DIR}/rebow-build-number.txt")

    file(MAKE_DIRECTORY "${REBOW_GENERATED_DIR}")
    execute_process(
      COMMAND "${CMAKE_COMMAND}"
        "-DREBOW_BUILD_NUMBER_FILE=${REBOW_BUILD_NUMBER_FILE}"
        "-DREBOW_BUILD_INFO=${REBOW_BUILD_INFO}"
        "-DREBOW_OUTPUT_PATH=${CMAKE_BINARY_DIR}/out"
        "-DREBOW_VERSION=${PROJECT_VERSION}"
        -DREBOW_INITIALIZE_ONLY=ON
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/AdvanceBuildNumber.cmake"
      COMMAND_ERROR_IS_FATAL ANY
    )

    target_include_directories(Rebow-vst3 PRIVATE "${REBOW_GENERATED_DIR}")
    add_custom_target(Rebow-prepare-build
      COMMAND "${CMAKE_COMMAND}"
        "-DREBOW_BUILD_NUMBER_FILE=${REBOW_BUILD_NUMBER_FILE}"
        "-DREBOW_BUILD_INFO=${REBOW_BUILD_INFO}"
        "-DREBOW_OUTPUT_PATH=${CMAKE_BINARY_DIR}/out"
        "-DREBOW_VERSION=${PROJECT_VERSION}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/AdvanceBuildNumber.cmake"
      COMMENT "Advancing Rebow build number"
      VERBATIM
    )
    add_dependencies(Rebow-vst3 Rebow-prepare-build)
    set_source_files_properties("${REBOW_BUILD_INFO}" PROPERTIES GENERATED TRUE)

    add_custom_command(TARGET Rebow-vst3 POST_BUILD
      COMMAND "${CMAKE_COMMAND}"
        "-DREBOW_SOURCE_BUNDLE=${CMAKE_BINARY_DIR}/out/Rebow.vst3"
        "-DREBOW_OUTPUT_PATH=${CMAKE_BINARY_DIR}/out"
        "-DREBOW_BUILD_NUMBER_FILE=${REBOW_BUILD_NUMBER_FILE}"
        "-DREBOW_VERSION=${PROJECT_VERSION}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/PublishVersionedVST3.cmake"
      COMMENT "Publishing versioned Rebow VST3 bundle in ${CMAKE_BINARY_DIR}/out"
      VERBATIM
    )
  endif()
endif()
