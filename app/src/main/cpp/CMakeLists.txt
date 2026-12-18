cmake_minimum_required(VERSION 3.22.1)
project(suryachandra LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(HARDENED_CXX_FLAGS
    -O2 -fstack-protector-strong -D_FORTIFY_SOURCE=2
    -Wformat -Wformat-security -Wall -Wextra -fPIE -fvisibility=hidden
)
set(HARDENED_C_FLAGS
    -O2 -fstack-protector-strong -D_FORTIFY_SOURCE=2 -fPIE -fvisibility=hidden
)
set(HARDENED_LINK_FLAGS
    -Wl,-z,relro -Wl,-z,now -Wl,-z,noexecstack
)

set(SWISSEPH_SOURCES
    third_party/swisseph/swecl.c
    third_party/swisseph/swedate.c
    third_party/swisseph/swehel.c
    third_party/swisseph/swehouse.c
    third_party/swisseph/swejpl.c
    third_party/swisseph/swemmoon.c
    third_party/swisseph/swemplan.c
    third_party/swisseph/sweph.c
    third_party/swisseph/swephlib.c
)

set(ARGON2_SOURCES
    third_party/argon2/src/argon2.c
    third_party/argon2/src/core.c
    third_party/argon2/src/blake2/blake2b.c
    third_party/argon2/src/thread.c
    third_party/argon2/src/encoding.c
    third_party/argon2/src/ref.c
)

add_library(thirdparty STATIC ${SWISSEPH_SOURCES} ${ARGON2_SOURCES})
target_include_directories(thirdparty PUBLIC
    third_party/swisseph
    third_party/argon2/include
    third_party/argon2/src
)
target_compile_definitions(thirdparty PUBLIC ARGON2_NO_THREADS=0)
target_compile_options(thirdparty PRIVATE ${HARDENED_C_FLAGS})

set(CORE_SOURCES
    src/astro.cpp
    src/calendar.cpp
    src/jyotish.cpp
    src/imageproc.cpp
    src/kdf.cpp
)

if(ANDROID)
    add_library(suryachandra SHARED ${CORE_SOURCES} src/jni_bridge.cpp)
    target_include_directories(suryachandra PRIVATE include)
    target_compile_options(suryachandra PRIVATE ${HARDENED_CXX_FLAGS})
    target_link_options(suryachandra PRIVATE ${HARDENED_LINK_FLAGS})
    target_link_libraries(suryachandra PRIVATE thirdparty log android jnigraphics)
else()
    add_library(suryachandra_core STATIC ${CORE_SOURCES})
    target_include_directories(suryachandra_core PUBLIC include)
    target_compile_options(suryachandra_core PRIVATE ${HARDENED_CXX_FLAGS})
    target_link_libraries(suryachandra_core PUBLIC thirdparty)

    enable_testing()
    add_executable(test_mk_core tests/test_mk_core.cpp)
    target_link_libraries(test_mk_core PRIVATE suryachandra_core m)
    target_link_options(test_mk_core PRIVATE ${HARDENED_LINK_FLAGS})
    add_test(NAME MkCoreTests COMMAND test_mk_core)
endif()
