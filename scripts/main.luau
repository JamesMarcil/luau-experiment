--!strict
-- ============================================================================
-- Comprehensive Luau Syntax & Feature Demonstration
-- ============================================================================

print("=== 1. Gradual Typing & Type Aliases ===")
type Point2D = {
    x: number,
    y: number,
}

type Shape = 
    | { kind: "circle", radius: number }
    | { kind: "rectangle", width: number, height: number }

type Result<T, E> = 
    | { success: true, value: T }
    | { success: false, error: E }

local origin: Point2D = { x = 0, y = 0 }
print(string.format("Origin Point: (%d, %d)", origin.x, origin.y))

print("\n=== 2. Generic Functions & Type Inference ===")
local function map<T, U>(list: {T}, transform: (T) -> U): {U}
    local result: {U} = {}
    for i, item in ipairs(list) do
        table.insert(result, transform(item))
    end
    return result
end

local numbers = { 1, 2, 3, 4, 5 }
local squares = map(numbers, function(n: number): number
    return n * n
end)
print("Squares:", table.concat(map(squares, tostring), ", "))

print("\n=== 3. Compound Assignment Operators ===")
local counter = 10
counter += 5
counter *= 2
counter -= 4
counter /= 2
print("Counter result after (10 + 5) * 2 - 4 / 2:", counter)

print("\n=== 4. If-Else Expressions (Ternary Operator) ===")
local score = 85
local grade = if score >= 90 then "A"
              elseif score >= 80 then "B"
              elseif score >= 70 then "C"
              else "F"
print(string.format("Score %d receives grade: %s", score, grade))

print("\n=== 5. String Interpolation ===")
local user = "Luau Developer"
local version = "0.735"
local greeting = `Welcome, {user}! Running precompiled Luau bytecode (tag: {version}).`
print(greeting)

print("\n=== 6. Pattern Matching with Discriminated Unions ===")
local function computeArea(s: Shape): number
    if s.kind == "circle" then
        return math.pi * s.radius * s.radius
    elseif s.kind == "rectangle" then
        return s.width * s.height
    end
    error("Unknown shape")
end

local circle: Shape = { kind = "circle", radius = 5 }
local rect: Shape = { kind = "rectangle", width = 4, height = 6 }
print(string.format("Circle area: %.2f", computeArea(circle)))
print(string.format("Rectangle area: %.2f", computeArea(rect)))

print("\n=== 7. Object-Oriented Programming (Metatables) ===")
local Vector = {}
Vector.__index = Vector

type VectorImpl = {
    x: number,
    y: number,
    magnitude: (self: VectorImpl) -> number,
    add: (self: VectorImpl, other: VectorImpl) -> VectorImpl,
}

function Vector.new(x: number, y: number): VectorImpl
    local self = setmetatable({ x = x, y = y }, Vector)
    return (self :: any) :: VectorImpl
end

function Vector:magnitude(): number
    return math.sqrt(self.x * self.x + self.y * self.y)
end

function Vector:add(other: VectorImpl): VectorImpl
    return Vector.new(self.x + other.x, self.y + other.y)
end

local v1 = Vector.new(3, 4)
local v2 = Vector.new(1, 2)
local v3 = v1:add(v2)
print(string.format("Vector v1 magnitude: %.1f", v1:magnitude()))
print(string.format("Vector v1 + v2: (%d, %d)", v3.x, v3.y))

print("\n=== 8. Generalized Iteration (pairs/ipairs omitted) ===")
local inventory = { sword = 1, shield = 2, potion = 5 }
for item, count in inventory do
    print(string.format(" - %s: %d", item, count))
end

return 100