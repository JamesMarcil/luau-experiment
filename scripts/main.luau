-- Sample Luau script loaded from the filesystem
local function greet(name: string): string
    return string.format("Hello, %s! Loaded and executed from file.", name)
end

print(greet("World"))

local sum = 0
for i = 1, 10 do
    sum += i
end

return sum
