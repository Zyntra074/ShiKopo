            local function FormatKeyName(key)
                local name = type(key) == "string" and key or key.Name
                local short = {
                    Unbound="—", MouseButton1="M1", MouseButton2="M2", MouseButton3="M3",
                    LeftControl="L Ctrl", RightControl="R Ctrl", LeftShift="L Shift",
                    RightShift="R Shift", LeftAlt="L Alt", RightAlt="R Alt",
                }
                return short[name] or name
            end

            function GroupObj:Toggle(text, default, callback, subConfigCallback, extraBtnText, extraBtnCallback, extraBtn2Text, extraBtn2Callback)
                local TFrame = CreateElementFrame(text)
                local hasSub = type(subConfigCallback) == "function"
                local hasExtra = extraBtnText and type(extraBtnCallback) == "function"
                local hasExtra2 = extraBtn2Text and type(extraBtn2Callback) == "function"
                
                local rightOffset = 50
                if hasSub then rightOffset = 78 end

                local TLab = Instance.new("TextLabel")
                Style.caption(TLab,text)
                TLab.Position = UDim2.new(0, 10, 0, 0)
                TLab.BackgroundTransparency = 1
                TLab.Font = Style.Font.Control
                TLab.TextColor3 = Themes.Text
                TLab.TextSize = Style.Size.Caption
                TLab.TextWrapped = true
                TLab.TextXAlignment = Enum.TextXAlignment.Left
                TLab.Parent = TFrame
                
                local actions = hasExtra or hasExtra2

                if hasExtra then
                    local ExtraBtn = Instance.new("TextButton")
                    ExtraBtn.Size = UDim2.new(0, 72, 0, 24)
                    ExtraBtn.Position = UDim2.new(1, -78, 0, 28)
                    Style.paint(ExtraBtn,"BackgroundColor3","Field")
                    Style.caption(ExtraBtn,extraBtnText)
                    ExtraBtn.Font = Style.Font.Control
                    ExtraBtn.TextColor3 = Themes.White
                    ExtraBtn.TextSize = Style.Size.Caption
                    ExtraBtn.ZIndex = 86
                    ExtraBtn.Parent = TFrame
                    Parts.feedback(ExtraBtn,"action")
                    local EBC = Instance.new("UICorner"); EBC.CornerRadius = UDim.new(0,Style.Radius.Control); EBC.Parent = ExtraBtn

                    Runtime:Connect(ExtraBtn.MouseButton1Click, function()
                        Runtime:Try("interface", extraBtnCallback)
                    end)
                end

                if hasExtra2 then
                    local ExtraBtn2 = Instance.new("TextButton")
                    ExtraBtn2.Size = UDim2.new(0, 84, 0, 24)
                    ExtraBtn2.Position = UDim2.new(1, -168, 0, 28)
                    ExtraBtn2.BackgroundColor3 = Themes.Field
                    Style.caption(ExtraBtn2,extraBtn2Text)
                    ExtraBtn2.Font = Style.Font.Control
                    Style.paint(ExtraBtn2,"TextColor3","Text")
                    ExtraBtn2.TextSize = Style.Size.Caption
                    ExtraBtn2.ZIndex = 86
                    ExtraBtn2.Parent = TFrame
                    Parts.feedback(ExtraBtn2)
                    local EBC2 = Instance.new("UICorner"); EBC2.CornerRadius = UDim.new(0,Style.Radius.Control); EBC2.Parent = ExtraBtn2

                    Runtime:Connect(ExtraBtn2.MouseButton1Click, function()
                        Runtime:Try("interface", extraBtn2Callback, ExtraBtn2)
                    end)
                end

                TFrame.Size = UDim2.new(1,0,0,actions and 56 or 28)
                TLab.Size = UDim2.new(1,-(rightOffset + 16),0,28)

                local TBtn = Instance.new("TextButton")
                TBtn.Size = UDim2.new(0, 34, 0, 24)
                TBtn.Position = UDim2.new(1, -38, 0, 2)
                TBtn.Text = ""
                TBtn.ZIndex = 86
                TBtn.Parent = TFrame
                
                local drawSwitch = Parts.switch(TBtn,default)

                local enabled = default
                local GearBtn
                local subWindowFrame = nil

                if hasSub then
                    GearBtn = Instance.new("ImageButton")
                    GearBtn.Size = UDim2.new(0, 24, 0, 24)
                    GearBtn.Position = UDim2.new(1, -66, 0, 2)
                    GearBtn.BackgroundTransparency = 1
                    GearBtn.ZIndex = 86
                    GearBtn.Parent = TFrame
                    Parts.more(GearBtn)

                    -- Criar o Hub Secundário (Sub-Hub)
                    local subFrame, subGroupObj = CreateSubWindow("Configurações - " .. text)
                    subWindowFrame = subFrame

                    -- Executar callback para popular o Sub-Hub
                    assert(Runtime:Try("construção da interface",subConfigCallback,subGroupObj))

                    -- Evento de clique na Engrenagem (Sempre acessível!)
                    Runtime:Connect(GearBtn.MouseButton1Click, function()
                        showDialog(subWindowFrame)
                    end)
                end
                
                local ToggleObj = {
                    Frame = TFrame,
                    Get = function() return enabled end,
                    Set = function(val)
                        local previousState=enabled
                        enabled = val
                        local ok,err=Runtime:Try("interface", callback, enabled)
                        if not ok then
                            enabled=previousState
                            return false,err
                        end
                        if favoriteViews[text] then favoriteViews[text](enabled) end
                        drawSwitch(enabled)
                        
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
                
                local rightOffset = hasSub and 118 or 94
                -- Keep right-click on the label separate from the binding field.
                TFrame.FavoriteTarget.Size = UDim2.new(1,-rightOffset,1,0)
                local TLab = Instance.new("TextLabel")
                Style.caption(TLab,text)
                TLab.Position = UDim2.new(0, 10, 0, 0)
                TLab.Size = UDim2.new(1, -(rightOffset + 16), 1, 0)
                TFrame.Size = UDim2.new(1,0,0,30)
                TLab.BackgroundTransparency = 1
                TLab.Font = Style.Font.Control
                TLab.TextColor3 = Themes.Text
                TLab.TextSize = Style.Size.Caption
                TLab.TextWrapped = true
                TLab.TextXAlignment = Enum.TextXAlignment.Left
                TLab.Parent = TFrame
                
                local KeyBtn = Instance.new("TextButton")
                KeyBtn.Size = UDim2.new(0, 48, 0, 24)
                KeyBtn.TextTruncate = Enum.TextTruncate.AtEnd
                KeyBtn.Position = UDim2.new(1, -rightOffset, 0.5, -12)
                Style.paint(KeyBtn,"BackgroundColor3","Field")
                local currentKey = defaultKey or Enum.KeyCode.E
                KeyBtn.Text = FormatKeyName(currentKey)
                KeyBtn.Font = Style.Font.Control
                Style.paint(KeyBtn,"TextColor3","Text")
                KeyBtn.TextSize = Style.Size.Caption
                KeyBtn.ZIndex = 86
                KeyBtn.Parent = TFrame
                Parts.feedback(KeyBtn,"key")
                local KBC = Instance.new("UICorner"); KBC.CornerRadius = UDim.new(0,Style.Radius.Control); KBC.Parent = KeyBtn

                Parts.bind(KeyBtn,function(key)
                    currentKey = key
                    KeyBtn.Text = FormatKeyName(key)
                    Runtime:Try("interface",keybindCallback,key)
                end)

                local TBtn = Instance.new("TextButton")
                TBtn.Size = UDim2.new(0, 34, 0, 24)
                TBtn.Position = UDim2.new(1, -38, 0.5, -12)
                TBtn.Text = ""
                TBtn.ZIndex = 86
                TBtn.Parent = TFrame
                
                local drawSwitch = Parts.switch(TBtn,defaultState)

                local enabled = defaultState
                local GearBtn = nil
                local subWindowFrame = nil

                if hasSub then
                    GearBtn = Instance.new("ImageButton")
                    GearBtn.Size = UDim2.new(0, 24, 0, 24)
                    GearBtn.Position = UDim2.new(1, -66, 0.5, -12)
                    GearBtn.BackgroundTransparency = 1
                    GearBtn.ZIndex = 86
                    GearBtn.Parent = TFrame
                    Parts.more(GearBtn)

                    local subFrame, subGroupObj = CreateSubWindow("Configurações - " .. text)
                    subWindowFrame = subFrame

                    Runtime:Connect(GearBtn.MouseButton1Click, function()
                        showDialog(subWindowFrame)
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
                        local ok,err=Runtime:Try("interface", toggleCallback, enabled)
                        if not ok then
                            enabled=previousState
                            return false,err
                        end
                        if favoriteViews[text] then favoriteViews[text](enabled) end
                        drawSwitch(enabled)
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
            
            function GroupObj:Slider(...)
                return Parts.slider(CreateElementFrame(),...)
            end

            function GroupObj:Input(text, defaultVal, minVal, maxVal, callback, unitText)
                local IFrame = CreateElementFrame()
                IFrame.Size = UDim2.new(1, 0, 0, 36)

                local ILab = Instance.new("TextLabel")
                ILab.Text = text
                ILab.Position = UDim2.new(0, 10, 0, 0)
                ILab.Size = UDim2.new(1, -110, 1, 0)
                ILab.BackgroundTransparency = 1
                ILab.Font = Style.Font.Control
                ILab.TextColor3 = Themes.Text
                ILab.TextSize = Style.Size.Caption
                ILab.TextWrapped = true
                ILab.TextXAlignment = Enum.TextXAlignment.Left
                ILab.Parent = IFrame

                local TBox = Instance.new("TextBox")
                TBox.Size = UDim2.new(0, 90, 0, 24)
                TBox.Position = UDim2.new(1, -100, 0.5, -12)
                TBox.BackgroundColor3 = Themes.Field
                TBox.Text = tostring(defaultVal or 50) .. (unitText and (" " .. unitText) or "")
                TBox.Font = Style.Font.Control
                Style.paint(TBox,"TextColor3","Accent")
                TBox.TextSize = Style.Size.Detail
                TBox.ClearTextOnFocus = false
                TBox.ZIndex = 86
                TBox.Parent = IFrame
                local TBC = Instance.new("UICorner"); TBC.CornerRadius = UDim.new(0,Style.Radius.Control); TBC.Parent = TBox
                Parts.input(TBox)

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
            
            function GroupObj:ProfilePicker()
                local row = CreateElementFrame()
                row.Name,row.Size = "SavePanel",UDim2.new(1,0,0,30)
                local function element(kind,parent,name,title,x,y,w,h)
                    local item=Instance.new(kind)
                    item.Name,item.Text=name,title
                    item.Position,item.Size=UDim2.fromOffset(x,y),UDim2.new(w, -6,0,h)
                    item.BorderSizePixel,item.Font,item.TextSize=0,Style.Font.Control,Style.Size.Body
                    Style.paint(item,"BackgroundColor3","Field")
                    Style.paint(item,"TextColor3","Text")
                    if kind~="TextBox" then item.TextTruncate=Enum.TextTruncate.AtEnd end
                    Instance.new("UICorner",item).CornerRadius=UDim.new(0,Style.Radius.Control)
                    item.Parent=parent
                    return item
                end
                local open=element("TextButton",row,"Open","Saves",3,2,1,26)
                local editor=panel(row,"Editor",Themes.Sidebar,6)
                editor.Position,editor.Size,editor.Visible=UDim2.fromOffset(0,32),UDim2.new(1,0,0,208),false
                local name=element("TextBox",editor,"ProfileName","",3,4,1,26)
                name.PlaceholderText,name.ClearTextOnFocus="Nome do save",false
                local save=element("TextButton",editor,"Save","Salvar",3,34,0.5,26)
                local load=element("TextButton",editor,"Load","Carregar",3,34,0.5,26)
                load.Position=UDim2.new(0.5,3,0,34)
                local status=element("TextLabel",editor,"Status","",3,62,1,21)
                status.BackgroundTransparency=1
                local list=Instance.new("ScrollingFrame")
                list.Name,list.BackgroundTransparency,list.BorderSizePixel="Profiles",1,0
                list.Position,list.Size=UDim2.fromOffset(0,85),UDim2.new(1,0,0,90)
                list.ScrollBarThickness,list.Parent=4,editor
                Style.paint(list,"ScrollBarImageColor3","Accent")
                local remove=element("TextButton",editor,"Delete","Excluir",3,178,1,26)
                Style.paint(remove,"TextColor3","Danger")
                Style.paint(remove,"BackgroundColor3","DangerSurface")
                local confirm,deleting,timeout
                local function reset()
                    if deleting then status.Text="" end
                    Runtime:Cancel(timeout)
                    confirm,deleting,timeout=nil,nil,nil
                    remove.Text="Excluir"
                    save.Text="Salvar"
                end
                local names,buttons={},{}
                list.CanvasPosition=Vector2.new(0,0)
                local function render()
                    local top=math.max(0,math.floor(list.CanvasPosition.Y/29))
                    for slot=1,5 do
                        local value=names[top+slot]
                        local button=buttons[slot]
                        if value and not button then
                            button=element("TextButton",list,"Profile",value,2,0,1,26)
                            buttons[slot]=button
                            Runtime:Connect(button.MouseButton1Click,function()
                                if not button.Visible then return end
                                name.Text=button.Text
                                reset()
                                status.Text="Selecionado"
                            end)
                        end
                        if button then
                            button.Visible=value~=nil
                            if value then
                                button.Position=UDim2.fromOffset(2,(top+slot-1)*29)
                                button.Text=value
                            else
                                button.Text=""
                            end
                        end
                    end
                end
                Runtime:Connect(list:GetPropertyChangedSignal("CanvasPosition"),render)
                local function updateList(offset)
                    local height=#names*29
                    list.CanvasSize=UDim2.fromOffset(0,height)
                    list.CanvasPosition=Vector2.new(0,math.clamp(offset,0,math.max(0,height-list.Size.Y.Offset)))
                    render()
                end
                local function refresh()
                    local reason
                    names,reason=ConfigManager:Profiles()
                    updateList(0)
                    status.Text=reason or (#names==0 and "Nenhum save" or "Escolha um save")
                end
                Runtime:Connect(name:GetPropertyChangedSignal("Text"),reset)
                Runtime:Connect(open.MouseButton1Click,function()
                    reset()
                    editor.Visible=not editor.Visible
                    row.Size=UDim2.new(1,0,0,editor.Visible and 242 or 30)
                    if editor.Visible then refresh() end
                end)
                local function run(writing)
                    local ok,message,duplicate=ConfigManager:Profile(name.Text,writing,confirm==name.Text)
                    reset()
                    if duplicate then confirm=name.Text; save.Text="Substituir" end
                    if ok and writing then refresh() end
                    status.Text=tostring(message)
                    Style.paint(status,"TextColor3",ok and "Accent" or "TextDim")
                end
                Runtime:Connect(remove.MouseButton1Click,function()
                    local ok,message,pending,absent=ConfigManager:DeleteProfile(name.Text,deleting)
                    reset()
                    if pending then
                        deleting=pending
                        remove.Text="Confirmar exclusão"
                        timeout=Runtime:Delay(6,reset)
                    elseif absent then
                        local index=table.find(names,absent)
                        if index then table.remove(names,index) else refresh() end
                        name.Text=""
                        updateList(list.CanvasPosition.Y)
                    end
                    status.Text=message
                    Style.paint(status,"TextColor3",ok and "Accent" or "Danger")
                end)
                Runtime:Connect(save.MouseButton1Click,function() run(true) end)
                Runtime:Connect(load.MouseButton1Click,function() run(false) end)
            end

            function GroupObj:Credits()
                local row = CreateElementFrame()
                row.Name,row.Size = "DiscordCredits",UDim2.new(1,0,0,62)
                local avatar = Instance.new("ImageLabel")
                avatar.Name,avatar.Size,avatar.Position = "Avatar",UDim2.fromOffset(42,42),UDim2.fromOffset(5,10)
                avatar.BorderSizePixel,avatar.Image = 0,""
                Style.paint(avatar,"BackgroundColor3","Field")
                Instance.new("UICorner",avatar).CornerRadius = UDim.new(1,0)
                avatar.Parent = row
                local function line(name,value,y,size,color)
                    local item = label(row,name,value,size,Themes[color])
                    item.Position,item.Size = UDim2.fromOffset(56,y),UDim2.new(1,-60,0,18)
                    Style.paint(item,"TextColor3",color)
                    return item
                end
                line("Title","Créditos · Discord",3,11,"Accent")
                local display = line("Display","Libra",21,14,"Text")
                local handle = line("Handle","@libra_32",40,12,"TextDim")
                local initial = label(avatar,"Initial","L",18,Themes.Accent)
                initial.Size,initial.TextXAlignment = UDim2.fromScale(1,1),Enum.TextXAlignment.Center
                Runtime:Connect(avatar:GetPropertyChangedSignal("IsLoaded"),function()
                    initial.Visible = not avatar.IsLoaded or avatar.Image==""
                end)
                return avatar,display,handle,initial
            end

            function GroupObj:Button(text, callback)
                local BFrame = CreateElementFrame()
                local Btn = Instance.new("TextButton")
                Style.caption(Btn,text)
                Btn.Size = UDim2.new(1, -4, 1, -4)
                Btn.Position = UDim2.fromOffset(2,2)
                Btn.BackgroundColor3 = Themes.Field
                local corner = Instance.new("UICorner")
                corner.CornerRadius = UDim.new(0,Style.Radius.Control)
                corner.Parent = Btn
                Btn.Font = Style.Font.Control
                Btn.TextColor3 = Themes.Text
                Btn.TextSize = Style.Size.Body
                Btn.Parent = BFrame
                Parts.feedback(Btn,"action")
                Runtime:Connect(Btn.MouseButton1Click, callback)
                return BFrame
            end

            function GroupObj:ActionButton(text, btnText, callback, canFavorite, subConfigCallback)
                local AFrame = CreateElementFrame()
                local hasSub = type(subConfigCallback) == "function"
                
                local rightOffset = 85
                if hasSub then rightOffset = 110 end

                local TLab = Instance.new("TextLabel")
                Style.caption(TLab,text)
                TLab.Position = UDim2.new(0, 10, 0, 0)
                TLab.Size = UDim2.new(1, -(rightOffset + 10), 1, 0)
                TLab.BackgroundTransparency = 1
                TLab.Font = Style.Font.Control
                TLab.TextColor3 = Themes.Text
                TLab.TextSize = Style.Size.Caption
                TLab.TextWrapped = true
                TLab.TextXAlignment = Enum.TextXAlignment.Left
                TLab.Parent = AFrame
                
                local ActionBtn = Instance.new("TextButton")
                ActionBtn.Size = UDim2.fromOffset(75,24)
                ActionBtn.Position = UDim2.new(1, -(hasSub and 110 or 85), 0.5, -12)
                Style.paint(ActionBtn,"BackgroundColor3","Field")
                Style.caption(ActionBtn,btnText or "Abrir")
                ActionBtn.Font = Style.Font.Control
                ActionBtn.TextColor3 = Themes.White
                ActionBtn.TextSize = Style.Size.Detail
                ActionBtn.ZIndex = 86
                ActionBtn.Parent = AFrame
                Parts.feedback(ActionBtn,"action")
                local ABC = Instance.new("UICorner"); ABC.CornerRadius = UDim.new(0,Style.Radius.Control); ABC.Parent = ActionBtn

                Runtime:Connect(ActionBtn.MouseButton1Click, function()
                    Runtime:Try("interface", callback)
                end)

                if hasSub then
                    local GearBtn = Instance.new("ImageButton")
                    GearBtn.Size = UDim2.new(0, 24, 0, 24)
                    GearBtn.Position = UDim2.new(1, -32, 0.5, -12)
                    GearBtn.BackgroundTransparency = 1
                    GearBtn.ZIndex = 86
                    GearBtn.Parent = AFrame
                    Parts.more(GearBtn)

                    local subFrame, subGroupObj = CreateSubWindow("Configurações - " .. text)
                    Runtime:Connect(GearBtn.MouseButton1Click, function()
                        showDialog(subFrame)
                    end)

                    assert(Runtime:Try("construção da interface",subConfigCallback,subGroupObj))
                end
                
                return AFrame
            end

            function GroupObj:Bind(text, defaultKey, callback)
                local BFrame = CreateElementFrame()
                
                local TLab = Instance.new("TextLabel")
                Style.caption(TLab,text)
                TLab.Size = UDim2.new(1, -100, 1, 0)
                TLab.Position = UDim2.new(0, 10, 0, 0)
                TLab.BackgroundTransparency = 1
                TLab.Font = Style.Font.Control
                TLab.TextColor3 = Themes.Text
                TLab.TextSize = Style.Size.Caption
                TLab.TextWrapped = true
                TLab.TextXAlignment = Enum.TextXAlignment.Left
                TLab.Parent = BFrame

                local BindBtn = Instance.new("TextButton")
                local currentKey = defaultKey or Enum.KeyCode.E
                BindBtn.Text = FormatKeyName(currentKey)
                BindBtn.Size = UDim2.new(0, 80, 0, 26)
                BindBtn.Position = UDim2.new(1, -90, 0.5, -13)
                Style.paint(BindBtn,"BackgroundColor3","Field")
                BindBtn.TextTruncate = Enum.TextTruncate.AtEnd
                BindBtn.Font = Style.Font.Control
                Style.paint(BindBtn,"TextColor3","Text")
                BindBtn.TextSize = Style.Size.Detail
                BindBtn.Parent = BFrame
                Parts.feedback(BindBtn,"key")
                local BBC = Instance.new("UICorner"); BBC.CornerRadius = UDim.new(0, 4); BBC.Parent = BindBtn
                
                ConfigManager.ShowCursorKey = function(key)
                    currentKey = key
                    BindBtn.Text = FormatKeyName(key)
                end
                Parts.bind(BindBtn,function(key)
                    currentKey = key
                    BindBtn.Text = FormatKeyName(key)
                    Runtime:Try("interface",callback,key)
                end)
                return BFrame
            end
            
            function GroupObj:Dropdown(text, options, default, callback)
                local DFrame = CreateElementFrame()
                DFrame.Size = UDim2.new(1, 0, 0, 46) -- Default height closed
                DFrame.ClipsDescendants = true
                DFrame.ZIndex = 5 -- Higher ZIndex for dropdown

                local DLab = Instance.new("TextLabel")
                Style.caption(DLab,text)
                DLab.Size = UDim2.new(1, -16, 0, 18)
                DLab.Position = UDim2.new(0, 8, 0, 0)
                DLab.BackgroundTransparency = 1
                DLab.Font = Style.Font.Control
                DLab.TextColor3 = Themes.Text
                DLab.TextSize = Style.Size.Detail
                DLab.TextWrapped = true
                DLab.TextXAlignment = Enum.TextXAlignment.Left
                DLab.Parent = DFrame
                
                local currentOption = default or options[1] or "..."
                
                local DropBtn = Instance.new("TextButton")
                DropBtn.Size = UDim2.new(1, -12, 0, 24)
                DropBtn.Position = UDim2.fromOffset(6,18)
                DropBtn.BackgroundColor3 = Themes.Field
                DropBtn.Text = "   " .. tostring(currentOption)
                DropBtn.Font = Style.Font.Body
                DropBtn.TextSize = Style.Size.Detail
                DropBtn.TextColor3 = Themes.TextDim
                DropBtn.TextXAlignment = Enum.TextXAlignment.Left
                fitDropdown(DropBtn)
                DropBtn.Parent = DFrame
                local DC = Instance.new("UICorner"); DC.CornerRadius = UDim.new(0, 4); DC.Parent = DropBtn
                

                -- Container for list
                local ListFrame = Instance.new("ScrollingFrame")
                ListFrame.Size = UDim2.new(1, -20, 0, 100)
                ListFrame.Position = UDim2.new(0, 10, 0, 46) -- Under the button
                ListFrame.BackgroundColor3 = Themes.Field
                ListFrame.BorderSizePixel = 0
                ListFrame.ScrollBarThickness = 2
                ListFrame.Visible = false
                ListFrame.ZIndex = 10
                ListFrame.Parent = DFrame
                local LC = Instance.new("UICorner"); LC.CornerRadius = UDim.new(0, 4); LC.Parent = ListFrame
                local LPad = Instance.new("UIPadding"); LPad.PaddingTop = UDim.new(0,5); LPad.PaddingLeft = UDim.new(0,5); LPad.Parent = ListFrame
                local LLayout = Instance.new("UIListLayout"); LLayout.Padding = UDim.new(0, 2); LLayout.SortOrder = Enum.SortOrder.LayoutOrder; LLayout.Parent = ListFrame
                watchList(ListFrame,LLayout)
                local decorate = Parts.dropdown(DropBtn,ListFrame,function() return currentOption end)

                local isOpen = false
                
                local function showValue(value)
                    currentOption=value
                    DropBtn.Text="   "..value
                end
                local DropdownObj = {
                    Show=showValue,
                    Frame=DFrame,
                    Get=function() return currentOption end,
                    Validate=function(value) return type(value)=="string" and table.find(options,value)~=nil end,
                    Set=function(value)
                        assert(type(value)=="string" and table.find(options,value),"Opção indisponível: "..tostring(value))
                        local ok,err=Runtime:Try("seleção",callback,value)
                        if not ok then return false,err end
                        showValue(value)
                    end
                }

                -- Function to refresh the list elements
                function DropdownObj:Refresh(newOptions)
                    options = newOptions
                    if not table.find(options,currentOption) and #options > 0 then
                        local fallback = table.find(options,default) and default or options[1]
                        DropdownObj.Set(fallback)
                    end
                    -- Clear existing
                    for _, child in pairs(ListFrame:GetChildren()) do
                        if child:IsA("TextButton") then child:Destroy() end
                    end
                    
                    -- Rebuild
                    for i, opt in pairs(options) do
                        local OptBtn = Instance.new("TextButton")
                        OptBtn.Size = UDim2.new(1, -10, 0, 24)
                        OptBtn.BackgroundTransparency = 1
                        OptBtn.Text = tostring(opt)
                        OptBtn.TextColor3 = Themes.TextDim
                        OptBtn.Font = Style.Font.Body
                        OptBtn.TextSize = Style.Size.Detail
                        OptBtn.TextXAlignment = Enum.TextXAlignment.Left
                        OptBtn.ZIndex = 11
                        OptBtn.TextTruncate = Enum.TextTruncate.AtEnd
                        OptBtn.Parent = ListFrame
                        decorate(OptBtn)
                        
                        Runtime:Connect(OptBtn.MouseButton1Click, function()
                            if DropdownObj.Set(opt)==false then return end
                            -- Close
                            isOpen = false
                            ListFrame.Visible = false
                            DFrame.Size = UDim2.new(1,0,0,46)
                            
                        end)
                    end
                    ListFrame.CanvasSize = UDim2.new(0, 0, 0, LLayout.AbsoluteContentSize.Y + 10)
                end

                Runtime:Connect(DropBtn.MouseButton1Click, function()
                    isOpen = not isOpen
                    if isOpen then
                        ListFrame.Visible = true
                        DFrame.Size = UDim2.new(1,0,0,150)
                    else
                        ListFrame.Visible = false
                        DFrame.Size = UDim2.new(1,0,0,46)
                    end
                end)
                
                -- Init
                DropdownObj:Refresh(options)
                
                -- Keep selection valid if not in new options?
                -- For 'Todos' logic, we assume it's always there.
                
                return DropdownObj
            end

            function GroupObj:InteractiveList(text, getOptionsFunc, onAdd, onRemove)
                local control = multiSelect(CreateElementFrame(),text,getOptionsFunc,onAdd,onRemove)
                ConfigManager:Register("lista:"..GroupObj.ConfigPrefix..":"..text,control)
                return control
            end

            return GroupObj
        end

        return TabObj
    end
    
