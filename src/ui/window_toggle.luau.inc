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
        desk.bar.Visible = Main.Visible
    end
    Runtime:Connect(minimize.MouseButton1Click,function() menu(false) end)
    Runtime:Connect(UIS.InputBegan,function(input,gp)
        if not gp and not getgenv().IsBindingKey and input.KeyCode == Enum.KeyCode.RightShift then
            Runtime.ToggleMenu()
        end
    end)

    local function resizeWindow()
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
        desk.top = math.max(48,y+desk.bar.Size.Y.Offset+6,area and area.Max.Y or 0)
        desk.bar.Position = UDim2.fromOffset(math.floor(math.clamp((width-barWidth)/2,left,math.max(left,right-barWidth))),y)
        reflow()
        desk.positionMusic()
        center(FavHUDFrame,preferredSize.X.Offset,preferredSize.Y.Offset)
        ContextMenuFrame.Visible = false
    end

    -- Persistent desktop launcher, independent of the selected page.
    do
        local bar = panel(ScreenGui,"TopBar",Themes.Sidebar,12)
        desk.bar = bar
        bar.Visible = false
        bar.Active = true
        bar.ZIndex = 100
        bar.Size = UDim2.fromOffset(197,30)
        local outline = Instance.new("UIStroke")
        outline.Color = Themes.Border
        outline.Parent = bar
        local divider = panel(bar,"Divider",Themes.Border)
        divider.Size = UDim2.fromOffset(1,14)
        divider.Position = UDim2.fromOffset(161,8)
        local tip = label(bar,"Tooltip","",Style.Size.Caption,Themes.Text)
        tip.BackgroundColor3 = Themes.Sidebar
        tip.BackgroundTransparency = 0
        tip.TextXAlignment = Enum.TextXAlignment.Center
        tip.Size = UDim2.fromOffset(88,24)
        tip.BorderSizePixel = 0
        tip.Visible = false
        local rounding = Instance.new("UICorner")
        rounding.CornerRadius = UDim.new(0,6)
        rounding.Parent = tip
        local owner
        Runtime:Connect(bar:GetPropertyChangedSignal("Visible"),function() tip.Visible=false end)

        icons.Menu = {{1,2,16,2},{1,8,16,2},{1,14,11,2}}
        icons.Favorites = {{3,1,12,3},{3,3,3,13},{12,3,3,13},{3,12,8,3,1,-35},{7,12,8,3,1,35}}
        icons.Search = {{1,1,13,13,7},{10,13,8,3,1,45}}
        icons.Music = {{5,3,2,11},{14,1,2,11},{5,2,11,3,1,-10},{1,12,6,5,3},{10,10,6,5,3}}
        icons.Center = {{1,1,6,2},{1,1,2,6},{11,1,6,2},{15,1,2,6},{1,15,6,2},{1,11,2,6},{11,15,6,2},{15,11,2,6},{7,7,4,4}}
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
                button.BackgroundTransparency = (on or hover) and 0 or 1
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
                tip.Position = UDim2.fromOffset(math.clamp(x-30,0,109),34)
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
        local updateSettings = tool("Configs","Configs",97,function()
            menu(true)
            for _,tab in ipairs(Window.Tabs) do
                if tab.Btn.Name == "Configs" then tab.Select() break end
            end
        end,function() return Main.Visible and Window.Active and Window.Active.Btn.Name=="Configs" end)
        local playerCard = panel(ScreenGui,"MusicPlayer",Themes.Sidebar,10)
        playerCard.Size = UDim2.fromOffset(228,130)
        playerCard.ZIndex = 99
        function desk.positionMusic()
            local w,h = viewport()
            local x = math.clamp(bar.Position.X.Offset-15,4,w-232)
            local y = math.min(bar.Position.Y.Offset+36,h-134)
            local left = Main.Position.X.Offset
            local right = left+Main.Size.X.Offset*desktopScale.Scale
            if Main.Visible and y+130>Main.Position.Y.Offset and x+228>left and x<right then
                if left>=240 then x=left-236
                elseif w-right>=240 then x=right+8 end
            end
            playerCard.Position = UDim2.fromOffset(x,y)
        end
        playerCard.Active = true
        playerCard.Visible = false
        edge(playerCard,"Border",0)
        local function caption(name,text,x,y,width,color)
            local item = label(playerCard,name,text,Style.Size.Detail,color)
            item.Size = UDim2.fromOffset(width,18)
            item.Position = UDim2.fromOffset(x,y)
            return item
        end
        caption("Title","Musica",12,8,60,Themes.Accent)
        local state = caption("State","",74,8,142,Themes.TextDim)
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
            Style.paint(b,"BackgroundColor3",id=="Playback" and "Action" or "Field")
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
            state.Text = sound and Music.paused and "Pausada" or
                sound and sound.IsPlaying and "Tocando" or Music.status
            play.Text = Music.finished and "Reproduzir" or not sound and "Tentar de novo" or Music.paused and "Retomar" or "Pausar"
            volume.Text = math.max(Music.volume>0 and 1 or 0,math.round(Music.volume)).."%"
            fill.Size = UDim2.new(Music.volume/100,0,1,0)
        end
        Music.refresh()
        local updateMusic = tool("Music","Musica",128,function()
            desk.positionMusic()
            playerCard.Visible = not playerCard.Visible
            Music.refresh()
            Runtime:SetJob("MusicUI",playerCard.Visible,RunService.Heartbeat,0.25,Music.refresh)
        end,function() return playerCard.Visible end)
        Runtime:Connect(bar:GetPropertyChangedSignal("Visible"),function()
            if not bar.Visible then
                playerCard.Visible = false
                Runtime:SetJob("MusicUI",false)
                updateMusic()
            end
        end)
        tool("Center","Centralizar",165,function()
            desk.moved = {}
            desk.centered = true
            resizeWindow()
        end)
        Runtime:Connect(Main:GetPropertyChangedSignal("Visible"),function() updateMenu() updateSettings() end)
        Window.UpdateSettings = updateSettings
        Runtime:Connect(FavHUDFrame:GetPropertyChangedSignal("Visible"),updateFav)
        Runtime:Connect(filter.Focused,updateSearch)
        Runtime:Connect(filter.FocusLost,updateSearch)
    end
    Runtime:Connect(guiService:GetPropertyChangedSignal("TopbarInset"),resizeWindow)
    Runtime:Connect(ScreenGui:GetPropertyChangedSignal("AbsoluteSize"), resizeWindow)
    resizeWindow()

    return Window, ScreenGui
end
