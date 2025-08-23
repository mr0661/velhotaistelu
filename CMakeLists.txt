cmake_minimum_required(VERSION 3.19)
set(PROJECT_NAME velhotaistelu)
project(${PROJECT_NAME})
set(CMAKE_CXX_STANDARD 20)
add_compile_definitions(TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/data")
add_compile_definitions(DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
add_compile_options(-Wno-unknown-warning-option)
if(EXISTS
   "${CMAKE_BINARY_DIR}/conan_toolchain.cmake")
  message("Found '${CMAKE_BINARY_DIR}/conan_toolchain.cmake'")
else()
  message(
    FATAL_ERROR
      "conan_toolchain not found you should run:\n conan install ${CMAKE_SOURCE_DIR} --output-folder ${CMAKE_BINARY_DIR} -s build_type=${CMAKE_BUILD_TYPE}"
  )
endif()
set(NAME ${PROJECT_NAME}_static)

add_library(
  ${NAME}
  STATIC)

include_directories(../vu/include)
include_directories(../vu/source/external)
include_directories(${CMAKE_BINARY_DIR}/nans/include)
set(NANS_CUSTOM_OP_HEADER "\"${CMAKE_CURRENT_SOURCE_DIR}/src/game/nans.h\"")
add_subdirectory(build-release/nans)
add_subdirectory(
  ../vu
  ${CMAKE_CURRENT_BINARY_DIR}/vu)
add_subdirectory(src)

target_link_libraries(
  ${NAME}
  vu
  nans)

add_executable(${PROJECT_NAME} src/main.cpp)
target_link_libraries(
  ${PROJECT_NAME}
  ${NAME})

find_package(
  GTest
  REQUIRED)
set(TESTS_NAME velho_tests)
add_executable(${TESTS_NAME})
add_subdirectory(tests)
target_link_libraries(
  ${TESTS_NAME}
  ${NAME}
  GTest::gtest_main)
