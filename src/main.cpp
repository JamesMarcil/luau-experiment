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

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <path-to-.luau-or-.luauc-file>" << std::endl;
        return 1;
    }

    fs::path inputPath = argv[1];

    // 1. Read file content from disk
    std::string fileContent;
    try {
        fileContent = readFile(inputPath);
    } catch (const std::exception& ex) {
        std::cerr << "File error: " << ex.what() << std::endl;
        return 1;
    }

    std::string bytecode;
    std::string extension = inputPath.extension().string();

    // 2. Check if file is source (.luau / .lua) or precompiled bytecode (.luauc)
    if (extension == ".luauc") {
        bytecode = std::move(fileContent);
        std::cout << "Loaded precompiled bytecode (" << bytecode.size() << " bytes) from: " << inputPath.string() << std::endl;
    } else {
        // Compile source code to bytecode on-the-fly using build-configuration settings
        Luau::CompileOptions options = {};
#ifdef LUAU_RUNTIME_OPT_LEVEL
        options.optimizationLevel = LUAU_RUNTIME_OPT_LEVEL;
#else
        options.optimizationLevel = 1;
#endif

#ifdef LUAU_RUNTIME_DBG_LEVEL
        options.debugLevel = LUAU_RUNTIME_DBG_LEVEL;
#else
        options.debugLevel = 1;
#endif

#ifdef LUAU_RUNTIME_TYPE_INFO_LEVEL
        options.typeInfoLevel = LUAU_RUNTIME_TYPE_INFO_LEVEL;
#else
        options.typeInfoLevel = 0;
#endif

        std::cout << "Compiling source file (" << fileContent.size() << " bytes) from: " << inputPath.string()
                  << " [Optimization: " << options.optimizationLevel
                  << ", Debug: " << options.debugLevel
                  << ", TypeInfo: " << options.typeInfoLevel << "]" << std::endl;

        bytecode = Luau::compile(fileContent, options);
    }

    // 3. Initialize Luau VM state
    lua_State* L = luaL_newstate();
    luaL_openlibs(L);

    // Register custom C++ `readline(prompt)` function in the global environment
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

    // 4. Load and execute bytecode in VM
    std::string chunkName = "=" + inputPath.filename().string();
    if (luau_load(L, chunkName.c_str(), bytecode.data(), bytecode.size(), 0) == 0) {
        if (lua_pcall(L, 0, 1, 0) == 0) {
            if (!lua_isnil(L, -1)) {
                if (lua_isnumber(L, -1)) {
                    std::cout << "Script returned: " << lua_tonumber(L, -1) << std::endl;
                } else if (lua_isstring(L, -1)) {
                    std::cout << "Script returned: " << lua_tostring(L, -1) << std::endl;
                } else if (lua_isboolean(L, -1)) {
                    std::cout << "Script returned: " << (lua_toboolean(L, -1) ? "true" : "false") << std::endl;
                }
            }
            lua_pop(L, 1);
        } else {
            std::cerr << "Runtime error: " << lua_tostring(L, -1) << std::endl;
            lua_pop(L, 1);
            lua_close(L);
            return 1;
        }
    } else {
        std::cerr << "Load error: " << lua_tostring(L, -1) << std::endl;
        lua_pop(L, 1);
        lua_close(L);
        return 1;
    }

    lua_close(L);
    return 0;
}
