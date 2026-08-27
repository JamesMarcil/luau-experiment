cmake_minimum_required(VERSION 4.4)
project(luau_experiment CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Disable Luau CLI and tests when building as a dependency
set(LUAU_BUILD_CLI OFF CACHE BOOL "" FORCE)
set(LUAU_BUILD_TESTS OFF CACHE BOOL "" FORCE)

add_subdirectory(extern/luau)

# Add Luau compiler CLI target directly
add_executable(luau_compile
    extern/luau/CLI/src/Compile.cpp
    extern/luau/CLI/src/Coverage.cpp
    extern/luau/CLI/src/FileUtils.cpp
    extern/luau/CLI/src/Flags.cpp
)
target_include_directories(luau_compile PRIVATE
    extern/luau/CLI/include
    extern/luau/Common/include
    extern/luau/Ast/include
    extern/luau/Compiler/include
    extern/luau/CodeGen/include
    extern/luau/VM/include
)
target_link_libraries(luau_compile PRIVATE
    Luau.Compiler
    Luau.CodeGen
    Luau.VM
    Luau.Ast
    Luau.Common
)

# Add Luau type analyzer CLI target
add_executable(luau_analyze
    extern/luau/CLI/src/Analyze.cpp
    extern/luau/CLI/src/AnalyzeRequirer.cpp
    extern/luau/CLI/src/Coverage.cpp
    extern/luau/CLI/src/FileUtils.cpp
    extern/luau/CLI/src/Flags.cpp
)
target_include_directories(luau_analyze PRIVATE
    extern/luau/CLI/include
    extern/luau/Common/include
    extern/luau/Ast/include
    extern/luau/Analysis/include
    extern/luau/Config/include
    extern/luau/Require/include
)
target_link_libraries(luau_analyze PRIVATE
    Luau.Analysis
    Luau.Require
    Luau.CLI.lib
    Luau.Ast
    Luau.Common
)

# Find all Luau scripts in the scripts directory
file(GLOB_RECURSE LUAU_SCRIPTS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/*.luau"
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/*.lua"
)

# Custom target to run Luau type checking on all scripts in scripts/
add_custom_target(check_luau_types
    COMMAND luau_analyze "${CMAKE_CURRENT_SOURCE_DIR}/scripts"
    DEPENDS luau_analyze ${LUAU_SCRIPTS}
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    COMMENT "Running Luau static type checker on all scripts in scripts/..."
    VERBATIM
)

# Path for compiled bytecode output
set(BYTECODE_OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/main.luauc")

# Custom command to compile scripts/main.luau using luau_compile into bytecode
add_custom_command(
    OUTPUT "${BYTECODE_OUTPUT}"
    COMMAND luau_compile --binary "${CMAKE_CURRENT_SOURCE_DIR}/scripts/main.luau" > "${BYTECODE_OUTPUT}"
    DEPENDS luau_compile "${CMAKE_CURRENT_SOURCE_DIR}/scripts/main.luau"
    VERBATIM
    COMMENT "Compiling scripts/main.luau to bytecode..."
)

add_custom_target(compile_luau_scripts
    DEPENDS "${BYTECODE_OUTPUT}"
)

add_executable(luau_experiment
    src/main.cpp
    "${BYTECODE_OUTPUT}"
)

add_dependencies(luau_experiment compile_luau_scripts)

target_include_directories(luau_experiment PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(luau_experiment PRIVATE
    Luau.VM
    Luau.Compiler
)

set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT luau_experiment)
set_target_properties(luau_experiment PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    VS_DEBUGGER_COMMAND_ARGUMENTS "${BYTECODE_OUTPUT}"
)

