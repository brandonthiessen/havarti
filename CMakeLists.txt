cmake_minimum_required(VERSION 3.20)
project(havarti LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(HAVARTI_BUILD_TESTS "Build tests" OFF)
option(HAVARTI_BUILD_BENCHMARKS "Build benchmarks" OFF)
option(HAVARTI_ENABLE_IPO "Enable interprocedural optimization" ON)
option(HAVARTI_NATIVE_OPTIMIZATION "Optimize for the build machine's CPU" OFF)

# Link-time optimization (Release only)
if(HAVARTI_ENABLE_IPO)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT IPO_SUPPORTED OUTPUT IPO_ERROR)

    if(IPO_SUPPORTED)
        set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
    else()
        message(STATUS "IPO unavailable: ${IPO_ERROR}")
    endif()
endif()

# Native CPU optimization (GCC/Clang)
if(HAVARTI_NATIVE_OPTIMIZATION)
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "arm64|aarch64")
        set(HAVARTI_NATIVE_FLAG -mcpu=native)
    else()
        set(HAVARTI_NATIVE_FLAG -march=native)
    endif()

    add_compile_options(
        "$<$<AND:$<CONFIG:Release>,$<CXX_COMPILER_ID:GNU,Clang,AppleClang>>:${HAVARTI_NATIVE_FLAG}>"
    )
endif()

add_library(havarti_core
    src/async_trade_sink.cpp
    src/order_index.cpp
    src/order_pool.cpp
    src/orderbook.cpp
    src/price_level.cpp
    src/price_levels.cpp
)

add_library(havarti::core ALIAS havarti_core)

target_include_directories(havarti_core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

add_library(havarti_support
    support/mock_trade_sink.cpp
    support/null_trade_sink.cpp
    support/order_generator.cpp
)

add_library(havarti::support ALIAS havarti_support)

target_include_directories(havarti_support
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/support>
)

target_link_libraries(havarti_support
    PUBLIC
        havarti::core
)

if(HAVARTI_BUILD_BENCHMARKS)
    add_subdirectory(bench)
endif()

if(HAVARTI_BUILD_TESTS)
    add_subdirectory(tests)
endif()