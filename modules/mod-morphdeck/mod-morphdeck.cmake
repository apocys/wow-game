# MorphDeck: register pure unit tests with the core unit_tests target (src/test/CMakeLists.txt).
# Module sources are collected from src/ only, so tests/ and tools/ are never compiled into the server.
if (BUILD_TESTING)
  file(GLOB MORPHDECK_TEST_SOURCES "${CMAKE_SOURCE_DIR}/modules/mod-morphdeck/tests/*.cpp")
  set_property(GLOBAL APPEND PROPERTY ACORE_MODULE_TEST_SOURCES ${MORPHDECK_TEST_SOURCES})
  set_property(GLOBAL APPEND PROPERTY ACORE_MODULE_TEST_INCLUDES
    "${CMAKE_SOURCE_DIR}/modules/mod-morphdeck/src")
endif()
