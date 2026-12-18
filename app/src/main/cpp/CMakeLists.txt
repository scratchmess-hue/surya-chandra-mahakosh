cmake_minimum_required(VERSION 3.22.1)
project(suryachandra LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Hardened Compiler & Linker Flags
set(HARDENED_COMPILE_FLAGS
    -O2
    -fstack-protector-strong
    -D_FORTIFY_SOURCE=2
    -Wformat
    -Wformat-security
    -Wall
    -Wextra
    -fPIE
    -fvisibility=hidden
)

set(HARDENED_LINK_FLAGS
    -Wl,-z,relro
    -Wl,-z,now
    -Wl,-z,noexecstack
)

set(CORE_SOURCES
    src/ephemeris_engine.cpp
    src/solar_lunar_calendar.cpp
    src/panchanga_eclipses.cpp
    src/kundali_varga.cpp
    src/shadbala_ashtakavarga.cpp
    src/dasha_returns.cpp
    src/compatibility_muhurta.cpp
    src/wmm_vastu.cpp
    src/cheena_cv_parser.cpp
    src/vault_crypto.cpp
)

if(ANDROID)
    add_library(suryachandra SHARED
        ${CORE_SOURCES}
        src/jni_bridge.cpp
    )
    target_include_directories(suryachandra PRIVATE include)
    target_compile_options(suryachandra PRIVATE ${HARDENED_COMPILE_FLAGS})
    target_link_options(suryachandra PRIVATE ${HARDENED_LINK_FLAGS})
    target_link_libraries(suryachandra PRIVATE log android jnigraphics)
else()
    add_library(suryachandra_core STATIC ${CORE_SOURCES})
    target_include_directories(suryachandra_core PUBLIC include)
    target_compile_options(suryachandra_core PRIVATE ${HARDENED_COMPILE_FLAGS})

    option(BUILD_TESTS "Build native astronomical and crypto unit tests" ON)
    if(BUILD_TESTS)
        enable_testing()
        add_executable(test_mahakosh_core tests/test_mahakosh_core.cpp)
        target_link_libraries(test_mahakosh_core PRIVATE suryachandra_core)
        target_link_options(test_mahakosh_core PRIVATE ${HARDENED_LINK_FLAGS})
        add_test(NAME MahakoshCoreTests COMMAND test_mahakosh_core)
    endif()
endif()
