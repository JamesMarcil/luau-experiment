#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "lua.h"
#include "lualib.h"
#include "Luau/Compiler.h"

namespace fs = std::filesystem;

static std::string readFile(const fs::path& path) {
    std::ifstream file(path, std::ios::in | std::ios::binary);
    if (!file) {
        throw std::runtime_error("Could not open file: " + path.string());
    }
    std::ostringstream ss;
    ss << file.rdbuf();
    std::string content = ss.str();

    // Strip UTF-8 BOM if present (0xEF, 0xBB, 0xBF)
    if (content.size() >= 3 &&
        static_cast<unsigned char>(content[0]) == 0xEF &&
        static_cast<unsigned char>(content[1]) == 0xBB &&
        static_cast<unsigned char>(content[2]) == 0xBF) {
        content = content.substr(3);
    }

    return content;
}

#include <chrono>
#include <iomanip>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " [--benchmark [iterations] | -b [iterations]] <path-to-.luau-or-.luauc-file>" << std::endl;
        return 1;
    }

    bool benchmarkMode = false;
    int benchmarkIterations = 1;
    fs::path inputPath;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--benchmark" || arg == "-b") {
            benchmarkMode = true;
            if (i + 1 < argc && argv[i + 1][0] != '-') {
                try {
                    int iters = std::stoi(argv[i + 1]);
                    if (iters > 0) {
                        benchmarkIterations = iters;
                        ++i;
                    }
                } catch (...) {
                    // Not a number, will be treated as path
                }
            }
        } else {
            inputPath = arg;
        }
    }

    if (inputPath.empty()) {
        std::cerr << "Error: No input script specified." << std::endl;
        return 1;
    }

    using Clock = std::chrono::high_resolution_clock;
    using DurationUs = std::chrono::duration<double, std::micro>;
    using DurationMs = std::chrono::duration<double, std::milli>;

    // 1. Read file content from disk
    auto t_read_start = Clock::now();
    std::string fileContent;
    try {
        fileContent = readFile(inputPath);
    } catch (const std::exception& ex) {
        std::cerr << "File error: " << ex.what() << std::endl;
        return 1;
    }
    auto t_read_end = Clock::now();
    double readTimeMs = DurationMs(t_read_end - t_read_start).count();

    std::string extension = inputPath.extension().string();
    bool isBytecode = (extension == ".luauc");

    Luau::CompileOptions compileOptions = {};
#ifdef LUAU_RUNTIME_OPT_LEVEL
    compileOptions.optimizationLevel = LUAU_RUNTIME_OPT_LEVEL;
#else
    compileOptions.optimizationLevel = 1;
#endif

#ifdef LUAU_RUNTIME_DBG_LEVEL
    compileOptions.debugLevel = LUAU_RUNTIME_DBG_LEVEL;
#else
    compileOptions.debugLevel = 1;
#endif

#ifdef LUAU_RUNTIME_TYPE_INFO_LEVEL
    compileOptions.typeInfoLevel = LUAU_RUNTIME_TYPE_INFO_LEVEL;
#else
    compileOptions.typeInfoLevel = 0;
#endif

    double totalCompileTimeMs = 0.0;
    double totalLoadTimeMs = 0.0;
    double totalExecTimeMs = 0.0;

    std::string lastResultString;

    for (int iter = 0; iter < benchmarkIterations; ++iter) {
        std::string bytecode;

        if (isBytecode) {
            bytecode = fileContent;
        } else {
            auto t_comp_start = Clock::now();
            bytecode = Luau::compile(fileContent, compileOptions);
            auto t_comp_end = Clock::now();
            totalCompileTimeMs += DurationMs(t_comp_end - t_comp_start).count();
        }

        // Initialize Luau VM state
        lua_State* L = luaL_newstate();
        luaL_openlibs(L);

        auto host_readline = [](lua_State* state) -> int {
            if (lua_gettop(state) >= 1 && lua_isstring(state, 1)) {
                std::cout << lua_tostring(state, 1);
                std::cout.flush();
            }
            std::string line;
            if (std::getline(std::cin, line)) {
                lua_pushlstring(state, line.data(), line.size());
            } else {
                lua_pushnil(state);
            }
            return 1;
        };
        lua_pushcfunction(L, host_readline, "readline");
        lua_setglobal(L, "readline");

        // Load bytecode into VM
        std::string chunkName = "=" + inputPath.filename().string();
        auto t_load_start = Clock::now();
        int loadStatus = luau_load(L, chunkName.c_str(), bytecode.data(), bytecode.size(), 0);
        auto t_load_end = Clock::now();
        totalLoadTimeMs += DurationMs(t_load_end - t_load_start).count();

        if (loadStatus != 0) {
            std::cerr << "Load error: " << lua_tostring(L, -1) << std::endl;
            lua_pop(L, 1);
            lua_close(L);
            return 1;
        }

        // Execute bytecode in VM
        auto t_exec_start = Clock::now();
        int pcallStatus = lua_pcall(L, 0, 1, 0);
        auto t_exec_end = Clock::now();
        totalExecTimeMs += DurationMs(t_exec_end - t_exec_start).count();

        if (pcallStatus != 0) {
            std::cerr << "Runtime error: " << lua_tostring(L, -1) << std::endl;
            lua_pop(L, 1);
            lua_close(L);
            return 1;
        }

        if (iter == 0) {
            if (!lua_isnil(L, -1)) {
                if (lua_isnumber(L, -1)) {
                    lastResultString = std::to_string(lua_tonumber(L, -1));
                } else if (lua_isstring(L, -1)) {
                    lastResultString = lua_tostring(L, -1);
                } else if (lua_isboolean(L, -1)) {
                    lastResultString = lua_toboolean(L, -1) ? "true" : "false";
                }
            }
        }
        lua_pop(L, 1);
        lua_close(L);
    }

    if (benchmarkMode) {
        double avgCompileMs = totalCompileTimeMs / benchmarkIterations;
        double avgLoadMs = totalLoadTimeMs / benchmarkIterations;
        double avgExecMs = totalExecTimeMs / benchmarkIterations;
        double avgTotalPipelineMs = avgCompileMs + avgLoadMs + avgExecMs;

        std::cout << std::fixed << std::setprecision(4);
        std::cout << "\n=================================================================" << std::endl;
        std::cout << "  BENCHMARK REPORT: " << inputPath.filename().string() << std::endl;
        std::cout << "  Format: " << (isBytecode ? "Precompiled Bytecode (.luauc)" : "Raw Source (.luau)") << std::endl;
        std::cout << "  Iterations: " << benchmarkIterations << std::endl;
        std::cout << "=================================================================" << std::endl;
        std::cout << "  File Read Time:           " << std::setw(10) << readTimeMs << " ms" << std::endl;
        if (!isBytecode) {
            std::cout << "  Bytecode Compile Time:    " << std::setw(10) << avgCompileMs << " ms (avg)" << std::endl;
        }
        std::cout << "  VM Bytecode Load Time:    " << std::setw(10) << avgLoadMs << " ms (avg)" << std::endl;
        std::cout << "  VM Execution Time:        " << std::setw(10) << avgExecMs << " ms (avg)" << std::endl;
        std::cout << "-----------------------------------------------------------------" << std::endl;
        std::cout << "  Total VM Pipeline Time:   " << std::setw(10) << avgTotalPipelineMs << " ms (avg)" << std::endl;
        std::cout << "=================================================================" << std::endl;
        if (!lastResultString.empty()) {
            std::cout << "  Script Result: " << lastResultString << std::endl;
        }
    } else {
        if (!lastResultString.empty()) {
            std::cout << "Script returned: " << lastResultString << std::endl;
        }
    }

    return 0;
}
