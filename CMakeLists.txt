# Tests on the computer for the plain C++ parts of the kit (the test tone, the volume curve). The rest of the kit needs the Arduino core and is built with PlatformIO
# as part of a firmware (esp-speaker, esp-multiroom-server).
#   cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure
cmake_minimum_required(VERSION 3.16)
project(esp_device_kit_tests CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
add_compile_options(-Wall -Wextra -Wno-unused-parameter)

add_library(kit_pure STATIC ${CMAKE_SOURCE_DIR}/src/tone.cpp ${CMAKE_SOURCE_DIR}/src/volume_curve.cpp ${CMAKE_SOURCE_DIR}/src/wifi_rules.cpp ${CMAKE_SOURCE_DIR}/src/web_page.cpp ${CMAKE_SOURCE_DIR}/src/mini_json.cpp)
target_include_directories(kit_pure PUBLIC ${CMAKE_SOURCE_DIR}/src)

file(GLOB TEST_SRC ${CMAKE_SOURCE_DIR}/test/*.cpp)
add_executable(unit_tests ${TEST_SRC})
target_link_libraries(unit_tests kit_pure)
target_include_directories(unit_tests PRIVATE ${CMAKE_SOURCE_DIR}/test)

enable_testing()
add_test(NAME unit_tests COMMAND unit_tests)

# the layers: this kit depends on nothing of Sendspin
add_test(NAME kit_has_no_sendspin_dependency COMMAND ${CMAKE_COMMAND} -DSRC=${CMAKE_SOURCE_DIR} -P ${CMAKE_SOURCE_DIR}/tools/check_layers.cmake)
