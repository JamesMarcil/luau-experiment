--!strict
-- ============================================================================
-- Unhandled Runtime Error Demonstration in Luau
-- ============================================================================
-- When an unhandled error occurs in Luau without pcall/xpcall:
-- 1. The VM halts execution of the active chunk.
-- 2. lua_pcall in the host application (C++) returns a non-zero error status.
-- 3. The error message with line numbers is placed on top of the Lua stack.
-- ============================================================================

local function computeRatio(numerator: number, denominator: number): number
    if denominator == 0 then
        error("Unhandled Fatal Error: denominator cannot be zero in computeRatio()!")
    end
    return numerator / denominator
end

local function stepTwo(): number
    return computeRatio(100, 0)
end

local function stepOne(): number
    print("Executing stepOne()...")
    return stepTwo()
end

print("Starting execution of unhandled_error.luau...")
local result = stepOne()
print("This line will NEVER be reached! Result:", result)

return result