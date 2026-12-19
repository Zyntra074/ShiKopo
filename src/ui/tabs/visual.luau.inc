-- >>> TAB: VISUAL
do
    local Visual = Win:Tab("Visual")

    local ESPGroup = Visual:Group("ESP Jogadores")
    local outline = ESPGroup:Toggle("Outline",false,function(enabled)
        Win:PreviewAvatar(enabled)
    end)
    ConfigManager:Register("avatarPreviewEnabled",outline)

    local espToggle = ESPGroup:Toggle("Ativar ESP (Box)", ESPCore:IsEnabled(), function(v)
        ESPCore:SetEnabled(v)
    end, function(sub)
        sub:SetWidth(320)
        local espNamesToggle = sub:ToggleSlider("Mostrar Nomes", 8, 24, (getgenv().ESPNameSize or 12), (getgenv().ESPNames or false), function(v)
            getgenv().ESPNames = v
        end, function(v)
            getgenv().ESPNameSize = v
        end)
        ConfigManager:Register("espNames", espNamesToggle)

        local espHealthToggle = sub:Toggle("Barra de Vida", (getgenv().ESPHealth or false), function(v)
            getgenv().ESPHealth = v
        end)
        ConfigManager:Register("espHealth", espHealthToggle)

        local espTracersToggle = sub:Toggle("Linhas (Tracers)", (getgenv().ESPTracers or false), function(v)
            getgenv().ESPTracers = v
        end)
        ConfigManager:Register("espTracers", espTracersToggle)

        local espInventoryToggle = sub:Toggle("Mostrar Inventário (Barra)", (getgenv().ESPInventory or false), function(v)
            getgenv().ESPInventory = v
        end)
        ConfigManager:Register("espInventory", espInventoryToggle)
    end)
    ConfigManager:Register("espEnabled", espToggle)

    -- ============================================
    -- GRUPO: ALERTA DE AMEAÇA (HIGH ALERT)
    -- ============================================
    local AlertGroup = Visual:Group("Alerta de Ameaça (High Alert)",2)
    local alertToggle = AlertGroup:Toggle("High Alert (Bordas)", HighAlertCore:IsEnabled(), function(v)
        HighAlertCore:SetEnabled(v)
    end, function(sub)
        local alertTeamToggle = sub:Toggle("Ignorar Aliados (Time)", HighAlertCore:IsTeamCheck(), function(v)
            HighAlertCore:SetTeamCheck(v)
        end)
        ConfigManager:Register("highAlertTeamCheck", alertTeamToggle)

        local alertArrowToggle = sub:Toggle("Seta Direcional (Centro)", HighAlertCore:IsArrowEnabled(), function(v)
            HighAlertCore:SetArrowEnabled(v)
        end)
        ConfigManager:Register("highAlertArrow", alertArrowToggle)

        local alertThicknessSlider = sub:Slider("Tamanho da Borda", 3, 50, HighAlertCore:GetBorderThickness(), function(v)
            HighAlertCore:SetBorderThickness(v)
        end)
        ConfigManager:Register("highAlertThickness", alertThicknessSlider)

        local alertRadiusSlider = sub:Slider("Distância da Seta", 30, 300, HighAlertCore:GetArrowRadius(), function(v)
            HighAlertCore:SetArrowRadius(v)
        end)
        ConfigManager:Register("highAlertArrowRadius", alertRadiusSlider)

        local alertSizeSlider = sub:Slider("Tamanho da Seta", 8, 50, HighAlertCore:GetArrowSize(), function(v)
            HighAlertCore:SetArrowSize(v)
        end)
        ConfigManager:Register("highAlertArrowSize", alertSizeSlider)
    end)
    ConfigManager:Register("highAlertEnabled", alertToggle)
    
    -- ============================================
    -- GRUPO: MINIMAPA (RADAR)
    -- ============================================
    local MinimapGroup = Visual:Group("Minimapa (Radar)")
    local minimapToggle = MinimapGroup:Toggle("Ativar Minimapa", MinimapCore:IsEnabled(), function(v)
        MinimapCore:SetEnabled(v)
    end, function(sub)
        local shapeSel = sub:ShapeSelector("Formato", MinimapCore:IsRound(), function(isRound)
            MinimapCore:SetRound(isRound)
        end)
        ConfigManager:Register("minimapRound", shapeSel)

        local lockToggle = sub:Toggle("Travar (Não Arrastar)", MinimapCore:IsLocked(), function(v)
            MinimapCore:SetLocked(v)
        end)
        ConfigManager:Register("minimapLocked", lockToggle)

        local terrainToggle = sub:Toggle("Mostrar Mapa (Terreno)", MinimapCore:IsTerrain(), function(v)
            MinimapCore:SetTerrain(v)
        end)
        ConfigManager:Register("minimapTerrain", terrainToggle)

        local sizeSlider = sub:Slider("Tamanho do HUD", 100, 300, MinimapCore:GetSize(), function(v)
            MinimapCore:SetSize(v)
        end)
        ConfigManager:Register("minimapSize", sizeSlider)

        local zoomSlider = sub:Slider("Distância (Zoom)", 50, 500, MinimapCore:GetZoom(), function(v)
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

