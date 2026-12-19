-- ShiKopo | Fling por contato (Script em ServerScriptService, não LocalScript).
-- Em experiência pessoal, 0 usa o proprietário. Em grupo, informe seu UserId.
-- Teste no Studio com dois jogadores: use o UserId do primeiro, toque no
-- segundo, confira o lançamento e repita após renascer. NPCs não são alvos.
-- Para desativar, desabilite este Script e reinicie a sessão.
local Players = game:GetService("Players")
local OWNER_ID = 0
local SPEED = 420
local LIFT = 145
local COOLDOWN = 1.25
local MAX_DISTANCE = 10

local ownerId = OWNER_ID
if ownerId == 0 and game.CreatorType == Enum.CreatorType.User then
    ownerId = game.CreatorId
end
if ownerId == 0 then
    warn("ShiKopo: configure OWNER_ID com seu UserId.")
    return
end

local nextHit = setmetatable({}, { __mode = "k" })

local function liveRoot(character)
    local humanoid = character:FindFirstChildOfClass("Humanoid")
    local root = character:FindFirstChild("HumanoidRootPart")
    if humanoid and humanoid.Health > 0 and not humanoid.SeatPart
        and root and root:IsA("BasePart") and not root.Anchored then
        return root
    end
    return nil
end

local function onTouch(owner, character, hit)
    if owner.Character ~= character or not hit then return end
    local target = hit.Parent
    if not target or not target:IsA("Model") or target == character then return end
    local player = Players:GetPlayerFromCharacter(target)
    if not player or player == owner or player.Character ~= target then return end

    local now = os.clock()
    if now < (nextHit[target] or 0) then return end
    local source = liveRoot(character)
    local root = liveRoot(target)
    if not source or not root or source.AssemblyRootPart == root.AssemblyRootPart then return end
    local delta = root.Position - source.Position
    if delta.Magnitude > MAX_DISTANCE then return end
    local flat = Vector3.new(delta.X, 0, delta.Z)
    local direction = if flat.Magnitude > 0.01 then flat.Unit else Vector3.xAxis
    local mass = root.AssemblyMass
    if mass <= 0 or mass >= math.huge then return end

    nextHit[target] = now + COOLDOWN
    local velocity = direction * SPEED + Vector3.yAxis * LIFT
    root:ApplyImpulse((velocity - root.AssemblyLinearVelocity) * mass)
end

local connections = {}
local active
local function clear()
    for _, connection in connections do connection:Disconnect() end
    table.clear(connections)
    active = nil
end

local function bind(owner, character)
    if active == character or owner.Character ~= character then return end
    clear()
    active = character
    local function watch(part)
        if not part:IsA("BasePart") or not part.CanTouch then return end
        table.insert(connections, part.Touched:Connect(function(hit)
            if part.Parent == character then onTouch(owner, character, hit) end
        end))
    end
    table.insert(connections, character.ChildAdded:Connect(watch))
    for _, part in character:GetChildren() do watch(part) end
end

local function join(player)
    if player.UserId ~= ownerId then return end
    player.CharacterAdded:Connect(function(character) bind(player, character) end)
    player.CharacterRemoving:Connect(function(character)
        if active == character then clear() end
    end)
    if player.Character then bind(player, player.Character) end
end

Players.PlayerAdded:Connect(join)
Players.PlayerRemoving:Connect(function(player)
    if player.UserId == ownerId then clear() end
end)
for _, player in Players:GetPlayers() do join(player) end
