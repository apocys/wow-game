#
# This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
#
# This file is free software; as a special exception the author gives
# unlimited permission to copy and/or distribute it, with or without
# modifications, as long as this notice is preserved.
#
# This program is distributed in the hope that it will be useful, but
# WITHOUT ANY WARRANTY, to the extent permitted by law; without even the
# implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
#

# Register the module's pure unit tests with the core unit_tests target.
# src/test/CMakeLists.txt reads these global properties, so no core file changes.
if (BUILD_TESTING)
  set_property(GLOBAL APPEND PROPERTY ACORE_MODULE_TEST_SOURCES
    "${CMAKE_CURRENT_LIST_DIR}/tests/MorphDeckProtocolTest.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/tests/StormbreakProgressionTest.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/tests/StormbreakLedgerTest.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/tests/StormbreakAttributionTest.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/tests/StormbreakReconnectTest.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/tests/StormbreakLoadoutTest.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/tests/StormbreakAbilityTest.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/tests/StormbreakStormTest.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/tests/StormbreakResolutionTest.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/tests/StormbreakRewardTest.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/tests/StormbreakWardenTest.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/tests/StormbreakGateTest.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/tests/StormbreakRosterTest.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/tests/MorphdeckFormTest.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/tests/MorphdeckNurseryTest.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/tests/MorphdeckMilestonesTest.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/tests/MorphdeckCreaturesTest.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/tests/MorphdeckForgeTest.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/tests/MorphdeckLarderTest.cpp")
  set_property(GLOBAL APPEND PROPERTY ACORE_MODULE_TEST_INCLUDES
    "${CMAKE_CURRENT_LIST_DIR}/src"
    "${CMAKE_CURRENT_LIST_DIR}/src/stormbreak")
endif()
