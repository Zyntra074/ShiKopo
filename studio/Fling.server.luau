local studio = game:GetService("RunService"):IsStudio()
local adminId = script:GetAttribute("AdminUserId")
if adminId == nil and game.CreatorType == Enum.CreatorType.User then
    adminId = game.CreatorId
end
if not studio and (type(adminId) ~= "number" or not (adminId > 0 and adminId % 1 == 0)) then
    warn("ShiKopo: defina o atributo numérico AdminUserId no Script do servidor.")
    return
end

local function authorized(player)
    return studio or player.UserId == adminId
end

local Players = game:GetService("Players")
local remote = Instance.new("RemoteEvent")
remote.Name = "ShiKopoFling"
remote:SetAttribute("ContactMode",true)
if not studio then remote:SetAttribute("AdminUserId",adminId) end
local nextLaunch = {}

local function activeRoot(player)
    local character = player.Character
    if not character or not character:IsDescendantOf(workspace) then return end
    local humanoid = character:FindFirstChildOfClass("Humanoid")
    local root = character:FindFirstChild("HumanoidRootPart")
    if humanoid and humanoid.Health > 0 and not humanoid.Sit
        and root and root:IsA("BasePart") and not root.Anchored then
        return root
    end
end

local sessions = {}
local outwardSpeed,upwardSpeed = 450,220
local repeatSeconds = 1

local function launch(sender,hit)
    if not hit.Parent:IsA("Model") then return end
    local target = Players:GetPlayerFromCharacter(hit.Parent)
    if not target or target==sender or target.Parent~=Players then return end
    local now = os.clock()
    if now < (nextLaunch[target] or 0) then return end
    local source,root = activeRoot(sender),activeRoot(target)
    if not source or not root then return end
    local mass = root.AssemblyMass
    if not (mass>0 and mass<math.huge) then return end
    local delta = root.Position-source.Position
    local length = math.sqrt(delta.X*delta.X+delta.Z*delta.Z)
    if not (length<=16 and math.abs(delta.Y)<=16) then return end
    local direction = length>0.01 and Vector3.new(delta.X,0,delta.Z)/length or Vector3.new(0,0,-1)
    nextLaunch[target] = now+repeatSeconds
    root:ApplyImpulse((direction*outwardSpeed+Vector3.new(0,upwardSpeed,0))*mass)
end

local function detach(state)
    for _,connection in pairs(state.parts) do connection:Disconnect() end
    table.clear(state.parts)
    state.character=nil
end

local function disable(player)
    local state=sessions[player]
    if not state then return end
    sessions[player]=nil
    state.added:Disconnect()
    state.removing:Disconnect()
    detach(state)
end

local function enable(player)
    if sessions[player] then return end
    local state={parts={}}
    sessions[player]=state
    local function attach(character)
        if sessions[player]~=state or character~=player.Character then return end
        detach(state)
        state.character=character
        local function watch(part)
            if state.character~=character or part.Parent~=character or state.parts[part] then return end
            if not part:IsA("BasePart") or not part.CanTouch then return end
            state.parts[part]=part.Touched:Connect(function(hit)
                if state.character~=character or player.Character~=character or part.Parent~=character then return end
                if hit.Parent and hit.Parent~=character then launch(player,hit) end
            end)
        end
        state.parts.add=character.ChildAdded:Connect(watch)
        state.parts.remove=character.ChildRemoved:Connect(function(part)
            if state.character==character and state.parts[part] then
                state.parts[part]:Disconnect()
                state.parts[part]=nil
            end
        end)
        for _,part in ipairs(character:GetChildren()) do watch(part) end
    end
    state.added=player.CharacterAdded:Connect(attach)
    state.removing=player.CharacterRemoving:Connect(function(character)
        if state.character==character then detach(state) end
    end)
    if player.Character then attach(player.Character) end
end

Players.PlayerRemoving:Connect(function(player)
    disable(player)
    nextLaunch[player]=nil
end)

remote.OnServerEvent:Connect(function(sender,enabled)
    if not authorized(sender) or sender.Parent~=Players or type(enabled)~="boolean" then return end
    if enabled then enable(sender) else disable(sender) end
end)

remote.Parent = game:GetService("ReplicatedStorage")

local template = script:FindFirstChild("ShiKopoFlingClient")
if template and template:IsA("LocalScript") then
    local function install(player)
        if not authorized(player) then return end
        local gui = player:WaitForChild("PlayerGui",30)
        if not gui or player.Parent ~= Players or gui:FindFirstChild("ShiKopoFlingHost") then return end
        local host = Instance.new("ScreenGui")
        host.Name = "ShiKopoFlingHost"
        host.ResetOnSpawn = false
        local client = template:Clone()
        client.Enabled = true
        client.Parent = host
        host.Parent = gui
    end
    Players.PlayerAdded:Connect(install)
    for _,player in ipairs(Players:GetPlayers()) do
        task.spawn(install,player)
    end
elseif not studio then
    warn("ShiKopo: adicione o LocalScript ShiKopoFlingClient como filho deste Script.")
end
