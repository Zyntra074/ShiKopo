                function SubGroupObj:ShapeSelector(stext, defaultIsRound, scallback)
                    local SFrame = CreateSubElementFrame()
                    local SLab = Instance.new("TextLabel")
                    SLab.Text = stext
                    SLab.Size = UDim2.new(1, -70, 1, 0)
                    SLab.Position = UDim2.new(0, 10, 0, 0)
                    SLab.BackgroundTransparency = 1
                    SLab.Font = Enum.Font.GothamMedium
                    SLab.TextColor3 = Themes.Text
                    SLab.TextSize = 13
                    SLab.TextXAlignment = Enum.TextXAlignment.Left
                    SLab.ZIndex = 83
                    SLab.Parent = SFrame

                    local ButtonsFrame = Instance.new("Frame")
                    ButtonsFrame.Size = UDim2.new(0, 54, 0, 24)
                    ButtonsFrame.Position = UDim2.new(1, -64, 0.5, -12)
                    ButtonsFrame.BackgroundTransparency = 1
                    ButtonsFrame.ZIndex = 83
                    ButtonsFrame.Parent = SFrame

                    -- Botão Círculo
                    local CircleBtn = Instance.new("TextButton")
                    CircleBtn.Size = UDim2.new(0, 22, 0, 22)
                    CircleBtn.Position = UDim2.new(0, 0, 0.5, -11)
                    CircleBtn.Text = ""
                    CircleBtn.ZIndex = 84
                    CircleBtn.Parent = ButtonsFrame
                    local CircleCorner = Instance.new("UICorner"); CircleCorner.CornerRadius = UDim.new(1, 0); CircleCorner.Parent = CircleBtn
                    local CircleStroke = Instance.new("UIStroke"); CircleStroke.Thickness = 1.5; CircleStroke.Parent = CircleBtn

                    local CircleInner = Instance.new("Frame")
                    CircleInner.Size = UDim2.new(0, 8, 0, 8)
                    CircleInner.Position = UDim2.new(0.5, -4, 0.5, -4)
                    CircleInner.ZIndex = 85
                    CircleInner.Parent = CircleBtn
                    local InnerCorner = Instance.new("UICorner"); InnerCorner.CornerRadius = UDim.new(1, 0); InnerCorner.Parent = CircleInner

                    -- Botão Quadrado
                    local SquareBtn = Instance.new("TextButton")
                    SquareBtn.Size = UDim2.new(0, 22, 0, 22)
                    SquareBtn.Position = UDim2.new(0, 28, 0.5, -11)
                    SquareBtn.Text = ""
                    SquareBtn.ZIndex = 84
                    SquareBtn.Parent = ButtonsFrame
                    local SquareCorner = Instance.new("UICorner"); SquareCorner.CornerRadius = UDim.new(0, 4); SquareCorner.Parent = SquareBtn
                    local SquareStroke = Instance.new("UIStroke"); SquareStroke.Thickness = 1.5; SquareStroke.Parent = SquareBtn

                    local SquareInner = Instance.new("Frame")
                    SquareInner.Size = UDim2.new(0, 8, 0, 8)
                    SquareInner.Position = UDim2.new(0.5, -4, 0.5, -4)
                    SquareInner.ZIndex = 85
                    SquareInner.Parent = SquareBtn
                    local SInnerCorner = Instance.new("UICorner"); SInnerCorner.CornerRadius = UDim.new(0, 2); SInnerCorner.Parent = SquareInner

                    local isRoundState = defaultIsRound

                    local function updateSelection(roundVal)
                        isRoundState = roundVal
                        if isRoundState then
                            TweenService:Create(CircleBtn, TweenInfo.new(0.2), {BackgroundColor3 = Themes.Accent}):Play()
                            CircleStroke.Color = Themes.Accent
                            CircleInner.BackgroundColor3 = Color3.fromRGB(255, 255, 255)

                            TweenService:Create(SquareBtn, TweenInfo.new(0.2), {BackgroundColor3 = Color3.fromRGB(45, 45, 50)}):Play()
                            SquareStroke.Color = Color3.fromRGB(70, 70, 75)
                            SquareInner.BackgroundColor3 = Color3.fromRGB(100, 100, 105)
                        else
                            TweenService:Create(SquareBtn, TweenInfo.new(0.2), {BackgroundColor3 = Themes.Accent}):Play()
                            SquareStroke.Color = Themes.Accent
                            SquareInner.BackgroundColor3 = Color3.fromRGB(255, 255, 255)

                            TweenService:Create(CircleBtn, TweenInfo.new(0.2), {BackgroundColor3 = Color3.fromRGB(45, 45, 50)}):Play()
                            CircleStroke.Color = Color3.fromRGB(70, 70, 75)
                            CircleInner.BackgroundColor3 = Color3.fromRGB(100, 100, 105)
                        end
                        Runtime:Try("interface", scallback, isRoundState)
                    end

                    Runtime:Connect(CircleBtn.MouseButton1Click, function()
                        if not isRoundState then updateSelection(true) end
                    end)

                    Runtime:Connect(SquareBtn.MouseButton1Click, function()
                        if isRoundState then updateSelection(false) end
                    end)

                    updateSelection(defaultIsRound)

                    local SShapeObj = {
                        Frame = SFrame,
                        Get = function() return isRoundState end,
                        Set = function(val) updateSelection(val) end
                    }
                    return SShapeObj
                end

                function SubGroupObj:Toggle(stext, sdefault, scallback)
                    local STFrame = CreateSubElementFrame()
                    local STLab = Instance.new("TextLabel")
                    STLab.Text = stext
                    STLab.Size = UDim2.new(1, -60, 1, 0)
                    STLab.Position = UDim2.new(0, 10, 0, 0)
                    STLab.BackgroundTransparency = 1
                    STLab.Font = Enum.Font.GothamMedium
                    STLab.TextColor3 = Themes.Text
                    STLab.TextSize = 13
                    STLab.TextXAlignment = Enum.TextXAlignment.Left
                    STLab.ZIndex = 83
                    STLab.Parent = STFrame

                    local STBtn = Instance.new("TextButton")
                    STBtn.Size = UDim2.new(0, 40, 0, 20)
                    STBtn.Position = UDim2.new(1, -50, 0.5, -10)
                    STBtn.BackgroundColor3 = sdefault and Themes.Accent or Color3.fromRGB(60,60,65)
                    STBtn.Text = ""
                    STBtn.ZIndex = 83
                    STBtn.Parent = STFrame
                    local STBC = Instance.new("UICorner"); STBC.CornerRadius = UDim.new(1, 0); STBC.Parent = STBtn

                    local scircle = Instance.new("Frame")
                    scircle.Size = UDim2.new(0, 16, 0, 16)
                    scircle.Position = sdefault and UDim2.new(1, -18, 0.5, -8) or UDim2.new(0, 2, 0.5, -8)
                    scircle.BackgroundColor3 = Color3.fromRGB(255,255,255)
                    scircle.ZIndex = 84
                    scircle.Parent = STBtn
                    local SCC = Instance.new("UICorner"); SCC.CornerRadius = UDim.new(1, 0); SCC.Parent = scircle

                    local senabled = sdefault
                    local SToggleObj = {
                        Frame = STFrame,
                        Get = function() return senabled end,
                        Set = function(val)
                            local previousState=senabled
                            senabled = val
                            TweenService:Create(scircle, TweenInfo.new(0.2), {Position = senabled and UDim2.new(1, -18, 0.5, -8) or UDim2.new(0, 2, 0.5, -8)}):Play()
                            TweenService:Create(STBtn, TweenInfo.new(0.2), {BackgroundColor3 = senabled and Themes.Accent or Color3.fromRGB(60,60,65)}):Play()
                            local ok,err=Runtime:Try("interface",scallback,senabled)
                            if not ok then
                                senabled=previousState
                                scircle.Position=senabled and UDim2.new(1,-18,0.5,-8) or UDim2.new(0,2,0.5,-8)
                                STBtn.BackgroundColor3=senabled and Themes.Accent or Color3.fromRGB(60,60,65)
                                return false,err
                            end
                        end
                    }
                    Runtime:Connect(STBtn.MouseButton1Click, function() SToggleObj.Set(not senabled) end)
                    return SToggleObj
                end

                function SubGroupObj:ToggleSlider(stext, smin, smax, sdefaultVal, sdefaultState, scallbackToggle, scallbackSlider)
                    local STFrame = CreateSubElementFrame()
                    
                    local STLab = Instance.new("TextLabel")
                    STLab.Text = stext
                    STLab.Size = UDim2.new(0, 95, 1, 0)
                    STLab.Position = UDim2.new(0, 10, 0, 0)
                    STLab.BackgroundTransparency = 1
                    STLab.Font = Enum.Font.GothamMedium
                    STLab.TextColor3 = Themes.Text
                    STLab.TextSize = 13
                    STLab.TextXAlignment = Enum.TextXAlignment.Left
                    STLab.ZIndex = 83
                    STLab.Parent = STFrame

                    -- Barra de linha rosa/magenta com círculo preto articulado no meio
                    local BarTrack = Instance.new("TextButton")
                    BarTrack.Text = ""
                    BarTrack.AutoButtonColor = false
                    BarTrack.Size = UDim2.new(1, -165, 0, 6)
                    BarTrack.Position = UDim2.new(0, 108, 0.5, -3)
                    BarTrack.BackgroundColor3 = Color3.fromRGB(50, 25, 55)
                    BarTrack.BorderSizePixel = 0
                    BarTrack.ZIndex = 83
                    BarTrack.Parent = STFrame
                    local BTC = Instance.new("UICorner"); BTC.CornerRadius = UDim.new(1, 0); BTC.Parent = BarTrack

                    local initialVal = math.clamp(sdefaultVal or smin, smin, smax)
                    local currentSliderVal=initialVal
                    local initialProgress = (initialVal - smin) / (smax - smin)

                    local FillBar = Instance.new("Frame")
                    FillBar.Size = UDim2.new(initialProgress, 0, 1, 0)
                    FillBar.BackgroundColor3 = Themes.Accent
                    FillBar.BorderSizePixel = 0
                    FillBar.ZIndex = 84
                    FillBar.Parent = BarTrack
                    local FBC = Instance.new("UICorner"); FBC.CornerRadius = UDim.new(1, 0); FBC.Parent = FillBar

                    -- Círculo / Bola preta articulada na linha
                    local KnobCircle = Instance.new("Frame")
                    KnobCircle.Size = UDim2.new(0, 16, 0, 16)
                    KnobCircle.Position = UDim2.new(initialProgress, -8, 0.5, -8)
                    KnobCircle.BackgroundColor3 = Color3.fromRGB(15, 15, 20) -- Bola preta estilo desenho!
                    KnobCircle.ZIndex = 85
                    KnobCircle.Parent = BarTrack
                    local KC = Instance.new("UICorner"); KC.CornerRadius = UDim.new(1, 0); KC.Parent = KnobCircle
                    local KS = Instance.new("UIStroke"); KS.Color = Themes.Accent; KS.Thickness = 2; KS.Parent = KnobCircle

                    -- Lógica de arrasto do círculo na linha
                    local isDragging = false
                    local function UpdateBar(inputPos)
                        local trackAbsPos = BarTrack.AbsolutePosition.X
                        local trackAbsSize = BarTrack.AbsoluteSize.X
                        if trackAbsSize <= 0 then return end
                        
                        local relX = math.clamp(inputPos.X - trackAbsPos, 0, trackAbsSize)
                        local alpha = relX / trackAbsSize
                        local val = math.floor(smin + alpha * (smax - smin) + 0.5)
                        val = math.clamp(val, smin, smax)
                        
                        currentSliderVal=val
                        local progress = (val - smin) / (smax - smin)
                        FillBar.Size = UDim2.new(progress, 0, 1, 0)
                        KnobCircle.Position = UDim2.new(progress, -8, 0.5, -8)
                        Runtime:Try("interface", scallbackSlider, val)
                    end

                    Runtime:Connect(BarTrack.InputBegan, function(input)
                        if input.UserInputType == Enum.UserInputType.MouseButton1 or input.UserInputType == Enum.UserInputType.Touch then
                            isDragging = true
                            UpdateBar(input.Position)
                        end
                    end)

                    Runtime:Connect(UIS.InputChanged, function(input)
                        if isDragging and (input.UserInputType == Enum.UserInputType.MouseMovement or input.UserInputType == Enum.UserInputType.Touch) then
                            UpdateBar(input.Position)
                        end
                    end)

                    Runtime:Connect(UIS.InputEnded, function(input)
                        if input.UserInputType == Enum.UserInputType.MouseButton1 or input.UserInputType == Enum.UserInputType.Touch then
                            isDragging = false
                        end
                    end)

                    -- Toggle Switch no canto direito
                    local STBtn = Instance.new("TextButton")
                    STBtn.Size = UDim2.new(0, 40, 0, 20)
                    STBtn.Position = UDim2.new(1, -50, 0.5, -10)
                    STBtn.BackgroundColor3 = sdefaultState and Themes.Accent or Color3.fromRGB(60,60,65)
                    STBtn.Text = ""
                    STBtn.ZIndex = 83
                    STBtn.Parent = STFrame
                    local STBC = Instance.new("UICorner"); STBC.CornerRadius = UDim.new(1, 0); STBC.Parent = STBtn

                    local scircle = Instance.new("Frame")
                    scircle.Size = UDim2.new(0, 16, 0, 16)
                    scircle.Position = sdefaultState and UDim2.new(1, -18, 0.5, -8) or UDim2.new(0, 2, 0.5, -8)
                    scircle.BackgroundColor3 = Color3.fromRGB(255,255,255)
                    scircle.ZIndex = 84
                    scircle.Parent = STBtn
                    local SCC = Instance.new("UICorner"); SCC.CornerRadius = UDim.new(1, 0); SCC.Parent = scircle

                    local senabled = sdefaultState
                    local SToggleSliderObj = {
                        Frame = STFrame,
                        Get = function() return {Enabled=senabled,Value=currentSliderVal} end,
                        Validate=function(value)
                            return type(value)=="boolean" or (type(value)=="table" and type(value.Enabled)=="boolean" and type(value.Value)=="number" and value.Value>=smin and value.Value<=smax)
                        end,
                        Set = function(val)
                            if type(val)=="table" then
                                currentSliderVal=math.clamp(val.Value,smin,smax)
                                local progress=(currentSliderVal-smin)/(smax-smin)
                                FillBar.Size=UDim2.new(progress,0,1,0)
                                KnobCircle.Position=UDim2.new(progress,-8,0.5,-8)
                                Runtime:Try("tamanho do nome",scallbackSlider,currentSliderVal)
                                val=val.Enabled
                            end
                            senabled = val
                            TweenService:Create(scircle, TweenInfo.new(0.2), {Position = senabled and UDim2.new(1, -18, 0.5, -8) or UDim2.new(0, 2, 0.5, -8)}):Play()
                            TweenService:Create(STBtn, TweenInfo.new(0.2), {BackgroundColor3 = senabled and Themes.Accent or Color3.fromRGB(60,60,65)}):Play()
                            Runtime:Try("interface", scallbackToggle, senabled)
                        end
                    }
                    Runtime:Connect(STBtn.MouseButton1Click, function() SToggleSliderObj.Set(not senabled) end)
                    return SToggleSliderObj
                end

                function SubGroupObj:Input(stext, sdefaultVal, sminVal, smaxVal, scallback, sunitText)
                    local SIFrame = CreateSubElementFrame()
                    SIFrame.Size = UDim2.new(1, 0, 0, 36)

                    local SILab = Instance.new("TextLabel")
                    SILab.Text = stext
                    SILab.Position = UDim2.new(0, 10, 0, 0)
                    SILab.Size = UDim2.new(1, -110, 1, 0)
                    SILab.BackgroundTransparency = 1
                    SILab.Font = Enum.Font.GothamMedium
                    SILab.TextColor3 = Themes.Text
                    SILab.TextSize = 13
                    SILab.TextXAlignment = Enum.TextXAlignment.Left
                    SILab.ZIndex = 83
                    SILab.Parent = SIFrame

                    local STBox = Instance.new("TextBox")
                    STBox.Size = UDim2.new(0, 90, 0, 24)
                    STBox.Position = UDim2.new(1, -100, 0.5, -12)
                    STBox.BackgroundColor3 = Color3.fromRGB(45, 45, 52)
                    STBox.Text = tostring(sdefaultVal or 50) .. (sunitText and (" " .. sunitText) or "")
                    STBox.Font = Enum.Font.GothamBold
                    STBox.TextColor3 = Themes.Accent
                    STBox.TextSize = 12
                    STBox.ClearTextOnFocus = false
                    STBox.ZIndex = 86
                    STBox.Parent = SIFrame
                    local STBC = Instance.new("UICorner"); STBC.CornerRadius = UDim.new(0, 6); STBC.Parent = STBox
                    local STBS = Instance.new("UIStroke"); STBS.Color = Themes.Accent; STBS.Thickness = 1; STBS.Transparency = 0.5; STBS.Parent = STBox

                    local scurrentValue = tonumber(sdefaultVal) or 50

                    local function applyValue()
                        local cleanStr = STBox.Text:gsub("[^%d%.]", "")
                        local num = tonumber(cleanStr)
                        if num then
                            if sminVal then num = math.max(sminVal, num) end
                            if smaxVal then num = math.min(smaxVal, num) end
                            scurrentValue = num
                        end
                        STBox.Text = tostring(scurrentValue) .. (sunitText and (" " .. sunitText) or "")
                        Runtime:Try("interface", scallback, scurrentValue)
                    end

                    Runtime:Connect(STBox.FocusLost, function(enterPressed)
                        applyValue()
                    end)

                    local SInputObj = {
                        Frame = SIFrame,
                        Get = function() return scurrentValue end,
                        Set = function(val)
                            local num = tonumber(val) or scurrentValue
                            if sminVal then num = math.max(sminVal, num) end
                            if smaxVal then num = math.min(smaxVal, num) end
                            scurrentValue = num
                            STBox.Text = tostring(scurrentValue) .. (sunitText and (" " .. sunitText) or "")
                            Runtime:Try("interface", scallback, scurrentValue)
                        end
                    }
                    return SInputObj
                end

                function SubGroupObj:KeyboardMouseDisplay(initialTarget, onSelect)
                    local DisplayFrame = CreateSubElementFrame()
                    DisplayFrame.Size = UDim2.new(1, 0, 0, 240)
                    DisplayFrame.ClipsDescendants = true
                    DisplayFrame.ZIndex = 83

                    local StatusLab = Instance.new("TextLabel")
                    StatusLab.Text = "Alvo de Auto Click: " .. (initialTarget == "MouseButton1" and "[ Mouse Esq (M1) ]" or (initialTarget == "MouseButton2" and "[ Mouse Dir (M2) ]" or (initialTarget == "MouseButton3" and "[ Mouse Meio (M3) ]" or ("[ Tecla '" .. tostring(initialTarget) .. "' ]"))))
                    StatusLab.Size = UDim2.new(1, -20, 0, 20)
                    StatusLab.Position = UDim2.new(0, 10, 0, 4)
                    StatusLab.BackgroundTransparency = 1
                    StatusLab.Font = Enum.Font.GothamBold
                    StatusLab.TextColor3 = Themes.Accent
                    StatusLab.TextSize = 12
                    StatusLab.TextXAlignment = Enum.TextXAlignment.Left
                    StatusLab.ZIndex = 84
                    StatusLab.Parent = DisplayFrame

                    local Container = Instance.new("Frame")
                    Container.Size = UDim2.new(1, -20, 0, 205)
                    Container.Position = UDim2.new(0, 10, 0, 28)
                    Container.BackgroundTransparency = 1
                    Container.ZIndex = 84
                    Container.Parent = DisplayFrame

                    -- MOUSE INTERATIVO (Inspirado no visual roxo enviado pelo usuário)
                    local MouseFrame = Instance.new("Frame")
                    MouseFrame.Size = UDim2.new(0, 80, 0, 130)
                    MouseFrame.Position = UDim2.new(0, 0, 0, 10)
                    MouseFrame.BackgroundColor3 = Color3.fromRGB(180, 160, 240)
                    MouseFrame.ZIndex = 84
                    MouseFrame.Parent = Container
                    local MFC = Instance.new("UICorner"); MFC.CornerRadius = UDim.new(0, 24); MFC.Parent = MouseFrame
                    local MFS = Instance.new("UIStroke"); MFS.Color = Themes.Accent; MFS.Thickness = 1.5; MFS.Parent = MouseFrame

                    -- Botão Mouse Esquerdo (M1)
                    local M1Btn = Instance.new("TextButton")
                    M1Btn.Size = UDim2.new(0.48, 0, 0.45, 0)
                    M1Btn.Position = UDim2.new(0, 0, 0, 0)
                    M1Btn.BackgroundColor3 = Color3.fromRGB(150, 130, 220)
                    M1Btn.Text = "M1\n(Esq)"
                    M1Btn.Font = Enum.Font.GothamBold
                    M1Btn.TextColor3 = Color3.fromRGB(255, 255, 255)
                    M1Btn.TextSize = 10
                    M1Btn.ZIndex = 85
                    M1Btn.Parent = MouseFrame
                    local M1C = Instance.new("UICorner"); M1C.CornerRadius = UDim.new(0, 16); M1C.Parent = M1Btn

                    -- Botão Mouse Direito (M2)
                    local M2Btn = Instance.new("TextButton")
                    M2Btn.Size = UDim2.new(0.48, 0, 0.45, 0)
                    M2Btn.Position = UDim2.new(0.52, 0, 0, 0)
                    M2Btn.BackgroundColor3 = Color3.fromRGB(150, 130, 220)
                    M2Btn.Text = "M2\n(Dir)"
                    M2Btn.Font = Enum.Font.GothamBold
                    M2Btn.TextColor3 = Color3.fromRGB(255, 255, 255)
                    M2Btn.TextSize = 10
                    M2Btn.ZIndex = 85
                    M2Btn.Parent = MouseFrame
                    local M2C = Instance.new("UICorner"); M2C.CornerRadius = UDim.new(0, 16); M2C.Parent = M2Btn

                    -- Scroll / M3 (Meio)
                    local M3Btn = Instance.new("TextButton")
                    M3Btn.Size = UDim2.new(0, 16, 0, 26)
                    M3Btn.Position = UDim2.new(0.5, -8, 0.12, 0)
                    M3Btn.BackgroundColor3 = Color3.fromRGB(50, 45, 60)
                    M3Btn.Text = "M3"
                    M3Btn.Font = Enum.Font.GothamBold
                    M3Btn.TextColor3 = Color3.fromRGB(255, 255, 255)
                    M3Btn.TextSize = 8
                    M3Btn.ZIndex = 86
                    M3Btn.Parent = MouseFrame
                    local M3C = Instance.new("UICorner"); M3C.CornerRadius = UDim.new(0, 4); M3C.Parent = M3Btn

                    -- TECLADO INTERATIVO (Inspirado nas imagens enviadas pelo usuário)
                    local KBFrame = Instance.new("Frame")
                    KBFrame.Size = UDim2.new(1, -95, 1, 0)
                    KBFrame.Position = UDim2.new(0, 95, 0, 0)
                    KBFrame.BackgroundColor3 = Color3.fromRGB(28, 28, 34)
                    KBFrame.ZIndex = 84
                    KBFrame.Parent = Container
                    local KBC = Instance.new("UICorner"); KBC.CornerRadius = UDim.new(0, 8); KBC.Parent = KBFrame
                    local KBS = Instance.new("UIStroke"); KBS.Color = Color3.fromRGB(50, 50, 60); KBS.Thickness = 1; KBS.Parent = KBFrame

                    local rows = {
                        {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"},
                        {"Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P"},
                        {"A", "S", "D", "F", "G", "H", "J", "K", "L"},
                        {"Z", "X", "C", "V", "B", "N", "M"},
                        {"Space"}
                    }

                    local currentTarget=initialTarget
                    local function updateSelection(tgtName, displayLabelText)
                        currentTarget=tgtName
                        StatusLab.Text = "Alvo de Auto Click: " .. displayLabelText
                        Runtime:Try("interface", onSelect, tgtName)
                    end

                    Runtime:Connect(M1Btn.MouseButton1Click, function() updateSelection("MouseButton1", "[ Mouse Esq (M1) ]") end)
                    Runtime:Connect(M2Btn.MouseButton1Click, function() updateSelection("MouseButton2", "[ Mouse Dir (M2) ]") end)
                    Runtime:Connect(M3Btn.MouseButton1Click, function() updateSelection("MouseButton3", "[ Mouse Meio (M3) ]") end)

                    local posY = 8
                    for _, rowKeys in ipairs(rows) do
                        local keyHeight = 22

                        local RowContainer = Instance.new("Frame")
                        RowContainer.Size = UDim2.new(1, -12, 0, keyHeight)
                        RowContainer.Position = UDim2.new(0, 6, 0, posY)
                        RowContainer.BackgroundTransparency = 1
                        RowContainer.ZIndex = 85
                        RowContainer.Parent = KBFrame

                        local UILL = Instance.new("UIListLayout")
                        UILL.FillDirection = Enum.FillDirection.Horizontal
                        UILL.HorizontalAlignment = Enum.HorizontalAlignment.Center
                        UILL.Padding = UDim.new(0, 3)
                        UILL.Parent = RowContainer

                        for _, kName in ipairs(rowKeys) do
                            local KBtn = Instance.new("TextButton")
                            KBtn.Size = UDim2.new(0, (kName == "Space" and 120 or 20), 0, keyHeight)
                            KBtn.BackgroundColor3 = Color3.fromRGB(45, 45, 55)
                            KBtn.Text = kName
                            KBtn.Font = Enum.Font.GothamBold
                            KBtn.TextColor3 = Color3.fromRGB(230, 230, 240)
                            KBtn.TextSize = 10
                            KBtn.ZIndex = 86
                            KBtn.Parent = RowContainer
                            local KC = Instance.new("UICorner"); KC.CornerRadius = UDim.new(0, 4); KC.Parent = KBtn

                            Runtime:Connect(KBtn.MouseButton1Click, function()
                                updateSelection(kName, "[ Tecla '" .. kName .. "' ]")
                            end)
                        end

                        posY = posY + keyHeight + 4
                    end

                    local control={
                        Frame=DisplayFrame,
                        Get=function() return currentTarget end,
                        Validate=function(value) return type(value)=="string" and Runtime:Key(value)~=nil end,
                        Set=function(value)
                            local key=Runtime:Key(value)
                            assert(key,"Alvo de clique inválido")
                            updateSelection(key.Name,"[ "..key.Name.." ]")
                        end
                    }
                    ConfigManager:Register("autoClickTarget",control)
                    return control
                end

                function SubGroupObj:Slider(stext, smin, smax, sdefault, scallback, sformatter)
                    local SSFrame = CreateSubElementFrame()
                    SSFrame.Size = UDim2.new(1, 0, 0, 50)
                    
                    local SSLab = Instance.new("TextLabel")
                    SSLab.Text = stext
                    SSLab.Size = UDim2.new(1, -10, 0, 20)
                    SSLab.Position = UDim2.new(0, 10, 0, 5)
                    SSLab.BackgroundTransparency = 1
                    SSLab.Font = Enum.Font.GothamMedium
                    SSLab.TextColor3 = Themes.Text
                    SSLab.TextSize = 13
                    SSLab.TextXAlignment = Enum.TextXAlignment.Left
                    SSLab.ZIndex = 83
                    SSLab.Parent = SSFrame

                    local fmt = sformatter or function(v) return tostring(v) end
                    local SValLab = Instance.new("TextLabel")
                    SValLab.Text = fmt(sdefault)
                    SValLab.Size = UDim2.new(0, 60, 0, 20)
                    SValLab.Position = UDim2.new(1, -70, 0, 5)
                    SValLab.BackgroundTransparency = 1
                    SValLab.Font = Enum.Font.Gotham
                    SValLab.TextColor3 = Themes.TextDim
                    SValLab.TextSize = 12
                    SValLab.TextXAlignment = Enum.TextXAlignment.Right
                    SValLab.ZIndex = 83
                    SValLab.Parent = SSFrame

                    local STrack = Instance.new("TextButton")
                    STrack.Text = ""
                    STrack.Size = UDim2.new(1, -20, 0, 4)
                    STrack.Position = UDim2.new(0, 10, 0, 35)
                    STrack.BackgroundColor3 = Color3.fromRGB(50,50,55)
                    STrack.ZIndex = 83
                    STrack.Parent = SSFrame
                    local STrC = Instance.new("UICorner"); STrC.CornerRadius = UDim.new(1, 0); STrC.Parent = STrack

                    local SFill = Instance.new("Frame")
                    SFill.Size = UDim2.new((sdefault - smin)/(smax - smin), 0, 1, 0)
                    SFill.BackgroundColor3 = Themes.Accent
                    SFill.ZIndex = 84
                    SFill.Parent = STrack
                    local SFC = Instance.new("UICorner"); SFC.CornerRadius = UDim.new(1, 0); SFC.Parent = SFill

                    local sCurrentVal = sdefault
                    local sdragging = false
                    local function supdate(input)
                        local pos = input.Position.X
                        local rect = STrack.AbsolutePosition.X
                        local size = STrack.AbsoluteSize.X
                        local percent = math.clamp((pos - rect) / size, 0, 1)
                        local val = math.floor(smin + (smax - smin) * percent)
                        sCurrentVal = val
                        SValLab.Text = fmt(val)
                        SFill.Size = UDim2.new(percent, 0, 1, 0)
                        Runtime:Try("interface", scallback, val)
                    end
                    Runtime:Connect(STrack.InputBegan, function(input)
                        if input.UserInputType == Enum.UserInputType.MouseButton1 or input.UserInputType == Enum.UserInputType.Touch then sdragging = true; supdate(input) end
                    end)
                    Runtime:Connect(UserInputService.InputChanged, function(input)
                        if sdragging and (input.UserInputType == Enum.UserInputType.MouseMovement or input.UserInputType == Enum.UserInputType.Touch) then supdate(input) end
                    end)
                    Runtime:Connect(UserInputService.InputEnded, function(input)
                        if input.UserInputType == Enum.UserInputType.MouseButton1 or input.UserInputType == Enum.UserInputType.Touch then sdragging = false end
                    end)

                    local SSliderObj = {
                        Frame = SSFrame,
                        Get = function() return sCurrentVal end,
                        Set = function(val)
                            val = math.clamp(val, smin, smax)
                            sCurrentVal = val
                            local percent = (val - smin) / (smax - smin)
                            SValLab.Text = fmt(val)
                            SFill.Size = UDim2.new(percent, 0, 1, 0)
                            Runtime:Try("interface", scallback, val)
                        end
                    }
                    return SSliderObj
                end

                function SubGroupObj:Dropdown(stext, soptions, sdefault, scallback)
                    local SDFrame = CreateSubElementFrame()
                    SDFrame.Size = UDim2.new(1, 0, 0, 50)
                    SDFrame.ClipsDescendants = true
                    SDFrame.ZIndex = 83

                    local SDLab = Instance.new("TextLabel")
                    SDLab.Text = stext
                    SDLab.Size = UDim2.new(1, -10, 0, 20)
                    SDLab.Position = UDim2.new(0, 10, 0, 5)
                    SDLab.BackgroundTransparency = 1
                    SDLab.Font = Enum.Font.GothamMedium
                    SDLab.TextColor3 = Themes.Text
                    SDLab.TextSize = 13
                    SDLab.TextXAlignment = Enum.TextXAlignment.Left
                    SDLab.ZIndex = 84
                    SDLab.Parent = SDFrame

                    local scurrentOption = sdefault or soptions[1] or "..."

                    local SDropBtn = Instance.new("TextButton")
                    SDropBtn.Size = UDim2.new(1, -20, 0, 20)
                    SDropBtn.Position = UDim2.new(0, 10, 0, 25)
                    SDropBtn.BackgroundColor3 = Color3.fromRGB(45, 45, 50)
                    SDropBtn.Text = "   " .. tostring(scurrentOption)
                    SDropBtn.Font = Enum.Font.Gotham
                    SDropBtn.TextSize = 12
                    SDropBtn.TextColor3 = Themes.TextDim
                    SDropBtn.TextXAlignment = Enum.TextXAlignment.Left
                    SDropBtn.ZIndex = 84
                    SDropBtn.Parent = SDFrame
                    local SDC = Instance.new("UICorner"); SDC.CornerRadius = UDim.new(0, 4); SDC.Parent = SDropBtn

                    local SArrow = Instance.new("TextLabel")
                    SArrow.Text = "v"
                    SArrow.Size = UDim2.new(0, 20, 1, 0)
                    SArrow.Position = UDim2.new(1, -20, 0, 0)
                    SArrow.BackgroundTransparency = 1
                    SArrow.TextColor3 = Themes.TextDim
                    SArrow.Font = Enum.Font.GothamBold
                    SArrow.ZIndex = 85
                    SArrow.Parent = SDropBtn

                    local SListFrame = Instance.new("ScrollingFrame")
                    SListFrame.Size = UDim2.new(1, -20, 0, 100)
                    SListFrame.Position = UDim2.new(0, 10, 0, 55)
                    SListFrame.BackgroundColor3 = Color3.fromRGB(40, 40, 45)
                    SListFrame.BorderSizePixel = 0
                    SListFrame.ScrollBarThickness = 2
                    SListFrame.Visible = false
                    SListFrame.ZIndex = 86
                    SListFrame.Parent = SDFrame
                    local SLC = Instance.new("UICorner"); SLC.CornerRadius = UDim.new(0, 4); SLC.Parent = SListFrame
                    local SLPad = Instance.new("UIPadding"); SLPad.PaddingTop = UDim.new(0, 5); SLPad.PaddingLeft = UDim.new(0, 5); SLPad.Parent = SListFrame
                    local SLLayout = Instance.new("UIListLayout"); SLLayout.Padding = UDim.new(0, 2); SLLayout.SortOrder = Enum.SortOrder.LayoutOrder; SLLayout.Parent = SListFrame

                    local sIsOpen = false
                    local SubDropdownObj = {}

                    function SubDropdownObj:Refresh(snewOptions)
                        soptions = snewOptions
                        for _, child in pairs(SListFrame:GetChildren()) do
                            if child:IsA("TextButton") then child:Destroy() end
                        end
                        for _, opt in pairs(soptions) do
                            local OptBtn = Instance.new("TextButton")
                            OptBtn.Size = UDim2.new(1, -10, 0, 20)
                            OptBtn.BackgroundTransparency = 1
                            OptBtn.Text = tostring(opt)
                            OptBtn.TextColor3 = Themes.TextDim
                            OptBtn.Font = Enum.Font.Gotham
                            OptBtn.TextSize = 12
                            OptBtn.TextXAlignment = Enum.TextXAlignment.Left
                            OptBtn.ZIndex = 87
                            OptBtn.Parent = SListFrame

                            Runtime:Connect(OptBtn.MouseButton1Click, function()
                                scurrentOption = opt
                                SDropBtn.Text = "   " .. tostring(opt)
                                Runtime:Try("interface", scallback, opt)
                                sIsOpen = false
                                SListFrame.Visible = false
                                TweenService:Create(SArrow, TweenInfo.new(0.2), {Rotation = 0}):Play()
                                TweenService:Create(SDFrame, TweenInfo.new(0.3), {Size = UDim2.new(1, 0, 0, 50)}):Play()
                            end)
                        end
                        SListFrame.CanvasSize = UDim2.new(0, 0, 0, SLLayout.AbsoluteContentSize.Y + 10)
                    end

                    Runtime:Connect(SDropBtn.MouseButton1Click, function()
                        sIsOpen = not sIsOpen
                        if sIsOpen then
                            SListFrame.Visible = true
                            TweenService:Create(SArrow, TweenInfo.new(0.2), {Rotation = 180}):Play()
                            TweenService:Create(SDFrame, TweenInfo.new(0.3), {Size = UDim2.new(1, 0, 0, 160)}):Play()
                        else
                            SListFrame.Visible = false
                            TweenService:Create(SArrow, TweenInfo.new(0.2), {Rotation = 0}):Play()
                            TweenService:Create(SDFrame, TweenInfo.new(0.3), {Size = UDim2.new(1, 0, 0, 50)}):Play()
                        end
                    end)

                    SubDropdownObj.Get = function() return scurrentOption end
                    SubDropdownObj.Set = function(val)
                        scurrentOption = val
                        SDropBtn.Text = "   " .. tostring(val)
                        Runtime:Try("interface", scallback, val)
                    end

                    SubDropdownObj:Refresh(soptions)
                    return SubDropdownObj
                end

                function SubGroupObj:InteractiveList(stext, getOptionsFunc, onAdd, onRemove)
                    local SIFrame = CreateSubElementFrame()
                    SIFrame.Size = UDim2.new(1, 0, 0, 80)
                    SIFrame.ClipsDescendants = true
                    SIFrame.ZIndex = 83

                    local SILab = Instance.new("TextLabel")
                    SILab.Text = stext
                    SILab.Size = UDim2.new(1, -10, 0, 20)
                    SILab.Position = UDim2.new(0, 10, 0, 5)
                    SILab.BackgroundTransparency = 1
                    SILab.Font = Enum.Font.GothamMedium
                    SILab.TextColor3 = Themes.Text
                    SILab.TextSize = 13
                    SILab.TextXAlignment = Enum.TextXAlignment.Left
                    SILab.ZIndex = 84
                    SILab.Parent = SIFrame

                    local sSelectedPlayer = "Selecionar..."
                    local SDropBtn = Instance.new("TextButton")
                    SDropBtn.Size = UDim2.new(0.65, 0, 0, 25)
                    SDropBtn.Position = UDim2.new(0, 10, 0, 25)
                    SDropBtn.BackgroundColor3 = Color3.fromRGB(45,45,50)
                    SDropBtn.Text = "   " .. sSelectedPlayer
                    SDropBtn.Font = Enum.Font.Gotham
                    SDropBtn.TextSize = 12
                    SDropBtn.TextColor3 = Themes.TextDim
                    SDropBtn.TextXAlignment = Enum.TextXAlignment.Left
                    SDropBtn.ZIndex = 84
                    SDropBtn.Parent = SIFrame
                    local SDC = Instance.new("UICorner"); SDC.CornerRadius = UDim.new(0, 4); SDC.Parent = SDropBtn

                    local SDropArrow = Instance.new("TextLabel")
                    SDropArrow.Text = "v"
                    SDropArrow.Size = UDim2.new(0, 20, 1, 0)
                    SDropArrow.Position = UDim2.new(1, -20, 0, 0)
                    SDropArrow.BackgroundTransparency = 1
                    SDropArrow.TextColor3 = Themes.TextDim
                    SDropArrow.Font = Enum.Font.GothamBold
                    SDropArrow.ZIndex = 85
                    SDropArrow.Parent = SDropBtn

                    local SAddBtn = Instance.new("TextButton")
                    SAddBtn.Size = UDim2.new(0.25, 0, 0, 25)
                    SAddBtn.Position = UDim2.new(0.7, 5, 0, 25)
                    SAddBtn.BackgroundColor3 = Themes.Accent
                    SAddBtn.Text = "Add +"
                    SAddBtn.Font = Enum.Font.GothamBold
                    SAddBtn.TextSize = 12
                    SAddBtn.TextColor3 = Themes.Text
                    SAddBtn.ZIndex = 84
                    SAddBtn.Parent = SIFrame
                    local SAC = Instance.new("UICorner"); SAC.CornerRadius = UDim.new(0, 4); SAC.Parent = SAddBtn

                    local SAddedList = Instance.new("ScrollingFrame")
                    SAddedList.Size = UDim2.new(1, -20, 0, 0)
                    SAddedList.Position = UDim2.new(0, 10, 0, 60)
                    SAddedList.BackgroundTransparency = 1
                    SAddedList.BorderSizePixel = 0
                    SAddedList.ScrollBarThickness = 2
                    SAddedList.ZIndex = 84
                    SAddedList.Parent = SIFrame
                    local SALL = Instance.new("UIListLayout"); SALL.Padding = UDim.new(0, 5); SALL.Parent = SAddedList; SALL.SortOrder = Enum.SortOrder.LayoutOrder

                    local SDList = Instance.new("ScrollingFrame")
                    SDList.Size = UDim2.new(0.65, 0, 0, 120)
                    SDList.Position = UDim2.new(0, 10, 0, 55)
                    SDList.BackgroundColor3 = Color3.fromRGB(40,40,45)
                    SDList.Visible = false
                    SDList.ZIndex = 90
                    SDList.BorderSizePixel = 0
                    SDList.Parent = SIFrame
                    local SDLC = Instance.new("UICorner"); SDLC.CornerRadius = UDim.new(0, 4); SDLC.Parent = SDList
                    local SDLL = Instance.new("UIListLayout"); SDLL.Parent = SDList; SDLL.SortOrder = Enum.SortOrder.LayoutOrder; SDLL.Padding = UDim.new(0, 2)
                    local SDP = Instance.new("UIPadding"); SDP.PaddingLeft = UDim.new(0, 5); SDP.PaddingTop = UDim.new(0, 5); SDP.Parent = SDList

                    local sAddedItems = {}
                    local sIsDropdownOpen = false

                    local function SUpdateSize()
                        local listHeight = SALL.AbsoluteContentSize.Y
                        SAddedList.CanvasSize = UDim2.new(0, 0, 0, listHeight)
                        local displayListHeight = math.min(listHeight, 150)
                        SAddedList.Size = UDim2.new(1, -20, 0, displayListHeight)
                        
                        local baseHeight = 60 + displayListHeight + 10
                        if displayListHeight == 0 then baseHeight = 60 end
                        
                        if sIsDropdownOpen then
                            local totalWithDropdown = 55 + 120 + 10
                            if totalWithDropdown > baseHeight then
                                baseHeight = totalWithDropdown
                            end
                        end
                        TweenService:Create(SIFrame, TweenInfo.new(0.3), {Size = UDim2.new(1, 0, 0, baseHeight)}):Play()
                    end

                    local function SRefreshAddedList()
                        for _, c in pairs(SAddedList:GetChildren()) do if c:IsA("Frame") or c:IsA("TextLabel") then c:Destroy() end end
                        if #sAddedItems == 0 then
                            local Hint = Instance.new("TextLabel")
                            Hint.Text = "Nenhum ignorado"
                            Hint.Size = UDim2.new(1,0,0,20)
                            Hint.BackgroundTransparency = 1
                            Hint.TextColor3 = Themes.TextDim
                            Hint.TextTransparency = 0.5
                            Hint.Font = Enum.Font.Gotham
                            Hint.TextSize = 12
                            Hint.ZIndex = 85
                            Hint.Parent = SAddedList
                        else
                            for _, item in pairs(sAddedItems) do
                                local ItemFrame = Instance.new("Frame")
                                ItemFrame.Size = UDim2.new(1, 0, 0, 24)
                                ItemFrame.BackgroundColor3 = Color3.fromRGB(35,35,40)
                                ItemFrame.ZIndex = 85
                                ItemFrame.Parent = SAddedList
                                local IC = Instance.new("UICorner"); IC.CornerRadius = UDim.new(0, 4); IC.Parent = ItemFrame

                                local ItemLab = Instance.new("TextLabel")
                                ItemLab.Text = "  " .. item
                                ItemLab.Size = UDim2.new(0.8, 0, 1, 0)
                                ItemLab.BackgroundTransparency = 1
                                ItemLab.TextColor3 = Themes.TextDim
                                ItemLab.Font = Enum.Font.Gotham
                                ItemLab.TextSize = 12
                                ItemLab.TextXAlignment = Enum.TextXAlignment.Left
                                ItemLab.ZIndex = 86
                                ItemLab.Parent = ItemFrame

                                local DelBtn = Instance.new("TextButton")
                                DelBtn.Text = "x"
                                DelBtn.Size = UDim2.new(0, 24, 0, 24)
                                DelBtn.Position = UDim2.new(1, -24, 0, 0)
                                DelBtn.BackgroundTransparency = 1
                                DelBtn.TextColor3 = Color3.fromRGB(200, 80, 80)
                                DelBtn.Font = Enum.Font.GothamBold
                                DelBtn.TextSize = 14
                                DelBtn.ZIndex = 86
                                DelBtn.Parent = ItemFrame

                                Runtime:Connect(DelBtn.MouseButton1Click, function()
                                    table.remove(sAddedItems, table.find(sAddedItems, item))
                                    Runtime:Try("interface", onRemove, item)
                                    SRefreshAddedList()
                                end)
                            end
                        end
                        SUpdateSize()
                    end

                    Runtime:Connect(SDropBtn.MouseButton1Click, function()
                        sIsDropdownOpen = not sIsDropdownOpen
                        if sIsDropdownOpen then
                            SDList.Visible = true
                            SDropArrow.Rotation = 180
                            for _, c in pairs(SDList:GetChildren()) do if c:IsA("TextButton") or c:IsA("TextLabel") then c:Destroy() end end
                            local opts = getOptionsFunc()
                            for _, opt in pairs(opts) do
                                local B = Instance.new("TextButton")
                                B.Size = UDim2.new(1, -10, 0, 20)
                                B.Text = opt
                                B.BackgroundTransparency = 1
                                B.TextColor3 = Themes.TextDim
                                B.Font = Enum.Font.Gotham
                                B.TextSize = 12
                                B.TextXAlignment = Enum.TextXAlignment.Left
                                B.ZIndex = 91
                                B.Parent = SDList

                                Runtime:Connect(B.MouseButton1Click, function()
                                    sSelectedPlayer = opt
                                    SDropBtn.Text = "   " .. opt
                                    sIsDropdownOpen = false
                                    SDList.Visible = false
                                    SDropArrow.Rotation = 0
                                    SUpdateSize()
                                end)
                            end
                            SDList.CanvasSize = UDim2.new(0, 0, 0, SDLL.AbsoluteContentSize.Y + 10)
                        else
                            SDList.Visible = false
                            SDropArrow.Rotation = 0
                        end
                        SUpdateSize()
                    end)

                    Runtime:Connect(SAddBtn.MouseButton1Click, function()
                        if sSelectedPlayer ~= "Selecionar..." and not table.find(sAddedItems, sSelectedPlayer) then
                            table.insert(sAddedItems, sSelectedPlayer)
                            Runtime:Try("interface", onAdd, sSelectedPlayer)
                            sSelectedPlayer = "Selecionar..."
                            SDropBtn.Text = "   " .. sSelectedPlayer
                            SRefreshAddedList()
                        end
                    end)

                    SRefreshAddedList()
                    return SIFrame
                end

                return SubWindowFrame, SubGroupObj
            end

