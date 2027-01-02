-- >>> TAB: VISUAL
do
    local Visual = Win:Tab("Visual")

    local ESPGroup = Visual:Group("ESP Jogadores")
    local outline = ESPGroup:OutlineButton(function(enabled)
        Win:PreviewAvatar(enabled)
    end)
    ConfigManager:Register("avatarPreviewEnabled",outline)

    local espToggle = ESPGroup:Toggle("Ativar ESP (Box)", ESPCore:IsEnabled(), function(v)
        ESPCore:SetEnabled(v)
    end, function(sub)
        sub:SetTitle("ESP")
        sub:SetWidth(320)
        local env = getgenv()
        local colors,lockColors = {},nil
        local teamColors = sub:Toggle("Cor do time",env.ESPTeamColors==true,function(value)
            env.ESPTeamColors=value
            lockColors(value)
        end)
        ConfigManager:Register("espTeamColors",teamColors)
        local function coloredToggle(label,key,field)
            local toggle = sub:Toggle(label,env[field]==true,function(v) env[field]=v end)
            ConfigManager:Register(key,toggle)
            local colorKey = field.."Color"
            local color = sub:Color(toggle,function(value) env[colorKey]=value end)
            table.insert(colors,color)
            ConfigManager:Register(key.."Color",color)
            ConfigManager:Register(key.."RGB",color.RGB)
        end
        coloredToggle("Box","espBox","ESPBox")
        coloredToggle("Mostrar Nomes","espNames","ESPNames")

        local espHealthToggle = sub:Toggle("Barra de Vida", (getgenv().ESPHealth or false), function(v)
            getgenv().ESPHealth = v
        end)
        ConfigManager:Register("espHealth", espHealthToggle)

        coloredToggle("Linhas (Tracers)","espTracers","ESPTracers")

        lockColors=sub:ColorLock(teamColors,colors)
        lockColors(teamColors.Get())

        local espInventoryToggle = sub:Toggle("Mostrar Inventário (Barra)", (getgenv().ESPInventory or false), function(v)
            getgenv().ESPInventory = v
        end)
        ConfigManager:Register("espInventory", espInventoryToggle)
    end)
    ConfigManager:Register("espEnabled", espToggle)

    -- ============================================
    -- GRUPO: MINIMAPA (RADAR)
    -- ============================================
    local MinimapGroup = Visual:Group("Minimapa (Radar)",2)
    local minimapToggle = MinimapGroup:Toggle("Ativar Minimapa", MinimapCore:IsEnabled(), function(v)
        MinimapCore:SetEnabled(v)
    end, function(sub)
        local shapeSel,heading = sub:ShapeSelector("Formato", MinimapCore:IsRound(), function(isRound)
            MinimapCore:SetRound(isRound)
        end, MinimapCore:IsHeadingUp(), function(value)
            MinimapCore:SetHeadingUp(value)
        end)
        ConfigManager:Register("minimapHeadingUp",heading)
        ConfigManager:Register("minimapRound", shapeSel)

        local lockToggle = sub:Toggle("Travar (Não Arrastar)", MinimapCore:IsLocked(), function(v)
            MinimapCore:SetLocked(v)
        end)
        ConfigManager:Register("minimapLocked", lockToggle)

        local terrainToggle = sub:Toggle("Mostrar Mapa (Terreno)", MinimapCore:IsTerrain(), function(v)
            MinimapCore:SetTerrain(v)
        end)
        ConfigManager:Register("minimapTerrain", terrainToggle)

        local sizeSlider = sub:Slider("Tamanho do HUD", MinimapCore.MinSize, MinimapCore.MaxSize, MinimapCore:GetSize(), function(v)
            MinimapCore:SetSize(v)
        end)
        ConfigManager:Register("minimapSize", sizeSlider)

        local zoomSlider = sub:Slider("Distância (Zoom)", MinimapCore.MinZoom, MinimapCore.MaxZoom, MinimapCore:GetZoom(), function(v)
            MinimapCore:SetZoom(v)
        end)
        ConfigManager:Register("minimapZoom", zoomSlider)

        local renderSlider = sub:Slider("Render", 100, 2000, MinimapCore:GetRender(), function(v)
            MinimapCore:SetRender(v)
        end)
        ConfigManager:Register("minimapRender", renderSlider)
    end)
    ConfigManager:Register("minimapEnabled", minimapToggle)
    
end -- End Visual Block

