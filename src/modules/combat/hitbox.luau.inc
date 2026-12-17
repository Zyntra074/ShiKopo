-- [3] HITBOX EXPAND
local HitboxExpand = (function()
    local Players = game:GetService("Players")
    local RunService = game:GetService("RunService")
    local HitboxExpand = {}
    local player = Players.LocalPlayer

    local Config = { Size = 10, Disabled = true }
    local selectedParts = {} -- Ex: { ["Cabeça"] = true, ["HumanoidRootPart"] = true }
    local originalProperties = setmetatable({}, {__mode="k"})
    local update

    -- Mapeamento amigável de partes do corpo para os nomes padrão em R6 e R15
    local PartMappings = {
        ["Cabeça"] = {"Head"},
        ["Tronco"] = {"Torso", "UpperTorso", "LowerTorso"},
        ["Braço Esquerdo"] = {"Left Arm", "LeftUpperArm", "LeftLowerArm", "LeftHand"},
        ["Braço Direito"] = {"Right Arm", "RightUpperArm", "RightLowerArm", "RightHand"},
        ["Perna Esquerda"] = {"Left Leg", "LeftUpperLeg", "LeftLowerLeg", "LeftFoot"},
        ["Perna Direita"] = {"Right Leg", "RightUpperLeg", "RightLowerLeg", "RightFoot"}
    }

    function HitboxExpand:RestoreParts()
        for part, props in pairs(originalProperties) do
            if part and part.Parent then
                pcall(function()
                    part.Size = props.Size
                    part.Transparency = props.Transparency
                    part.CanCollide = props.CanCollide
                    part.Massless = props.Massless
                end)
            end
        end
        originalProperties = setmetatable({}, {__mode="k"})
    end

    function HitboxExpand:SetEnabled(enabled)
        Config.Disabled = not enabled
        if not enabled then self:RestoreParts() end
        Runtime:SetJob("Hitbox",enabled,RunService.Heartbeat,"Hitbox",update)
    end
    function HitboxExpand:IsEnabled() return not Config.Disabled end

    function HitboxExpand:SetSize(size) Config.Size=math.clamp(tonumber(size) or 10,1,30) end
    function HitboxExpand:GetSize() return Config.Size end

    function HitboxExpand:AddPart(friendlyName)
        selectedParts[friendlyName] = true
    end

    function HitboxExpand:RemovePart(friendlyName)
        selectedParts[friendlyName] = nil
        self:RestoreParts()
    end

    function HitboxExpand:SetSelectedParts(value)
        self:RestoreParts()
        selectedParts=value
    end

    function HitboxExpand:GetSelectedParts()
        return selectedParts
    end

    update=function()
        if not Config.Disabled then
            for _, v in pairs(Runtime:GetPlayers()) do
                if v ~= player and v.Character then
                    pcall(function()
                        local char = v.Character
                        -- Se nenhuma parte específica for escolhida na lista, expande por padrão a Cabeça
                        local activeMappings = selectedParts
                        if next(activeMappings) == nil then
                            activeMappings = { ["Cabeça"] = true }
                        end

                        for friendlyName, _ in pairs(activeMappings) do
                            local realPartNames = PartMappings[friendlyName]
                            if realPartNames then
                                for _, partName in ipairs(realPartNames) do
                                    local part = char:FindFirstChild(partName)
                                    if part and part:IsA("BasePart") then
                                        if not originalProperties[part] then
                                            originalProperties[part] = {
                                                Size = part.Size,
                                                Transparency = part.Transparency,
                                                CanCollide = part.CanCollide,
                                                Massless = part.Massless
                                            }
                                        end
                                        local size=Vector3.new(Config.Size,Config.Size,Config.Size)
                                        if part.Size~=size then part.Size=size end
                                        if part.Transparency~=0.7 then part.Transparency=0.7 end
                                        if part.CanCollide then part.CanCollide=false end
                                        if not part.Massless then part.Massless=true end
                                    end
                                end
                            end
                        end
                    end)
                end
            end
        end
    end
    Runtime:AddCleanup(function() HitboxExpand:SetEnabled(false) end)
    return HitboxExpand
end)()

