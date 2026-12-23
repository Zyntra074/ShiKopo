if not game:GetService("RunService"):IsStudio() then return end

local Players = game:GetService("Players")
local remote = Instance.new("RemoteEvent")
remote.Name = "ShiKopoStudioFling"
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
