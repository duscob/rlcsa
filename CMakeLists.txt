option(rlcsa_build_tests "Build all of rlcsa's tests." ON)

option(rlcsa_build_tools "Build all of rlcsa's tools." ON)

option(rlcsa_build_benchmarks "Build all of rlcsa's benchmarks." ON)


cmake_minimum_required(VERSION 3.2)


#Project Information
project(rlcsa)


# Location of internal cmake modules
set(CMAKE_MODULE_PATH
        ${CMAKE_MODULE_PATH}
        ${PROJECT_SOURCE_DIR}/cmake)

# Guard against in-source builds and bad build-type strings
include(ConfigSafeGuards)


#Global Setup
set(CMAKE_CXX_STANDARD 17)


# Set common include folder for module
set(COMMON_INCLUDES
        ${PROJECT_SOURCE_DIR}
        ${CMAKE_INSTALL_PREFIX}/include
        ${CMAKE_PREFIX_PATH}/include)

include_directories(${COMMON_INCLUDES})

set(CMAKE_CXX_FLAGS_DEBUG "-O0 -ggdb -g")
set(CMAKE_CXX_FLAGS_RELEASE "-Ofast -fstrict-aliasing -DNDEBUG -march=native")
set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-g -ggdb -Ofast -fstrict-aliasing -march=native")

set(SOURCE_FILES
        ${PROJECT_SOURCE_DIR}/rlcsa.h
        ${PROJECT_SOURCE_DIR}/rlcsa.cpp
        # bits/*
        ${PROJECT_SOURCE_DIR}/bits/array.h
        ${PROJECT_SOURCE_DIR}/bits/array.cpp
        ${PROJECT_SOURCE_DIR}/bits/bitbuffer.h
        ${PROJECT_SOURCE_DIR}/bits/bitbuffer.cpp
        ${PROJECT_SOURCE_DIR}/bits/bitvector.h
        ${PROJECT_SOURCE_DIR}/bits/bitvector.cpp
        ${PROJECT_SOURCE_DIR}/bits/deltavector.h
        ${PROJECT_SOURCE_DIR}/bits/deltavector.cpp
        ${PROJECT_SOURCE_DIR}/bits/multiarray.h
        ${PROJECT_SOURCE_DIR}/bits/multiarray.cpp
        ${PROJECT_SOURCE_DIR}/bits/nibblevector.h
        ${PROJECT_SOURCE_DIR}/bits/nibblevector.cpp
        ${PROJECT_SOURCE_DIR}/bits/rlevector.h
        ${PROJECT_SOURCE_DIR}/bits/rlevector.cpp
        ${PROJECT_SOURCE_DIR}/bits/succinctvector.h
        ${PROJECT_SOURCE_DIR}/bits/succinctvector.cpp
        ${PROJECT_SOURCE_DIR}/bits/vectors.h
        # misc/*
        ${PROJECT_SOURCE_DIR}/misc/definitions.h
        ${PROJECT_SOURCE_DIR}/misc/parameters.h
        ${PROJECT_SOURCE_DIR}/misc/parameters.cpp
        ${PROJECT_SOURCE_DIR}/misc/utils.h
        ${PROJECT_SOURCE_DIR}/misc/utils.cpp
        # ./*
        ${PROJECT_SOURCE_DIR}/adaptive_samples.h
        ${PROJECT_SOURCE_DIR}/adaptive_samples.cpp
        ${PROJECT_SOURCE_DIR}/alphabet.h
        ${PROJECT_SOURCE_DIR}/alphabet.cpp
        ${PROJECT_SOURCE_DIR}/docarray.h
        ${PROJECT_SOURCE_DIR}/docarray.cpp
        ${PROJECT_SOURCE_DIR}/lcpsamples.h
        ${PROJECT_SOURCE_DIR}/lcpsamples.cpp
        ${PROJECT_SOURCE_DIR}/rlcsa_builder.h
        ${PROJECT_SOURCE_DIR}/rlcsa_builder.cpp
        ${PROJECT_SOURCE_DIR}/sampler.h
        ${PROJECT_SOURCE_DIR}/sampler.cpp
        ${PROJECT_SOURCE_DIR}/sasamples.h
        ${PROJECT_SOURCE_DIR}/sasamples.cpp
        ${PROJECT_SOURCE_DIR}/suffixarray.h
        ${PROJECT_SOURCE_DIR}/suffixarray.cpp
)

find_package(OpenMP REQUIRED)
set(LIBS ${OpenMP_CXX_LIBRARIES})

add_library(rlcsa ${SOURCE_FILES})
target_link_libraries(rlcsa ${LIBS})


if (rlcsa_build_benchmarks)
    include(ConfigGBenchmark)

    find_library(GFLAGS_LIB gflags REQUIRED)
    find_package(Threads)

    find_package(sdsl)
    if (NOT sdsl_FOUND)
        include(ConfigSDSL)
    endif ()

    set(RLCSA_LIB rlcsa)
    set(LIBS ${LIBS} ${RLCSA_LIB})

    add_executable(bm_build_items benchmark/bm_build_items.cpp)
    target_link_libraries(bm_build_items "${GFLAGS_LIB};benchmark;${LIBS};")

    add_executable(bm_locate benchmark/bm_locate.cpp)
    target_link_libraries(bm_locate "${GFLAGS_LIB};benchmark;${LIBS};")
endif ()
