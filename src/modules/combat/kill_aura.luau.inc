-- [2.5] KILL AURA CORE
local KillAuraCore = (function()
    local Players = game:GetService("Players")
    local RunService = game:GetService("RunService")
    local KillAura = {}
    local player = Players.LocalPlayer
    local isEnabled = false
    local targetMode = "Todos" -- "Todos", "Amigos", "PlayerName"
    local teamTargetMode = "Nada" -- "Nada" or TeamName
    local tpPositionMode = "Em Cima" -- "Em Cima" (padrão), "Atrás", "Dentro"

    local function getCFrameOffset()
        if tpPositionMode == "Atrás" then
            return CFrame.new(0, 0, 4)
        elseif tpPositionMode == "Dentro" then
            return CFrame.new(0, 0, 0)
        else -- "Em Cima" (Padrão)
            return CFrame.new(0, 4.5, 0)
        end
    end

    local function isSameTeam(targetPlayer)
        if targetMode ~= "Todos" then return false end
        if not getgenv().TeamCheck then return false end
        return TeamManager.IsAlly(targetPlayer)
    end

    local function isTeamMatch(targetPlayer)
        if teamTargetMode == "Nada" then return true end
        if targetPlayer.Team and targetPlayer.Team.Name == teamTargetMode then return true end
        -- Fallback for TeamColor if needed, but usually Team Name is enough
        return false
    end

    local function findNearestTarget()
        local nearestTarget = nil
        local nearestDistance = math.huge
        local myRoot = player.Character and player.Character:FindFirstChild("HumanoidRootPart")
        if not myRoot then return nil end

        for _, targetPlayer in pairs(Runtime:GetPlayers()) do
            if targetPlayer ~= player then
                local shouldCheck = false
                
                -- FILTERING LOGIC
                if targetMode == "Todos" then
                    if not isSameTeam(targetPlayer) and isTeamMatch(targetPlayer) then shouldCheck = true end
                elseif targetMode == "Amigos" then
                    if Runtime:IsFriend(targetPlayer) and isTeamMatch(targetPlayer) then shouldCheck = true end
                else
                    -- Specific Player (modified: MUST MATCH TEAM if one is selected)
                    if (targetPlayer.Name == targetMode or targetPlayer.DisplayName == targetMode) and isTeamMatch(targetPlayer) then
                        shouldCheck = true 
                    end
                end

                if shouldCheck then
                    local char = targetPlayer.Character
                    if char and char:FindFirstChild("HumanoidRootPart") and char:FindFirstChild("Humanoid") and char.Humanoid.Health > 0 then
                        local dist = (char.HumanoidRootPart.Position - myRoot.Position).Magnitude
                        -- For specific player, distance doesn't matter (we always want them), but used for nearest if multiple match (unlikely)
                        if dist < nearestDistance then
                            nearestDistance = dist
                            nearestTarget = targetPlayer
                        end
                    end
                end
            end
        end
        return nearestTarget
    end

    local currentTarget = nil
    local collisions = setmetatable({}, {__mode="k"})
    local function restoreCollisions()
        for part, value in pairs(collisions) do
            if part.Parent then part.CanCollide=value end
        end
        collisions=setmetatable({}, {__mode="k"})
    end

    local function update()
        if not isEnabled then 
            currentTarget = nil
            return 
        end

        -- Check if current target is still valid
        if currentTarget then
            local char = currentTarget.Character
            if not char or not char:FindFirstChild("HumanoidRootPart") or not char:FindFirstChild("Humanoid") or char.Humanoid.Health <= 0 then
                currentTarget = nil
            end
            -- Validte Team in Real-Time (e.g. Prison Life arrest)
            if currentTarget and (not isTeamMatch(currentTarget) or isSameTeam(currentTarget)) then
                currentTarget = nil
            end
        end

        -- Find new target if we don't have one
        if not currentTarget then
            currentTarget = findNearestTarget()
        end

        -- Teleport execution
        if currentTarget and currentTarget.Character and currentTarget.Character:FindFirstChild("HumanoidRootPart") then
            if player.Character and player.Character:FindFirstChild("HumanoidRootPart") then
                local targetRoot = currentTarget.Character.HumanoidRootPart
                local newCFrame = targetRoot.CFrame * getCFrameOffset()
                player.Character.HumanoidRootPart.CFrame = newCFrame
            end
        end
    end

    -- Noclip Logic
    local function noclip()
        if isEnabled and player.Character then
            for _, part in pairs(player.Character:GetChildren()) do
                if part:IsA("BasePart") and part.CanCollide then
                    if collisions[part]==nil then collisions[part]=part.CanCollide end
                    part.CanCollide = false
                end
            end
        end
    end

    function KillAura:TeleportOnce()
        local target = findNearestTarget()
        if target and target.Character and target.Character:FindFirstChild("HumanoidRootPart") then
            if player.Character and player.Character:FindFirstChild("HumanoidRootPart") then
                local targetRoot = target.Character.HumanoidRootPart
                local newCFrame = targetRoot.CFrame * getCFrameOffset()
                player.Character.HumanoidRootPart.CFrame = newCFrame
                return target
            end
        end
        return nil
    end

    function KillAura:SetEnabled(enabled)
        isEnabled = enabled==true
        currentTarget=nil
        if not isEnabled then restoreCollisions() end
        Runtime:SetJob("TpPlayer",isEnabled,RunService.Heartbeat,0,update)
        Runtime:SetJob("TpPlayerColisao",isEnabled,RunService.Stepped,0,noclip)
        if getgenv then getgenv().KillAuraEnabled = isEnabled end
    end
    function KillAura:SetTargetMode(mode)
        targetMode = mode or "Todos"
        currentTarget = nil -- Reset target logic to force rescanning
    end
    function KillAura:SetTeamTarget(teamName)
        teamTargetMode = teamName or "Nada"
        currentTarget = nil
    end
    function KillAura:SetPositionMode(posMode)
        tpPositionMode = posMode or "Em Cima"
    end
    function KillAura:GetPositionMode()
        return tpPositionMode
    end
    function KillAura:IsEnabled() return isEnabled end
    if getgenv then isEnabled = getgenv().KillAuraEnabled or false else isEnabled = false end

    local initial=isEnabled
    isEnabled=false
    KillAura:SetEnabled(initial)
    Runtime:AddCleanup(function() KillAura:SetEnabled(false) end)
    return KillAura
end)()

