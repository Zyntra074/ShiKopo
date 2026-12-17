-- [1] RESPAWN CORE
local RespawnCore = (function()
    local Core = { OnDeath=Runtime:Own(Instance.new("BindableEvent")), OnRespawned=Runtime:Own(Instance.new("BindableEvent")) }
    local enabled, position, generation, died = false, nil, 0, nil
    function Core:SetEnabled(value)
        enabled = value == true
        generation = generation + 1
        if not enabled then position = nil end
    end
    function Core:IsEnabled() return enabled end
    function Core:GetLastPosition() return position end
    local function onCharacter(character)
        generation = generation + 1
        local token, destination = generation, position
        Runtime:Disconnect(died)
        Runtime:Spawn(function()
            local hum = character:WaitForChild("Humanoid",10)
            local root = character:WaitForChild("HumanoidRootPart",10)
            if not Runtime.Alive or player.Character ~= character or not hum or not root then return end
            died = Runtime:Connect(hum.Died,function()
                if enabled and player.Character==character then generation=generation+1; position=root.CFrame; Core.OnDeath:Fire() end
            end)
            if not enabled or not destination then return end
            task.wait(0.2)
            local start = os.clock()
            while Runtime.Alive and enabled and generation==token and player.Character==character
                and root.Parent and hum.Health>0 and os.clock()-start<1.5 do
                root.CFrame=destination
                root.AssemblyLinearVelocity,root.AssemblyAngularVelocity=Vector3.new(),Vector3.new()
                task.wait(0.05)
            end
            if Runtime.Alive and enabled and generation==token then position=nil; Core.OnRespawned:Fire() end
        end)
    end
    Runtime:Connect(player.CharacterAdded,onCharacter)
    if player.Character then onCharacter(player.Character) end
    Runtime:AddCleanup(function() Core:SetEnabled(false); Runtime:Disconnect(died) end)
    return Core
end)()

