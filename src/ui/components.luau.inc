    -- Shared visuals. The controls keep ownership of values, callbacks and persistence.
    local Parts = {}
    local function edge(node,role,alpha)
        local stroke = Instance.new("UIStroke")
        stroke.Name = "Outline"
        stroke.ApplyStrokeMode = Enum.ApplyStrokeMode.Border
        Style.paint(stroke,"Color",role)
        stroke.Transparency = alpha
        stroke.Parent = node
        return stroke
    end

    function Parts.feedback(button,kind,list)
        button.AutoButtonColor = false
        local box = button:FindFirstChild("CheckBox")
        local target = box or button
        local hover,down = false,false
        local function update()
            local locked = (kind=="key" and button.Text=="...") or (list and list.Visible)
            local rest = box and 0.15 or kind=="more" and 1 or 0.28
            local alpha = down and 0.65 or (hover or locked) and 0 or rest
            if kind=="action" then
                Style.paint(button,"BackgroundColor3",hover and "Hover" or "Field")
            end
            TweenService:Create(target,Style.Motion,{BackgroundTransparency=alpha}):Play()
        end
        Runtime:Connect(button.MouseEnter,function() hover=true update() end)
        Runtime:Connect(button.MouseLeave,function() hover=false down=false update() end)
        Runtime:Connect(button.MouseButton1Down,function() down=true update() end)
        Runtime:Connect(button.MouseButton1Up,function() down=false update() end)
        if kind=="key" then
            local function listen()
                Style.paint(button,"BackgroundColor3",button.Text=="..." and "Selected" or "Field")
                update()
            end
            Runtime:Connect(button:GetPropertyChangedSignal("Text"),listen)
            listen()
        else
            update()
        end
        return update
    end

    Parts.feedback(clear,"action")
    Parts.feedback(minimize)

    -- Only one pending key capture. Detach before invoking a callback that may yield.
    local capture
    local actions = game:GetService("ContextActionService")
    local clearAction = "ShiKopoClearBinding"
    function Parts.cancelCapture()
        if not capture then return end
        local pending = capture
        capture = nil
        Parts.hideMouse()
        Runtime:Disconnect(pending.connection)
        actions:UnbindAction(clearAction)
        getgenv().IsBindingKey = false
        pending.button.Text = pending.original
        Style.paint(pending.button,"TextColor3","Text")
    end
    local keyHint = label(ScreenGui,"KeyHint","Esquerdo edita   ·   Direito remove",Style.Size.Detail,Themes.Text)
    keyHint.Visible = false
    keyHint.Size = UDim2.fromOffset(228,26)
    keyHint.TextXAlignment = Enum.TextXAlignment.Center
    keyHint.Font = Style.Font.Body
    keyHint.BackgroundColor3 = Themes.Field
    keyHint.BackgroundTransparency = 0
    keyHint.BorderSizePixel = 0
    keyHint.ZIndex = 98
    local hintCorner = Instance.new("UICorner")
    hintCorner.CornerRadius = UDim.new(0,Style.Radius.Panel)
    hintCorner.Parent = keyHint
    local hintOwner
    local function hideHint()
        hintOwner = nil
        keyHint.Visible = false
    end
    function Parts.bind(button,accept)
        button.Name = "KeyBinding"
        Runtime:Connect(button.MouseEnter,function()
            if capture then return end
            hintOwner = button
            local p = button.AbsolutePosition-ScreenGui.AbsolutePosition
            local w,h = viewport()
            local x = p.X+(button.AbsoluteSize.X-keyHint.Size.X.Offset)/2
            local y = p.Y-32
            if y<desk.top then y=p.Y+button.AbsoluteSize.Y+6 end
            keyHint.Position = UDim2.fromOffset(math.clamp(x,0,w-keyHint.Size.X.Offset),math.clamp(y,0,h-keyHint.Size.Y.Offset))
            keyHint.Visible = true
        end)
        Runtime:Connect(button.MouseLeave,function()
            if hintOwner==button then hideHint() end
        end)
        local function clearBinding()
            hideHint()
            Parts.cancelCapture()
            accept(Runtime.Unbound)
        end
        Runtime:Connect(button.MouseButton2Click,clearBinding)
        Runtime:Connect(button.MouseButton1Click,function()
            hideHint()
            if getgenv().IsBindingKey then return end
            getgenv().IsBindingKey = true
            local pending = {button=button,original=button.Text}
            capture = pending
            button.Text = "..."
            Style.paint(button,"TextColor3","Accent")
            Parts.showMouse(function(key)
                if capture~=pending then return end
                Parts.cancelCapture()
                accept(key)
            end)
            local function remove()
                if capture==pending then clearBinding() end
            end
            -- Core UI can process Escape first. Also handle processed input below.
            actions:BindActionAtPriority(clearAction,function(_,state)
                if state==Enum.UserInputState.Begin then remove() end
                return Enum.ContextActionResult.Sink
            end,false,Enum.ContextActionPriority.High.Value+1,Enum.KeyCode.Escape,Enum.KeyCode.Backspace)
            pending.connection = Runtime:Connect(UIS.InputBegan,function(input,processed)
                if capture~=pending then return end
                local kind = input.UserInputType
                local mouse = kind==Enum.UserInputType.MouseButton1 or kind==Enum.UserInputType.MouseButton2 or kind==Enum.UserInputType.MouseButton3
                if not mouse and kind~=Enum.UserInputType.Keyboard then return end
                if input.KeyCode==Enum.KeyCode.Escape or input.KeyCode==Enum.KeyCode.Backspace then
                    remove()
                    return
                end
                -- Let the illustrated button finish its click before ending capture.
                if mouse and Parts.overMouse(input.Position) then return end
                Parts.cancelCapture()
                if processed then return end
                local key = mouse and kind or input.KeyCode
                if key~=Enum.KeyCode.Unknown then accept(key) end
            end)
        end)
    end
    Runtime:AddCleanup(Parts.cancelCapture)
    Runtime:Connect(filter.Focused,Parts.cancelCapture)

    function Parts.switch(button,value)
        button.Name = "Switch"
        button.BackgroundTransparency = 1
        local box = panel(button,"CheckBox",Themes.Field,3)
        box.Size = UDim2.fromOffset(14,14)
        box.Position = UDim2.new(0.5,-7,0.5,-7)
        local check = panel(box,"Check",Themes.Background,1)
        check.Size = UDim2.fromOffset(6,6)
        check.Position = UDim2.fromOffset(4,4)
        Parts.feedback(button)
        local function render(on)
            Style.paint(box,"BackgroundColor3",on and "Accent" or "Track")
            if on and not check.Visible then
                check.Position = UDim2.fromOffset(6,6)
                check.Size = UDim2.fromOffset(2,2)
                TweenService:Create(check,Style.Motion,{
                    Position=UDim2.fromOffset(4,4),Size=UDim2.fromOffset(6,6)
                }):Play()
            end
            check.Visible = on
        end
        render(value)
        return render
    end

    function Parts.more(button)
        button.Image = ""
        button.BackgroundColor3 = Themes.Field
        for x=6,16,5 do
            local dot = panel(button,"Dot",Themes.TextDim,1)
            dot.Size = UDim2.fromOffset(2,2)
            dot.Position = UDim2.fromOffset(x,11)
        end
        Parts.feedback(button,"more")
    end

    -- A single mouse can move only one slider. Stop if its page or window closes.
    local activeSlider
    local function moveSlider(x,y)
        local drag = activeSlider
        if not drag then return end
        local node = drag.rail
        while node and node~=ScreenGui do
            if not node.Visible then activeSlider=nil return end
            node = node.Parent
        end
        if not node then activeSlider=nil return end
        local width = drag.rail.AbsoluteSize.X
        if width>0 then
            local height = drag.rail.AbsoluteSize.Y
            local vertical = height>0 and math.clamp((y-drag.rail.AbsolutePosition.Y)/height,0,1) or 0
            drag.update(math.clamp((x-drag.rail.AbsolutePosition.X)/width,0,1),vertical)
        end
    end
    Runtime:Connect(UIS.InputChanged,function(input)
        if activeSlider and input.UserInputType==Enum.UserInputType.MouseMovement then moveSlider(input.Position.X,input.Position.Y) end
    end)
    Runtime:Connect(UIS.InputEnded,function(input)
        if input.UserInputType==Enum.UserInputType.MouseButton1 then activeSlider=nil end
    end)
    function Parts.stopInteraction()
        hideHint()
        activeSlider = nil
        Parts.cancelCapture()
    end
    Runtime:Connect(UIS.WindowFocusReleased,Parts.stopInteraction)
    Runtime:Connect(Main:GetPropertyChangedSignal("Visible"),Parts.stopInteraction)
    function Parts.drag(button,update,rail)
        Runtime:Connect(button.InputBegan,function(input)
            if input.UserInputType~=Enum.UserInputType.MouseButton1 then return end
            activeSlider = {rail=rail or button.Rail,update=update}
            moveSlider(input.Position.X,input.Position.Y)
        end)
    end

    function Parts.slider(row,text,low,high,default,callback,formatValue,fromDisplay)
        local layer = row.ZIndex+1
        row.Size = UDim2.new(1,0,0,50)
        local label = Instance.new("TextLabel")
        label.Text,label.Size,label.Position = text,UDim2.new(1,-82,0,20),UDim2.fromOffset(10,5)
        label.BackgroundTransparency,label.ZIndex = 1,layer
        label.Font,label.TextSize,label.TextXAlignment = Style.Font.Control,Style.Size.Body,Enum.TextXAlignment.Left
        Style.paint(label,"TextColor3","Text")
        label.Parent = row

        local box = Instance.new("TextBox")
        box.Name,box.ClearTextOnFocus,box.MultiLine = "Value",false,false
        box.Size,box.Position = UDim2.fromOffset(60,24),UDim2.new(1,-70,0,3)
        box.BackgroundTransparency,box.BorderSizePixel,box.ZIndex = 1,0,layer
        box.Font,box.TextSize,box.TextXAlignment = Style.Font.Body,Style.Size.Detail,Enum.TextXAlignment.Right
        box.ClipsDescendants = true
        Style.paint(box,"TextColor3","Accent")
        box.Parent = row

        local button = Instance.new("TextButton")
        button.Name,button.Text,button.AutoButtonColor = "Track","",false
        button.Size,button.Position = UDim2.new(1,-20,0,24),UDim2.fromOffset(10,26)
        button.BackgroundTransparency,button.ZIndex,button.Parent = 1,layer,row
        local rail = panel(button,"Rail",Themes.Track,3)
        rail.Size,rail.Position,rail.ZIndex = UDim2.new(1,0,0,6),UDim2.fromOffset(0,9),layer
        Style.paint(rail,"BackgroundColor3","Track")
        local outline = edge(rail,"Accent",1)
        Runtime:Connect(button.MouseEnter,function() outline.Transparency=0.4 end)
        Runtime:Connect(button.MouseLeave,function() outline.Transparency=1 end)
        local fill = panel(rail,"Progress",Themes.Accent,3)
        fill.Size,fill.ZIndex = UDim2.fromScale(1,1),layer+1
        Style.paint(fill,"BackgroundColor3","Accent")
        local mask = Instance.new("UIGradient",fill)
        mask.Name = "Boundary"
        mask.Transparency = NumberSequence.new({
            NumberSequenceKeypoint.new(0,0),NumberSequenceKeypoint.new(0.4999,0),
            NumberSequenceKeypoint.new(0.5001,1),NumberSequenceKeypoint.new(1,1)
        })

        local current = math.clamp(default,low,high)
        local display = formatValue or tostring
        local function render()
            box.Text = display(current)
            fill.Visible = current>low
            mask.Enabled = current<high
            mask.Offset = Vector2.new((current-low)/(high-low)-0.5,0)
        end
        local function set(value)
            current = math.clamp(value,low,high)
            render()
            Runtime:Try("interface",callback,current)
        end
        -- O cursor nativo pode ser recortado na borda direita do TextBox.
        local endCaret = panel(row,"EndCaret",Themes.Accent)
        endCaret.Size = UDim2.fromOffset(2,14)
        endCaret.Position = UDim2.new(1,-9,0,8)
        endCaret.ZIndex,endCaret.Visible = layer+1,false
        Style.paint(endCaret,"BackgroundColor3","Accent")
        local original
        local function syncCaret()
            local cursor,selection = box.CursorPosition,box.SelectionStart
            endCaret.Visible = original~=nil and cursor==#box.Text+1
                and (selection==-1 or selection==cursor)
        end
        for _,property in ipairs({"CursorPosition","SelectionStart","Text"}) do
            Runtime:Connect(box:GetPropertyChangedSignal(property),syncCaret)
        end
        Runtime:Connect(box.Focused,function()
            activeSlider = nil
            original = display(current):match("^[^/]+")
            if box.Text~=original then
                local caret = box.CursorPosition
                box.Text = original
                if caret>0 then box.CursorPosition = math.min(caret,#original+1) end
            end
            syncCaret()
        end)
        Runtime:Connect(box.FocusLost,function(_,input)
            local raw = box.Text:match("^%s*(.-)%s*$")
            local unchanged = raw==original
            original = nil
            syncCaret()
            if unchanged or (input and input.KeyCode==Enum.KeyCode.Escape) then render() return end
            local value = tonumber((raw:gsub(",",".")))
            if not value or value~=value or not raw:match("^[+-]?%d*[,%.]?%d*$") then render() return end
            set(fromDisplay and fromDisplay(value) or math.round(math.clamp(value,low,high)))
        end)
        Parts.drag(button,function(percent) set(math.floor(low+(high-low)*percent)) end)
        render()
        return {Frame=row,Get=function() return current end,Set=set}
    end

    function Parts.input(box)
        local line = edge(box,"Accent",1)
        Runtime:Connect(box.Focused,function() line.Transparency=0 end)
        Runtime:Connect(box.FocusLost,function() line.Transparency=1 end)
    end

    local function decorateOption(button,selected,multi)
        button.Name = "Option"
        button.AutoButtonColor = false
        button.BorderSizePixel = 0
        local corner = Instance.new("UICorner")
        corner.CornerRadius = UDim.new(0,Style.Radius.Control)
        corner.Parent = button
        local pad = Instance.new("UIPadding")
        pad.PaddingLeft = UDim.new(0,12)
        pad.PaddingRight = UDim.new(0,6)
        pad.Parent = button
        -- GuiButton.Selected is a boolean, not the row marker.
        local mark = panel(button,"SelectionMark",Themes.Accent,2)
        Style.paint(mark,"BackgroundColor3","Accent")
        mark.Size = UDim2.fromOffset(3,14)
        mark.Position = UDim2.new(0,-9,0.5,-7)
        mark.Visible = selected
        local function paint(hover)
            Style.paint(button,"BackgroundColor3",mark.Visible and "Selected" or "Hover")
            button.BackgroundTransparency = (mark.Visible or hover) and 0 or 1
            button.TextColor3 = multi and mark.Visible and Themes.MultiSelected
                or (mark.Visible or hover) and Themes.Text or Themes.TextDim
        end
        paint(false)
        Runtime:Connect(button.MouseEnter,function() paint(true) end)
        Runtime:Connect(button.MouseLeave,function() paint(false) end)
        Runtime:Connect(mark:GetPropertyChangedSignal("Visible"),function() paint(false) end)
    end

    function Parts.dropdown(button,list,readValue,multi)
        button.TextColor3 = Themes.Text
        local arrow = Instance.new("TextLabel")
        arrow.Name = "Chevron"
        arrow.Text = ""
        arrow.Size = UDim2.fromOffset(14,14)
        arrow.Position = UDim2.new(1,0,0.5,-7)
        arrow.BackgroundTransparency = 1
        arrow.Parent = button
        for i=0,1 do
            local arm = panel(arrow,"Arm",Themes.TextDim,1)
            arm.Size = UDim2.fromOffset(7,2)
            arm.Position = UDim2.fromOffset(1+i*5,6)
            arm.Rotation = 40-i*80
        end
        revealRow(list,-4)
        local refresh = Parts.feedback(button,"choice",list)
        local function syncSelection()
            if multi then return end
            local selected = tostring(readValue())
            for _,option in ipairs(list:GetChildren()) do
                if option.Name=="Option" then
                    local marker = option:FindFirstChild("SelectionMark")
                    if marker then marker.Visible = option.Text==selected end
                end
            end
        end
        Runtime:Connect(list:GetPropertyChangedSignal("Visible"),function()
            local open = list.Visible
            Style.paint(button,"BackgroundColor3",open and "Selected" or "Field")
            TweenService:Create(arrow,Style.Motion,{Rotation=open and 180 or 0}):Play()
            refresh()
            if open then syncSelection() end
        end)
        Runtime:Connect(button:GetPropertyChangedSignal("Text"),syncSelection)
        return function(option)
            decorateOption(option,not multi and option.Text==tostring(readValue()),multi)
        end
    end
