--!strict
-- ============================================================================
-- Runtime Error Handling Demonstration in Luau
-- ============================================================================

print("=== 1. Basic Protected Calls (pcall) ===")

local function riskyDivision(a: number, b: number): number
    if b == 0 then
        error("Division by zero error!")
    end
    return a / b
end

-- Calling riskyDivision safely with pcall
local success, result = pcall(riskyDivision, 10, 2)
if success then
    print(string.format("Successful division: 10 / 2 = %d", result))
else
    print("Caught error:", result)
end

local failSuccess, failError = pcall(riskyDivision, 10, 0)
if not failSuccess then
    print(string.format("Safely caught runtime error: '%s'", tostring(failError)))
end

print("\n=== 2. Extended Protected Calls with Custom Stack Trace (xpcall) ===")

local function errorHandler(err: unknown): string
    local trace = debug.traceback(tostring(err), 2)
    return string.format("[Custom Error Handler] Intercepted error:\n%s", trace)
end

local function deeplyNestedFunction(): string
    local function levelThree(): ()
        error("Something went wrong deep inside the call stack!")
    end
    levelThree()
    return "unreachable"
end

local xpcallSuccess, xpcallMsg = xpcall(deeplyNestedFunction, errorHandler)
if not xpcallSuccess then
    print(xpcallMsg)
end

print("\n=== 3. Custom Error Objects / Structured Errors ===")

type CustomError = {
    code: number,
    message: string,
    timestamp: number,
}

local function performOperation(valid: boolean): number
    if not valid then
        local errObj: CustomError = {
            code = 404,
            message = "Resource not found",
            timestamp = os.time(),
        }
        error(errObj)
    end
    return 200
end

local opSuccess, opResult = pcall(performOperation, false)
if not opSuccess then
    if typeof(opResult) == "table" then
        local customErr = opResult :: CustomError
        print(string.format("Caught structured error [%d]: %s (Timestamp: %d)",
            customErr.code, customErr.message, customErr.timestamp))
    else
        print("Unknown error:", opResult)
    end
end

print("\n=== 4. Assertions (assert) ===")

local function validatePositiveNumber(value: number): number
    return assert(value > 0 and value, "Expected positive number!")
end

local assertSuccess, assertResult = pcall(validatePositiveNumber, -5)
if not assertSuccess then
    print("Assertion triggered safely:", assertResult)
end

return 0