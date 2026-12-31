cmake_minimum_required(VERSION 3.20)

project(Knightfall
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

enable_testing()

find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)
pkg_check_modules(ZSTD REQUIRED IMPORTED_TARGET libzstd)

# ============================================================
# Common Compiler Warnings
# ============================================================

set(KNIGHTFALL_WARNINGS
    -Wall
    -Wextra
    -Wpedantic
    -Wconversion
    -Wshadow
)

# ============================================================
# Common Debug Sanitizers
# ============================================================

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

# ============================================================
# Main Chess Engine
# ============================================================

add_executable(knightfall
    src/main.cpp
    src/core/board.cpp
    src/core/attacks.cpp
    src/core/position.cpp
    src/core/move.cpp
    src/core/movegen.cpp
    src/core/makemove.cpp
    src/core/fen.cpp
    src/core/perft.cpp
    src/core/zobrist.cpp
    src/core/draw.cpp
    src/core/game_state.cpp
    src/core/evaluation.cpp
    src/core/search.cpp
    src/core/transposition_table.cpp
    src/core/see.cpp

    # Evaluation tuning pipeline
    src/tuning/pgn.cpp
    src/tuning/san.cpp
    src/tuning/replay.cpp
    src/tuning/dataset.cpp
    src/tuning/texel.cpp
    src/tuning/optimizer.cpp
    src/tuning/validation.cpp
)

target_include_directories(knightfall PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(knightfall PRIVATE
    ${KNIGHTFALL_WARNINGS}
)

target_link_libraries(knightfall PRIVATE Threads::Threads)

enable_debug_sanitizers(knightfall)

# ============================================================
# Bitboard Tests
# ============================================================

add_executable(test_bitboard
    tests/test_bitboard.cpp
)

target_include_directories(test_bitboard PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(test_bitboard PRIVATE
    ${KNIGHTFALL_WARNINGS}
)

enable_debug_sanitizers(test_bitboard)

add_test(NAME BitboardTests COMMAND test_bitboard)

# ============================================================
# Board Tests
# ============================================================

add_executable(test_board
    tests/test_board.cpp
    src/core/board.cpp
)

target_include_directories(test_board PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(test_board PRIVATE
    ${KNIGHTFALL_WARNINGS}
)

enable_debug_sanitizers(test_board)

add_test(NAME BoardTests COMMAND test_board)

# ============================================================
# Attack Generation Tests
# ============================================================

add_executable(test_attacks
    tests/test_attacks.cpp
    src/core/attacks.cpp
)

target_include_directories(test_attacks PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(test_attacks PRIVATE
    ${KNIGHTFALL_WARNINGS}
)

enable_debug_sanitizers(test_attacks)

add_test(NAME AttackTests COMMAND test_attacks)

# ============================================================
# Position Tests
# ============================================================

add_executable(test_position
    tests/test_position.cpp
    src/core/board.cpp
    src/core/position.cpp
    src/core/zobrist.cpp
)

target_include_directories(test_position PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(test_position PRIVATE
    ${KNIGHTFALL_WARNINGS}
)

enable_debug_sanitizers(test_position)

add_test(NAME PositionTests COMMAND test_position)

# ============================================================
# Move Representation Tests
# ============================================================

add_executable(test_move
    tests/test_move.cpp
    src/core/move.cpp
)

target_include_directories(test_move PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(test_move PRIVATE
    ${KNIGHTFALL_WARNINGS}
)

enable_debug_sanitizers(test_move)

add_test(NAME MoveTests COMMAND test_move)

# ============================================================
# Move Generation Tests
# ============================================================

add_executable(test_movegen
    tests/test_movegen.cpp
    src/core/board.cpp
    src/core/attacks.cpp
    src/core/position.cpp
    src/core/move.cpp
    src/core/movegen.cpp
    src/core/makemove.cpp
    src/core/zobrist.cpp
)

target_include_directories(test_movegen PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(test_movegen PRIVATE
    ${KNIGHTFALL_WARNINGS}
)

enable_debug_sanitizers(test_movegen)

add_test(NAME MoveGenerationTests COMMAND test_movegen)

# ============================================================
# Make/Unmake Move Tests
# ============================================================

add_executable(test_makemove
    tests/test_makemove.cpp
    src/core/board.cpp
    src/core/position.cpp
    src/core/move.cpp
    src/core/makemove.cpp
    src/core/zobrist.cpp
)

target_include_directories(test_makemove PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(test_makemove PRIVATE
    ${KNIGHTFALL_WARNINGS}
)

enable_debug_sanitizers(test_makemove)

add_test(NAME MakeUnmakeMoveTests COMMAND test_makemove)

# ============================================================
# Legal Move Generation Tests
# ============================================================

add_executable(test_legalmoves
    tests/test_legalmoves.cpp
    src/core/board.cpp
    src/core/attacks.cpp
    src/core/position.cpp
    src/core/move.cpp
    src/core/movegen.cpp
    src/core/makemove.cpp
    src/core/zobrist.cpp
)

target_include_directories(test_legalmoves PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(test_legalmoves PRIVATE
    ${KNIGHTFALL_WARNINGS}
)

enable_debug_sanitizers(test_legalmoves)

add_test(NAME LegalMoveTests COMMAND test_legalmoves)

# ============================================================
# FEN Tests
# ============================================================

add_executable(test_fen
    tests/test_fen.cpp
    src/core/board.cpp
    src/core/position.cpp
    src/core/fen.cpp
    src/core/zobrist.cpp
)

target_include_directories(test_fen PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(test_fen PRIVATE
    ${KNIGHTFALL_WARNINGS}
)

enable_debug_sanitizers(test_fen)

add_test(NAME FENTests COMMAND test_fen)

# ============================================================
# Perft Tests
# ============================================================

add_executable(test_perft
    tests/test_perft.cpp
    src/core/board.cpp
    src/core/attacks.cpp
    src/core/position.cpp
    src/core/move.cpp
    src/core/movegen.cpp
    src/core/makemove.cpp
    src/core/fen.cpp
    src/core/perft.cpp
    src/core/zobrist.cpp
)

target_include_directories(test_perft PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(test_perft PRIVATE
    ${KNIGHTFALL_WARNINGS}
)

enable_debug_sanitizers(test_perft)

add_test(NAME PerftTests COMMAND test_perft)

# ============================================================
# Zobrist Hashing Tests
# ============================================================

add_executable(test_zobrist
    tests/test_zobrist.cpp
    src/core/board.cpp
    src/core/position.cpp
    src/core/move.cpp
    src/core/makemove.cpp
    src/core/zobrist.cpp
)

target_include_directories(test_zobrist PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(test_zobrist PRIVATE
    ${KNIGHTFALL_WARNINGS}
)

enable_debug_sanitizers(test_zobrist)

add_test(NAME ZobristTests COMMAND test_zobrist)

# ============================================================
# Draw Detection Tests
# ============================================================

add_executable(test_draw
    tests/test_draw.cpp
    src/core/board.cpp
    src/core/attacks.cpp
    src/core/position.cpp
    src/core/move.cpp
    src/core/movegen.cpp
    src/core/makemove.cpp
    src/core/fen.cpp
    src/core/zobrist.cpp
    src/core/draw.cpp
)

target_include_directories(test_draw PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(test_draw PRIVATE
    ${KNIGHTFALL_WARNINGS}
)

enable_debug_sanitizers(test_draw)

add_test(NAME DrawTests COMMAND test_draw)

# ============================================================
# Game State Tests
# ============================================================

add_executable(test_game_state
    tests/test_game_state.cpp
    src/core/board.cpp
    src/core/attacks.cpp
    src/core/position.cpp
    src/core/move.cpp
    src/core/movegen.cpp
    src/core/makemove.cpp
    src/core/fen.cpp
    src/core/zobrist.cpp
    src/core/draw.cpp
    src/core/game_state.cpp
)

target_include_directories(test_game_state PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(test_game_state PRIVATE
    ${KNIGHTFALL_WARNINGS}
)

enable_debug_sanitizers(test_game_state)

add_test(NAME GameStateTests COMMAND test_game_state)

# ============================================================
# Evaluation Tests
# ============================================================

add_executable(test_evaluation
    tests/test_evaluation.cpp
    src/core/board.cpp
    src/core/position.cpp
    src/core/fen.cpp
    src/core/zobrist.cpp
    src/core/evaluation.cpp
    src/core/attacks.cpp
)

target_include_directories(test_evaluation PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(test_evaluation PRIVATE
    ${KNIGHTFALL_WARNINGS}
)

enable_debug_sanitizers(test_evaluation)

add_test(NAME EvaluationTests COMMAND test_evaluation)

# ============================================================
# Perft Divide Diagnostic
# ============================================================

add_executable(test_perft_divide
    tests/test_perft_divide.cpp
    src/core/board.cpp
    src/core/attacks.cpp
    src/core/position.cpp
    src/core/move.cpp
    src/core/movegen.cpp
    src/core/makemove.cpp
    src/core/fen.cpp
    src/core/perft.cpp
    src/core/zobrist.cpp
)

target_include_directories(test_perft_divide PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(test_perft_divide PRIVATE
    ${KNIGHTFALL_WARNINGS}
)

enable_debug_sanitizers(test_perft_divide)


# ============================================================
# Recursive Make/Unmake Integrity Tests
# ============================================================

add_executable(test_make_unmake_integrity
    tests/test_make_unmake_integrity.cpp
    src/core/board.cpp
    src/core/attacks.cpp
    src/core/position.cpp
    src/core/move.cpp
    src/core/movegen.cpp
    src/core/makemove.cpp
    src/core/fen.cpp
    src/core/zobrist.cpp
)

target_include_directories(test_make_unmake_integrity PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(test_make_unmake_integrity PRIVATE
    ${KNIGHTFALL_WARNINGS}
)

enable_debug_sanitizers(test_make_unmake_integrity)

add_test(
    NAME MakeUnmakeIntegrityTests
    COMMAND test_make_unmake_integrity
)


# ============================================================
# Search Tests
# ============================================================

add_executable(test_search
    tests/test_search.cpp
    src/core/board.cpp
    src/core/attacks.cpp
    src/core/position.cpp
    src/core/move.cpp
    src/core/movegen.cpp
    src/core/makemove.cpp
    src/core/fen.cpp
    src/core/zobrist.cpp
    src/core/draw.cpp
    src/core/evaluation.cpp
    src/core/search.cpp
    src/core/transposition_table.cpp

    src/core/see.cpp)

target_include_directories(test_search PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(test_search PRIVATE
    ${KNIGHTFALL_WARNINGS}
)

enable_debug_sanitizers(test_search)

add_test(NAME SearchTests COMMAND test_search)

# ============================================================
# Search Benchmark
# ============================================================

add_executable(benchmark_search
    tests/benchmark_search.cpp
    src/core/board.cpp
    src/core/attacks.cpp
    src/core/position.cpp
    src/core/move.cpp
    src/core/movegen.cpp
    src/core/makemove.cpp
    src/core/fen.cpp
    src/core/zobrist.cpp
    src/core/draw.cpp
    src/core/evaluation.cpp
    src/core/search.cpp
    src/core/transposition_table.cpp

    src/core/see.cpp)

target_include_directories(benchmark_search PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(benchmark_search PRIVATE
    ${KNIGHTFALL_WARNINGS}
)

target_compile_definitions(benchmark_search PRIVATE
    KNIGHTFALL_COMPILER_ID="${CMAKE_CXX_COMPILER_ID}"
    KNIGHTFALL_COMPILER_VERSION="${CMAKE_CXX_COMPILER_VERSION}"
    KNIGHTFALL_BUILD_TYPE="${CMAKE_BUILD_TYPE}"
)

target_link_libraries(benchmark_search PRIVATE Threads::Threads)


# ============================================================
# Transposition Table Tests
# ============================================================

add_executable(test_transposition_table
    tests/test_transposition_table.cpp
    src/core/transposition_table.cpp
)

target_include_directories(test_transposition_table PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(test_transposition_table PRIVATE
    ${KNIGHTFALL_WARNINGS}
)

enable_debug_sanitizers(test_transposition_table)

add_test(
    NAME TranspositionTableTests
    COMMAND test_transposition_table
)


# ============================================================
# Static Exchange Evaluation Tests
# ============================================================

add_executable(test_see
    tests/test_see.cpp
    src/core/board.cpp
    src/core/attacks.cpp
    src/core/move.cpp
    src/core/see.cpp
)

target_include_directories(test_see PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(test_see PRIVATE
    ${KNIGHTFALL_WARNINGS}
)

enable_debug_sanitizers(test_see)

add_test(NAME SEETests COMMAND test_see)


# ============================================================
# Evaluation Tuning Pipeline Tests
# ============================================================

set(KNIGHTFALL_TUNING_CORE_SOURCES
    src/core/board.cpp
    src/core/attacks.cpp
    src/core/position.cpp
    src/core/move.cpp
    src/core/movegen.cpp
    src/core/makemove.cpp
    src/core/fen.cpp
    src/core/zobrist.cpp
)

function(add_tuning_test target_name test_source)
    add_executable(${target_name}
        ${test_source}
        ${ARGN}
    )

    target_include_directories(${target_name} PRIVATE
        ${PROJECT_SOURCE_DIR}/src
    )

    target_compile_options(${target_name} PRIVATE
        ${KNIGHTFALL_WARNINGS}
    )

    enable_debug_sanitizers(${target_name})

    add_test(
        NAME ${target_name}
        COMMAND ${target_name}
    )
endfunction()

# PGN parser tests
add_tuning_test(test_pgn
    tests/test_pgn.cpp
    src/tuning/pgn.cpp
)

# SAN resolver tests
add_tuning_test(test_san
    tests/test_san.cpp
    src/tuning/san.cpp
    ${KNIGHTFALL_TUNING_CORE_SOURCES}
)

# PGN replay tests
add_tuning_test(test_replay
    tests/test_replay.cpp
    src/tuning/pgn.cpp
    src/tuning/san.cpp
    src/tuning/replay.cpp
    ${KNIGHTFALL_TUNING_CORE_SOURCES}
)

# Dataset extraction tests
add_tuning_test(test_dataset
    tests/test_dataset.cpp
    src/tuning/pgn.cpp
    src/tuning/san.cpp
    src/tuning/replay.cpp
    src/tuning/dataset.cpp
    ${KNIGHTFALL_TUNING_CORE_SOURCES}
)

# Dataset CSV persistence tests
add_tuning_test(test_dataset_io
    tests/test_dataset_io.cpp
    src/tuning/pgn.cpp
    src/tuning/san.cpp
    src/tuning/replay.cpp
    src/tuning/dataset.cpp
    ${KNIGHTFALL_TUNING_CORE_SOURCES}
)

# Texel loss tests
add_tuning_test(test_texel
    tests/test_texel.cpp
    src/tuning/texel.cpp
    src/tuning/dataset.cpp
    src/core/evaluation.cpp
    ${KNIGHTFALL_TUNING_CORE_SOURCES}
)

# Coordinate-descent optimizer tests
add_tuning_test(test_optimizer
    tests/test_optimizer.cpp
    src/tuning/optimizer.cpp
    src/tuning/texel.cpp
    src/tuning/dataset.cpp
    src/core/evaluation.cpp
    ${KNIGHTFALL_TUNING_CORE_SOURCES}
)

# Dataset validation split tests
add_tuning_test(test_validation
    tests/test_validation.cpp
    src/tuning/validation.cpp
)


# ============================================================
# PGN Dataset Builder Utility
# ============================================================

add_executable(build_dataset
    tools/build_dataset.cpp
    src/tuning/pgn.cpp
    src/tuning/san.cpp
    src/tuning/replay.cpp
    src/tuning/dataset.cpp
    ${KNIGHTFALL_TUNING_CORE_SOURCES}
)

target_include_directories(build_dataset PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(build_dataset PRIVATE
    ${KNIGHTFALL_WARNINGS}
)

enable_debug_sanitizers(build_dataset)


# ============================================================
# Baseline Texel Evaluation Utility
# ============================================================

add_executable(evaluate_baseline
    tools/evaluate_baseline.cpp
    src/tuning/texel.cpp
    src/tuning/dataset.cpp
    src/core/evaluation.cpp
    ${KNIGHTFALL_TUNING_CORE_SOURCES}
)

target_include_directories(evaluate_baseline PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(evaluate_baseline PRIVATE
    ${KNIGHTFALL_WARNINGS}
)

enable_debug_sanitizers(evaluate_baseline)

# ============================================================
# Evaluation Parameter Tuning Utility
# ============================================================

add_executable(tune_evaluation
    tools/tune_evaluation.cpp
    src/tuning/optimizer.cpp
    src/tuning/texel.cpp
    src/tuning/dataset.cpp
    src/core/evaluation.cpp
    ${KNIGHTFALL_TUNING_CORE_SOURCES}
)

target_include_directories(tune_evaluation PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(tune_evaluation PRIVATE
    ${KNIGHTFALL_WARNINGS}
)

enable_debug_sanitizers(tune_evaluation)


# ============================================================
# Evaluation Tuning Validation Utility
# ============================================================

add_executable(validate_tuning
    tools/validate_tuning.cpp
    src/tuning/validation.cpp
    src/tuning/optimizer.cpp
    src/tuning/texel.cpp
    src/tuning/dataset.cpp
    src/core/evaluation.cpp
    ${KNIGHTFALL_TUNING_CORE_SOURCES}
)

target_include_directories(validate_tuning PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(validate_tuning PRIVATE
    ${KNIGHTFALL_WARNINGS}
)

enable_debug_sanitizers(validate_tuning)


# ============================================================
# Lichess Streaming PGN Collector
# ============================================================

add_executable(lichess_collector
    tools/lichess_collector.cpp
    src/tuning/pgn.cpp
)

target_include_directories(lichess_collector PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(lichess_collector PRIVATE
    ${KNIGHTFALL_WARNINGS}
)

target_link_libraries(lichess_collector PRIVATE
    PkgConfig::ZSTD
)

enable_debug_sanitizers(lichess_collector)
