-- Local avatar only. Sample after physics, without changing other rigs or collisions.
local enableAntiFling = (function()
    local previousRoot,previousVelocity
    local zero = Vector3.new(0,0,0)
    local function reset()
        previousRoot,previousVelocity = nil,nil
    end
    local function sample(dt)
        local character = player.Character
        local root = character and character:FindFirstChild("HumanoidRootPart")
        local hum = character and character:FindFirstChildOfClass("Humanoid")
        if not root or not hum or hum.Health<=0 or root.Anchored or hum.Sit or hum.SeatPart
            or root:FindFirstChild("FlightVelocity") or dt>0.2 then
            reset()
            return
        end
        local assembly = root.AssemblyRootPart
        if assembly and not assembly:IsDescendantOf(character) then reset() return end
        local velocity,spin = root.AssemblyLinearVelocity,root.AssemblyAngularVelocity
        if not velocity or not spin then reset() return end
        if root==previousRoot then
            -- Heuristics in studs/s and radians/s. Ignore gradual acceleration and landings.
            local impulse = (velocity-previousVelocity).Magnitude
            if velocity.Magnitude>=135 and impulse>=120 and (spin.Magnitude>=32 or impulse>=300) then
                root.AssemblyLinearVelocity = previousVelocity
                root.AssemblyAngularVelocity = zero
                return
            end
        end
        previousRoot,previousVelocity = root,velocity
    end
    Runtime:AddCleanup(reset)
    return function(enabled)
        reset()
        Runtime:SetJob("AntiFling",enabled,RunService.Heartbeat,0,sample)
    end
end)()
