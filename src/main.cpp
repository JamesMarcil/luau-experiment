#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "lua.h"
#include "lualib.h"
#include "Luau/Compiler.h"

namespace fs = std::filesystem;

static std::string readBinaryFile(const fs::path& path) {
    std::ifstream file(path, std::ios::in | std::ios::binary);
    if (!file) {
        throw std::runtime_error("Could not open file: " + path.string());
    }
    std::ostringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

int main(int argc, char* argv[]) {
    fs::path bytecodePath;
#ifdef DEFAULT_BYTECODE_PATH
    bytecodePath = DEFAULT_BYTECODE_PATH;
#else
    bytecodePath = "main.luauc";
#endif

    if (argc > 1) {
        bytecodePath = argv[1];
    }

    // 1. Read precompiled Luau bytecode
    std::string bytecode;
    try {
        bytecode = readBinaryFile(bytecodePath);
    } catch (const std::exception& ex) {
        std::cerr << "File error: " << ex.what() << std::endl;
        return 1;
    }

    std::cout << "Loaded bytecode (" << bytecode.size() << " bytes) from: " << bytecodePath.string() << std::endl;

    // 2. Initialize Luau VM state
    lua_State* L = luaL_newstate();
    luaL_openlibs(L);

    // 3. Load and execute precompiled bytecode directly in VM
    std::string chunkName = "=" + bytecodePath.filename().string();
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
