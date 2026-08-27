--!strict
-- This script contains intentional type errors to test luau_analyze type checking.

type User = {
    id: number,
    name: string,
    email: string,
}

local function calculateDiscount(price: number, percentage: number): number
    return price * (1 - percentage / 100)
end

-- Error 1: Passing wrong argument types (string instead of number)
local discount = calculateDiscount("100", 15)

-- Error 2: Missing required field 'email' and wrong type for 'id'
local user: User = {
    id = "user_12345",
    name = "Alice",
}

-- Error 3: Accessing non-existent field on a typed table
print(user.nonExistentField)

-- Error 4: Returning a value incompatible with annotated return type
local function getAge(): number
    return "twenty-five"
end