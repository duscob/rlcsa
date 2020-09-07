option(rlcsa_build_tests "Build all of rlcsa's tests." ON)

option(rlcsa_build_tools "Build all of rlcsa's tools." ON)

option(rlcsa_build_benchmarks "Build all of rlcsa's benchmarks." ON)


cmake_minimum_required(VERSION 3.0)


#Project Information
project(rlcsa)


# Location of internal cmake modules
set(CMAKE_MODULE_PATH
        ${CMAKE_MODULE_PATH}
        ${PROJECT_SOURCE_DIR}/cmake)


#Global Setup
set(CMAKE_CXX_STANDARD 11)


# Set common include folder for module
set(COMMON_INCLUDES
        ${PROJECT_SOURCE_DIR}/include
        ${CMAKE_INSTALL_PREFIX}/include
        ${CMAKE_PREFIX_PATH}/include)

include_directories(${COMMON_INCLUDES})


set(SOURCE_FILES
        ${PROJECT_SOURCE_DIR}/rlcsa.h
        ${PROJECT_SOURCE_DIR}/rlcsa.cpp)

add_library(rlcsa ${SOURCE_FILES})


