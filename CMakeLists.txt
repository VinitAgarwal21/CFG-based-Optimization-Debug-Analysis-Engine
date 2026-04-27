cmake_minimum_required(VERSION 3.14)
project(cfg_engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Include headers
include_directories(${CMAKE_SOURCE_DIR}/include)

# Collect all source files
set(SOURCES
    src/lexer.cpp
    src/parser.cpp
    src/ir.cpp
    src/cfg.cpp
    src/dataflow.cpp
    src/cost_model.cpp
    src/optimizer.cpp
    src/debug_analysis.cpp
    src/dependency.cpp
    src/graphviz_export.cpp
    src/json_export.cpp
    src/main.cpp
)

# Build executable
add_executable(cfg_engine ${SOURCES})

# Output to project root for convenience
set_target_properties(cfg_engine PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}
)
