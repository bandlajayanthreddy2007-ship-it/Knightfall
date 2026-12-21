
cmake_minimum_required(VERSION 3.20)

project(Knightfall
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Common compiler warnings

set(KNIGHTFALL_WARNINGS
    -Wall
    -Wextra
    -Wpedantic
    -Wconversion
    -Wshadow
)

# Common Debug sanitizers

function(enable_debug_sanitizers target)

    if(CMAKE_BUILD_TYPE STREQUAL "Debug")

        target_compile_options(${target} PRIVATE
            -fsanitize=address,undefined
            -fno-omit-frame-pointer
        )

        target_link_options(${target} PRIVATE
            -fsanitize=address,undefined
        )

    endif()

endfunction()

# =====================================
# Main Chess Engine
# =====================================

add_executable(knightfall
    src/main.cpp
    src/core/board.cpp
    src/core/attacks.cpp
)

target_include_directories(knightfall
    PRIVATE ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(knightfall
    PRIVATE ${KNIGHTFALL_WARNINGS}
)

enable_debug_sanitizers(knightfall)

# =====================================
# Board Validation Tests
# =====================================

add_executable(test_board
    tests/test_board.cpp
    src/core/board.cpp
)

target_include_directories(test_board
    PRIVATE ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(test_board
    PRIVATE ${KNIGHTFALL_WARNINGS}
)

enable_debug_sanitizers(test_board)

# =====================================
# Attack Generation Tests
# =====================================

add_executable(test_attacks
    tests/test_attacks.cpp
    src/core/attacks.cpp
)

target_include_directories(test_attacks
    PRIVATE ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(test_attacks
    PRIVATE ${KNIGHTFALL_WARNINGS}
)

enable_debug_sanitizers(test_attacks)


