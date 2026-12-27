-- >>> TAB: COMBATE
do
    local Combat = Win:Tab("Combate")


    local AimbotGroup = Combat:Group("Aimbot Principal")

    local aimLists = AimbotGroup:Lists("Aim")
    local aimbotToggle,assistToggle
    local function addRadius(sub,key,assist)
        ConfigManager:Register(key,sub:Slider("Campo de Visão (FOV)",20,500,AimbotCore:GetFOV(assist),function(v)
            AimbotCore:SetFOV(v,assist)
        end))
    end
    aimbotToggle = AimbotGroup:ToggleKeybind("Ativar Aimbot",false,AimbotCore:GetTriggerKey(),function(v)
        if v and assistToggle.Get() then assistToggle.Set(false) end
        AimbotCore:SetEnabled(v)
    end,function(key)
        AimbotCore:SetTriggerKey(key)
    end,function(sub)
        addRadius(sub,"aimbotFOV",false)
        ConfigManager:Register("aimbotRandomParts",sub:Toggle("Humanizar (Random Parts)",getgenv().RandomParts or false,function(v)
            getgenv().RandomParts = v
        end))
        ConfigManager:Register("aimbotEasing",sub:Slider("Suavização (Easing)",1,10,math.floor((getgenv().AimbotEasing or 1)*10),function(v)
            getgenv().AimbotEasing = v/10
        end))
    end)
    ConfigManager:Register("aimbotEnabled",aimbotToggle)

    assistToggle = AimbotGroup:ToggleKeybind("Aim Assist",false,AimbotCore:GetTriggerKey(true),function(v)
        if v and aimbotToggle.Get() then aimbotToggle.Set(false) end
        AimbotCore:SetEnabled(v,true)
    end,function(key)
        AimbotCore:SetTriggerKey(key,true)
    end,function(sub)
        addRadius(sub,"aimAssistFOV",true)
        ConfigManager:Register("aimAssistSmoothness",sub:Slider("Suavidade",1,20,10,function(v)
            AimbotCore:SetSmoothness(v)
        end))
    end)
    ConfigManager:Register("aimAssistEnabled",assistToggle)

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

    aimLists:InteractiveList("Exceção Jogadores", GetExPlayersListMain, function(itemName)
        AimbotCore:IgnorePlayer(itemName)
    end, function(itemName)
        AimbotCore:UnignorePlayer(itemName)
    end)

    aimLists:InteractiveList("Exceção Times", GetExTeamsListMain, function(itemName)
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

    HitboxGroup:Lists("Hitbox"):InteractiveList("Partes do Corpo", GetBodyPartsList, function(partName)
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

    local shotLists = AutoShotGroup:Lists("AutoShot")
    shotLists:InteractiveList("Exceção Jogadores", GetExPlayersListMain, function(itemName)
        AutoShotCore:IgnorePlayer(itemName)
    end, function(itemName)
        AutoShotCore:UnignorePlayer(itemName)
    end)

    shotLists:InteractiveList("Exceção Times", GetExTeamsListMain, function(itemName)
        AutoShotCore:IgnoreTeam(itemName)
    end, function(itemName)
        AutoShotCore:UnignoreTeam(itemName)
    end)

end -- End Combat Block

