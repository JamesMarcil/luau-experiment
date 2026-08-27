#include <iostream>
#include <string>

#include "lua.h"
#include "lualib.h"
#include "Luau/Compiler.h"

int main(int argc, char* argv[]) {
    // 1. Initialize Luau VM state
    lua_State* L = luaL_newstate();
    luaL_openlibs(L);

    // 2. Source code to compile and run
    std::string source = R"(
        local message = "Hello from Luau VM!"
        print(message)
        return 42
    )";

    // 3. Compile source into Luau bytecode
    std::string bytecode = Luau::compile(source);

    // 4. Load and run bytecode in the VM
    if (luau_load(L, "chunk", bytecode.data(), bytecode.size(), 0) == 0) {
        if (lua_pcall(L, 0, 1, 0) == 0) {
            int result = static_cast<int>(lua_tointeger(L, -1));
            std::cout << "Luau script returned: " << result << std::endl;
            lua_pop(L, 1);
        } else {
            std::cerr << "Runtime error: " << lua_tostring(L, -1) << std::endl;
            lua_pop(L, 1);
        }
    } else {
        std::cerr << "Load error: " << lua_tostring(L, -1) << std::endl;
        lua_pop(L, 1);
    }

    lua_close(L);
    return 0;
}
