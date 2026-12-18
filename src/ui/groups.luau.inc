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
                    if (item:IsA("TextLabel") or item:IsA("TextButton")) and
                        (normalize(item.Text):find(query,1,true) or
                        (originalLabels[item] and normalize(originalLabels[item]):find(query,1,true))) then
                        visible = true
                        break
                    end
                end
            end
            if not visible and group.Visible then
                Drawer.close(group)
                for _,dialog in ipairs(tab.Details[group]) do
                    if dialog.Parent==ScreenGui then dialog.Visible=false end
                end
            end
            group.Visible = visible
            if visible then found = found+1 end
        end
        tab.Layout()
        empty.Visible = found == 0
        tab.Page.CanvasPosition = Vector2.new(0,0)
    end
    Runtime:Connect(filter:GetPropertyChangedSignal("Text"), applyFilter)

    -- O tamanho real de UIListLayout pode mudar depois da criação dos itens.
    local function watchList(list, layout)
        list.ScrollBarThickness = 4
        Style.paint(list,"ScrollBarImageColor3","Accent")
        local function resize()
            list.CanvasSize = UDim2.fromOffset(0,layout.AbsoluteContentSize.Y+10)
        end
        Runtime:Connect(layout:GetPropertyChangedSignal("AbsoluteContentSize"),resize)
        resize()
    end

    local function fitDropdown(button)
        button.TextTruncate = Enum.TextTruncate.AtEnd
        local inset = Instance.new("UIPadding")
        inset.PaddingRight = UDim.new(0,20)
        inset.Parent = button
    end

    local function multiSelect(IFrame,text,getOptionsFunc,onAdd,onRemove)
        IFrame.ClipsDescendants = true
        local title = label(IFrame,"Title",text,Style.Size.Detail,Themes.Text)
        Style.caption(title,text)
        title.Font = Style.Font.Body
        title.Font = Style.Font.Control
        title.Position = UDim2.fromOffset(8,0)
        title.Size = UDim2.new(1,-16,0,18)
        local field = Instance.new("TextButton")
        field.Size = UDim2.new(1,-12,0,24)
        field.Position = UDim2.fromOffset(6,18)
        field.BackgroundColor3 = Themes.Field
        field.Font = Style.Font.Body
        field.TextSize = Style.Size.Detail
        field.TextXAlignment = Enum.TextXAlignment.Left
        fitDropdown(field)
        field.Parent = IFrame
        local corner = Instance.new("UICorner")
        corner.CornerRadius = UDim.new(0,4)
        corner.Parent = field

        local menu = Instance.new("ScrollingFrame")
        menu.Position = UDim2.fromOffset(6,46)
        menu.BackgroundColor3 = Themes.Field
        menu.BorderSizePixel = 0
        menu.Visible = false
        menu.Parent = IFrame
        local layout = Instance.new("UIListLayout")
        layout.SortOrder = Enum.SortOrder.LayoutOrder
        layout.Padding = UDim.new(0,2)
        layout.Parent = menu
        local pad = Instance.new("UIPadding")
        pad.PaddingLeft = UDim.new(0,4)
        pad.PaddingTop = UDim.new(0,4)
        pad.Parent = menu
        watchList(menu,layout)
        local decorate = Parts.dropdown(field,menu,nil,true)
        local addedItems,rows = {},{}
        local hint = label(menu,"Empty","Sem opções disponíveis",Style.Size.Detail,Themes.TextDim)
        hint.Size = UDim2.new(1,-10,0,24)

        local function refresh()
            local n = #addedItems
            local summary = n==0 and "Selecionar..." or addedItems[n]
            if n>1 then summary = "("..n..") "..summary end
            field.Text = "   "..summary
            if not menu.Visible then
                IFrame.Size = UDim2.new(1,0,0,46)
                return
            end
            local order = {}
            local function include(name)
                if order[name] then return end
                order[name] = #order+1
                table.insert(order,name)
            end
            for _,name in ipairs(getOptionsFunc()) do include(name) end
            -- Saved entries remain removable even when their source has disappeared.
            for _,name in ipairs(addedItems) do include(name) end
            for name,row in pairs(rows) do
                if not order[name] then
                    rows[name] = nil
                    row:Destroy()
                end
            end
            for index,name in ipairs(order) do
                local row = rows[name]
                if not row then
                    row = Instance.new("TextButton")
                    row.Size = UDim2.new(1,-12,0,24)
                    row.Text = name
                    row.Font = Style.Font.Control
                    row.TextSize = Style.Size.Detail
                    row.TextTruncate = Enum.TextTruncate.AtEnd
                    row.TextXAlignment = Enum.TextXAlignment.Left
                    row.Parent = menu
                    decorate(row)
                    rows[name] = row
                    Runtime:Connect(row.MouseButton1Click,function()
                        local pos = table.find(addedItems,name)
                        if pos then
                            table.remove(addedItems,pos)
                            Runtime:Try("lista",onRemove,name)
                        elseif not table.find(getOptionsFunc(),name) then
                            Notify("A opção não está mais disponível.")
                        elseif #addedItems>=100 then
                            Notify("Limite de 100 itens selecionados.")
                            return
                        else
                            table.insert(addedItems,name)
                            Runtime:Try("lista",onAdd,name)
                            menu.CanvasPosition = Vector2.new(0,0)
                        end
                        refresh()
                    end)
                end
                local pos = table.find(addedItems,name)
                row.LayoutOrder = pos and -pos or index
                row.SelectionMark.Visible = pos~=nil
            end
            hint.Visible = #order==0
            local height = math.min(138,math.max(1,#order)*26+8)
            menu.Size = UDim2.new(1,-12,0,height)
            IFrame.Size = UDim2.new(1,0,0,50+height)
        end
        Runtime:Connect(field.MouseButton1Click,function()
            menu.Visible = not menu.Visible
            menu.CanvasPosition = Vector2.new(0,0)
            refresh()
        end)
        refresh()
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
                refresh()
            end
        }
        return control
    end

    -- Segments in an 18 px square, independent of remote assets and glyph support.
    -- Each segment stores x, y, width, height, optional radius and rotation.
    local icons = {
        Combate={{8,0,2,6},{8,12,2,6},{0,8,6,2},{12,8,6,2},{8,8,2,2}},
        User={{6,1,6,6,3},{2,9,14,7,4}},
        Visual={{1,4,7,2,1,-35},{10,4,7,2,1,35},{1,12,7,2,1,35},{10,12,7,2,1,-35},{6,6,6,6,3}},
        Local={{1,1,7,7,2},{10,1,7,7,2},{1,10,7,7,2},{10,10,7,7,2}},
        Configs={{1,2,16,2},{1,8,16,2},{1,14,16,2},{4,0,4,6},{10,6,4,6},{4,12,4,6}},
    }
    local function drawIcon(parent,name)
        local icon = panel(parent,"Index",Themes.Element)
        icon.BackgroundTransparency = 1
        icon.Size = UDim2.fromOffset(18,18)
        icon.Position = UDim2.new(0,-31,0.5,-9)
        local pupil
        for index,p in ipairs(icons[name] or icons.Local) do
            local part = panel(icon,"Segment",Themes.TextDim,p[5] or 1)
            part.Position = UDim2.fromOffset(p[1],p[2])
            part.Size = UDim2.fromOffset(p[3],p[4])
            part.Rotation = p[6] or 0
            if name=="Visual" and index==5 then pupil=part end
        end
        return icon,pupil
    end

    function Window:Tab(name)
        local TabBtn = Instance.new("TextButton")
        TabBtn.Name = name
        TabBtn.Text = name
        local slot = #Window.Tabs
        TabBtn.Position = UDim2.new(slot/5,0,0,0)
        TabBtn.Size = UDim2.new(0.2,-4,0,28)
        TabBtn.TextSize = Style.Size.Caption
        TabBtn.BorderSizePixel = 0
        TabBtn.BackgroundTransparency = 1
        TabBtn.TextColor3 = Themes.TextDim
        TabBtn.TextXAlignment = Enum.TextXAlignment.Left
        TabBtn.Font = Style.Font.Control
        Style.paint(TabBtn,"BackgroundColor3","Selected")
        TabBtn.Parent = TabContainer
        local pad = Instance.new("UIPadding")
        pad.PaddingLeft = UDim.new(0,28)
        pad.Parent = TabBtn
        local index = drawIcon(TabBtn,name)
        index.Position = UDim2.new(0,-24,0.5,-9)
        TabBtn.AutoButtonColor = false
        local function hover(active)
            if Window.Active and Window.Active.Btn == TabBtn then return end
            Style.paint(TabBtn,"BackgroundColor3",active and "Hover" or "Selected")
            TabBtn.BackgroundTransparency = active and 0 or 1
            TabBtn.TextColor3 = active and Themes.Text or Themes.TextDim
        end
        Runtime:Connect(TabBtn.MouseEnter,function() hover(true) end)
        Runtime:Connect(TabBtn.MouseLeave,function() hover(false) end)
        local line = panel(TabBtn,"Indicator",Themes.Accent,2)
        Style.paint(line,"BackgroundColor3","Accent")
        line.Visible = false
        line.Size = UDim2.new(1,18,0,1)
        line.Position = UDim2.new(0,-23,1,-2)
        local TabCorner = Instance.new("UICorner")
        TabCorner.CornerRadius = UDim.new(0,Style.Radius.Panel)
        TabCorner.Parent = TabBtn

        local TabPage = Instance.new("ScrollingFrame")
        TabPage.Size = UDim2.new(1, -10, 1, -10) -- Margin Right and Bottom fixed
        TabPage.Position = UDim2.new(0, 5, 0, 0) -- Margin Left
        TabPage.BackgroundTransparency = 1
        TabPage.BorderSizePixel = 0
        TabPage.ScrollBarThickness = 4
        Style.paint(TabPage,"ScrollBarImageColor3","Accent")
        TabPage.Visible = false
        TabPage.Name = name
        TabPage.Parent = Pages
        
        local TabObj = {Details={}, Btn=TabBtn, Page=TabPage, Index=index, Line=line, Groups={}, Columns={}}
        -- Keep each group on its assigned side as controls grow. Both sides scroll together.
        function TabObj.Layout()
            local gap = Style.Gap.Section
            local sides = {}
            for _,group in ipairs(TabObj.Groups) do
                if group.Visible then sides[TabObj.Columns[group]] = true end
            end
            local split = sides[1] and sides[2]
            local left,rightInset = 2,10
            local margins = left+rightInset
            local halfOffset = (margins+gap)/2
            local nextY = {2,2}
            for _,group in ipairs(TabObj.Groups) do
                if group.Visible then
                    local column = split and TabObj.Columns[group] or 1
                    local right = column==2
                    group.Position = UDim2.new(right and 0.5 or 0,right and left+gap-halfOffset or left,0,nextY[column])
                    group.Size = UDim2.new(split and 0.5 or 1,split and -halfOffset or -margins,0,group.Size.Y.Offset)
                    nextY[column] += group.Size.Y.Offset+gap
                end
            end
            local contentHeight = math.max(nextY[1],nextY[2])
            TabPage.CanvasSize = UDim2.fromOffset(0,contentHeight)
        end
        table.insert(Window.Tabs,TabObj)
        local function selectTab()
            Parts.stopInteraction()
            showDialog(nil)
            ContextMenuFrame.Visible = false
            Drawer.close()
            local previous = Window.Active
            Window.Active = TabObj
            Window.UpdateSettings()
            for _,t in ipairs(Window.Tabs) do
                local selected = t == TabObj
                if not selected then settle(t.Page) end
                t.Page.Visible = selected
                t.Btn.BackgroundTransparency = 1
                t.Btn.TextColor3 = selected and Themes.Text or Themes.TextDim
                Style.paint(t.Btn,"BackgroundColor3","Selected")
                for _,part in ipairs(t.Index:GetChildren()) do
                    Style.paint(part,"BackgroundColor3",selected and "Accent" or "TextDim")
                end
                t.Line.Visible = selected
                if selected then
                    t.Line.Size = UDim2.fromOffset(0,1)
                    TweenService:Create(t.Line,Style.Motion,{Size=UDim2.new(1,18,0,1)}):Play()
                end
            end
            filter.Text = ""
            applyFilter()
            if ready and previous and previous~=TabObj then
                settle(TabPage)
                local dx = table.find(Window.Tabs,previous)<table.find(Window.Tabs,TabObj) and 12 or -12
                local rest = TabPage.Position
                enter(TabPage,TabPage,"Position",rest+UDim2.fromOffset(dx,0),rest,slide)
            end
        end
        TabObj.Select = selectTab
        Runtime:Connect(TabBtn.MouseButton1Click, selectTab)
        if #Window.Tabs == 1 then selectTab() end

        -- Group Logic
        function TabObj:Group(text,column,owner)
            local GroupFrame = Instance.new("Frame")
            GroupFrame.Size = UDim2.new(1, 0, 0, 0) -- Auto Size
            GroupFrame.BackgroundColor3 = Themes.GroupDB
            GroupFrame.BorderSizePixel = 0
            GroupFrame.ClipsDescendants = true -- Fix animation overflow
            GroupFrame.Name = text
            if owner then
                Drawer.attach(owner.frame,owner.title,GroupFrame,drawIcon)
                table.insert(TabObj.Details[owner.frame],GroupFrame)
            else
                GroupFrame.Parent = TabPage
                TabObj.Details[GroupFrame] = {}
                TabObj.Columns[GroupFrame] = column or 1
                table.insert(TabObj.Groups,GroupFrame)
                if Window.Active == TabObj then applyFilter() else TabObj.Layout() end
            end
            local GC = Instance.new("UICorner"); GC.CornerRadius = UDim.new(0,Style.Radius.Panel); GC.Parent = GroupFrame
            
            local GTitle = Instance.new("TextLabel")
            Style.caption(GTitle,text)
            GTitle.Size = UDim2.new(1, -32, 0, Style.Gap.Header)
            GTitle.Position = UDim2.fromOffset(10,0)
            GTitle.BackgroundTransparency = 1
            GTitle.Font = Style.Font.Title
            GTitle.TextSize = Style.Size.Body
            GTitle.TextColor3 = Themes.Text
            GTitle.TextXAlignment = Enum.TextXAlignment.Left
            GTitle.Parent = GroupFrame
            
            local Container = Instance.new("Frame")
            Container.Size = UDim2.new(1, -2*Style.Gap.Inset, 0, 0)
            Container.Position = UDim2.new(0, Style.Gap.Inset, 0, Style.Gap.Header)
            Container.BackgroundTransparency = 1
            Container.Parent = GroupFrame
            
            local GLayout = Instance.new("UIListLayout"); GLayout.Padding = UDim.new(0, Style.Gap.Row); GLayout.Parent = Container; GLayout.SortOrder = Enum.SortOrder.LayoutOrder
            
            local function fitGroup()
                local newHeight = GLayout.AbsoluteContentSize.Y
                if owner then
                    newHeight = 0
                    for _,row in ipairs(Container:GetChildren()) do
                        if row:IsA("Frame") and row.Visible then
                            newHeight += row.Size.Y.Offset+Style.Gap.Row
                        end
                    end
                end
                Container.Size = UDim2.new(1, -2*Style.Gap.Inset, 0, newHeight)
                local width = GroupFrame.Size.X
                GroupFrame.Size = UDim2.new(width.Scale,width.Offset,0,newHeight + Style.Gap.Header + Style.Gap.Inset)
                if not owner then TabObj.Layout() end
            end
            if not owner then Runtime:Connect(GLayout:GetPropertyChangedSignal("AbsoluteContentSize"),fitGroup) end

            local GroupObj = {ConfigPrefix=owner and owner.frame.Name or text}
            function GroupObj:Lists(heading)
                return TabObj:Group(heading,nil,{frame=GroupFrame,title=GTitle})
            end

            -- Helper for Element Backgrounds
            local function CreateElementFrame(modName)
                local EFrame = Instance.new("Frame")
                EFrame.Size = UDim2.new(1, 0, 0, 30)
                EFrame.BackgroundTransparency = 1
                EFrame.Parent = Container
                if owner then
                    Runtime:Connect(EFrame:GetPropertyChangedSignal("Size"),fitGroup)
                    fitGroup()
                end
                local EC = Instance.new("UICorner"); EC.CornerRadius = UDim.new(0,Style.Radius.Control); EC.Parent = EFrame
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
                SubWindowFrame.Visible = false
                SubWindowFrame.Parent = ScreenGui

                local SubCorner = Instance.new("UICorner"); SubCorner.CornerRadius = UDim.new(0, 10); SubCorner.Parent = SubWindowFrame
                local SubStroke = Instance.new("UIStroke"); Style.paint(SubStroke,"Color","Border"); SubStroke.Transparency = 0.4; SubStroke.Thickness = 1; SubStroke.Parent = SubWindowFrame

                -- Header do Hub Secundário
                local Header = Instance.new("Frame")
                Header.Name = "Header"
                Header.Size = UDim2.new(1, 0, 0, 40)
                Header.BackgroundColor3 = Themes.Sidebar
                Header.BorderSizePixel = 0
                Header.ZIndex = 81
                Header.Parent = SubWindowFrame

                MakeDraggable(Header, SubWindowFrame)
                Runtime:Connect(SubWindowFrame:GetPropertyChangedSignal("Visible"),Parts.stopInteraction)
                local HeaderCorner = Instance.new("UICorner"); HeaderCorner.CornerRadius = UDim.new(0, 10); HeaderCorner.Parent = Header
                local HeaderFix = Instance.new("Frame"); HeaderFix.Size = UDim2.new(1, 0, 0, 10); HeaderFix.Position = UDim2.new(0, 0, 1, -10); HeaderFix.BackgroundColor3 = Themes.Sidebar; HeaderFix.BorderSizePixel = 0; HeaderFix.ZIndex = 81; HeaderFix.Parent = Header

                local GearIconHeader = Instance.new("ImageLabel")
                GearIconHeader.Size = UDim2.new(0, 18, 0, 18)
                GearIconHeader.Position = UDim2.new(0, 12, 0.5, -9)
                GearIconHeader.BackgroundTransparency = 1
                GearIconHeader.Image = "rbxassetid://6031280882"
                Style.paint(GearIconHeader,"ImageColor3","TextDim")
                GearIconHeader.ZIndex = 82
                GearIconHeader.Parent = Header

                local SubTitle = Instance.new("TextLabel")
                SubTitle.Text = titleText:gsub("^Configurações %- ", "")
                SubTitle.TextTruncate = Enum.TextTruncate.AtEnd
                SubTitle.Font = Style.Font.Title
                SubTitle.TextSize = Style.Size.Body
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
                CloseBtn.Font = Style.Font.Title
                CloseBtn.TextSize = Style.Size.Detail
                CloseBtn.TextColor3 = Themes.TextDim
                CloseBtn.BackgroundColor3 = Themes.Field
                Parts.feedback(CloseBtn)
                CloseBtn.Size = UDim2.new(0, 24, 0, 24)
                CloseBtn.Position = UDim2.new(1, -32, 0.5, -12)
                CloseBtn.ZIndex = 83
                CloseBtn.Parent = Header
                local CBCorner = Instance.new("UICorner"); CBCorner.CornerRadius = UDim.new(0,Style.Radius.Control); CBCorner.Parent = CloseBtn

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
                Style.paint(SubContent,"ScrollBarImageColor3","Accent")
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
                    SEFrame.Size = UDim2.new(1, 0, 0, 32)
                    SEFrame.BackgroundTransparency = 1
                    SEFrame.ZIndex = 82
                    SEFrame.Parent = SubContent
                    local SEC = Instance.new("UICorner"); SEC.CornerRadius = UDim.new(0,Style.Radius.Control); SEC.Parent = SEFrame
                    return SEFrame
                end

