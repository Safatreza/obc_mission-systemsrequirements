cmake_minimum_required(VERSION 3.18)
project(obc_sad_fsm LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ── Compiler warnings ─────────────────────────────────────────────────────────
if(MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(
        -Wall -Wextra -Wpedantic -Werror
        -Wshadow -Wconversion -Wsign-conversion
    )
endif()

# ── FSM library ───────────────────────────────────────────────────────────────
add_library(fsm STATIC
    fsm/fsm.cpp
)
target_include_directories(fsm PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# ── Test executable ───────────────────────────────────────────────────────────
add_executable(test_fsm
    tests/test_fsm.cpp
)
target_link_libraries(test_fsm PRIVATE fsm)

# Register with CTest so 'ctest' or 'cmake --build . --target test' works.
enable_testing()
add_test(NAME fsm_unit_tests COMMAND test_fsm)
