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
    fs::path scriptPath = "scripts/main.luau";
    if (argc > 1) {
        scriptPath = argv[1];
    }

    // 1. Read Luau source code from file
    std::string source;
    try {
        source = readFile(scriptPath);
    } catch (const std::exception& ex) {
        std::cerr << "File error: " << ex.what() << std::endl;
        return 1;
    }

    // 2. Initialize Luau VM state
    lua_State* L = luaL_newstate();
    luaL_openlibs(L);

    // 3. Compile source into Luau bytecode
    std::string chunkName = scriptPath.filename().string();
    std::string bytecode = Luau::compile(source);

    // 4. Load and run bytecode in the VM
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
