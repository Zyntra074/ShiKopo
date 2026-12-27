                function SubGroupObj:ShapeSelector(stext, defaultIsRound, scallback)
                    local SFrame = CreateSubElementFrame()
                    local SLab = Instance.new("TextLabel")
                    SLab.Text = stext
                    SLab.Size = UDim2.new(1, -70, 1, 0)
                    SLab.Position = UDim2.new(0, 10, 0, 0)
                    SLab.BackgroundTransparency = 1
                    SLab.Font = Style.Font.Control
                    SLab.TextColor3 = Themes.Text
                    SLab.TextSize = Style.Size.Body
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

                    local SquareInner = Instance.new("Frame")
                    SquareInner.Size = UDim2.new(0, 8, 0, 8)
                    SquareInner.Position = UDim2.new(0.5, -4, 0.5, -4)
                    SquareInner.ZIndex = 85
                    SquareInner.Parent = SquareBtn
                    local SInnerCorner = Instance.new("UICorner"); SInnerCorner.CornerRadius = UDim.new(0, 2); SInnerCorner.Parent = SquareInner

                    local isRoundState = defaultIsRound

                    local function updateSelection(roundVal)
                        isRoundState = roundVal
                        local function paintChoice(button,inner,selected)
                            Style.paint(button,"BackgroundColor3",selected and "Selected" or "Field")
                            Style.paint(inner,"BackgroundColor3",selected and "Accent" or "Track")
                        end
                        paintChoice(CircleBtn,CircleInner,isRoundState)
                        paintChoice(SquareBtn,SquareInner,not isRoundState)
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
                    STLab.Size = UDim2.new(1, -66, 1, 0)
                    STLab.Position = UDim2.new(0, 10, 0, 0)
                    STLab.BackgroundTransparency = 1
                    STLab.TextWrapped = true
                    STLab.Font = Style.Font.Control
                    STLab.TextColor3 = Themes.Text
                    STLab.TextSize = Style.Size.Body
                    STLab.TextXAlignment = Enum.TextXAlignment.Left
                    STLab.ZIndex = 83
                    STLab.Parent = STFrame

                    local STBtn = Instance.new("TextButton")
                    STBtn.Size = UDim2.new(0, 40, 0, 24)
                    STBtn.Position = UDim2.new(1, -50, 0.5, -12)
                    STBtn.Text = ""
                    STBtn.ZIndex = 83
                    STBtn.Parent = STFrame

                    local drawSwitch = Parts.switch(STBtn,sdefault)

                    local senabled = sdefault
                    local SToggleObj = {
                        Frame = STFrame,
                        Get = function() return senabled end,
                        Set = function(val)
                            local previousState=senabled
                            senabled = val
                            local ok,err=Runtime:Try("interface",scallback,senabled)
                            if not ok then
                                senabled=previousState
                                return false,err
                            end
                            drawSwitch(senabled)
                        end
                    }
                    Runtime:Connect(STBtn.MouseButton1Click, function() SToggleObj.Set(not senabled) end)
                    return SToggleObj
                end

                local picker
                local function createPicker()
                    local active,h,s,v
                    local function part(class,parent,name,x,y,w,height,z)
                        local node = Instance.new(class)
                        node.Name = name
                        node.BorderSizePixel = 0
                        node.Position = UDim2.fromOffset(x,y)
                        node.Size = UDim2.fromOffset(w,height)
                        node.ZIndex = z
                        node.Parent = parent
                        return node
                    end
                    local panel = part("Frame",SubWindowFrame,"ColorPicker",0,0,172,210,90)
                    panel.Visible = false
                    panel.Active = true
                    pop(panel,0.96,slide)
                    Style.paint(panel,"BackgroundColor3","Sidebar")
                    Instance.new("UICorner",panel).CornerRadius = UDim.new(0,6)
                    Style.paint(Instance.new("UIStroke",panel),"Color","Border")
                    local function place()
                        if not panel.Visible then return end
                        local x = SubWindowFrame.Position.X.Offset
                        local width = SubWindowFrame.Size.X.Offset
                        local space = viewport()-width
                        local side = x>=172 and -172 or width
                        if space<172 then
                            side = 0
                        elseif x<172 and space-x<172 then
                            contain(SubWindowFrame,space-172,SubWindowFrame.Position.Y.Offset)
                        end
                        panel.Position = UDim2.fromOffset(side,0)
                    end
                    Runtime:Connect(SubWindowFrame:GetPropertyChangedSignal("Position"),place)
                    Runtime:Connect(ScreenGui:GetPropertyChangedSignal("AbsoluteSize"),place)
                    local white,black = Color3.new(1,1,1),Color3.new(0,0,0)
                    local plane = part("Frame",panel,"Saturation",12,12,148,98,91)
                    local gradient = Instance.new("UIGradient",plane)
                    local shadow = part("Frame",plane,"Value",0,0,148,98,92)
                    shadow.BackgroundColor3 = black
                    local fade = Instance.new("UIGradient",shadow)
                    fade.Rotation = 90
                    fade.Transparency = NumberSequence.new(1,0)
                    local hue = part("Frame",panel,"Hue",12,120,148,7,91)
                    hue.BackgroundColor3 = white
                    local keys = {}
                    for i=0,6 do
                        table.insert(keys,ColorSequenceKeypoint.new(i/6,Color3.fromHSV(i/6,1,1)))
                    end
                    Instance.new("UIGradient",hue).Color = ColorSequence.new(keys)
                    local dot = part("Frame",plane,"Cursor",0,0,7,7,93)
                    dot.BackgroundTransparency = 1
                    Instance.new("UICorner",dot).CornerRadius = UDim.new(1,0)
                    local ring = Instance.new("UIStroke",dot)
                    local marker = part("Frame",hue,"Cursor",0,0,4,13,93)
                    marker.BackgroundColor3 = white
                    Instance.new("UIStroke",marker).Transparency = 0.4
                    local hex = part("TextBox",panel,"Hex",12,139,148,28,91)
                    hex.ClearTextOnFocus = false
                    hex.Font,hex.TextSize = Style.Font.Control,13
                    Style.paint(hex,"BackgroundColor3","Field")
                    Style.paint(hex,"TextColor3","Text")
                    Instance.new("UICorner",hex).CornerRadius = UDim.new(0,4)
                    local rgb = part("TextButton",panel,"RGB",12,175,148,24,91)
                    rgb.Text = "RGB"
                    rgb.Font,rgb.TextSize = Style.Font.Control,12
                    rgb.AutoButtonColor = false
                    Instance.new("UICorner",rgb).CornerRadius = UDim.new(0,4)
                    local hint = part("TextLabel",panel,"RGBHint",8,123,156,48,96)
                    hint.Text = "RGB alterna as cores. Desative para editar a cor fixa."
                    hint.TextWrapped = true
                    hint.Font,hint.TextSize = Style.Font.Control,11
                    Style.paint(hint,"TextColor3","Text")
                    Style.paint(hint,"BackgroundColor3","Field")
                    Instance.new("UICorner",hint).CornerRadius = UDim.new(0,4)
                    hint.Visible = false
                    Runtime:Connect(rgb.MouseEnter,function() hint.Visible=true end)
                    Runtime:Connect(rgb.MouseLeave,function() hint.Visible=false end)
                    Runtime:Connect(rgb.MouseButton1Click,function()
                        if active then active.RGB.Set(not active.RGB.Get()) end
                    end)
                    local function refresh()
                        gradient.Color = ColorSequence.new(white,Color3.fromHSV(h,1,1))
                        plane.BackgroundColor3 = white
                        dot.Position = UDim2.new(s,-3,1-v,-3)
                        ring.Color = v>0.7 and s<0.4 and black or white
                        marker.Position = UDim2.new(h,-2,0,-3)
                        hex.Text = "#"..active.Frame.BackgroundColor3:ToHex():upper()
                    end
                    local function sync(control)
                        if active~=control then return end
                        local cycling = control.RGB.Get()
                        hex.TextEditable = not cycling
                        hex.TextTransparency = cycling and 0.3 or 0
                        Style.paint(rgb,"BackgroundColor3",cycling and "Selected" or "Field")
                        Style.paint(rgb,"TextColor3",cycling and "Accent" or "Text")
                        local hueValue,sat,value = control.Frame.BackgroundColor3:ToHSV()
                        if sat>0 then h=hueValue end
                        s,v = sat,value
                        refresh()
                    end
                    local function close()
                        active=nil
                        hint.Visible=false
                        panel.Visible=false
                        Parts.stopInteraction()
                    end
                    Runtime:Connect(SubWindowFrame:GetPropertyChangedSignal("Visible"),close)
                    Runtime:Connect(hex.FocusLost,function()
                        if active and (active.RGB.Get() or not active.Set(hex.Text)) then refresh() end
                    end)
                    local function bind(rail,height,update)
                        local hit = part("TextButton",rail,"Hit",0,(rail.Size.Y.Offset-height)/2,148,height,94)
                        hit.Text = ""
                        hit.BackgroundTransparency = 1
                        Parts.drag(hit,function(x,y)
                            if not active or active.RGB.Get() then return end
                            update(x,y)
                            active.apply(Color3.fromHSV(h,s,v))
                            refresh()
                        end,rail)
                    end
                    bind(plane,98,function(x,y) s,v=x,1-y end)
                    bind(hue,19,function(x) h=x end)
                    local cycling = {}
                    local function animate()
                        local phase = (os.clock()/6)%1
                        local color = Color3.fromHSV(phase,1,1)
                        for control in pairs(cycling) do control.paint(color) end
                        if active and cycling[active] then
                            h,s,v=phase,1,1
                            refresh()
                        end
                    end
                    local function cycle(control,enabled)
                        cycling[control] = enabled or nil
                        Runtime:SetJob("PaletteRGB",next(cycling)~=nil,game:GetService("RunService").RenderStepped,1/30,animate)
                        if enabled then animate() else control.paint(Color3.fromHex(control.Get())) end
                        sync(control)
                    end
                    return {sync=sync,cycle=cycle,close=close,open=function(control)
                        if control.locked then return end
                        if active==control then close() return end
                        active,h=control,0
                        sync(control)
                        panel.Visible=true
                        place()
                    end}
                end

                function SubGroupObj:ColorLock(toggle,colors)
                    local hint=Instance.new("TextLabel")
                    hint.Name="TeamColorHint"
                    hint.Position=UDim2.fromOffset(6,2)
                    hint.Size=UDim2.new(1,-44,0,36)
                    hint.ZIndex=96
                    hint.BorderSizePixel=0
                    hint.Font,hint.TextSize=Style.Font.Control,12
                    hint.TextWrapped=true
                    hint.Visible=false
                    Style.paint(hint,"TextColor3","Text")
                    Style.paint(hint,"BackgroundColor3","Sidebar")
                    hint.Parent=Header
                    local function hide() hint.Visible=false end
                    local function show()
                        hint.Text=toggle.Get() and "Cores manuais e RGB bloqueados. Desative Cor do time para editar."
                            or "Usa as cores dos times e bloqueia a edição manual e o RGB."
                        hint.Visible=true
                    end
                    Runtime:Connect(toggle.Frame.MouseEnter,show)
                    Runtime:Connect(toggle.Frame.MouseLeave,hide)
                    Runtime:Connect(SubWindowFrame:GetPropertyChangedSignal("Visible"),hide)
                    for _,color in ipairs(colors) do
                        Runtime:Connect(color.Frame.MouseEnter,function() if toggle.Get() then show() end end)
                        Runtime:Connect(color.Frame.MouseLeave,hide)
                    end
                    return function(value)
                        for _,color in ipairs(colors) do color.lock(value) end
                        if hint.Visible then show() end
                    end
                end

                function SubGroupObj:Color(toggle,callback)
                    picker = picker or createPicker()
                    local row = toggle.Frame
                    local label = row:FindFirstChildOfClass("TextLabel")
                    label.Size = UDim2.new(1,-94,1,0)
                    local chip = Instance.new("TextButton")
                    chip.Name = "Color"
                    chip.Text = ""
                    chip.Size = UDim2.fromOffset(18,18)
                    chip.Position = UDim2.new(1,-76,0.5,-9)
                    chip.ZIndex = 84
                    chip.AutoButtonColor = false
                    chip.Parent = row
                    Instance.new("UICorner",chip).CornerRadius = UDim.new(0,4)
                    Style.paint(Instance.new("UIStroke",chip),"Color","Border")
                    local control = {Frame=chip}
                    local fixed,enabled = "FFFFFF",false
                    control.RGB = {Frame=chip,Get=function() return enabled end,Set=function(value)
                        enabled=value==true
                        picker.cycle(control,enabled and not control.locked)
                    end}
                    function control.lock(value)
                        control.locked=value
                        if value then picker.close() end
                        chip.BackgroundTransparency=value and 0.8 or 0
                        chip.Text=value and "×" or ""
                        chip.TextSize=16
                        chip.TextColor3=Themes.Text
                        picker.cycle(control,enabled and not value)
                    end
                    function control.Get() return fixed end
                    function control.Validate(value)
                        return type(value)=="string" and value:match("^%s*#?%x%x%x%x%x%x%s*$")~=nil
                    end
                    function control.apply(color)
                        fixed=color:ToHex():upper()
                        if not enabled then control.paint(color) end
                    end
                    function control.paint(color)
                        chip.BackgroundColor3=color
                        callback(color)
                    end
                    function control.Set(value)
                        if not control.Validate(value) then return false end
                        control.apply(Color3.fromHex(value:match("%x%x%x%x%x%x")))
                        picker.sync(control)
                        return true
                    end
                    control.Set("FFFFFF")
                    Runtime:Connect(chip.MouseButton1Click,function() picker.open(control) end)
                    return control
                end

                function SubGroupObj:Input(stext, sdefaultVal, sminVal, smaxVal, scallback, sunitText)
                    local SIFrame = CreateSubElementFrame()
                    SIFrame.Size = UDim2.new(1, 0, 0, 36)

                    local SILab = Instance.new("TextLabel")
                    SILab.Text = stext
                    SILab.Position = UDim2.new(0, 10, 0, 0)
                    SILab.Size = UDim2.new(1, -110, 1, 0)
                    SILab.BackgroundTransparency = 1
                    SILab.Font = Style.Font.Control
                    SILab.TextColor3 = Themes.Text
                    SILab.TextSize = Style.Size.Body
                    SILab.TextXAlignment = Enum.TextXAlignment.Left
                    SILab.ZIndex = 83
                    SILab.Parent = SIFrame

                    local STBox = Instance.new("TextBox")
                    STBox.Size = UDim2.new(0, 90, 0, 24)
                    STBox.Position = UDim2.new(1, -100, 0.5, -12)
                    STBox.BackgroundColor3 = Themes.Field
                    STBox.Text = tostring(sdefaultVal or 50) .. (sunitText and (" " .. sunitText) or "")
                    STBox.Font = Style.Font.Title
                    Style.paint(STBox,"TextColor3","Accent")
                    STBox.TextSize = Style.Size.Detail
                    STBox.ClearTextOnFocus = false
                    STBox.ZIndex = 86
                    STBox.Parent = SIFrame
                    local STBC = Instance.new("UICorner"); STBC.CornerRadius = UDim.new(0,Style.Radius.Control); STBC.Parent = STBox
                    Parts.input(STBox)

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
                    StatusLab.Font = Style.Font.Title
                    Style.paint(StatusLab,"TextColor3","Accent")
                    StatusLab.TextSize = Style.Size.Detail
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
                    MouseFrame.Size = UDim2.new(1,0,0,42)
                    MouseFrame.Position = UDim2.fromOffset(0,4)
                    MouseFrame.BackgroundTransparency = 1
                    MouseFrame.ZIndex = 84
                    MouseFrame.Parent = Container
                    local MFC = Instance.new("UICorner"); MFC.CornerRadius = UDim.new(0, 24); MFC.Parent = MouseFrame


                    -- Botão Mouse Esquerdo (M1)
                    local M1Btn = Instance.new("TextButton")
                    M1Btn.Size = UDim2.new(1/3,-4,1,0)
                    M1Btn.Position = UDim2.new(0/3,2,0,0)
                    Style.paint(M1Btn,"BackgroundColor3","Selected")
                    M1Btn.Text = "M1\n(Esq)"
                    M1Btn.Font = Style.Font.Control
                    M1Btn.TextColor3 = Themes.White
                    M1Btn.TextSize = Style.Size.Detail
                    M1Btn.ZIndex = 85
                    M1Btn.Parent = MouseFrame
                    local M1C = Instance.new("UICorner"); M1C.CornerRadius = UDim.new(0,Style.Radius.Control); M1C.Parent = M1Btn

                    -- Botão Mouse Direito (M2)
                    local M2Btn = Instance.new("TextButton")
                    M2Btn.Size = UDim2.new(1/3,-4,1,0)
                    M2Btn.Position = UDim2.new(2/3,2,0,0)
                    Style.paint(M2Btn,"BackgroundColor3","Selected")
                    M2Btn.Text = "M2\n(Dir)"
                    M2Btn.Font = Style.Font.Control
                    M2Btn.TextColor3 = Themes.White
                    M2Btn.TextSize = Style.Size.Detail
                    M2Btn.ZIndex = 85
                    M2Btn.Parent = MouseFrame
                    local M2C = Instance.new("UICorner"); M2C.CornerRadius = UDim.new(0,Style.Radius.Control); M2C.Parent = M2Btn

                    -- Scroll / M3 (Meio)
                    local M3Btn = Instance.new("TextButton")
                    M3Btn.Size = UDim2.new(1/3,-4,1,0)
                    M3Btn.Position = UDim2.new(1/3,2,0,0)
                    Style.paint(M3Btn,"BackgroundColor3","Selected")
                    M3Btn.Text = "M3"
                    M3Btn.Font = Style.Font.Control
                    M3Btn.TextColor3 = Themes.White
                    M3Btn.TextSize = Style.Size.Detail
                    M3Btn.ZIndex = 86
                    M3Btn.Parent = MouseFrame
                    local M3C = Instance.new("UICorner"); M3C.CornerRadius = UDim.new(0,Style.Radius.Control); M3C.Parent = M3Btn

                    -- TECLADO INTERATIVO (Inspirado nas imagens enviadas pelo usuário)
                    local KBFrame = Instance.new("Frame")
                    KBFrame.Size = UDim2.new(1,0,1,-56)
                    KBFrame.Position = UDim2.fromOffset(0,56)
                    KBFrame.BackgroundColor3 = Themes.Background
                    KBFrame.ZIndex = 84
                    KBFrame.Parent = Container
                    local KBC = Instance.new("UICorner"); KBC.CornerRadius = UDim.new(0,Style.Radius.Panel); KBC.Parent = KBFrame
                    local KBS = Instance.new("UIStroke"); KBS.Color = Themes.Border; KBS.Thickness = 1; KBS.Parent = KBFrame

                    local rows = {
                        {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"},
                        {"Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P"},
                        {"A", "S", "D", "F", "G", "H", "J", "K", "L"},
                        {"Z", "X", "C", "V", "B", "N", "M"},
                        {"Space"}
                    }

                    local keys = {MouseButton1=M1Btn,MouseButton2=M2Btn,MouseButton3=M3Btn}
                    local function paintKeys(selected)
                        for name,key in pairs(keys) do
                            Style.paint(key,"BackgroundColor3",name==selected and "Selected" or "Field")
                            Style.paint(key,"TextColor3",name==selected and "Accent" or "TextDim")
                        end
                    end
                    local currentTarget=initialTarget
                    local function updateSelection(tgtName, displayLabelText)
                        currentTarget=tgtName
                        paintKeys(tgtName)
                        StatusLab.Text = "Alvo de Auto Click: " .. displayLabelText
                        Runtime:Try("interface", onSelect, tgtName)
                    end

                    Runtime:Connect(M1Btn.MouseButton1Click, function() updateSelection("MouseButton1", "[ Mouse Esq (M1) ]") end)
                    Runtime:Connect(M2Btn.MouseButton1Click, function() updateSelection("MouseButton2", "[ Mouse Dir (M2) ]") end)
                    Runtime:Connect(M3Btn.MouseButton1Click, function() updateSelection("MouseButton3", "[ Mouse Meio (M3) ]") end)

                    local posY = 8
                    for _, rowKeys in ipairs(rows) do
                        local keyHeight = 23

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
                            KBtn.Size = UDim2.new(kName == "Space" and 0.6 or 0.1, -3, 0, keyHeight)
                            KBtn.BackgroundColor3 = Themes.Field
                            KBtn.Text = kName
                            KBtn.Font = Style.Font.Control
                            KBtn.TextColor3 = Themes.Text
                            KBtn.TextSize = Style.Size.Micro
                            KBtn.ZIndex = 86
                            KBtn.Parent = RowContainer
                            keys[kName] = KBtn
                            local KC = Instance.new("UICorner"); KC.CornerRadius = UDim.new(0, 4); KC.Parent = KBtn

                            Runtime:Connect(KBtn.MouseButton1Click, function()
                                updateSelection(kName, "[ Tecla '" .. kName .. "' ]")
                            end)
                        end

                        posY = posY + keyHeight + 4
                    end

                    paintKeys(initialTarget)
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
                    SSLab.Size = UDim2.new(1, -82, 0, 20)
                    SSLab.Position = UDim2.new(0, 10, 0, 5)
                    SSLab.BackgroundTransparency = 1
                    SSLab.Font = Style.Font.Control
                    SSLab.TextColor3 = Themes.Text
                    SSLab.TextSize = Style.Size.Body
                    SSLab.TextXAlignment = Enum.TextXAlignment.Left
                    SSLab.ZIndex = 83
                    SSLab.Parent = SSFrame

                    local fmt = sformatter or function(v) return tostring(v) end
                    local SValLab = Instance.new("TextLabel")
                    SValLab.Text = fmt(sdefault)
                    SValLab.Size = UDim2.new(0, 60, 0, 20)
                    SValLab.Position = UDim2.new(1, -70, 0, 5)
                    SValLab.BackgroundTransparency = 1
                    SValLab.Font = Style.Font.Body
                    SValLab.TextColor3 = Themes.TextDim
                    SValLab.TextSize = Style.Size.Detail
                    Style.paint(SValLab,"TextColor3","Accent")
                    SValLab.TextXAlignment = Enum.TextXAlignment.Right
                    SValLab.ZIndex = 83
                    SValLab.Parent = SSFrame

                    local STrack = Instance.new("TextButton")
                    STrack.Text = ""
                    STrack.Size = UDim2.new(1, -20, 0, 24)
                    STrack.Position = UDim2.new(0, 10, 0, 25)
                    STrack.BackgroundColor3 = Themes.Track
                    STrack.ZIndex = 83
                    STrack.Parent = SSFrame
                    local STrC = Instance.new("UICorner"); STrC.CornerRadius = UDim.new(1, 0); STrC.Parent = STrack

                    local SFill = Instance.new("Frame")
                    SFill.Size = UDim2.new((sdefault - smin)/(smax - smin), 0, 1, 0)
                    Style.paint(SFill,"BackgroundColor3","Accent")
                    SFill.ZIndex = 84
                    Parts.slider(STrack,SFill)
                    local SFC = Instance.new("UICorner"); SFC.CornerRadius = UDim.new(1, 0); SFC.Parent = SFill

                    local sCurrentVal = sdefault
                    Parts.drag(STrack,function(percent)
                        local val = math.floor(smin + (smax - smin) * percent)
                        sCurrentVal = val
                        SValLab.Text = fmt(val)
                        SFill.Size = UDim2.new((val-smin)/(smax-smin), 0, 1, 0)
                        Runtime:Try("interface", scallback, val)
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
                    SDFrame.Size = UDim2.new(1, 0, 0, 32)
                    SDFrame.ClipsDescendants = true
                    SDFrame.ZIndex = 83

                    local SDLab = Instance.new("TextLabel")
                    SDLab.Text = stext
                    SDLab.Size = UDim2.new(0, 116, 0, 32)
                    SDLab.Position = UDim2.new(0, 8, 0, 0)
                    SDLab.BackgroundTransparency = 1
                    SDLab.Font = Style.Font.Control
                    SDLab.TextColor3 = Themes.Text
                    SDLab.TextSize = Style.Size.Detail
                    SDLab.TextWrapped = true
                    SDLab.TextXAlignment = Enum.TextXAlignment.Left
                    SDLab.ZIndex = 84
                    SDLab.Parent = SDFrame

                    local scurrentOption = sdefault or soptions[1] or "..."

                    local SDropBtn = Instance.new("TextButton")
                    SDropBtn.Size = UDim2.new(1, -132, 0, 24)
                    SDropBtn.Position = UDim2.fromOffset(126,4)
                    SDropBtn.BackgroundColor3 = Themes.Field
                    SDropBtn.Text = "   " .. tostring(scurrentOption)
                    SDropBtn.Font = Style.Font.Body
                    SDropBtn.TextSize = Style.Size.Detail
                    SDropBtn.TextColor3 = Themes.TextDim
                    SDropBtn.TextXAlignment = Enum.TextXAlignment.Left
                    SDropBtn.ZIndex = 84
                    fitDropdown(SDropBtn)
                    SDropBtn.Parent = SDFrame
                    local SDC = Instance.new("UICorner"); SDC.CornerRadius = UDim.new(0, 4); SDC.Parent = SDropBtn


                    local SListFrame = Instance.new("ScrollingFrame")
                    SListFrame.Size = UDim2.new(1, -20, 0, 100)
                    SListFrame.Position = UDim2.new(0, 10, 0, 32)
                    SListFrame.BackgroundColor3 = Themes.Field
                    SListFrame.BorderSizePixel = 0
                    SListFrame.ScrollBarThickness = 2
                    SListFrame.Visible = false
                    SListFrame.ZIndex = 86
                    SListFrame.Parent = SDFrame
                    local SLC = Instance.new("UICorner"); SLC.CornerRadius = UDim.new(0, 4); SLC.Parent = SListFrame
                    local SLPad = Instance.new("UIPadding"); SLPad.PaddingTop = UDim.new(0, 5); SLPad.PaddingLeft = UDim.new(0, 5); SLPad.Parent = SListFrame
                    local SLLayout = Instance.new("UIListLayout"); SLLayout.Padding = UDim.new(0, 2); SLLayout.SortOrder = Enum.SortOrder.LayoutOrder; SLLayout.Parent = SListFrame
                    watchList(SListFrame,SLLayout)
                    local decorate = Parts.dropdown(SDropBtn,SListFrame,function() return scurrentOption end)

                    local sIsOpen = false
                    local SubDropdownObj = {}

                    function SubDropdownObj:Refresh(snewOptions)
                        soptions = snewOptions
                        for _, child in pairs(SListFrame:GetChildren()) do
                            if child:IsA("TextButton") then child:Destroy() end
                        end
                        for _, opt in pairs(soptions) do
                            local OptBtn = Instance.new("TextButton")
                            OptBtn.Size = UDim2.new(1, -10, 0, 24)
                            OptBtn.BackgroundTransparency = 1
                            OptBtn.Text = tostring(opt)
                            OptBtn.TextColor3 = Themes.TextDim
                            OptBtn.Font = Style.Font.Body
                            OptBtn.TextSize = Style.Size.Detail
                            OptBtn.TextXAlignment = Enum.TextXAlignment.Left
                            OptBtn.ZIndex = 87
                            OptBtn.TextTruncate = Enum.TextTruncate.AtEnd
                            OptBtn.Parent = SListFrame
                            decorate(OptBtn)

                            Runtime:Connect(OptBtn.MouseButton1Click, function()
                                scurrentOption = opt
                                SDropBtn.Text = "   " .. tostring(opt)
                                Runtime:Try("interface", scallback, opt)
                                sIsOpen = false
                                SListFrame.Visible = false
                                SDFrame.Size = UDim2.new(1,0,0,32)
                            end)
                        end
                        SListFrame.CanvasSize = UDim2.new(0, 0, 0, SLLayout.AbsoluteContentSize.Y + 10)
                    end

                    Runtime:Connect(SDropBtn.MouseButton1Click, function()
                        sIsOpen = not sIsOpen
                        if sIsOpen then
                            SListFrame.Visible = true
                            SDFrame.Size = UDim2.new(1,0,0,136)
                        else
                            SListFrame.Visible = false
                            SDFrame.Size = UDim2.new(1,0,0,32)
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

                function SubGroupObj:InteractiveList(text, getOptionsFunc, onAdd, onRemove)
                    return multiSelect(CreateSubElementFrame(),text,getOptionsFunc,onAdd,onRemove).Frame
                end

                return SubWindowFrame, SubGroupObj
            end

