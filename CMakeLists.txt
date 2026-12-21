
cmake_minimum_required(VERSION 3.20)

project(Knightfall
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(knightfall
    src/main.cpp
    src/core/board.cpp
)

target_include_directories(knightfall
    PRIVATE ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(knightfall
    PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -Wconversion
    -Wshadow
)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_options(knightfall PRIVATE
        -fsanitize=address,undefined
        -fno-omit-frame-pointer
    )
    target_link_options(knightfall PRIVATE
        -fsanitize=address,undefined
    )
endif()

# Board validation executable

add_executable(test_board
    tests/test_board.cpp
    src/core/board.cpp
)

target_include_directories(test_board
    PRIVATE ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(test_board
    PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -Wconversion
    -Wshadow
)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_options(test_board PRIVATE
        -fsanitize=address,undefined
        -fno-omit-frame-pointer
    )

    target_link_options(test_board PRIVATE
        -fsanitize=address,undefined
    )
endif()
