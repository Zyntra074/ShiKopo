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
        reflow()
        desk.positionMusic()
        center(FavHUDFrame,preferredSize.X.Offset,preferredSize.Y.Offset)
        ContextMenuFrame.Visible = false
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
        bar.Size = UDim2.fromOffset(98,30)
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
            local lens
            if id == "Search" then
                lens = panel(icon,"Lens",Themes.Sidebar,5)
                lens.Position = UDim2.fromOffset(3,3)
                lens.Size = UDim2.fromOffset(9,9)
                lens.ZIndex = 2
            end
            local hover = false
            local function refresh()
                local on = active and active()
                Style.paint(button,"BackgroundColor3",on and "Selected" or "Hover")
                TweenService:Create(button,Style.Motion,{BackgroundTransparency=(on or hover) and 0 or 1}):Play()
                button.TextColor3 = (on or hover) and Themes.Text or Themes.TextDim
                for _,part in ipairs(icon:GetChildren()) do
                    if part == lens then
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
        local playerCard = panel(ScreenGui,"MusicPlayer",Themes.Sidebar,10)
        playerCard.Size = UDim2.fromOffset(228,130)
        playerCard.ZIndex = 99
        function desk.positionMusic()
            local w,h = viewport()
            local x = math.clamp(math.floor((w-228)/2),4,w-232)
            local y = math.min(bar.Position.Y.Offset+36,h-134)
            local left = Main.Position.X.Offset
            local right = left+Main.Size.X.Offset*(motion[Main] and motion[Main].goal or desktopScale.Scale)
            if Main.Visible and y+130>Main.Position.Y.Offset and x+228>left and x<right then
                if left>=240 then x=left-236
                elseif w-right>=240 then x=right+8 end
            end
            playerCard.Position = UDim2.fromOffset(x,y)
        end
        playerCard.Active = true
        playerCard.Visible = false
        pop(playerCard,0.95)
        edge(playerCard,"Border",0)
        local function caption(name,text,x,y,width,color)
            local item = label(playerCard,name,text,Style.Size.Detail,color)
            item.Size = UDim2.fromOffset(width,18)
            item.Position = UDim2.fromOffset(x,y)
            return item
        end
        caption("Title","Musica",12,8,60,Themes.Accent)
        local state = caption("State","",74,8,112,Themes.TextDim)
        state.TextXAlignment = Enum.TextXAlignment.Right
        state.Font = Style.Font.Body
        state.TextSize = Style.Size.Caption
        caption("Track",Music.title,12,30,204,Themes.Text)
        local track = panel(playerCard,"Volume",Themes.Field,3)
        track.Position = UDim2.fromOffset(12,61)
        track.Size = UDim2.fromOffset(155,5)
        local fill = panel(track,"Fill",Themes.Accent,3)
        Style.paint(fill,"BackgroundColor3","Accent")
        local volume = caption("Level","",169,54,47,Themes.Text)
        volume.TextXAlignment = Enum.TextXAlignment.Right
        local function control(id,title,x,width,action)
            local b = Instance.new("TextButton")
            b.Name,b.Text = id,title
            b.Font,b.TextSize = Style.Font.Title,Style.Size.Detail
            b.Size = UDim2.fromOffset(width,32)
            b.Position = UDim2.fromOffset(x,85)
            b.TextColor3 = Themes.White
            b.BorderSizePixel = 0
            Style.paint(b,"BackgroundColor3","Field")
            b.Parent = playerCard
            local radius = Instance.new("UICorner")
            radius.CornerRadius = UDim.new(0,6)
            radius.Parent = b
            Parts.feedback(b,"action")
            Runtime:Connect(b.MouseButton1Click,action)
            return b
        end
        control("Down","−",12,40,function() Music:adjust(-5) end)
        local play = control("Playback","",58,112,function() Music:toggle() end)
        control("Up","+",176,40,function() Music:adjust(5) end)
        Music.refresh = function()
            local sound = Music.sound
            state.Text = playerCard.Visible and Music:muted() and "Roblox no mudo" or sound and Music.paused and "Pausada" or
                sound and sound.IsPlaying and "Tocando" or Music.status
            play.Text = (Music.finished or Music.status=="Aguardando play" or Music.status=="Roblox no mudo") and "Reproduzir" or not sound and "Tentar de novo" or Music.paused and "Retomar" or "Pausar"
            volume.Text = math.max(Music.volume>0 and 1 or 0,math.round(Music.volume)).."%"
            fill.Size = UDim2.new(Music.volume/100,0,1,0)
        end
        Music.refresh()
        function Window:ToggleMusic()
            desk.positionMusic()
            playerCard.Visible = not playerCard.Visible
            Music.refresh()
            Runtime:SetJob("MusicUI",playerCard.Visible,RunService.Heartbeat,0.25,Music.refresh)
        end
        local close = control("Close","×",194,26,function() Window:ToggleMusic() end)
        close.Position = UDim2.fromOffset(194,5)
        close.Size = UDim2.fromOffset(26,24)
        Runtime:Connect(bar:GetPropertyChangedSignal("Visible"),function()
            if not bar.Visible then
                playerCard.Visible = false
                Runtime:SetJob("MusicUI",false)
            end
        end)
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
