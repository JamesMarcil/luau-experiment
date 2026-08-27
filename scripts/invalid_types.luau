--!strict
-- This script contains commented out type errors to test luau_analyze type checking.

type User = {
    id: number,
    name: string,
    email: string,
}

local function calculateDiscount(price: number, percentage: number): number
    return price * (1 - percentage / 100)
end

-- Valid call
local discount = calculateDiscount(100, 15)
print(string.format("Discounted price: %.2f", discount))

-- Error 1 (Commented): Passing wrong argument types (string instead of number)
-- local discount = calculateDiscount("100", 15)

-- Valid user definition
local user: User = {
    id = 12345,
    name = "Alice",
    email = "alice@example.com",
}
print(string.format("User: %s (%d)", user.name, user.id))

-- Error 2 (Commented): Missing required field 'email' and wrong type for 'id'
-- local user: User = {
--     id = "user_12345",
--     name = "Alice",
-- }

-- Error 3 (Commented): Accessing non-existent field on a typed table
-- print(user.nonExistentField)

-- Valid function return
local function getAge(): number
    return 25
end
print("Age:", getAge())

-- Error 4 (Commented): Returning a value incompatible with annotated return type
-- local function getAge(): number
--     return "twenty-five"
-- end