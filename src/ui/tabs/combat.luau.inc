-- >>> TAB: COMBATE
do
    local Combat = Win:Tab("Combate")


    local AimbotGroup = Combat:Group("Aimbot Principal")

    local aimbotToggle
    aimbotToggle = AimbotGroup:ToggleKeybind("Ativar Aimbot", AimbotCore:IsEnabled(), AimbotCore:GetTriggerKey(), function(v)
        AimbotCore:SetEnabled(v)
    end, function(k)
        AimbotCore:SetTriggerKey(k)
    end, function(sub)
        local keyOptions = {
            "M2 (Botão Direito)",
            "M1 (Botão Esquerdo)",
            "M3 (Scroll / Meio)",
            "E", "Q", "F", "C", "V", "X", "Z", "LeftShift", "LeftControl", "LeftAlt"
        }
        local keyMap = {
            ["M2 (Botão Direito)"] = Enum.UserInputType.MouseButton2,
            ["M1 (Botão Esquerdo)"] = Enum.UserInputType.MouseButton1,
            ["M3 (Scroll / Meio)"] = Enum.UserInputType.MouseButton3,
            ["E"] = Enum.KeyCode.E,
            ["Q"] = Enum.KeyCode.Q,
            ["F"] = Enum.KeyCode.F,
            ["C"] = Enum.KeyCode.C,
            ["V"] = Enum.KeyCode.V,
            ["X"] = Enum.KeyCode.X,
            ["Z"] = Enum.KeyCode.Z,
            ["LeftShift"] = Enum.KeyCode.LeftShift,
            ["LeftControl"] = Enum.KeyCode.LeftControl,
            ["LeftAlt"] = Enum.KeyCode.LeftAlt,
        }

        sub:Dropdown("Tecla de Disparo", keyOptions, "M2 (Botão Direito)", function(selected)
            local targetKey = keyMap[selected] or Enum.UserInputType.MouseButton2
            AimbotCore:SetTriggerKey(targetKey)
            if aimbotToggle and aimbotToggle.SetKey then
                aimbotToggle.SetKey(targetKey)
            end
        end)

        local teamCheckToggle = sub:Toggle("Ignorar Aliados", getgenv().TeamCheck, function(v)
            getgenv().TeamCheck = v
        end)
        ConfigManager:Register("aimbotTeamCheck", teamCheckToggle)

        local legitToggle = sub:Toggle("Modo Legit", getgenv().LegitMode or false, function(v)
            getgenv().LegitMode = v
        end)
        ConfigManager:Register("aimbotLegit", legitToggle)

        local randomPartsToggle = sub:Toggle("Humanizar (Random Parts)", getgenv().RandomParts or false, function(v)
            getgenv().RandomParts = v
        end)
        ConfigManager:Register("aimbotRandomParts", randomPartsToggle)

        local aimAssistToggle = sub:Toggle("Modo Aim Assist (Suave)", getgenv().AimAssistMode or false, function(v)
            getgenv().AimAssistMode = v
        end)
        ConfigManager:Register("aimbotAimAssist", aimAssistToggle)

        local smoothnessSlider = sub:Slider("Suavidade (Assist)", 1, 20, 10, function(v)
            getgenv().AimbotSmoothness = v
        end)
        ConfigManager:Register("aimbotSmoothness", smoothnessSlider)

        local cursorAimToggle = sub:Toggle("Cursor Aim", AimbotCore:IsCursorAim(), function(v)
            AimbotCore:SetCursorAim(v)
        end)
        ConfigManager:Register("aimbotCursorAim", cursorAimToggle)

        local fovSlider = sub:Slider("Campo de Visão (FOV)", 20, 500, (AimbotCore:GetFOV() or 90), function(v)
            AimbotCore:SetFOV(v)
        end)
        ConfigManager:Register("aimbotFOV", fovSlider)

        local easingSlider = sub:Slider("Suavização (Easing)", 1, 10, math.floor((getgenv().AimbotEasing or 1) * 10), function(v)
            getgenv().AimbotEasing = v / 10 
        end)
        ConfigManager:Register("aimbotEasing", easingSlider)
    end)
    ConfigManager:Register("aimbotEnabled", aimbotToggle)

    local function GetExPlayersListMain()
        local list = {"Amigos"}
        for _, p in pairs(game:GetService("Players"):GetPlayers()) do
            if p ~= game:GetService("Players").LocalPlayer then
                table.insert(list, p.Name)
            end
        end
        return list
    end

    local function GetExTeamsListMain()
        local list = {}
        pcall(function()
            for _, t in pairs(game:GetService("Teams"):GetTeams()) do
                table.insert(list, t.Name)
            end
        end)
        return list
    end

    AimbotGroup:InteractiveList("Exceção Jogadores", GetExPlayersListMain, function(itemName)
        AimbotCore:IgnorePlayer(itemName)
    end, function(itemName)
        AimbotCore:UnignorePlayer(itemName)
    end)

    AimbotGroup:InteractiveList("Exceção Times", GetExTeamsListMain, function(itemName)
        AimbotCore:IgnoreTeam(itemName)
    end, function(itemName)
        AimbotCore:UnignoreTeam(itemName)
    end)

    local HitboxGroup = Combat:Group("Hitbox",2)
    local hitboxToggle = HitboxGroup:Toggle("Expandir Hitbox", HitboxExpand:IsEnabled(), function(v)
        HitboxExpand:SetEnabled(v)
    end, function(sub)
        local hitboxSizeSlider = sub:Slider("Tamanho", 1, 30, HitboxExpand:GetSize(), function(v)
            HitboxExpand:SetSize(v)
        end)
        ConfigManager:Register("hitboxSize", hitboxSizeSlider)
    end)
    ConfigManager:Register("hitboxEnabled", hitboxToggle)

    local function GetBodyPartsList()
        return {
            "Cabeça",
            "Tronco",
            "Braço Esquerdo",
            "Braço Direito",
            "Perna Esquerda",
            "Perna Direita"
        }
    end

    HitboxGroup:InteractiveList("Partes do Corpo", GetBodyPartsList, function(partName)
        HitboxExpand:AddPart(partName)
    end, function(partName)
        HitboxExpand:RemovePart(partName)
    end)

    -- >>> CATEGORIA: AUTO SHOT
    local AutoShotGroup = Combat:Group("AutoShot",2)
    local autoShotToggle = AutoShotGroup:Toggle("Ativar AutoShot", AutoShotCore:IsEnabled(), function(v)
        AutoShotCore:SetEnabled(v)
    end, function(sub)
        local intervalInput = sub:Input("Intervalo de Clique", AutoShotCore:GetIntervalMS(), 1, 10000, function(v)
            AutoShotCore:SetIntervalMS(v)
        end, "ms")
        ConfigManager:Register("autoShotInterval", intervalInput)

        local teamCheckToggle = sub:Toggle("Ignorar Aliados", AutoShotCore:IsTeamCheck(), function(v)
            AutoShotCore:SetTeamCheck(v)
        end)
        ConfigManager:Register("autoShotTeamCheck", teamCheckToggle)
    end)
    ConfigManager:Register("autoShotEnabled", autoShotToggle)

    AutoShotGroup:InteractiveList("Exceção Jogadores", GetExPlayersListMain, function(itemName)
        AutoShotCore:IgnorePlayer(itemName)
    end, function(itemName)
        AutoShotCore:UnignorePlayer(itemName)
    end)

    AutoShotGroup:InteractiveList("Exceção Times", GetExTeamsListMain, function(itemName)
        AutoShotCore:IgnoreTeam(itemName)
    end, function(itemName)
        AutoShotCore:UnignoreTeam(itemName)
    end)

end -- End Combat Block

