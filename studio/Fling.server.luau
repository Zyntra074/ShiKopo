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

Players.PlayerRemoving:Connect(function(player)
    nextLaunch[player] = nil
end)

remote.OnServerEvent:Connect(function(sender,target)
    if not authorized(sender) then return end
    if typeof(target) ~= "Instance" or not target:IsA("Player")
        or target.Parent ~= Players or target == sender then return end
    local now = os.clock()
    if now < (nextLaunch[sender] or 0) or now < (nextLaunch[target] or 0) then return end
    local source = activeRoot(sender)
    local root = activeRoot(target)
    if not source or not root then return end
    local mass = root.AssemblyMass
    if not (mass > 0 and mass < math.huge) then return end
    local delta = root.Position - source.Position
    local flat = Vector3.new(delta.X,0,delta.Z)
    local length = math.sqrt(delta.X * delta.X + delta.Z * delta.Z)
    if not (length < math.huge) then return end
    local direction = length > 0.01 and flat / length or Vector3.new(0,0,-1)
    nextLaunch[sender] = now + 2
    nextLaunch[target] = now + 2
    root:ApplyImpulse((direction * 45 + Vector3.new(0,85,0)) * mass)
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
