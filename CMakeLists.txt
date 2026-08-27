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
    COMMAND luau_analyze --mode=strict --formatter=gnu "${CMAKE_CURRENT_SOURCE_DIR}/scripts"
    DEPENDS luau_analyze ${LUAU_SCRIPTS} "${CMAKE_CURRENT_SOURCE_DIR}/.luaurc"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    COMMENT "Running Luau static type checker (strict mode) on all scripts in scripts/..."
    VERBATIM
)

# Directory for compiled bytecode output
set(BYTECODE_DIR "${CMAKE_CURRENT_BINARY_DIR}/scripts")
file(MAKE_DIRECTORY "${BYTECODE_DIR}")

set(ALL_BYTECODE_OUTPUTS "")

# Custom commands to compile each script in scripts/ into bytecode
# In Debug: full debug symbols (-g2), standard optimization (-O1), type info (-t1)
# In Release: maximum optimization (-O2), line info (-g1), type info (-t1)
set(LUAU_COMPILE_FLAGS
    "$<$<CONFIG:Debug>:-g2>"
    "$<$<CONFIG:Debug>:-O1>"
    "$<$<NOT:$<CONFIG:Debug>>:-g1>"
    "$<$<NOT:$<CONFIG:Debug>>:-O2>"
    "-t1"
)

foreach(SCRIPT_FILE ${LUAU_SCRIPTS})
    get_filename_component(SCRIPT_NAME_WE ${SCRIPT_FILE} NAME_WE)
    set(OUTPUT_BYTECODE "${BYTECODE_DIR}/${SCRIPT_NAME_WE}.luauc")
    list(APPEND ALL_BYTECODE_OUTPUTS "${OUTPUT_BYTECODE}")

    add_custom_command(
        OUTPUT "${OUTPUT_BYTECODE}"
        COMMAND luau_compile --binary ${LUAU_COMPILE_FLAGS} "${SCRIPT_FILE}" > "${OUTPUT_BYTECODE}"
        DEPENDS luau_compile "${SCRIPT_FILE}"
        VERBATIM
        COMMAND_EXPAND_LISTS
        COMMENT "Compiling ${SCRIPT_FILE} to ${OUTPUT_BYTECODE}..."
    )
endforeach()

add_custom_target(compile_luau_scripts
    DEPENDS ${ALL_BYTECODE_OUTPUTS}
)

add_executable(luau_experiment
    src/main.cpp
    ${ALL_BYTECODE_OUTPUTS}
)

add_dependencies(luau_experiment compile_luau_scripts)

target_include_directories(luau_experiment PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(luau_experiment PRIVATE
    Luau.VM
    Luau.Compiler
)

target_compile_definitions(luau_experiment PRIVATE
    $<$<CONFIG:Debug>:LUAU_RUNTIME_OPT_LEVEL=1>
    $<$<CONFIG:Debug>:LUAU_RUNTIME_DBG_LEVEL=2>
    $<$<NOT:$<CONFIG:Debug>>:LUAU_RUNTIME_OPT_LEVEL=2>
    $<$<NOT:$<CONFIG:Debug>>:LUAU_RUNTIME_DBG_LEVEL=1>
    LUAU_RUNTIME_TYPE_INFO_LEVEL=1
)

set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT luau_experiment)
set_target_properties(luau_experiment PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    VS_DEBUGGER_COMMAND_ARGUMENTS "--benchmark 50 ${BYTECODE_DIR}/benchmark.luauc"
)

# Custom target to run comparative benchmark between .luau source and .luauc bytecode
add_custom_target(run_benchmark
    COMMAND luau_experiment --benchmark 100 "${CMAKE_CURRENT_SOURCE_DIR}/scripts/benchmark.luau"
    COMMAND luau_experiment --benchmark 100 "${BYTECODE_DIR}/benchmark.luauc"
    DEPENDS luau_experiment compile_luau_scripts
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    COMMENT "Running performance benchmark harness (.luau vs .luauc)..."
    VERBATIM
)

