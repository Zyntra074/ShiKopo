-- >>> TAB: LOCAL PLAYER
do
    local Local = Win:Tab("Local")
    local CharGroup = Local:Group("Personagem")
    local respawnToggle = CharGroup:Toggle("Respawn Onde Morreu", RespawnCore:IsEnabled(), function(v)
        RespawnCore:SetEnabled(v)
    end)
    ConfigManager:Register("respawnEnabled", respawnToggle)

    local UtilityGroup = Local:Group("Utilidades")
    UtilityGroup:Bind("Tecla Soltar Cursor", (getgenv().UnlockMouseKey or Enum.KeyCode.RightControl), function(key)
        getgenv().UnlockMouseKey = key
    end)
    UtilityGroup:Button("Resetar Cursor (Emergência)", function()
        MouseUnlocker:SetUnlocked(true)
        task.wait(0.1)
        MouseUnlocker:SetUnlocked(false)
    end)

    local AntiAFKGroup = Local:Group("Anti-AFK")

    -- Mini-HUD Creation
    local AFKHud = Instance.new("Frame")
    AFKHud.Name = "AFKHud"
    AFKHud.Size = UDim2.new(0, 220, 0, 100)
    AFKHud.Position = UDim2.new(0.5, -110, 0.05, 0) -- Top Center-ish
    AFKHud.BackgroundColor3 = Themes.Background
    AFKHud.BorderSizePixel = 0
    AFKHud.Visible = false
    AFKHud.Parent = SG
    AFKHud.Active = true
    -- AFKHud.Draggable = true (Deprecated and causes conflicts)
    AFKHud.ZIndex = 100 -- Ensure it's above Main

    -- Custom Dragging for Mini-HUD
    local draggingAFK, dragInputAFK, dragStartAFK, startPosAFK
    Runtime:Connect(AFKHud.InputBegan, function(input)
        if input.UserInputType == Enum.UserInputType.MouseButton1 then
            draggingAFK = true
            dragStartAFK = input.Position
            startPosAFK = AFKHud.Position
            
            Runtime:InputEnd(input,function() draggingAFK=false end)
        end
    end)

    Runtime:Connect(AFKHud.InputChanged, function(input)
        if input.UserInputType == Enum.UserInputType.MouseMovement and draggingAFK then
            local delta = input.Position - dragStartAFK
            AFKHud.Position = UDim2.new(startPosAFK.X.Scale, startPosAFK.X.Offset + delta.X, startPosAFK.Y.Scale, startPosAFK.Y.Offset + delta.Y)
        end
    end) 

    local AFKCorner = Instance.new("UICorner"); AFKCorner.CornerRadius = UDim.new(0, 8); AFKCorner.Parent = AFKHud
    local AFKStroke = Instance.new("UIStroke"); AFKStroke.Color = Themes.Accent; AFKStroke.Thickness = 1; AFKStroke.Parent = AFKHud

    -- Title
    local TitleLab = Instance.new("TextLabel")
    TitleLab.Text = "Anti Afk"
    TitleLab.Size = UDim2.new(1, 0, 0, 30)
    TitleLab.Position = UDim2.new(0, 0, 0, 5)
    TitleLab.BackgroundTransparency = 1
    TitleLab.Font = Enum.Font.GothamBold
    TitleLab.TextSize = 18
    TitleLab.TextColor3 = Themes.Accent
    TitleLab.Parent = AFKHud

    -- Divider
    local Div = Instance.new("Frame")
    Div.Size = UDim2.new(1, -20, 0, 1)
    Div.Position = UDim2.new(0, 10, 0, 35)
    Div.BackgroundColor3 = Color3.fromRGB(50,50,55)
    Div.BorderSizePixel = 0
    Div.Parent = AFKHud

    -- Status
    local StatusLab = Instance.new("TextLabel")
    StatusLab.Text = "Status: ativo"
    StatusLab.Size = UDim2.new(1, 0, 0, 25)
    StatusLab.Position = UDim2.new(0, 0, 0, 40)
    StatusLab.BackgroundTransparency = 1
    StatusLab.Font = Enum.Font.GothamBold
    StatusLab.TextSize = 16
    StatusLab.TextColor3 = Themes.Text
    StatusLab.Parent = AFKHud

    -- Time
    local TimeLab = Instance.new("TextLabel")
    TimeLab.Text = "Tempo: 00:00:00"
    TimeLab.Size = UDim2.new(1, 0, 0, 25)
    TimeLab.Position = UDim2.new(0, 0, 0, 65)
    TimeLab.BackgroundTransparency = 1
    TimeLab.Font = Enum.Font.Gotham
    TimeLab.TextSize = 16
    TimeLab.TextColor3 = Themes.Text
    TimeLab.Parent = AFKHud

    -- Logic
    local antiAfkEnabled = false
    local startTime = os.time() 

    Runtime:Connect(game:GetService("Players").LocalPlayer.Idled, function()
        if antiAfkEnabled then
            local vu = game:GetService("VirtualUser")
            vu:CaptureController()
            vu:ClickButton2(Vector2.new())
        end
    end)

    local function UpdateTimer()
        if not AFKHud.Visible then return end
        local diff = os.time() - startTime
        local h = math.floor(diff / 3600)
        local m = math.floor((diff % 3600) / 60)
        local s = diff % 60
        TimeLab.Text = string.format("Tempo: %02d:%02d:%02d", h, m, s)
    end

    local antiAfkToggle = AntiAFKGroup:Toggle("Ativar Anti-AFK", false, function(v)
        antiAfkEnabled = v
        AFKHud.Visible = v
        if v then startTime=os.time(); UpdateTimer() end
        Runtime:SetJob("AntiAFKTimer",v,RunService.Heartbeat,1,UpdateTimer)
    end)
    ConfigManager:Register("antiAfkEnabled", antiAfkToggle)

    -- >>> CATEGORIA: AUTO CLICK
    local AutoClickGroup = Local:Group("Auto Click")
    local autoClickToggle = AutoClickGroup:ToggleKeybind("Selecionar/Ativar Auto Click", AutoClickerCore:IsMainEnabled(), AutoClickerCore:GetTriggerKey(), function(v)
        AutoClickerCore:SetMainEnabled(v)
    end, function(k)
        AutoClickerCore:SetTriggerKey(k)
    end, function(sub)
        local intervalInput = sub:Input("Intervalo de Clique", AutoClickerCore:GetIntervalMS(), 1, 10000, function(v)
            AutoClickerCore:SetIntervalMS(v)
        end, "ms")
        ConfigManager:Register("autoClickInterval", intervalInput)

        sub:KeyboardMouseDisplay(AutoClickerCore:GetClickTarget(), function(selectedTarget)
            AutoClickerCore:SetClickTarget(selectedTarget)
        end)
    end)
    ConfigManager:Register("autoClickEnabled", autoClickToggle)
end -- End Local Block



