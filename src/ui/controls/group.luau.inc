            function GroupObj:Toggle(text, default, callback, subConfigCallback, extraBtnText, extraBtnCallback, extraBtn2Text, extraBtn2Callback)
                local TFrame = CreateElementFrame(text)
                local hasSub = type(subConfigCallback) == "function"
                local hasExtra = extraBtnText and type(extraBtnCallback) == "function"
                local hasExtra2 = extraBtn2Text and type(extraBtn2Callback) == "function"
                
                local rightOffset = 50
                if hasSub then rightOffset = 78 end

                local TLab = Instance.new("TextLabel")
                TLab.Text = text
                TLab.Position = UDim2.new(0, 10, 0, 0)
                TLab.BackgroundTransparency = 1
                TLab.Font = Enum.Font.GothamMedium
                TLab.TextColor3 = Themes.Text
                TLab.TextSize = 13
                TLab.TextXAlignment = Enum.TextXAlignment.Left
                TLab.Parent = TFrame
                
                local totalExtraWidth = 0

                if hasExtra then
                    local ExtraBtn = Instance.new("TextButton")
                    ExtraBtn.Size = UDim2.new(0, 70, 0, 24)
                    ExtraBtn.Position = UDim2.new(1, -(rightOffset + 74), 0.5, -12)
                    ExtraBtn.BackgroundColor3 = Themes.Accent
                    ExtraBtn.Text = extraBtnText
                    ExtraBtn.Font = Enum.Font.GothamBold
                    ExtraBtn.TextColor3 = Color3.fromRGB(255, 255, 255)
                    ExtraBtn.TextSize = 11
                    ExtraBtn.ZIndex = 86
                    ExtraBtn.Parent = TFrame
                    local EBC = Instance.new("UICorner"); EBC.CornerRadius = UDim.new(0, 6); EBC.Parent = ExtraBtn
                    local EBS = Instance.new("UIStroke"); EBS.Color = Color3.fromRGB(255, 255, 255); EBS.Thickness = 1; EBS.Transparency = 0.8; EBS.Parent = ExtraBtn

                    Runtime:Connect(ExtraBtn.MouseButton1Click, function()
                        Runtime:Try("interface", extraBtnCallback)
                    end)
                    totalExtraWidth = 78
                end

                if hasExtra2 then
                    local ExtraBtn2 = Instance.new("TextButton")
                    ExtraBtn2.Size = UDim2.new(0, 84, 0, 24)
                    ExtraBtn2.Position = UDim2.new(1, -(rightOffset + totalExtraWidth + 88), 0.5, -12)
                    ExtraBtn2.BackgroundColor3 = Color3.fromRGB(45, 45, 55)
                    ExtraBtn2.Text = extraBtn2Text
                    ExtraBtn2.Font = Enum.Font.GothamBold
                    ExtraBtn2.TextColor3 = Themes.Accent
                    ExtraBtn2.TextSize = 11
                    ExtraBtn2.ZIndex = 86
                    ExtraBtn2.Parent = TFrame
                    local EBC2 = Instance.new("UICorner"); EBC2.CornerRadius = UDim.new(0, 6); EBC2.Parent = ExtraBtn2
                    local EBS2 = Instance.new("UIStroke"); EBS2.Color = Themes.Accent; EBS2.Thickness = 1; EBS2.Transparency = 0.6; EBS2.Parent = ExtraBtn2

                    Runtime:Connect(ExtraBtn2.MouseButton1Click, function()
                        Runtime:Try("interface", extraBtn2Callback, ExtraBtn2)
                    end)
                    totalExtraWidth = totalExtraWidth + 92
                end

                TLab.Size = UDim2.new(1, -(rightOffset + totalExtraWidth + 10), 1, 0)
                
                local TBtn = Instance.new("TextButton")
                TBtn.Size = UDim2.new(0, 40, 0, 20)
                TBtn.Position = UDim2.new(1, -50, 0.5, -10)
                TBtn.BackgroundColor3 = default and Themes.Accent or Color3.fromRGB(60,60,65)
                TBtn.Text = ""
                TBtn.ZIndex = 86
                TBtn.Parent = TFrame
                local TBC = Instance.new("UICorner"); TBC.CornerRadius = UDim.new(1, 0); TBC.Parent = TBtn
                
                local circle = Instance.new("Frame")
                circle.Size = UDim2.new(0, 16, 0, 16)
                circle.Position = default and UDim2.new(1, -18, 0.5, -8) or UDim2.new(0, 2, 0.5, -8)
                circle.BackgroundColor3 = Color3.fromRGB(255,255,255)
                circle.ZIndex = 87
                circle.Parent = TBtn
                local CC = Instance.new("UICorner"); CC.CornerRadius = UDim.new(1, 0); CC.Parent = circle

                local enabled = default
                local GearBtn = nil
                local subWindowFrame = nil

                if hasSub then
                    GearBtn = Instance.new("ImageButton")
                    GearBtn.Size = UDim2.new(0, 20, 0, 20)
                    GearBtn.Position = UDim2.new(1, -78, 0.5, -10)
                    GearBtn.BackgroundTransparency = 1
                    GearBtn.ZIndex = 86
                    GearBtn.Image = "rbxassetid://6031280882" -- Ícone de engrenagem
                    GearBtn.ImageColor3 = enabled and Themes.Accent or Color3.fromRGB(150, 150, 160)
                    GearBtn.ImageTransparency = enabled and 0 or 0.3
                    GearBtn.Parent = TFrame

                    -- Criar o Hub Secundário (Sub-Hub)
                    local subFrame, subGroupObj = CreateSubWindow("Configurações - " .. text)
                    subWindowFrame = subFrame

                    -- Executar callback para popular o Sub-Hub
                    assert(Runtime:Try("construção da interface",subConfigCallback,subGroupObj))

                    -- Evento de clique na Engrenagem (Sempre acessível!)
                    Runtime:Connect(GearBtn.MouseButton1Click, function()
                        subWindowFrame.Visible = not subWindowFrame.Visible
                        if subWindowFrame.Visible then
                            subWindowFrame.Size = UDim2.new(0, 360, 0, 0)
                            subWindowFrame.BackgroundTransparency = 1
                            TweenService:Create(subWindowFrame, TweenInfo.new(0.3, Enum.EasingStyle.Back, Enum.EasingDirection.Out), {Size = UDim2.new(0, 360, 0, 260), BackgroundTransparency = 0}):Play()
                        end
                    end)
                end
                
                local ToggleObj = {
                    Frame = TFrame,
                    Get = function() return enabled end,
                    Set = function(val)
                        local previousState=enabled
                        enabled = val
                        TweenService:Create(circle, TweenInfo.new(0.2), {Position = enabled and UDim2.new(1, -18, 0.5, -8) or UDim2.new(0, 2, 0.5, -8)}):Play()
                        TweenService:Create(TBtn, TweenInfo.new(0.2), {BackgroundColor3 = enabled and Themes.Accent or Color3.fromRGB(60,60,65)}):Play()
                        
                        if GearBtn then
                            TweenService:Create(GearBtn, TweenInfo.new(0.2), {
                                ImageColor3 = enabled and Themes.Accent or Color3.fromRGB(150, 150, 160),
                                ImageTransparency = enabled and 0 or 0.3
                            }):Play()
                        end
                        local ok,err=Runtime:Try("interface", callback, enabled)
                        if not ok then
                            enabled=previousState
                            circle.Position=enabled and UDim2.new(1,-18,0.5,-8) or UDim2.new(0,2,0.5,-8)
                            TBtn.BackgroundColor3=enabled and Themes.Accent or Color3.fromRGB(60,60,65)
                            return false,err
                        end
                    end
                }

                Runtime:Connect(TBtn.MouseButton1Click, function()
                    ToggleObj.Set(not enabled)
                end)

                getgenv().RegisteredSockets = getgenv().RegisteredSockets or {}
                getgenv().RegisteredSockets[text] = {
                    type = "Toggle",
                    text = text,
                    get = function() return ToggleObj.Get() end,
                    set = function(v) ToggleObj.Set(v) end,
                    extraBtnText = extraBtnText,
                    extraBtnCallback = extraBtnCallback,
                    extraBtn2Text = extraBtn2Text,
                    extraBtn2Callback = extraBtn2Callback
                }

                return ToggleObj
            end

            function GroupObj:ToggleKeybind(text, defaultState, defaultKey, toggleCallback, keybindCallback, subConfigCallback)
                local TFrame = CreateElementFrame(text)
                local hasSub = type(subConfigCallback) == "function"
                
                local rightOffset = hasSub and 125 or 95
                local TLab = Instance.new("TextLabel")
                TLab.Text = text
                TLab.Position = UDim2.new(0, 10, 0, 0)
                TLab.Size = UDim2.new(1, -(rightOffset + 45), 1, 0)
                TLab.BackgroundTransparency = 1
                TLab.Font = Enum.Font.GothamMedium
                TLab.TextColor3 = Themes.Text
                TLab.TextSize = 13
                TLab.TextXAlignment = Enum.TextXAlignment.Left
                TLab.Parent = TFrame
                
                local function FormatKeyName(key)
                    if typeof(key) == "EnumItem" then
                        if key.EnumType == Enum.KeyCode then
                            return key.Name
                        elseif key.EnumType == Enum.UserInputType then
                            if key == Enum.UserInputType.MouseButton1 then
                                return "M1"
                            elseif key == Enum.UserInputType.MouseButton2 then
                                return "M2"
                            elseif key == Enum.UserInputType.MouseButton3 then
                                return "M3"
                            else
                                return key.Name
                            end
                        end
                    elseif typeof(key) == "string" then
                        local strKey = key:lower()
                        if strKey == "rightclick" or strKey == "mousebutton2" or strKey == "m2" then return "M2" end
                        if strKey == "leftclick" or strKey == "mousebutton1" or strKey == "m1" then return "M1" end
                        if strKey == "middleclick" or strKey == "mousebutton3" or strKey == "m3" then return "M3" end
                        return key
                    end
                    return "M2"
                end

                local KeyBtn = Instance.new("TextButton")
                KeyBtn.Size = UDim2.new(0, 42, 0, 22)
                KeyBtn.Position = UDim2.new(1, -(hasSub and 125 or 95), 0.5, -11)
                KeyBtn.BackgroundColor3 = Themes.Element
                local currentKey = defaultKey or Enum.KeyCode.E
                KeyBtn.Text = FormatKeyName(currentKey)
                KeyBtn.Font = Enum.Font.GothamBold
                KeyBtn.TextColor3 = Themes.Text
                KeyBtn.TextSize = 11
                KeyBtn.ZIndex = 86
                KeyBtn.Parent = TFrame
                local KBC = Instance.new("UICorner"); KBC.CornerRadius = UDim.new(0, 6); KBC.Parent = KeyBtn
                local KBS = Instance.new("UIStroke"); KBS.Color = Themes.Accent; KBS.Thickness = 1; KBS.Transparency = 0.5; KBS.Parent = KeyBtn

                local listening = false
                Runtime:Connect(KeyBtn.MouseButton1Click, function()
                    if listening then return end
                    if getgenv().IsBindingKey then return end
                    getgenv().IsBindingKey=true
                    listening = true
                    KeyBtn.Text = "..."
                    KeyBtn.TextColor3 = Themes.Accent
                    
                    local conn
                    conn = Runtime:Connect(game:GetService("UserInputService").InputBegan, function(input, gpe)
                        if input.UserInputType == Enum.UserInputType.Keyboard then
                            local pressedKey = input.KeyCode
                            if pressedKey ~= Enum.KeyCode.Escape then
                                currentKey = pressedKey
                                KeyBtn.Text = FormatKeyName(currentKey)
                                Runtime:Try("interface", keybindCallback, currentKey)
                            else
                                KeyBtn.Text = FormatKeyName(currentKey)
                            end
                            listening = false
                            getgenv().IsBindingKey=false
                            KeyBtn.TextColor3 = Themes.Text
                            Runtime:Disconnect(conn)
                        elseif input.UserInputType == Enum.UserInputType.MouseButton1 
                            or input.UserInputType == Enum.UserInputType.MouseButton2 
                            or input.UserInputType == Enum.UserInputType.MouseButton3 then
                            currentKey = input.UserInputType
                            KeyBtn.Text = FormatKeyName(currentKey)
                            Runtime:Try("interface", keybindCallback, currentKey)
                            listening = false
                            getgenv().IsBindingKey=false
                            KeyBtn.TextColor3 = Themes.Text
                            Runtime:Disconnect(conn)
                        end
                    end)
                end)
                
                local TBtn = Instance.new("TextButton")
                TBtn.Size = UDim2.new(0, 40, 0, 20)
                TBtn.Position = UDim2.new(1, -50, 0.5, -10)
                TBtn.BackgroundColor3 = defaultState and Themes.Accent or Color3.fromRGB(60,60,65)
                TBtn.Text = ""
                TBtn.ZIndex = 86
                TBtn.Parent = TFrame
                local TBC = Instance.new("UICorner"); TBC.CornerRadius = UDim.new(1, 0); TBC.Parent = TBtn
                
                local circle = Instance.new("Frame")
                circle.Size = UDim2.new(0, 16, 0, 16)
                circle.Position = defaultState and UDim2.new(1, -18, 0.5, -8) or UDim2.new(0, 2, 0.5, -8)
                circle.BackgroundColor3 = Color3.fromRGB(255,255,255)
                circle.ZIndex = 87
                circle.Parent = TBtn
                local CC = Instance.new("UICorner"); CC.CornerRadius = UDim.new(1, 0); CC.Parent = circle

                local enabled = defaultState
                local GearBtn = nil
                local subWindowFrame = nil

                if hasSub then
                    GearBtn = Instance.new("ImageButton")
                    GearBtn.Size = UDim2.new(0, 20, 0, 20)
                    GearBtn.Position = UDim2.new(1, -78, 0.5, -10)
                    GearBtn.BackgroundTransparency = 1
                    GearBtn.ZIndex = 86
                    GearBtn.Image = "rbxassetid://6031280882" -- Ícone de engrenagem
                    GearBtn.ImageColor3 = enabled and Themes.Accent or Color3.fromRGB(150, 150, 160)
                    GearBtn.ImageTransparency = enabled and 0 or 0.3
                    GearBtn.Parent = TFrame

                    local subFrame, subGroupObj = CreateSubWindow("Configurações - " .. text)
                    subWindowFrame = subFrame

                    Runtime:Connect(GearBtn.MouseButton1Click, function()
                        subWindowFrame.Visible = not subWindowFrame.Visible
                        if subWindowFrame.Visible then
                            subWindowFrame.Size = UDim2.new(0, 360, 0, 0)
                            subWindowFrame.BackgroundTransparency = 1
                            TweenService:Create(subWindowFrame, TweenInfo.new(0.3, Enum.EasingStyle.Back, Enum.EasingDirection.Out), {Size = UDim2.new(0, 360, 0, 320), BackgroundTransparency = 0}):Play()
                        end
                    end)

                    assert(Runtime:Try("construção da interface",subConfigCallback,subGroupObj))
                end

                local ToggleObj = {
                    Frame = TFrame,
                    Get = function() return enabled end,
                    GetKey = function() return currentKey end,
                    Set = function(val)
                        local previousState=enabled
                        enabled = val
                        TweenService:Create(circle, TweenInfo.new(0.2), {Position = enabled and UDim2.new(1, -18, 0.5, -8) or UDim2.new(0, 2, 0.5, -8)}):Play()
                        TweenService:Create(TBtn, TweenInfo.new(0.2), {BackgroundColor3 = enabled and Themes.Accent or Color3.fromRGB(60,60,65)}):Play()
                        if GearBtn then
                            TweenService:Create(GearBtn, TweenInfo.new(0.2), {
                                ImageColor3 = enabled and Themes.Accent or Color3.fromRGB(150, 150, 160),
                                ImageTransparency = enabled and 0 or 0.3
                            }):Play()
                        end
                        local ok,err=Runtime:Try("interface", toggleCallback, enabled)
                        if not ok then
                            enabled=previousState
                            circle.Position=enabled and UDim2.new(1,-18,0.5,-8) or UDim2.new(0,2,0.5,-8)
                            TBtn.BackgroundColor3=enabled and Themes.Accent or Color3.fromRGB(60,60,65)
                            return false,err
                        end
                    end,
                    SetKey = function(key)
                        currentKey = key
                        KeyBtn.Text = FormatKeyName(currentKey)
                        Runtime:Try("interface", keybindCallback, currentKey)
                    end
                }

                Runtime:Connect(TBtn.MouseButton1Click, function()
                    ToggleObj.Set(not enabled)
                end)

                getgenv().RegisteredSockets = getgenv().RegisteredSockets or {}
                getgenv().RegisteredSockets[text] = {
                    type = "Toggle",
                    text = text,
                    get = function() return ToggleObj.Get() end,
                    set = function(v) ToggleObj.Set(v) end
                }

                return ToggleObj
            end
            
            function GroupObj:Slider(text, min, max, default, callback, valueFormatter)
                local SFrame = CreateElementFrame(text)
                SFrame.Size = UDim2.new(1, 0, 0, 50)
                
                local SLab = Instance.new("TextLabel")
                SLab.Text = text
                SLab.Size = UDim2.new(1, -10, 0, 20)
                SLab.Position = UDim2.new(0, 10, 0, 5)
                SLab.BackgroundTransparency = 1
                SLab.Font = Enum.Font.GothamMedium
                SLab.TextColor3 = Themes.Text
                SLab.TextSize = 13
                SLab.TextXAlignment = Enum.TextXAlignment.Left
                SLab.Parent = SFrame
                
                local formatter = valueFormatter or function(v) return tostring(v) end

                local ValLab = Instance.new("TextLabel")
                ValLab.Text = formatter(default)
                ValLab.Size = UDim2.new(0, 60, 0, 20) -- Maintained size increase for dual values
                ValLab.Position = UDim2.new(1, -70, 0, 5)
                ValLab.BackgroundTransparency = 1
                ValLab.Font = Enum.Font.Gotham
                ValLab.TextColor3 = Themes.TextDim
                ValLab.TextSize = 12
                ValLab.TextXAlignment = Enum.TextXAlignment.Right
                ValLab.Parent = SFrame
                
                local Track = Instance.new("TextButton")
                Track.Text = ""
                Track.Size = UDim2.new(1, -20, 0, 4)
                Track.Position = UDim2.new(0, 10, 0, 35)
                Track.BackgroundColor3 = Color3.fromRGB(50,50,55)
                Track.Parent = SFrame
                local TrC = Instance.new("UICorner"); TrC.CornerRadius = UDim.new(1, 0); TrC.Parent = Track
                
                local Fill = Instance.new("Frame")
                Fill.Size = UDim2.new((default - min)/(max - min), 0, 1, 0)
                Fill.BackgroundColor3 = Themes.Accent
                Fill.Parent = Track
                local FC = Instance.new("UICorner"); FC.CornerRadius = UDim.new(1, 0); FC.Parent = Fill
                
                local currentVal = default
                local dragging = false
                local function update(input)
                    local pos = input.Position.X
                    local rect = Track.AbsolutePosition.X
                    local size = Track.AbsoluteSize.X
                    local percent = math.clamp((pos - rect) / size, 0, 1)
                    local val = math.floor(min + (max - min) * percent)
                    currentVal = val
                    ValLab.Text = formatter(val)
                    Fill.Size = UDim2.new(percent, 0, 1, 0)
                    Runtime:Try("interface", callback, val)
                end
                
                Runtime:Connect(Track.InputBegan, function(input)
                    if input.UserInputType == Enum.UserInputType.MouseButton1 or input.UserInputType == Enum.UserInputType.Touch then 
                        dragging = true
                        update(input) 
                    end
                end)
                Runtime:Connect(UserInputService.InputChanged, function(input)
                    if dragging and (input.UserInputType == Enum.UserInputType.MouseMovement or input.UserInputType == Enum.UserInputType.Touch) then 
                        update(input) 
                    end
                end)
                Runtime:Connect(UserInputService.InputEnded, function(input)
                    if input.UserInputType == Enum.UserInputType.MouseButton1 or input.UserInputType == Enum.UserInputType.Touch then 
                        dragging = false 
                    end
                end)

                local SliderObj = {
                    Frame = SFrame,
                    Get = function() return currentVal end,
                    Set = function(val)
                        val = math.clamp(val, min, max)
                        currentVal = val
                        local percent = (val - min) / (max - min)
                        ValLab.Text = formatter(val)
                        Fill.Size = UDim2.new(percent, 0, 1, 0)
                        Runtime:Try("interface", callback, val)
                    end
                }
                return SliderObj
            end

            function GroupObj:Input(text, defaultVal, minVal, maxVal, callback, unitText)
                local IFrame = CreateElementFrame(text)
                IFrame.Size = UDim2.new(1, 0, 0, 36)

                local ILab = Instance.new("TextLabel")
                ILab.Text = text
                ILab.Position = UDim2.new(0, 10, 0, 0)
                ILab.Size = UDim2.new(1, -110, 1, 0)
                ILab.BackgroundTransparency = 1
                ILab.Font = Enum.Font.GothamMedium
                ILab.TextColor3 = Themes.Text
                ILab.TextSize = 13
                ILab.TextXAlignment = Enum.TextXAlignment.Left
                ILab.Parent = IFrame

                local TBox = Instance.new("TextBox")
                TBox.Size = UDim2.new(0, 90, 0, 24)
                TBox.Position = UDim2.new(1, -100, 0.5, -12)
                TBox.BackgroundColor3 = Color3.fromRGB(45, 45, 52)
                TBox.Text = tostring(defaultVal or 50) .. (unitText and (" " .. unitText) or "")
                TBox.Font = Enum.Font.GothamBold
                TBox.TextColor3 = Themes.Accent
                TBox.TextSize = 12
                TBox.ClearTextOnFocus = false
                TBox.ZIndex = 86
                TBox.Parent = IFrame
                local TBC = Instance.new("UICorner"); TBC.CornerRadius = UDim.new(0, 6); TBC.Parent = TBox
                local TBS = Instance.new("UIStroke"); TBS.Color = Themes.Accent; TBS.Thickness = 1; TBS.Transparency = 0.5; TBS.Parent = TBox

                local currentValue = tonumber(defaultVal) or 50

                local function applyValue()
                    local cleanStr = TBox.Text:gsub("[^%d%.]", "")
                    local num = tonumber(cleanStr)
                    if num then
                        if minVal then num = math.max(minVal, num) end
                        if maxVal then num = math.min(maxVal, num) end
                        currentValue = num
                    end
                    TBox.Text = tostring(currentValue) .. (unitText and (" " .. unitText) or "")
                    Runtime:Try("interface", callback, currentValue)
                end

                Runtime:Connect(TBox.FocusLost, function(enterPressed)
                    applyValue()
                end)

                local InputObj = {
                    Frame = IFrame,
                    Get = function() return currentValue end,
                    Set = function(val)
                        local num = tonumber(val) or currentValue
                        if minVal then num = math.max(minVal, num) end
                        if maxVal then num = math.min(maxVal, num) end
                        currentValue = num
                        TBox.Text = tostring(currentValue) .. (unitText and (" " .. unitText) or "")
                        Runtime:Try("interface", callback, currentValue)
                    end
                }
                return InputObj
            end
            
            function GroupObj:Button(text, callback)
                local BFrame = CreateElementFrame()
                local Btn = Instance.new("TextButton")
                Btn.Text = text
                Btn.Size = UDim2.new(1, 0, 1, 0)
                Btn.BackgroundTransparency = 1
                Btn.Font = Enum.Font.GothamBold
                Btn.TextColor3 = Themes.Text
                Btn.TextSize = 13
                Btn.Parent = BFrame
                Runtime:Connect(Btn.MouseButton1Click, callback)
                return BFrame
            end

            function GroupObj:ActionButton(text, btnText, callback, canFavorite, subConfigCallback)
                local AFrame = (canFavorite == false) and CreateElementFrame(nil) or CreateElementFrame(text)
                local hasSub = type(subConfigCallback) == "function"
                
                local rightOffset = 85
                if hasSub then rightOffset = 110 end

                local TLab = Instance.new("TextLabel")
                TLab.Text = text
                TLab.Position = UDim2.new(0, 10, 0, 0)
                TLab.Size = UDim2.new(1, -(rightOffset + 10), 1, 0)
                TLab.BackgroundTransparency = 1
                TLab.Font = Enum.Font.GothamMedium
                TLab.TextColor3 = Themes.Text
                TLab.TextSize = 13
                TLab.TextXAlignment = Enum.TextXAlignment.Left
                TLab.Parent = AFrame
                
                local ActionBtn = Instance.new("TextButton")
                ActionBtn.Size = UDim2.new(0, 75, 0, 24)
                ActionBtn.Position = UDim2.new(1, -(hasSub and 110 or 85), 0.5, -12)
                ActionBtn.BackgroundColor3 = Themes.Accent
                ActionBtn.Text = btnText or "Abrir"
                ActionBtn.Font = Enum.Font.GothamBold
                ActionBtn.TextColor3 = Color3.fromRGB(255, 255, 255)
                ActionBtn.TextSize = 12
                ActionBtn.ZIndex = 86
                ActionBtn.Parent = AFrame
                local ABC = Instance.new("UICorner"); ABC.CornerRadius = UDim.new(0, 6); ABC.Parent = ActionBtn
                local ABS = Instance.new("UIStroke"); ABS.Color = Color3.fromRGB(255, 255, 255); ABS.Thickness = 1; ABS.Transparency = 0.8; ABS.Parent = ActionBtn

                Runtime:Connect(ActionBtn.MouseButton1Click, function()
                    Runtime:Try("interface", callback)
                end)

                if hasSub then
                    local GearBtn = Instance.new("ImageButton")
                    GearBtn.Size = UDim2.new(0, 20, 0, 20)
                    GearBtn.Position = UDim2.new(1, -30, 0.5, -10)
                    GearBtn.BackgroundTransparency = 1
                    GearBtn.ZIndex = 86
                    GearBtn.Image = "rbxassetid://6031280882" -- Ícone de engrenagem
                    GearBtn.ImageColor3 = Themes.Accent
                    GearBtn.ImageTransparency = 0
                    GearBtn.Parent = AFrame

                    local subFrame, subGroupObj = CreateSubWindow("Configurações - " .. text)
                    Runtime:Connect(GearBtn.MouseButton1Click, function()
                        subFrame.Visible = not subFrame.Visible
                        if subFrame.Visible then
                            subFrame.Size = UDim2.new(0, 360, 0, 0)
                            subFrame.BackgroundTransparency = 1
                            TweenService:Create(subFrame, TweenInfo.new(0.3, Enum.EasingStyle.Back, Enum.EasingDirection.Out), {Size = UDim2.new(0, 360, 0, 260), BackgroundTransparency = 0}):Play()
                        end
                    end)

                    assert(Runtime:Try("construção da interface",subConfigCallback,subGroupObj))
                end
                
                return AFrame
            end

            function GroupObj:Bind(text, defaultKey, callback)
                local BFrame = CreateElementFrame()
                
                local TLab = Instance.new("TextLabel")
                TLab.Text = text
                TLab.Size = UDim2.new(1, -100, 1, 0)
                TLab.Position = UDim2.new(0, 10, 0, 0)
                TLab.BackgroundTransparency = 1
                TLab.Font = Enum.Font.GothamMedium
                TLab.TextColor3 = Themes.Text
                TLab.TextSize = 13
                TLab.TextXAlignment = Enum.TextXAlignment.Left
                TLab.Parent = BFrame

                local function FormatKeyName(key)
                    if typeof(key) == "EnumItem" then
                        if key.EnumType == Enum.KeyCode then
                            return key.Name
                        elseif key.EnumType == Enum.UserInputType then
                            if key == Enum.UserInputType.MouseButton1 then return "M1"
                            elseif key == Enum.UserInputType.MouseButton2 then return "M2"
                            elseif key == Enum.UserInputType.MouseButton3 then return "M3"
                            else return key.Name end
                        end
                    elseif typeof(key) == "string" then
                        local strKey = key:lower()
                        if strKey == "rightclick" or strKey == "mousebutton2" or strKey == "m2" then return "M2" end
                        if strKey == "leftclick" or strKey == "mousebutton1" or strKey == "m1" then return "M1" end
                        if strKey == "middleclick" or strKey == "mousebutton3" or strKey == "m3" then return "M3" end
                        return key
                    end
                    return "E"
                end
                
                local BindBtn = Instance.new("TextButton")
                local currentKey = defaultKey or Enum.KeyCode.E
                BindBtn.Text = FormatKeyName(currentKey)
                BindBtn.Size = UDim2.new(0, 80, 0, 20)
                BindBtn.Position = UDim2.new(1, -90, 0.5, -10)
                BindBtn.BackgroundColor3 = Color3.fromRGB(50,50,55)
                BindBtn.Font = Enum.Font.GothamBold
                BindBtn.TextColor3 = Themes.Text
                BindBtn.TextSize = 12
                BindBtn.Parent = BFrame
                local BBC = Instance.new("UICorner"); BBC.CornerRadius = UDim.new(0, 4); BBC.Parent = BindBtn
                
                Runtime:Connect(BindBtn.MouseButton1Click, function()
                    if getgenv().IsBindingKey then return end
                    getgenv().IsBindingKey = true
                    BindBtn.Text = "..."
                    BindBtn.TextColor3 = Themes.Accent
                    
                    local conn
                    conn = Runtime:Connect(UserInputService.InputBegan, function(input)
                        if input.UserInputType == Enum.UserInputType.Keyboard then
                            local newKey = input.KeyCode
                            if newKey ~= Enum.KeyCode.Escape then
                                currentKey = newKey
                                BindBtn.Text = FormatKeyName(currentKey)
                                Runtime:Try("interface", callback, currentKey)
                            else
                                BindBtn.Text = FormatKeyName(currentKey)
                            end
                            BindBtn.TextColor3 = Themes.Text
                            getgenv().IsBindingKey = false
                            Runtime:Disconnect(conn)
                        elseif input.UserInputType == Enum.UserInputType.MouseButton1 
                            or input.UserInputType == Enum.UserInputType.MouseButton2 
                            or input.UserInputType == Enum.UserInputType.MouseButton3 then
                            currentKey = input.UserInputType
                            BindBtn.Text = FormatKeyName(currentKey)
                            BindBtn.TextColor3 = Themes.Text
                            getgenv().IsBindingKey = false
                            Runtime:Disconnect(conn)
                            Runtime:Try("interface", callback, currentKey)
                        end
                    end)
                end)
                return BFrame
            end
            
            function GroupObj:Dropdown(text, options, default, callback)
                local DFrame = CreateElementFrame()
                DFrame.Size = UDim2.new(1, 0, 0, 50) -- Default height closed
                DFrame.ClipsDescendants = true
                DFrame.ZIndex = 5 -- Higher ZIndex for dropdown

                local DLab = Instance.new("TextLabel")
                DLab.Text = text
                DLab.Size = UDim2.new(1, -10, 0, 20)
                DLab.Position = UDim2.new(0, 10, 0, 5)
                DLab.BackgroundTransparency = 1
                DLab.Font = Enum.Font.GothamMedium
                DLab.TextColor3 = Themes.Text
                DLab.TextSize = 13
                DLab.TextXAlignment = Enum.TextXAlignment.Left
                DLab.Parent = DFrame
                
                local currentOption = default or options[1] or "..."
                
                local DropBtn = Instance.new("TextButton")
                DropBtn.Size = UDim2.new(1, -20, 0, 20)
                DropBtn.Position = UDim2.new(0, 10, 0, 25)
                DropBtn.BackgroundColor3 = Color3.fromRGB(45,45,50)
                DropBtn.Text = "   " .. tostring(currentOption)
                DropBtn.Font = Enum.Font.Gotham
                DropBtn.TextSize = 12
                DropBtn.TextColor3 = Themes.TextDim
                DropBtn.TextXAlignment = Enum.TextXAlignment.Left
                DropBtn.Parent = DFrame
                local DC = Instance.new("UICorner"); DC.CornerRadius = UDim.new(0, 4); DC.Parent = DropBtn
                
                local Arrow = Instance.new("TextLabel")
                Arrow.Text = "v"
                Arrow.Size = UDim2.new(0, 20, 1, 0)
                Arrow.Position = UDim2.new(1, -20, 0, 0)
                Arrow.BackgroundTransparency = 1
                Arrow.TextColor3 = Themes.TextDim
                Arrow.Font = Enum.Font.GothamBold
                Arrow.Parent = DropBtn

                -- Container for list
                local ListFrame = Instance.new("ScrollingFrame")
                ListFrame.Size = UDim2.new(1, -20, 0, 100)
                ListFrame.Position = UDim2.new(0, 10, 0, 55) -- Under the button
                ListFrame.BackgroundColor3 = Color3.fromRGB(40,40,45)
                ListFrame.BorderSizePixel = 0
                ListFrame.ScrollBarThickness = 2
                ListFrame.Visible = false
                ListFrame.ZIndex = 10
                ListFrame.Parent = DFrame
                local LC = Instance.new("UICorner"); LC.CornerRadius = UDim.new(0, 4); LC.Parent = ListFrame
                local LPad = Instance.new("UIPadding"); LPad.PaddingTop = UDim.new(0,5); LPad.PaddingLeft = UDim.new(0,5); LPad.Parent = ListFrame
                local LLayout = Instance.new("UIListLayout"); LLayout.Padding = UDim.new(0, 2); LLayout.SortOrder = Enum.SortOrder.LayoutOrder; LLayout.Parent = ListFrame

                local isOpen = false
                
                local DropdownObj = {
                    Frame=DFrame,
                    Get=function() return currentOption end,
                    Validate=function(value) return type(value)=="string" and table.find(options,value)~=nil end,
                    Set=function(value)
                        assert(type(value)=="string" and table.find(options,value),"Opção indisponível: "..tostring(value))
                        local ok,err=Runtime:Try("seleção",callback,value)
                        if not ok then return false,err end
                        currentOption=value
                        DropBtn.Text="   "..value
                    end
                }

                -- Function to refresh the list elements
                function DropdownObj:Refresh(newOptions)
                    options = newOptions
                    -- Clear existing
                    for _, child in pairs(ListFrame:GetChildren()) do
                        if child:IsA("TextButton") then child:Destroy() end
                    end
                    
                    -- Rebuild
                    for i, opt in pairs(options) do
                        local OptBtn = Instance.new("TextButton")
                        OptBtn.Size = UDim2.new(1, -10, 0, 20)
                        OptBtn.BackgroundTransparency = 1
                        OptBtn.Text = tostring(opt)
                        OptBtn.TextColor3 = Themes.TextDim
                        OptBtn.Font = Enum.Font.Gotham
                        OptBtn.TextSize = 12
                        OptBtn.TextXAlignment = Enum.TextXAlignment.Left
                        OptBtn.ZIndex = 11
                        OptBtn.Parent = ListFrame
                        
                        Runtime:Connect(OptBtn.MouseButton1Click, function()
                            currentOption = opt
                            DropBtn.Text = "   " .. tostring(opt)
                            Runtime:Try("interface", callback, opt)
                            -- Close
                            isOpen = false
                            ListFrame.Visible = false
                            TweenService:Create(Arrow, TweenInfo.new(0.2), {Rotation = 0}):Play()
                            TweenService:Create(DFrame, TweenInfo.new(0.3), {Size = UDim2.new(1, 0, 0, 50)}):Play()
                            
                            -- Notify Group Layout Update
                            Runtime:Delay(0.3, function() 
                                if Container then 
                                    -- Trigger resize of container if needed, tricky with nested layouts
                                    -- Usually just changing DFrame size handles it if Layout is listening
                                end
                            end)
                        end)
                    end
                    ListFrame.CanvasSize = UDim2.new(0, 0, 0, LLayout.AbsoluteContentSize.Y + 10)
                end

                Runtime:Connect(DropBtn.MouseButton1Click, function()
                    isOpen = not isOpen
                    if isOpen then
                        ListFrame.Visible = true
                        TweenService:Create(Arrow, TweenInfo.new(0.2), {Rotation = 180}):Play()
                        TweenService:Create(DFrame, TweenInfo.new(0.3), {Size = UDim2.new(1, 0, 0, 160)}):Play() -- Expand
                    else
                        ListFrame.Visible = false
                        TweenService:Create(Arrow, TweenInfo.new(0.2), {Rotation = 0}):Play()
                        TweenService:Create(DFrame, TweenInfo.new(0.3), {Size = UDim2.new(1, 0, 0, 50)}):Play() -- Collapse
                    end
                end)
                
                -- Init
                DropdownObj:Refresh(options)
                
                -- Keep selection valid if not in new options?
                -- For 'Todos' logic, we assume it's always there.
                
                return DropdownObj
            end

            function GroupObj:InteractiveList(text, getOptionsFunc, onAdd, onRemove)
                local IFrame = CreateElementFrame()
                IFrame.Size = UDim2.new(1, 0, 0, 80) -- Initial size
                IFrame.ClipsDescendants = true
                IFrame.ZIndex = 4

                local ILab = Instance.new("TextLabel")
                ILab.Text = text
                ILab.Size = UDim2.new(1, -10, 0, 20)
                ILab.Position = UDim2.new(0, 10, 0, 5)
                ILab.BackgroundTransparency = 1
                ILab.Font = Enum.Font.GothamMedium
                ILab.TextColor3 = Themes.Text
                ILab.TextSize = 13
                ILab.TextXAlignment = Enum.TextXAlignment.Left
                ILab.Parent = IFrame

                -- Dropdown for selection
                local selectedPlayer = "Selecionar..."
                local DropBtn = Instance.new("TextButton")
                DropBtn.Size = UDim2.new(0.65, 0, 0, 25)
                DropBtn.Position = UDim2.new(0, 10, 0, 25)
                DropBtn.BackgroundColor3 = Color3.fromRGB(45,45,50)
                DropBtn.Text = "   " .. selectedPlayer
                DropBtn.Font = Enum.Font.Gotham
                DropBtn.TextSize = 12
                DropBtn.TextColor3 = Themes.TextDim
                DropBtn.TextXAlignment = Enum.TextXAlignment.Left
                DropBtn.Parent = IFrame
                local DC = Instance.new("UICorner"); DC.CornerRadius = UDim.new(0, 4); DC.Parent = DropBtn
                
                local DropArrow = Instance.new("TextLabel")
                DropArrow.Text = "v"
                DropArrow.Size = UDim2.new(0, 20, 1, 0)
                DropArrow.Position = UDim2.new(1, -20, 0, 0)
                DropArrow.BackgroundTransparency = 1
                DropArrow.TextColor3 = Themes.TextDim
                DropArrow.Font = Enum.Font.GothamBold
                DropArrow.Parent = DropBtn

                -- Add Button
                local AddBtn = Instance.new("TextButton")
                AddBtn.Size = UDim2.new(0.25, 0, 0, 25)
                AddBtn.Position = UDim2.new(0, 0, 0, 25)
                AddBtn.AnchorPoint = Vector2.new(0,0)
                -- Position logic: 10px (left) + 0.65 width + 10px spacing?
                -- Using anchor point relative to frame right might be easier but let's stick to UDim2 math
                AddBtn.Position = UDim2.new(0.7, 5, 0, 25)
                AddBtn.BackgroundColor3 = Themes.Accent
                AddBtn.Text = "Add +"
                AddBtn.Font = Enum.Font.GothamBold
                AddBtn.TextSize = 12
                AddBtn.TextColor3 = Themes.Text
                AddBtn.Parent = IFrame
                local AC = Instance.new("UICorner"); AC.CornerRadius = UDim.new(0, 4); AC.Parent = AddBtn

                -- Added Items List Container
                local AddedList = Instance.new("ScrollingFrame")
                AddedList.Size = UDim2.new(1, -20, 0, 0) -- Height dynamic
                AddedList.Position = UDim2.new(0, 10, 0, 60)
                AddedList.BackgroundTransparency = 1
                AddedList.BorderSizePixel = 0
                AddedList.ScrollBarThickness = 2
                AddedList.Parent = IFrame
                local ALL = Instance.new("UIListLayout"); ALL.Padding = UDim.new(0, 5); ALL.Parent = AddedList; ALL.SortOrder = Enum.SortOrder.LayoutOrder

                -- Dropdown List (Options)
                local DList = Instance.new("ScrollingFrame")
                DList.Size = UDim2.new(0.65, 0, 0, 120)
                DList.Position = UDim2.new(0, 10, 0, 55)
                DList.BackgroundColor3 = Color3.fromRGB(40,40,45)
                DList.Visible = false
                DList.ZIndex = 20
                DList.BorderSizePixel = 0
                DList.Parent = IFrame
                local DLC = Instance.new("UICorner"); DLC.CornerRadius = UDim.new(0, 4); DLC.Parent = DList
                local DLL = Instance.new("UIListLayout"); DLL.Parent = DList; DLL.SortOrder = Enum.SortOrder.LayoutOrder; DLL.Padding = UDim.new(0, 2)
                local DP = Instance.new("UIPadding"); DP.PaddingLeft = UDim.new(0, 5); DP.PaddingTop = UDim.new(0, 5); DP.Parent = DList

                local addedItems = {}
                local isDropdownOpen = false
                
                local function UpdateSize()
                    local listHeight = ALL.AbsoluteContentSize.Y
                    AddedList.CanvasSize = UDim2.new(0, 0, 0, listHeight)
                    -- Determine required height for the Added List (limit it to avoid massive UI)
                    local displayListHeight = math.min(listHeight, 150)
                    AddedList.Size = UDim2.new(1, -20, 0, displayListHeight)
                    
                    local baseHeight = 60 + displayListHeight + 10 
                    if displayListHeight == 0 then baseHeight = 60 end -- Minimal height if empty
                    
                    if isDropdownOpen then
                        local totalWithDropdown = 55 + 120 + 10
                        if totalWithDropdown > baseHeight then
                            baseHeight = totalWithDropdown
                        end
                    end
                    
                    TweenService:Create(IFrame, TweenInfo.new(0.3), {Size = UDim2.new(1, 0, 0, baseHeight)}):Play()
                    
                     -- Force Layout Update for Group
                     Runtime:Delay(0.35, function() 
                        if IFrame.Parent and IFrame.Parent:IsA("UIListLayout") then
                            IFrame.Parent:ApplyLayout()
                        end
                         -- Hacky fix: Force the Group (parent of container) to resize
                         local container = IFrame.Parent.Parent
                         if container and container:FindFirstChild("UIListLayout") then
                             -- Usually container.Parent is the Group Frame
                             -- We need to check if VoidLib has a mechanism for this.
                             -- Assuming standard AutoLayout or manual resize from Lib
                         end
                    end)
                end

                local function RefreshAddedList()
                    -- clear
                    for _, c in pairs(AddedList:GetChildren()) do if c:IsA("Frame") or c:IsA("TextLabel") then c:Destroy() end end
                    
                    if #addedItems == 0 then
                         local Hint = Instance.new("TextLabel")
                         Hint.Text = "Nenhum ignorado"
                         Hint.Size = UDim2.new(1,0,0,20)
                         Hint.BackgroundTransparency = 1
                         Hint.TextColor3 = Themes.TextDim
                         Hint.TextTransparency = 0.5
                         Hint.Font = Enum.Font.Gotham
                         Hint.TextSize = 12
                         Hint.Parent = AddedList
                    else
                        for i, item in pairs(addedItems) do
                            local ItemFrame = Instance.new("Frame")
                            ItemFrame.Size = UDim2.new(1, 0, 0, 24)
                            ItemFrame.BackgroundColor3 = Color3.fromRGB(35,35,40)
                            ItemFrame.Parent = AddedList
                            local IC = Instance.new("UICorner"); IC.CornerRadius = UDim.new(0, 4); IC.Parent = ItemFrame
                            
                            local ItemLab = Instance.new("TextLabel")
                            ItemLab.Text = "  " .. item
                            ItemLab.Size = UDim2.new(0.8, 0, 1, 0)
                            ItemLab.BackgroundTransparency = 1
                            ItemLab.TextColor3 = Themes.TextDim
                            ItemLab.Font = Enum.Font.Gotham
                            ItemLab.TextSize = 12
                            ItemLab.TextXAlignment = Enum.TextXAlignment.Left
                            ItemLab.Parent = ItemFrame
                            
                            local DelBtn = Instance.new("TextButton")
                            DelBtn.Text = "x"
                            DelBtn.Size = UDim2.new(0, 24, 0, 24)
                            DelBtn.Position = UDim2.new(1, -24, 0, 0)
                            DelBtn.BackgroundTransparency = 1
                            DelBtn.TextColor3 = Color3.fromRGB(200, 80, 80)
                            DelBtn.Font = Enum.Font.GothamBold
                            DelBtn.TextSize = 14
                            DelBtn.Parent = ItemFrame
                            
                            Runtime:Connect(DelBtn.MouseButton1Click, function()
                                table.remove(addedItems, table.find(addedItems, item))
                                Runtime:Try("interface", onRemove, item)
                                RefreshAddedList()
                            end)
                        end
                    end
                    UpdateSize()
                end

                Runtime:Connect(DropBtn.MouseButton1Click, function()
                    isDropdownOpen = not isDropdownOpen
                    
                    if isDropdownOpen then
                        DList.Visible = true
                        DropArrow.Rotation = 180
                         -- Refresh Options
                         for _, c in pairs(DList:GetChildren()) do if c:IsA("TextButton") or c:IsA("TextLabel") then c:Destroy() end end
                         local opts = getOptionsFunc()
                         
                         local count = 0
                         for _, opt in pairs(opts) do
                             local B = Instance.new("TextButton")
                             B.Size = UDim2.new(1, -10, 0, 20)
                             B.Text = opt
                             B.BackgroundTransparency = 1
                             B.TextColor3 = Themes.TextDim
                             B.Font = Enum.Font.Gotham
                             B.TextSize = 12
                             B.TextXAlignment = Enum.TextXAlignment.Left
                             B.Parent = DList
                             Runtime:Connect(B.MouseButton1Click, function()
                                selectedPlayer = opt
                                DropBtn.Text = "   " .. selectedPlayer
                                isDropdownOpen = false
                                DList.Visible = false
                                DropArrow.Rotation = 0
                                UpdateSize()
                             end)
                             count = count + 1
                         end

                         if count == 0 then
                             local B = Instance.new("TextLabel")
                             B.Size = UDim2.new(1, -10, 0, 20)
                             B.Text = "Nenhum player"
                             B.BackgroundTransparency = 1
                             B.TextColor3 = Themes.TextDim
                             B.Font = Enum.Font.Gotham
                             B.TextSize = 12
                             B.Parent = DList
                         end
                         
                         DList.CanvasSize = UDim2.new(0,0,0, DLL.AbsoluteContentSize.Y + 10)
                    else
                        DList.Visible = false
                        DropArrow.Rotation = 0
                    end
                    UpdateSize()
                end)

                Runtime:Connect(AddBtn.MouseButton1Click, function()
                    if selectedPlayer ~= "Selecionar..." and not table.find(addedItems, selectedPlayer) then
                        table.insert(addedItems, selectedPlayer)
                        Runtime:Try("interface", onAdd, selectedPlayer)
                        RefreshAddedList()
                    end
                end)
                
                -- Init
                RefreshAddedList()
                
                local control={
                    Frame=IFrame,
                    Get=function()
                        local result={}
                        for i,value in ipairs(addedItems) do result[i]=value end
                        return result
                    end,
                    Validate=function(value)
                        if type(value)~="table" or #value>100 then return false end
                        local seen={}
                        for key,item in pairs(value) do
                            if type(key)~="number" or key<1 or key>#value or key%1~=0 or type(item)~="string" or #item>100 or seen[item] then return false end
                            seen[item]=true
                        end
                        return true
                    end,
                    Set=function(values)
                        for _,item in ipairs(addedItems) do Runtime:Try("lista",onRemove,item) end
                        addedItems={}
                        for _,item in ipairs(values) do
                            table.insert(addedItems,item)
                            Runtime:Try("lista",onAdd,item)
                        end
                        RefreshAddedList()
                    end
                }
                ConfigManager:Register("lista:"..GroupObj.ConfigPrefix..":"..text,control)
                return control
            end

            return GroupObj
        end

        return TabObj
    end
    
