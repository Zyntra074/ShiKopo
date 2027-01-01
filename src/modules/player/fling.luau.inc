-- Fling por contato no metodo do Infinite Yield (somente cliente).
-- Referencia: DarkNetworks/Infinite-Yield, latest.lua (fling/unfling, 5.9.3).
-- Densidade infinita + noclip + Massless + velocidade zerada e um
-- BodyAngularVelocity alternando 99999 rad/s por 0,2 s e zero por 0,1 s.
-- Ao contrario do original, as propriedades originais sao restauradas e
-- apenas o BodyAngularVelocity criado aqui e removido.
local FlingCore = (function()
    local core = {}
    local ZERO = Vector3.new(0, 0, 0)
    local SPIN = Vector3.new(0, 99999, 0)
    local TORQUE = Vector3.new(0, math.huge, 0)
    local DENSITY, FRICTION, ELASTICITY = math.huge, 0.3, 0.5
    local PREPARE_TIME, SPIN_TIME, PAUSE_TIME = 0.1, 0.2, 0.1
    local BODY_NAME = "ShiKopoFlingSpin"
    local active = false
    local rig = nil

    local function getRoot(char)
        return char:FindFirstChild("HumanoidRootPart")
            or char:FindFirstChild("Torso")
            or char:FindFirstChild("UpperTorso")
    end

    local function track(current, part)
        local info = current.Originals[part]
        if not info then
            info = { Collide = part.CanCollide }
            current.Originals[part] = info
        end
        return info
    end

    local function applyPhysics(current, part)
        local info = track(current, part)
        if not info.PhysicsSaved then
            info.PhysicsSaved = true
            info.Physics = part.CustomPhysicalProperties
        end
        part.CustomPhysicalProperties = PhysicalProperties.new(DENSITY, FRICTION, ELASTICITY)
    end

    local function applyDirect(current, part)
        applyPhysics(current, part)
        local info = track(current, part)
        if not info.MasslessSaved then
            info.MasslessSaved = true
            info.Massless = part.Massless
        end
        part.CanCollide = false
        part.Massless = true
        part.AssemblyLinearVelocity = ZERO
    end

    local function applyNoclip(current)
        for _, child in ipairs(current.Character:GetDescendants()) do
            if child:IsA("BasePart") then
                track(current, child)
                if child.CanCollide then child.CanCollide = false end
            end
        end
    end

    local function cleanup()
        local current = rig
        if not current then return end
        rig = nil
        if current.Body then
            pcall(function() current.Body:Destroy() end)
            current.Body = nil
        end
        for part, info in pairs(current.Originals) do
            if part.Parent then
                if info.Collide ~= nil then
                    pcall(function() part.CanCollide = info.Collide end)
                end
                if info.MasslessSaved then
                    pcall(function() part.Massless = info.Massless end)
                end
                if info.PhysicsSaved then
                    pcall(function() part.CustomPhysicalProperties = info.Physics end)
                end
            end
        end
        current.Originals = {}
    end

    local function createBody(current)
        local body = Instance.new("BodyAngularVelocity")
        body.Name = BODY_NAME
        body.Parent = current.Root
        body.AngularVelocity = SPIN
        body.MaxTorque = TORQUE
        body.P = math.huge
        current.Body = body
        current.SpinOn = true
        current.PhaseTime = 0
    end

    local function update(current, dt)
        if not current.Body then
            current.Elapsed = current.Elapsed + dt
            if current.Elapsed + 0.000001 < PREPARE_TIME then return end
            createBody(current)
            return
        end
        if current.Body.Parent ~= current.Root then
            pcall(function() current.Body:Destroy() end)
            current.Body = nil
            createBody(current)
            return
        end
        current.PhaseTime = current.PhaseTime + dt
        local limit = current.SpinOn and SPIN_TIME or PAUSE_TIME
        if current.PhaseTime + 0.000001 >= limit then
            current.PhaseTime = 0
            current.SpinOn = not current.SpinOn
        end
        current.Body.AngularVelocity = current.SpinOn and SPIN or ZERO
    end

    local function setup(char)
        if not char or not char.Parent then return false end
        local hum = char:FindFirstChildOfClass("Humanoid")
        local root = getRoot(char)
        if not hum or not root or hum.Health <= 0 then return false end
        local current = {
            Character = char, Root = root, Humanoid = hum,
            Originals = {}, Elapsed = 0, PhaseTime = 0, SpinOn = false, Body = nil,
        }
        for _, child in ipairs(char:GetDescendants()) do
            if child:IsA("BasePart") then applyPhysics(current, child) end
        end
        for _, child in ipairs(char:GetChildren()) do
            if child:IsA("BasePart") then applyDirect(current, child) end
        end
        applyNoclip(current)
        rig = current
        return true
    end

    local function valid(char)
        if not rig or rig.Character ~= char or not char.Parent then return false end
        if not rig.Humanoid.Parent or not rig.Root.Parent then return false end
        if rig.Root.Parent ~= char or getRoot(char) ~= rig.Root then return false end
        return rig.Humanoid.Health > 0
    end

    local function step(dt)
        local char = player.Character
        if rig and not valid(char) then cleanup() end
        if not rig and active and char then setup(char) end
        if rig then
            applyNoclip(rig)
            update(rig, tonumber(dt) or 1/60)
        end
    end

    function core:SetEnabled(enabled)
        enabled = enabled == true
        if active == enabled then
            if active and not rig then setup(player.Character) end
            return
        end
        active = enabled
        if active then
            Runtime:SetJob("Fling", true, RunService.Stepped, 0, step)
            setup(player.Character)
        else
            Runtime:SetJob("Fling", false, RunService.Stepped, 0, step)
            cleanup()
        end
    end
    function core:IsEnabled() return active end

    Runtime:Connect(player.CharacterRemoving, function(char)
        if rig and rig.Character == char then cleanup() end
    end)
    Runtime:AddCleanup(function()
        active = false
        cleanup()
    end)
    return core
end)()
local enableFling = function(enabled) FlingCore:SetEnabled(enabled) end
