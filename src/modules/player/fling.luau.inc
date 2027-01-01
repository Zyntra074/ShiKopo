-- Fling por caminhada (walkfling), somente cliente.
-- O avatar local continua normal: sem noclip, densidade, Massless ou giro.
-- O mecanismo segue o walkfling usado em scripts da comunidade: a cada
-- Heartbeat aplica um pulso breve de AssemblyLinearVelocity no HumanoidRootPart
-- (ou Torso/UpperTorso), restaura o valor original no RenderStepped e aplica
-- um pequeno acrescimo vertical alternado no Stepped. O pulso e o contato
-- resultante arremessam outros jogadores sem deixar residuo no avatar local.
-- Referencia comunitaria: 18drsl-bot/walkfling-gui e o prototipo local
-- fling-basico.lua. O Infinite Yield oficial nao possui comando walkfling.
local FlingCore = (function()
    local core = {}
    local POWER = 50000
    local UPWARD = Vector3.new(0, 50000, 0)
    local FLIP = 0.1

    local active = false
    local pulse = nil
    local settle = nil
    local flipSign = 1

    local function getRoot(char)
        return char:FindFirstChild("HumanoidRootPart")
            or char:FindFirstChild("Torso")
            or char:FindFirstChild("UpperTorso")
    end

    local function setVelocity(part, velocity)
        if part and part.Parent then
            pcall(function() part.AssemblyLinearVelocity = velocity end)
        end
    end

    local function validRoot(char)
        if not char or not char.Parent then return nil end
        local hum = char:FindFirstChildOfClass("Humanoid")
        local root = getRoot(char)
        if not hum or not hum.Parent or not root or root.Parent ~= char then return nil end
        if hum.Health <= 0 then return nil end
        return root
    end

    local function dropPulse(restore)
        local p = pulse
        pulse = nil
        if restore and p and p.Root.Parent then
            setVelocity(p.Root, p.Original)
        end
        return p
    end

    local function dropSettle(restore)
        local s = settle
        settle = nil
        if restore and s and s.Root.Parent then
            setVelocity(s.Root, s.Original)
        end
        return s
    end

    local function release()
        dropPulse(true)
        dropSettle(true)
        flipSign = 1
    end

    local function stepPulse()
        if not active then return end
        local char = player.Character
        local root = validRoot(char)
        if pulse and (not root or pulse.Char ~= char or pulse.Root ~= root) then
            dropPulse(true)
        end
        if settle and (not root or settle.Char ~= char or settle.Root ~= root) then
            dropSettle(true)
        end
        if not root or root.Anchored then
            dropPulse(true)
            dropSettle(true)
            return
        end
        if pulse then return end
        local base = root.AssemblyLinearVelocity
        if settle then
            -- Remove apenas o acrescimo vertical aplicado pelo proprio Fling.
            if settle.Delta then
                base = base - Vector3.new(0, settle.Delta, 0)
            end
            settle = nil
        end
        pulse = { Char = char, Root = root, Original = base }
        setVelocity(root, base * POWER + UPWARD)
    end

    local function stepRestore()
        if not active then return end
        local p = pulse
        if not p then return end
        pulse = nil
        if p.Root.Parent then setVelocity(p.Root, p.Original) end
        local char = player.Character
        local root = validRoot(char)
        if root and root == p.Root and char == p.Char and not root.Anchored then
            settle = { Char = p.Char, Root = p.Root, Original = p.Original, Delta = nil }
        end
    end

    local function stepFlip()
        if not active then return end
        local s = settle
        if not s or s.Delta ~= nil then return end
        local char = player.Character
        local root = validRoot(char)
        if not root or root ~= s.Root or char ~= s.Char or root.Anchored then
            settle = nil
            return
        end
        local delta = FLIP * flipSign
        flipSign = -flipSign
        setVelocity(s.Root, s.Original + Vector3.new(0, delta, 0))
        s.Delta = delta
    end

    local function releaseCharacter(char)
        if pulse and pulse.Char == char then dropPulse(true) end
        if settle and settle.Char == char then dropSettle(true) end
    end

    function core:SetEnabled(enabled)
        enabled = enabled == true
        if active == enabled then return end
        active = enabled
        if active then
            flipSign = 1
            Runtime:SetJob("Fling", true, RunService.Heartbeat, 0, stepPulse)
            Runtime:SetJob("FlingRestore", true, RunService.RenderStepped, 0, stepRestore)
            Runtime:SetJob("FlingFlip", true, RunService.Stepped, 0, stepFlip)
        else
            Runtime:SetJob("Fling", false, RunService.Heartbeat, 0, stepPulse)
            Runtime:SetJob("FlingRestore", false, RunService.RenderStepped, 0, stepRestore)
            Runtime:SetJob("FlingFlip", false, RunService.Stepped, 0, stepFlip)
            release()
        end
    end
    function core:IsEnabled() return active end

    Runtime:Connect(player.CharacterRemoving, function(char)
        releaseCharacter(char)
    end)
    Runtime:Connect(player.CharacterAdded, function()
        if not active then return end
        local char = player.Character
        if pulse and pulse.Char ~= char then dropPulse(true) end
        if settle and settle.Char ~= char then dropSettle(true) end
    end)
    Runtime:AddCleanup(function()
        active = false
        release()
    end)
    return core
end)()
local enableFling = function(enabled) FlingCore:SetEnabled(enabled) end
