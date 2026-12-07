cmake_minimum_required(VERSION 3.10)


#Project Information
project(rlcsa)

option(RLCSA_ENABLE_BENCHMARKS "Enable benchmarks of ${PROJECT_NAME} project." ON)


# Location of internal cmake modules
set(CMAKE_MODULE_PATH
        ${CMAKE_MODULE_PATH}
        ${PROJECT_SOURCE_DIR}/cmake)

# Guard against in-source builds and bad build-type strings
include(ConfigSafeGuards)


#Global Setup
set(CMAKE_CXX_STANDARD 17)

set(CMAKE_CXX_FLAGS_DEBUG "-O0 -ggdb -g")
set(CMAKE_CXX_FLAGS_RELEASE "-Ofast -fstrict-aliasing -DNDEBUG -march=native")
set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-g -ggdb -Ofast -fstrict-aliasing -march=native")

# Always link with libstdc++fs.a (std::filesystem) when using GCC 8.
# Note: This command makes sure that this option comes pretty late on the cmdline.
link_libraries("$<$<AND:$<CXX_COMPILER_ID:GNU>,$<VERSION_LESS:$<CXX_COMPILER_VERSION>,9.0>>:-lstdc++fs>")
add_link_options(LINKER:--as-needed)


# Set common include folder for module
set(COMMON_INCLUDES
        ${PROJECT_SOURCE_DIR}
        ${CMAKE_INSTALL_PREFIX}/include
        ${CMAKE_PREFIX_PATH}/include)

include_directories(${COMMON_INCLUDES})

# Build targets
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


if (RLCSA_ENABLE_BENCHMARKS)
    set(benchmark_LIBS rlcsa ${LIBS})

    include(ConfigSRIBenchmark)

    find_package(benchmark 1.6)
    if (NOT benchmark_FOUND)
        include(ConfigGBenchmark)
    endif ()
    list(APPEND benchmark_LIBS benchmark::benchmark benchmark::benchmark_main)

    find_library(GFLAGS_LIB gflags REQUIRED)
    list(APPEND benchmark_LIBS ${GFLAGS_LIB})
    find_package(Threads)
    list(APPEND benchmark_LIBS ${CMAKE_THREAD_LIBS_INIT})

    find_package(sdsl 3.0)
    if (NOT sdsl_FOUND)
        include(ConfigSDSL)
    endif ()

    add_executable(bm_build_items benchmark/bm_build_items.cpp)
    target_link_libraries(bm_build_items "${benchmark_LIBS}")

    add_executable(bm_locate benchmark/bm_locate.cpp)
    target_link_libraries(bm_locate "${benchmark_LIBS}")

    add_executable(bm_space benchmark/bm_space.cpp)
    target_link_libraries(bm_space "${benchmark_LIBS}")
endif ()
