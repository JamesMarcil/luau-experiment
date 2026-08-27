--!strict
-- Benchmark test script for timing execution & compilation
local function nbodySimulation(iterations: number): number
    local x, y, z = 0.0, 0.0, 0.0
    local vx, vy, vz = 0.01, 0.02, 0.03

    for i = 1, iterations do
        x += vx
        y += vy
        z += vz
        vx += 0.0001 * math.sin(x)
        vy += 0.0001 * math.cos(y)
        vz += 0.0001 * math.sin(z)
    end
    return x + y + z
end

local function computePrimes(limit: number): number
    local count = 0
    for n = 2, limit do
        local isPrime = true
        local root = math.floor(math.sqrt(n))
        for d = 2, root do
            if n % d == 0 then
                isPrime = false
                break
            end
        end
        if isPrime then
            count += 1
        end
    end
    return count
end

local primeCount = computePrimes(15000)
local simResult = nbodySimulation(50000)

return primeCount + math.floor(simResult)