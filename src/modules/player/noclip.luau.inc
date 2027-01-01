-- A referência do Infinite Yield (latest.lua, bd7d651) usa Stepped antes da física.
-- O TP cobre filhos diretos. O Noclip também cobre acessórios e ferramentas.
local AvatarCollision = (function()
    local saved = {}
    local activeCharacter
    local full, direct = false, false

    local function restore()
        for part,value in pairs(saved) do part.CanCollide = value end
        table.clear(saved)
        activeCharacter = nil
    end

    local function step()
        local character = player.Character
        if character ~= activeCharacter then restore() end
        if not character or not (full or direct) then return end
        local humanoid = character:FindFirstChildOfClass("Humanoid")
        local allParts = full and humanoid and humanoid.Health > 0
        if not (allParts or direct) then restore() return end
        activeCharacter = character
        for part,value in pairs(saved) do
            if not ((direct and part.Parent == character) or (allParts and part:IsDescendantOf(character))) then
                part.CanCollide = value
                saved[part] = nil
            end
        end
        local parts = allParts and character:GetDescendants() or character:GetChildren()
        for _,part in ipairs(parts) do
            if part:IsA("BasePart") then
                if saved[part] == nil then saved[part] = part.CanCollide end
                if part.CanCollide then part.CanCollide = false end
            end
        end
    end

    local function configure()
        Runtime:SetJob("Noclip",full,RunService.Stepped,0,step)
        Runtime:SetJob("TpPlayerColisao",direct and not full,RunService.Stepped,0,step)
        if full or direct then step() else restore() end
    end

    Runtime:Connect(player.CharacterRemoving,function(character)
        if character == activeCharacter then restore() end
    end)
    Runtime:AddCleanup(function()
        full,direct = false,false
        restore()
    end)
    return {
        setNoclip = function(enabled)
            full = enabled == true
            configure()
        end,
        setTP = function(enabled)
            direct = enabled == true
            configure()
        end,
    }
end)()

