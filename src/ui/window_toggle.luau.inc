    Main.ClipsDescendants = true
    local function menu(open)
        if not welcomed then return end
        Main.Visible = open
        ContextMenuFrame.Visible = false
        showDialog(nil)
        if open then desk.raise(Main) end
    end

    function Runtime.ToggleMenu()
        if not welcomed then return end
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
        isResizing = false
        reflow()
        center(FavHUDFrame,FavHUDFrame.Size.X.Offset,FavHUDFrame.Size.Y.Offset)
        ContextMenuFrame.Visible = false
        local w = viewport()
        desk.scale.Scale = math.min(1,(w-16)/desk.bar.Size.X.Offset)
        desk.bar.Position = UDim2.fromOffset(math.floor((w-desk.bar.Size.X.Offset*desk.scale.Scale)/2),8)
    end

    -- Persistent desktop launcher, independent of the selected page.
    do
        local bar = panel(ScreenGui,"TopBar",Themes.Sidebar,12)
        desk.bar = bar
        bar.Visible = false
        bar.Active = true
        bar.ZIndex = 100
        bar.Size = UDim2.fromOffset(512,40)
        desk.scale = Instance.new("UIScale")
        desk.scale.Parent = bar
        local outline = Instance.new("UIStroke")
        outline.Color = Themes.Border
        outline.Parent = bar
        local divider = panel(bar,"Divider",Themes.Border)
        divider.Size = UDim2.fromOffset(1,18)
        divider.Position = UDim2.fromOffset(397,11)

        icons.Menu = {{1,2,16,2},{1,8,16,2},{1,14,11,2}}
        icons.Favorites = {{3,1,12,3},{3,3,3,13},{12,3,3,13},{3,12,8,3,1,-35},{7,12,8,3,1,35}}
        icons.Search = {{1,1,13,13,7},{10,13,8,3,1,45}}
        icons.Center = {{1,1,6,2},{1,1,2,6},{11,1,6,2},{15,1,2,6},{1,15,6,2},{1,11,2,6},{11,15,6,2},{15,11,2,6},{7,7,4,4}}
        local function tool(id,title,x,width,action,active)
            local button = Instance.new("TextButton")
            button.Name = id
            button.Text = title
            button.Font = Style.Font.Control
            button.TextSize = Style.Size.Detail
            button.TextXAlignment = Enum.TextXAlignment.Left
            button.Size = UDim2.fromOffset(width,32)
            button.Position = UDim2.fromOffset(x,4)
            button.BorderSizePixel = 0
            button.AutoButtonColor = false
            button.Parent = bar
            local pad = Instance.new("UIPadding")
            pad.PaddingLeft = UDim.new(0,34)
            pad.Parent = button
            local corner = Instance.new("UICorner")
            corner.CornerRadius = UDim.new(0,8)
            corner.Parent = button
            local icon = drawIcon(button,id)
            icon.Position = UDim2.new(0,-26,0.5,-9)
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
            Runtime:Connect(button.MouseEnter,function() hover=true refresh() end)
            Runtime:Connect(button.MouseLeave,function() hover=false refresh() end)
            Runtime:Connect(button.MouseButton1Click,function()
                if not welcomed then return end
                ContextMenuFrame.Visible = false
                action()
                refresh()
            end)
            refresh()
            return refresh
        end
        local updateMenu = tool("Menu","Menu",4,80,function() menu(not Main.Visible) end,function() return Main.Visible end)
        local updateFav = tool("Favorites","Favoritos",88,108,function() Window:ToggleFavHUD() end,function() return FavHUDFrame.Visible end)
        local updateSearch = tool("Search","Buscar",200,92,function()
            menu(true)
            filter:CaptureFocus()
        end,function() return filter:IsFocused() end)
        local updateSettings = tool("Configs","Configs",296,96,function()
            menu(true)
            for _,tab in ipairs(Window.Tabs) do
                if tab.Btn.Name == "Configs" then tab.Select() break end
            end
        end,function() return Main.Visible and heading.Text=="Configs" end)
        tool("Center","Centralizar",402,106,function()
            desk.moved = {}
            resizeWindow()
        end)
        Runtime:Connect(Main:GetPropertyChangedSignal("Visible"),function() updateMenu() updateSettings() end)
        Runtime:Connect(heading:GetPropertyChangedSignal("Text"),updateSettings)
        Runtime:Connect(FavHUDFrame:GetPropertyChangedSignal("Visible"),updateFav)
        Runtime:Connect(filter.Focused,updateSearch)
        Runtime:Connect(filter.FocusLost,updateSearch)
    end
    Runtime:Connect(ScreenGui:GetPropertyChangedSignal("AbsoluteSize"), resizeWindow)
    resizeWindow()

    return Window, ScreenGui
end
