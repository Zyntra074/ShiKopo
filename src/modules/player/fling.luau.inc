-- [2.20] FLING CORE (contato, somente cliente)
-- Escuta o toque nas partes do avatar local e aplica um impulso ao jogador
-- tocado. Sem componente de servidor, a replicação do impulso depende da
-- posse de rede de cada personagem no jogo.
local FlingCore = (function()
    local core = {}
    local OUTWARD_SPEED, UPWARD_SPEED = 450, 220
    local REPEAT_SECONDS, REACH = 1, 16
    local active = false
    local character = nil
    local addedConnection, removedConnection = nil, nil
    local touches = {}
    local nextLaunch = {}

    local function activeRoot(who)
        local char = who and who.Character
        if not char or not char:IsDescendantOf(workspace) then return nil end
        local hum = char:FindFirstChildOfClass("Humanoid")
        local root = char:FindFirstChild("HumanoidRootPart")
        if not hum or hum.Health <= 0 or hum.Sit or hum.SeatPart then return nil end
        if not root or not root:IsA("BasePart") or root.Anchored then return nil end
        return root
    end

    local function playerFromHit(hit)
        local node = hit.Parent
        while node do
            if node:IsA("Model") then
                local target = Players:GetPlayerFromCharacter(node)
                if target then return target, node end
            end
            node = node.Parent
        end
        return nil
    end

    local function launch(char, part, hit)
        if not active or character ~= char or player.Character ~= char then return end
        if part.Parent ~= char or not part.CanTouch then return end
        if typeof(hit) ~= "Instance" or not hit:IsA("BasePart") or not hit.Parent then return end
        if hit == part or hit:IsDescendantOf(char) then return end
        local target, targetModel = playerFromHit(hit)
        if not target or target == player or target.Parent ~= Players or target.Character ~= targetModel then return end
        local sourceRoot = activeRoot(player)
        local root = activeRoot(target)
        if not sourceRoot or not root or root == sourceRoot then return end
        local delta = root.Position - sourceRoot.Position
        local length = math.sqrt(delta.X * delta.X + delta.Z * delta.Z)
        if length > REACH or math.abs(delta.Y) > REACH then return end
        local direction
        if length > 0.01 then
            direction = Vector3.new(delta.X / length, 0, delta.Z / length)
        else
            local look = sourceRoot.CFrame.LookVector
            local flat = math.sqrt(look.X * look.X + look.Z * look.Z)
            direction = flat > 0.01 and Vector3.new(look.X / flat, 0, look.Z / flat) or Vector3.new(0, 0, -1)
        end
        local mass = root.AssemblyMass
        if type(mass) ~= "number" or not (mass > 0 and mass < math.huge) then return end
        local now = os.clock()
        if now < (nextLaunch[target] or 0) then return end
        nextLaunch[target] = now + REPEAT_SECONDS
        root:ApplyImpulse((direction * OUTWARD_SPEED + Vector3.new(0, UPWARD_SPEED, 0)) * mass)
    end

    local function watch(char, child)
        if not active or character ~= char or touches[child] then return end
        if typeof(child) ~= "Instance" or not child:IsA("BasePart") or not child.CanTouch then return end
        local connection = Runtime:Connect(child.Touched, function(hit)
            if active and character == char and player.Character == char and child.Parent == char and child.CanTouch then
                Runtime:Try("Fling", launch, char, child, hit)
            end
        end)
        if connection then touches[child] = connection end
    end

    local function unwatch(child)
        local connection = touches[child]
        if connection then
            touches[child] = nil
            Runtime:Disconnect(connection)
        end
    end

    local function detach()
        for child in pairs(touches) do unwatch(child) end
        if addedConnection then Runtime:Disconnect(addedConnection); addedConnection = nil end
        if removedConnection then Runtime:Disconnect(removedConnection); removedConnection = nil end
        character = nil
    end

    local function attach(char)
        detach()
        if not active or not char then return end
        character = char
        addedConnection = Runtime:Connect(char.ChildAdded, function(child)
            if active and character == char then watch(char, child) end
        end)
        removedConnection = Runtime:Connect(char.ChildRemoved, function(child)
            if character == char then unwatch(child) end
        end)
        for _, child in ipairs(char:GetChildren()) do watch(char, child) end
    end

    function core:SetEnabled(enabled)
        enabled = enabled == true
        if active == enabled then
            if active and character ~= player.Character then attach(player.Character) end
            return
        end
        active = enabled
        nextLaunch = {}
        if active then
            if player.Character then attach(player.Character) end
        else
            detach()
        end
    end
    function core:IsEnabled() return active end

    Runtime:Connect(player.CharacterAdded, function(char)
        if active then attach(char) end
    end)
    Runtime:Connect(player.CharacterRemoving, function(char)
        if character == char then detach() end
    end)
    Runtime:Connect(Players.PlayerRemoving, function(leaving)
        nextLaunch[leaving] = nil
    end)
    Runtime:AddCleanup(function() core:SetEnabled(false) end)
    return core
end)()
local enableFling = function(enabled) FlingCore:SetEnabled(enabled) end
