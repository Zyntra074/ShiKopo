    local accents = {
        ["á"]="a",["à"]="a",["ã"]="a",["â"]="a",["Á"]="a",["À"]="a",["Ã"]="a",["Â"]="a",
        ["é"]="e",["ê"]="e",["É"]="e",["Ê"]="e",["í"]="i",["Í"]="i",["ó"]="o",["Ó"]="o",
        ["õ"]="o",["Õ"]="o",["ô"]="o",["Ô"]="o",["ú"]="u",["Ú"]="u",["ç"]="c",["Ç"]="c",
    }
    local function normalize(value)
        return (value:lower():gsub(utf8.charpattern,accents))
    end

    local function applyFilter()
        local tab = Window.Active
        if not tab then return end
        local query = normalize(filter.Text):match("^%s*(.-)%s*$")
        local found = 0
        for _,group in ipairs(tab.Groups) do
            local visible = query == "" or normalize(group.Name):find(query,1,true) ~= nil
            if not visible then
                local items = group:GetDescendants()
                for _,dialog in ipairs(tab.Details[group]) do
                    for _,child in ipairs(dialog:GetDescendants()) do table.insert(items,child) end
                end
                for _,item in ipairs(items) do
                    if (item:IsA("TextLabel") or item:IsA("TextButton")) and normalize(item.Text):find(query,1,true) then
                        visible = true
                        break
                    end
                end
            end
            group.Visible = visible
            if visible then found = found+1 end
        end
        count.Text = tostring(found) .. (found == 1 and " grupo" or " grupos")
        empty.Visible = found == 0
        tab.Page.CanvasPosition = Vector2.new(0,0)
    end
    Runtime:Connect(filter:GetPropertyChangedSignal("Text"), applyFilter)

    -- O tamanho real de UIListLayout pode mudar depois da criação dos itens.
    local function watchList(list, layout)
        list.ScrollBarThickness = 4
        list.ScrollBarImageColor3 = Themes.Accent
        local function resize()
            list.CanvasSize = UDim2.fromOffset(0,layout.AbsoluteContentSize.Y+10)
        end
        Runtime:Connect(layout:GetPropertyChangedSignal("AbsoluteContentSize"),resize)
        resize()
    end

    local function sizeSelection(frame, added, layout, open)
        local height = layout.AbsoluteContentSize.Y
        added.CanvasSize = UDim2.fromOffset(0,height)
        added.Size = UDim2.new(1,-20,0,math.min(height,150))
        local y = open and 184 or 60
        added.Position = UDim2.fromOffset(10,y)
        frame.Size = UDim2.new(1,0,0,y+math.min(height,150)+8)
    end

    local function sliderRail(button)
        button.BackgroundTransparency = 1
        button.AutoButtonColor = false
        local rail = panel(button,"Rail",Themes.Track,3)
        rail.Size = UDim2.new(1,0,0,6)
        rail.Position = UDim2.new(0,0,0.5,-3)
        return rail
    end

    local function fitDropdown(button)
        button.TextTruncate = Enum.TextTruncate.AtEnd
        local inset = Instance.new("UIPadding")
        inset.PaddingRight = UDim.new(0,20)
        inset.Parent = button
    end

    function Window:Tab(name)
        local TabBtn = Instance.new("TextButton")
        TabBtn.Name = name
        TabBtn.Text = name
        TabBtn.Position = UDim2.fromOffset(0,#Window.Tabs*46)
        TabBtn.Size = UDim2.new(1,0,0,40)
        TabBtn.TextSize = 14
        TabBtn.TextXAlignment = Enum.TextXAlignment.Left
        TabBtn.Font = Enum.Font.GothamMedium
        TabBtn.BackgroundColor3 = Themes.Selected
        TabBtn.Parent = TabContainer
        local pad = Instance.new("UIPadding")
        pad.PaddingLeft = UDim.new(0,44)
        pad.Parent = TabBtn
        local index = label(TabBtn,"Index",string.format("%02d",#Window.Tabs+1),11,Themes.TextDim)
        index.Position = UDim2.fromOffset(-30,0)
        index.Size = UDim2.new(0,24,1,0)
        local line = panel(TabBtn,"Indicator",Themes.Accent,2)
        line.Size = UDim2.fromOffset(3,18)
        line.Position = UDim2.new(0,-44,0.5,-9)
        local TabCorner = Instance.new("UICorner")
        TabCorner.CornerRadius = UDim.new(0,8)
        TabCorner.Parent = TabBtn

        local TabPage = Instance.new("ScrollingFrame")
        TabPage.Size = UDim2.new(1, -10, 1, -10) -- Margin Right and Bottom fixed
        TabPage.Position = UDim2.new(0, 5, 0, 0) -- Margin Left
        TabPage.BackgroundTransparency = 1
        TabPage.BorderSizePixel = 0
        TabPage.ScrollBarThickness = 4
        TabPage.ScrollBarImageColor3 = Themes.Accent
        TabPage.Visible = false
        TabPage.Name = name
        TabPage.Parent = Pages
        
        -- Fix Scrolling & Padding
        local layout = Instance.new("UIListLayout"); layout.Padding = UDim.new(0, 8); layout.Parent = TabPage; layout.SortOrder = Enum.SortOrder.LayoutOrder
        local padding = Instance.new("UIPadding"); padding.PaddingTop = UDim.new(0, 2); padding.PaddingBottom = UDim.new(0, 10); padding.PaddingLeft = UDim.new(0, 2); padding.PaddingRight = UDim.new(0, 10); padding.Parent = TabPage

        -- Automatic Canvas Size
        Runtime:Connect(layout:GetPropertyChangedSignal("AbsoluteContentSize"), function()
            TabPage.CanvasSize = UDim2.new(0, 0, 0, layout.AbsoluteContentSize.Y + 20)
        end)

        local TabObj = {Details={}, Btn=TabBtn, Page=TabPage, Index=index, Line=line, Groups={}}
        table.insert(Window.Tabs,TabObj)
        local function selectTab()
            showDialog(nil)
            ContextMenuFrame.Visible = false
            Window.Active = TabObj
            heading.Text = name
            for _,t in ipairs(Window.Tabs) do
                local selected = t == TabObj
                t.Page.Visible = selected
                t.Btn.BackgroundTransparency = selected and 0 or 1
                t.Btn.TextColor3 = selected and Themes.Text or Themes.TextDim
                t.Index.TextColor3 = selected and Themes.Accent or Themes.TextDim
                t.Line.Visible = selected
            end
            filter.Text = ""
            applyFilter()
        end
        Runtime:Connect(TabBtn.MouseButton1Click, selectTab)
        if #Window.Tabs == 1 then selectTab() end

        -- Group Logic
        function TabObj:Group(text)
            local GroupFrame = Instance.new("Frame")
            GroupFrame.Size = UDim2.new(1, 0, 0, 0) -- Auto Size
            GroupFrame.BackgroundColor3 = Themes.GroupDB
            GroupFrame.BorderSizePixel = 0
            GroupFrame.ClipsDescendants = true -- Fix animation overflow
            GroupFrame.Name = text
            GroupFrame.Parent = TabPage
            TabObj.Details[GroupFrame] = {}
            table.insert(TabObj.Groups,GroupFrame)
            if Window.Active == TabObj then applyFilter() end
            local GC = Instance.new("UICorner"); GC.CornerRadius = UDim.new(0, 8); GC.Parent = GroupFrame
            local GStroke = Instance.new("UIStroke"); GStroke.Color = Themes.Border; GStroke.Thickness = 1; GStroke.Transparency = 0; GStroke.Parent = GroupFrame
            
            local GTitle = Instance.new("TextLabel")
            GTitle.Text = text
            GTitle.Size = UDim2.new(1, -20, 0, 36)
            GTitle.Position = UDim2.new(0, 14, 0, 0)
            GTitle.BackgroundTransparency = 1
            GTitle.Font = Enum.Font.GothamBold
            GTitle.TextSize = 13
            GTitle.TextColor3 = Themes.Accent
            GTitle.TextXAlignment = Enum.TextXAlignment.Left
            GTitle.Parent = GroupFrame
            
            local Container = Instance.new("Frame")
            Container.Size = UDim2.new(1, -16, 0, 0)
            Container.Position = UDim2.new(0, 8, 0, 36)
            Container.BackgroundTransparency = 1
            Container.Parent = GroupFrame
            
            local GLayout = Instance.new("UIListLayout"); GLayout.Padding = UDim.new(0, 5); GLayout.Parent = Container; GLayout.SortOrder = Enum.SortOrder.LayoutOrder
            
            Runtime:Connect(GLayout:GetPropertyChangedSignal("AbsoluteContentSize"), function()
                local newHeight = GLayout.AbsoluteContentSize.Y
                Container.Size = UDim2.new(1, -16, 0, newHeight)
                GroupFrame.Size = UDim2.new(1,0,0,newHeight + 44)
            end)
            
            local GroupObj = {ConfigPrefix=text}

            -- Helper for Element Backgrounds
            local function CreateElementFrame(modName)
                local EFrame = Instance.new("Frame")
                EFrame.Size = UDim2.new(1, 0, 0, 42)
                EFrame.BackgroundColor3 = Themes.Element
                EFrame.Parent = Container
                local EC = Instance.new("UICorner"); EC.CornerRadius = UDim.new(0, 6); EC.Parent = EFrame
                if modName then
                    AttachSocketInteractions(EFrame, modName)
                end
                return EFrame
            end

            -- Criador de Hubs Secundários (Sub-Windows/Modais Arrastáveis com Engrenagem)
            local function CreateSubWindow(titleText)
                local SubWindowFrame = Instance.new("Frame")
                SubWindowFrame.Name = "SubHub_" .. titleText:gsub("%s+", "")
                table.insert(dialogs, SubWindowFrame)
                table.insert(TabObj.Details[GroupFrame], SubWindowFrame)
                center(SubWindowFrame,414,352)
                SubWindowFrame.BackgroundColor3 = Themes.Background
                SubWindowFrame.BorderSizePixel = 0
                SubWindowFrame.ZIndex = 80
                SubWindowFrame.Visible = false
                SubWindowFrame.Parent = ScreenGui

                local SubCorner = Instance.new("UICorner"); SubCorner.CornerRadius = UDim.new(0, 10); SubCorner.Parent = SubWindowFrame
                local SubStroke = Instance.new("UIStroke"); SubStroke.Color = Themes.Accent; SubStroke.Transparency = 0.4; SubStroke.Thickness = 1; SubStroke.Parent = SubWindowFrame

                -- Header do Hub Secundário
                local Header = Instance.new("Frame")
                Header.Size = UDim2.new(1, 0, 0, 40)
                Header.BackgroundColor3 = Themes.Sidebar
                Header.BorderSizePixel = 0
                Header.ZIndex = 81
                Header.Parent = SubWindowFrame

                MakeDraggable(Header, SubWindowFrame)
                local HeaderCorner = Instance.new("UICorner"); HeaderCorner.CornerRadius = UDim.new(0, 10); HeaderCorner.Parent = Header
                local HeaderFix = Instance.new("Frame"); HeaderFix.Size = UDim2.new(1, 0, 0, 10); HeaderFix.Position = UDim2.new(0, 0, 1, -10); HeaderFix.BackgroundColor3 = Themes.Sidebar; HeaderFix.BorderSizePixel = 0; HeaderFix.ZIndex = 81; HeaderFix.Parent = Header

                local GearIconHeader = Instance.new("ImageLabel")
                GearIconHeader.Size = UDim2.new(0, 18, 0, 18)
                GearIconHeader.Position = UDim2.new(0, 12, 0.5, -9)
                GearIconHeader.BackgroundTransparency = 1
                GearIconHeader.Image = "rbxassetid://6031280882"
                GearIconHeader.ImageColor3 = Themes.Accent
                GearIconHeader.ZIndex = 82
                GearIconHeader.Parent = Header

                local SubTitle = Instance.new("TextLabel")
                SubTitle.Text = titleText:gsub("^Configurações %- ", "")
                SubTitle.TextTruncate = Enum.TextTruncate.AtEnd
                SubTitle.Font = Enum.Font.GothamBold
                SubTitle.TextSize = 13
                SubTitle.TextColor3 = Themes.Text
                SubTitle.Size = UDim2.new(1, -75, 1, 0)
                SubTitle.Position = UDim2.new(0, 36, 0, 0)
                SubTitle.BackgroundTransparency = 1
                SubTitle.TextXAlignment = Enum.TextXAlignment.Left
                SubTitle.ZIndex = 82
                SubTitle.Parent = Header

                -- Botão X Vermelho de Fechar
                local CloseBtn = Instance.new("TextButton")
                CloseBtn.Text = "X"
                CloseBtn.Font = Enum.Font.GothamBold
                CloseBtn.TextSize = 12
                CloseBtn.TextColor3 = Color3.fromRGB(255, 80, 80)
                CloseBtn.BackgroundColor3 = Color3.fromRGB(55, 25, 30)
                CloseBtn.Size = UDim2.new(0, 24, 0, 24)
                CloseBtn.Position = UDim2.new(1, -32, 0.5, -12)
                CloseBtn.ZIndex = 83
                CloseBtn.Parent = Header
                local CBCorner = Instance.new("UICorner"); CBCorner.CornerRadius = UDim.new(0, 6); CBCorner.Parent = CloseBtn

                Runtime:Connect(CloseBtn.MouseButton1Click, function()
                    SubWindowFrame.Visible = false
                end)

                -- Container de Rolagem dos elementos
                local SubContent = Instance.new("ScrollingFrame")
                SubContent.Size = UDim2.new(1, -16, 1, -50)
                SubContent.Position = UDim2.new(0, 8, 0, 44)
                SubContent.BackgroundTransparency = 1
                SubContent.BorderSizePixel = 0
                SubContent.ScrollBarThickness = 2
                SubContent.ScrollBarImageColor3 = Themes.Accent
                SubContent.ZIndex = 81
                SubContent.Parent = SubWindowFrame

                local SubLayout = Instance.new("UIListLayout"); SubLayout.Padding = UDim.new(0, 6); SubLayout.SortOrder = Enum.SortOrder.LayoutOrder; SubLayout.Parent = SubContent
                local SubPad = Instance.new("UIPadding"); SubPad.PaddingTop = UDim.new(0, 4); SubPad.PaddingBottom = UDim.new(0, 8); SubPad.PaddingLeft = UDim.new(0, 4); SubPad.PaddingRight = UDim.new(0, 8); SubPad.Parent = SubContent

                Runtime:Connect(SubLayout:GetPropertyChangedSignal("AbsoluteContentSize"), function()
                    SubContent.CanvasSize = UDim2.new(0, 0, 0, SubLayout.AbsoluteContentSize.Y + 16)
                end)

                -- Construtor de Elementos do Sub-Hub
                local SubGroupObj = {}
                local function CreateSubElementFrame()
                    local SEFrame = Instance.new("Frame")
                    SEFrame.Size = UDim2.new(1, 0, 0, 42)
                    SEFrame.BackgroundColor3 = Themes.Element
                    SEFrame.ZIndex = 82
                    SEFrame.Parent = SubContent
                    local SEC = Instance.new("UICorner"); SEC.CornerRadius = UDim.new(0, 6); SEC.Parent = SEFrame
                    return SEFrame
                end

