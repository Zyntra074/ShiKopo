    Main.ClipsDescendants = true
    local function menu(open)
        if not ready then return end
        Main.Visible = open
        ContextMenuFrame.Visible = false
        showDialog(nil)
    end

    function Runtime.ToggleMenu()
        if not ready then return end
        menu(not Main.Visible)
    end
    Runtime:Connect(minimize.MouseButton1Click,function() menu(false) end)
    -- Read rendered frame intervals, independently of the simulation and HUD profile.
    local meter = panel(ScreenGui,"PerformanceMeter",Color3.fromRGB(20,24,40),13)
    meter.Size = UDim2.fromOffset(178,26)
    meter.BackgroundTransparency = 0.06
    meter.ZIndex = 100
    meter.Visible = false
    local showMeter = true
    do
        local green = Color3.fromRGB(94,232,159)
        local yellow = Color3.fromRGB(255,220,93)
        local orange = Color3.fromRGB(255,163,77)
        local red = Color3.fromRGB(255,101,111)
        local idle = Color3.fromRGB(184,193,212)
        local function field(name,text,x,width)
            local item = label(meter,name,text,Style.Size.Detail,idle)
            item.Position = UDim2.fromOffset(x,0)
            item.Size = UDim2.fromOffset(width,26)
            item.TextXAlignment = Enum.TextXAlignment.Center
            return item
        end
        local fps = field("FPS","FPS —",6,68)
        field("Dot","•",74,10)
        local ping = field("Ping","PING —",84,90)
        local elapsed,frames = 0,0
        function desk.setMeter(enabled)
            showMeter = enabled
            meter.Visible = enabled and desk.bar.Visible
            if not enabled then
                elapsed,frames = 0,0
                fps.Text,ping.Text = "FPS —","PING —"
                fps.TextColor3,ping.TextColor3 = idle,idle
            end
        end
        local function latency() return Players.LocalPlayer:GetNetworkPing() end
        Runtime:Connect(RunService.RenderStepped,function(dt)
            if not meter.Visible or not (dt>0 and dt<math.huge) then return end
            elapsed += dt
            frames += 1
            if elapsed<0.25 then return end
            local rate = math.round(frames/elapsed)
            elapsed,frames = 0,0
            fps.Text = "FPS "..rate
            fps.TextColor3 = rate>=60 and green or rate>=30 and orange or red
            local ok,seconds = pcall(latency)
            if ok and type(seconds)=="number" and seconds>=0 and seconds<math.huge then
                local ms = math.round(seconds*1000)
                ping.Text = "PING "..(ms>9999 and "9999+" or tostring(ms)).." ms"
                ping.TextColor3 = ms<50 and green or ms<100 and yellow or ms<150 and orange or red
            else
                ping.Text,ping.TextColor3 = "PING —",idle
            end
        end)
    end

    -- The cursor must clear the opposite edge before changing lanes.
    local gap = 8
    local lane = {preferred=-1,distance=0}
    local meterScale = Instance.new("UIScale")
    meterScale.Parent = meter
    meter.Active = true
    local function placeMeter(x)
        local lo,hi = lane.left,lane.right-lane.width
        if lane.side==-1 then hi=lane.start-gap-lane.width else lo=lane.finish+gap end
        meter.Position = UDim2.fromOffset(math.clamp(x,lo,hi),lane.y)
    end
    local function releaseMeter() lane.grab=nil end
    Runtime:Connect(meter:GetPropertyChangedSignal("Visible"),releaseMeter)
    Runtime:Connect(meter.InputBegan,function(input)
        if meter.Visible and input.UserInputType==Enum.UserInputType.MouseButton1 then
            lane.grab = input.Position.X-meter.Position.X.Offset
        end
    end)
    Runtime:Connect(UIS.InputChanged,function(input)
        if not lane.grab or input.UserInputType~=Enum.UserInputType.MouseMovement then return end
        local cursor = input.Position.X
        if cursor>=lane.finish and lane.canRight then
            lane.side = 1
        elseif cursor<=lane.start and lane.canLeft then
            lane.side = -1
        end
        placeMeter(cursor-lane.grab)
        lane.preferred = lane.side
        lane.distance = lane.side==-1 and lane.start-gap-lane.width-meter.Position.X.Offset
            or meter.Position.X.Offset-lane.finish-gap
    end)
    Runtime:Connect(UIS.InputEnded,function(input)
        if input.UserInputType==Enum.UserInputType.MouseButton1 then releaseMeter() end
    end)
    Runtime:Connect(UIS.WindowFocusReleased,releaseMeter)

    local function resizeWindow()
        releaseMeter()
        desk.stop()
        stopFavorites()
        -- Desktop coordinates start at the screen edge. Keep clear of native buttons.
        local width = viewport()
        local area = guiService.TopbarInset
        local left,right,y = 6,width-6,10
        local barWidth = desk.bar.Size.X.Offset
        if area and area.Height>0 then
            left,right = area.Min.X+6, math.min(width,area.Max.X)-6
            if right-left<barWidth or area.Height<desk.bar.Size.Y.Offset then
                left,right,y = 6,width-6,area.Max.Y+4
            else
                y = area.Min.Y+math.min(10,math.floor((area.Height-desk.bar.Size.Y.Offset)/2))
            end
        end
        local mw = meter.Size.X.Offset
        local function barX()
            return math.floor(math.clamp((width-barWidth)/2,left,right-barWidth))
        end
        local bx = barX()
        -- Move the pair together when the native strip leaves neither side free.
        if showMeter and math.max(bx-left,right-bx-barWidth)<mw+gap and area and area.Height>0 then
            left,right,y = 6,width-6,area.Max.Y+4
            bx = barX()
        end
        if not showMeter then
            desk.bar.Position = UDim2.fromOffset(bx,y)
        else
            lane.width = math.min(mw,right-left-barWidth-gap)
            meterScale.Scale = lane.width/mw
            if math.max(bx-left,right-bx-barWidth)<lane.width+gap then
                bx = lane.preferred==-1 and left+lane.width+gap or right-barWidth-lane.width-gap
            end
            desk.bar.Position = UDim2.fromOffset(bx,y)
            lane.left,lane.right = left,right
            lane.start,lane.finish = bx,bx+barWidth
            lane.y = y+(desk.bar.Size.Y.Offset-meter.Size.Y.Offset*meterScale.Scale)/2
            lane.canLeft = bx-left>=lane.width+gap
            lane.canRight = right-lane.finish>=lane.width+gap
            lane.side = lane.preferred
            if not lane.canLeft then lane.side=1 elseif not lane.canRight then lane.side=-1 end
            placeMeter(lane.side==-1 and bx-gap-lane.width-lane.distance or lane.finish+gap+lane.distance)
        end
        desk.top = math.max(48,y+desk.bar.Size.Y.Offset+6,area and area.Max.Y or 0)
        desk.layoutPlayers()
        reflow()
        center(FavHUDFrame,preferredSize.X.Offset,preferredSize.Y.Offset)
        ContextMenuFrame.Visible = false
    end

    local windows = {Menu=Main,Favorites=FavHUDFrame}
    function ConfigManager.ReadDesktop()
        local state={Map=MinimapCore:GetPosition(),Width=preferredSize.X.Offset,Height=preferredSize.Y.Offset,
            Side=lane.preferred,Distance=lane.distance,Profiling=Runtime.Profiling}
        for key,frame in pairs(windows) do
            state[key]=desk.moved[frame] and {x=frame.Position.X.Offset,y=frame.Position.Y.Offset} or false
        end
        EnsureFavoritedOrder()
        state.Order=table.clone(getgenv().FavoritedOrder)
        return state
    end
    function ConfigManager.CheckDesktop(state)
        assert(type(state)=="table" and validData(state),"Layout inválido")
        for _,key in ipairs({"Map","Menu","Players","Favorites"}) do
            local p=state[key]
            assert(p==false or type(p)=="table" and type(p.x)=="number" and type(p.y)=="number","Posição inválida")
        end
        assert(state.Width>=1 and state.Height>=1 and state.Distance>=0 and (state.Side==1 or state.Side==-1),"Dimensões inválidas")
        assert(type(state.Profiling)=="boolean" and type(state.Order)=="table","Preferências inválidas")
        local seen={}
        for i,name in pairs(state.Order) do
            assert(type(i)=="number" and i%1==0 and i>=1 and i<=#state.Order and type(name)=="string" and not seen[name],"Favorito inválido")
            seen[name]=true
        end
    end
    function ConfigManager.ApplyDesktop(state)
        lane.preferred,lane.distance=state.Side,state.Distance
        preferredSize=UDim2.fromOffset(state.Width,state.Height)
        for key,frame in pairs(windows) do
            local p=state[key]
            desk.moved[frame]=p and true or nil
            if p then frame.Position=UDim2.fromOffset(p.x,p.y) end
        end
        resizeWindow()
        MinimapCore:SetPosition(state.Map)
        ConfigManager.Profiling.Set(state.Profiling)
        if not sameData(state.Order,getgenv().FavoritedOrder) then
            local mods={}
            for _,name in ipairs(state.Order) do mods[name]=true end
            getgenv().FavoritedMods,getgenv().FavoritedOrder=mods,table.clone(state.Order)
            if FavHUDFrame.Visible then RefreshFavHUD() end
            SaveFavoritesToFile()
        end
    end
    function Window:ShowMeter(enabled)
        desk.setMeter(enabled)
        resizeWindow()
    end

    -- Persistent desktop launcher, independent of the selected page.
    do
        local bar = panel(ScreenGui,"TopBar",Themes.Sidebar,12)
        desk.bar = bar
        Runtime:Connect(bar:GetPropertyChangedSignal("Visible"),function()
            releaseMeter()
            meter.Visible = showMeter and bar.Visible
        end)
        bar.Visible = false
        pop(bar,0.93)
        bar.Active = true
        bar.ZIndex = 100
        bar.Size = UDim2.fromOffset(130,30)
        local outline = Instance.new("UIStroke")
        outline.Color = Themes.Border
        outline.Parent = bar
        local tip = label(bar,"Tooltip","",Style.Size.Caption,Themes.Text)
        tip.BackgroundColor3 = Themes.Sidebar
        tip.BackgroundTransparency = 0
        tip.TextXAlignment = Enum.TextXAlignment.Center
        tip.Size = UDim2.fromOffset(88,24)
        tip.BorderSizePixel = 0
        tip.Visible = false
        pop(tip,0.94,Style.Motion)
        local rounding = Instance.new("UICorner")
        rounding.CornerRadius = UDim.new(0,6)
        rounding.Parent = tip
        local owner
        Runtime:Connect(bar:GetPropertyChangedSignal("Visible"),function() tip.Visible=false end)

        icons.Menu = {{1,2,16,2},{1,8,16,2},{1,14,11,2}}
        icons.Favorites = {{3,1,12,3},{3,3,3,13},{12,3,3,13},{3,12,8,3,1,-35},{7,12,8,3,1,35}}
        icons.Players = {{5,0,8,8,4},{1,10,16,8,5}}
        icons.Search = {{1,1,13,13,7},{10,13,8,3,1,45}}
        local function tool(id,title,x,action,active)
            local button = Instance.new("TextButton")
            button.Name = id
            button.Text = ""
            button.Font = Style.Font.Control
            button.Size = UDim2.fromOffset(28,26)
            button.Position = UDim2.fromOffset(x,2)
            button.BorderSizePixel = 0
            button.AutoButtonColor = false
            button.Parent = bar
            local corner = Instance.new("UICorner")
            corner.CornerRadius = UDim.new(0,8)
            corner.Parent = button
            local icon = drawIcon(button,id)
            icon.Position = UDim2.fromOffset(5,4)
            local lens,shoulders
            if id == "Search" then
                lens = panel(icon,"Lens",Themes.Sidebar,5)
                lens.Position = UDim2.fromOffset(3,3)
                lens.Size = UDim2.fromOffset(9,9)
                lens.ZIndex = 2
            elseif id == "Players" then
                lens = panel(icon,"Face",Themes.Sidebar,3)
                lens.Position = UDim2.fromOffset(7,2)
                lens.Size = UDim2.fromOffset(4,4)
                shoulders = panel(icon,"Shoulders",Themes.Sidebar,3)
                shoulders.Position = UDim2.fromOffset(3,12)
                shoulders.Size = UDim2.fromOffset(12,4)
                lens.ZIndex,shoulders.ZIndex = 2,2
            end
            local hover = false
            local function refresh()
                local on = active and active()
                Style.paint(button,"BackgroundColor3",on and "Selected" or "Hover")
                TweenService:Create(button,Style.Motion,{BackgroundTransparency=(on or hover) and 0 or 1}):Play()
                button.TextColor3 = (on or hover) and Themes.Text or Themes.TextDim
                for _,part in ipairs(icon:GetChildren()) do
                    if part == lens or part == shoulders then
                        Style.paint(part,"BackgroundColor3",on and "Selected" or hover and "Hover" or "Sidebar")
                    else
                        Style.paint(part,"BackgroundColor3",(on or hover) and "Accent" or "TextDim")
                    end
                end
            end
            Runtime:Connect(button.MouseEnter,function()
                owner,hover = button,true
                tip.Text = title
                tip.Position = UDim2.fromOffset(math.clamp(x-30,0,bar.Size.X.Offset-tip.Size.X.Offset),34)
                tip.Visible = true
                refresh()
            end)
            Runtime:Connect(button.MouseLeave,function()
                if owner==button then tip.Visible=false end
                hover = false
                refresh()
            end)
            Runtime:Connect(button.MouseButton1Click,function()
                if not ready then return end
                tip.Visible = false
                ContextMenuFrame.Visible = false
                action()
                refresh()
            end)
            refresh()
            return refresh
        end
        local updateMenu = tool("Menu","Menu",4,function() menu(not Main.Visible) end,function() return Main.Visible end)
        local updateFav = tool("Favorites","Favoritos",35,function() Window:ToggleFavHUD() end,function() return FavHUDFrame.Visible end)
        local updateSearch = tool("Search","Buscar",66,function()
            menu(true)
            filter:CaptureFocus()
        end,function() return filter:IsFocused() end)
        desk.mountPlayers(bar,tool)
        windows.Players=ScreenGui.PlayerPanel
        Runtime:Connect(Main:GetPropertyChangedSignal("Visible"),updateMenu)
        Runtime:Connect(FavHUDFrame:GetPropertyChangedSignal("Visible"),updateFav)
        Runtime:Connect(filter.Focused,updateSearch)
        Runtime:Connect(filter.FocusLost,updateSearch)
    end
    Runtime:Connect(guiService:GetPropertyChangedSignal("TopbarInset"),resizeWindow)
    Runtime:Connect(ScreenGui:GetPropertyChangedSignal("AbsoluteSize"), resizeWindow)
    resizeWindow()

    return Window, ScreenGui
end
