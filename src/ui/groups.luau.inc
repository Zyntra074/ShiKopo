    local accents = {
        ["á"]="a",["à"]="a",["ã"]="a",["â"]="a",["Á"]="a",["À"]="a",["Ã"]="a",["Â"]="a",
        ["é"]="e",["ê"]="e",["É"]="e",["Ê"]="e",["í"]="i",["Í"]="i",["ó"]="o",["Ó"]="o",
        ["õ"]="o",["Õ"]="o",["ô"]="o",["Ô"]="o",["ú"]="u",["Ú"]="u",["ç"]="c",["Ç"]="c",
    }
    local function normalize(value)
        return (value:lower():gsub(utf8.charpattern,accents))
    end

    local Search = {}
    do
        local results = Instance.new("ScrollingFrame")
        results.Name = "Results"
        results.Position = UDim2.fromOffset(0,36)
        results.Size = UDim2.new(1,0,1,-36)
        results.BackgroundColor3 = Color3.fromRGB(0,0,0)
        results.BorderSizePixel = 0
        results.ScrollBarThickness = 4
        Style.paint(results,"ScrollBarImageColor3","Accent")
        results.Visible = false
        results.Parent = Main
        empty.Parent = results
        local exit = Instance.new("TextButton")
        exit.Name = "ExitSearch"
        exit.Text = "×"
        exit.Size = UDim2.fromOffset(24,24)
        exit.Position = UDim2.new(1,-64,0,6)
        exit.Font = Style.Font.Control
        exit.TextSize = 17
        Style.paint(exit,"TextColor3","Text")
        exit.BackgroundTransparency = 1
        exit.Visible = false
        exit.Parent = Main
        local entries,hits = {},{}
        local aliases = {
            TP="teleporte teleport", Voo="voar fly", AutoShot="disparo automatico",
            ["Anti-AFK"]="inatividade", ["Auto Click"]="clique automatico",
            Desempenho="performance fps", ["Aparência"]="cores",
            ["Minimapa (Radar)"]="mapa mira orientação direção",
            ["ESP Jogadores"]="outline barquinho",
        }
        local function clean(text)
            return (normalize(text):gsub("[^a-z0-9]+"," "):match("^%s*(.-)%s*$"))
        end
        local function words(root)
            local parts = {}
            for _,node in ipairs(root:GetDescendants()) do
                if node:IsA("TextLabel") or node:IsA("TextButton") then
                    table.insert(parts,node.Text)
                    if originalLabels[node] then table.insert(parts,originalLabels[node]) end
                end
            end
            return clean(table.concat(parts," "))
        end
        function Search.register(tab,group,title,container,fit)
            local page = label(group,"Origin",tab.Btn.Name,Style.Size.Detail,Themes.TextDim)
            page.TextXAlignment = Enum.TextXAlignment.Right
            page.Position = UDim2.new(1,-104,0,0)
            page.Size = UDim2.fromOffset(94,Style.Gap.Header)
            page.Visible = false
            local entry = {group=group,tab=tab,page=page,container=container,fit=fit,
                name=clean(title.Text),order=#entries+1,rows={},dialogs={}}
            table.insert(entries,entry)
            return entry
        end
        local function index(entry)
            if entry.fields then return end
            local group = entry.group
            local fields = {entry.name,group.Name,aliases[group.Name] or ""}
            for _,detail in ipairs(entry.tab.Details[group]) do
                if not entry.dialogs[detail] then table.insert(fields,words(detail)) end
            end
            entry.category = clean(table.concat(fields," "))
            entry.fields = clean(entry.page.Text.." "..entry.category)
            for _,row in ipairs(entry.container:GetChildren()) do
                if row:IsA("Frame") then
                    local text = words(row)
                    for dialog,parent in pairs(entry.dialogs) do
                        if parent==row then text = text.." "..words(dialog) end
                    end
                    table.insert(entry.rows,{node=row,text=text})
                end
            end
        end
        local function matches(text,terms)
            for _,term in ipairs(terms) do
                if not text:find(term,1,true) then return false end
            end
            return true
        end
        -- One substitution, insertion, deletion or adjacent transposition.
        local function closeWord(a,b)
            if math.abs(#a-#b)>1 then return false end
            if #a>#b then a,b=b,a end
            local i=1
            while i<=#a and a:byte(i)==b:byte(i) do i+=1 end
            if #a<#b then return a:sub(i)==b:sub(i+1) end
            return a:sub(i+1)==b:sub(i+1) or
                (a:byte(i)==b:byte(i+1) and a:byte(i+1)==b:byte(i) and a:sub(i+2)==b:sub(i+2))
        end
        local function near(text,term)
            for word in text:gmatch("%S+") do
                if closeWord(word,term) then return true end
            end
            return false
        end
        function Search.layout()
            local y = 8
            for _,entry in ipairs(hits) do
                local group = entry.group
                group.Position = UDim2.fromOffset(10,y)
                group.Size = UDim2.new(1,-22,0,group.Size.Y.Offset)
                y += group.Size.Y.Offset+6
            end
            results.CanvasSize = UDim2.fromOffset(0,y)
        end
        local scroll = {}
        local function restore()
            local previous = hits
            hits = {}
            for _,entry in ipairs(previous) do
                entry.page.Visible = false
                entry.group.Parent = entry.tab.Page
                for _,row in ipairs(entry.rows) do row.node.Visible = row.visible end
                entry.fit()
            end
        end
        function Search.close()
            if not results.Visible then return end
            Parts.stopInteraction()
            Drawer.close()
            showDialog(nil)
            results.Visible,exit.Visible = false,false
            empty.Visible = false
            restore()
            for tab,position in pairs(scroll) do
                tab.Layout()
                tab.Page.CanvasPosition = position
            end
            table.clear(scroll)
            TabContainer.Visible,Pages.Visible,SnowContainer.Visible = true,true,true
            filter.Size = UDim2.fromOffset(124,24)
            if filter:IsFocused() then filter:ReleaseFocus() end
            filter.Text = ""
        end
        local function update()
            local raw = filter.Text
            if not results.Visible and raw=="" and not filter:IsFocused() then return end
            if not Main.Visible then return end
            Parts.stopInteraction()
            Drawer.close()
            showDialog(nil)
            ContextMenuFrame.Visible = false
            if not results.Visible then
                for _,tab in ipairs(Window.Tabs) do scroll[tab] = tab.Page.CanvasPosition end
            end
            TabContainer.Visible,Pages.Visible,SnowContainer.Visible = false,false,false
            results.Visible,exit.Visible = true,true
            filter.Size = UDim2.fromOffset(100,24)
            restore()
            local query = clean(raw)
            local terms = {}
            for term in query:gmatch("%S+") do table.insert(terms,term) end
            local compact = query:gsub(" ","")
            if query~="" then
                for _,entry in ipairs(entries) do
                    index(entry)
                    local exact = entry.name:gsub(" ","")==compact or clean(entry.page.Text)==query
                    local whole = exact or matches(entry.fields,terms) or entry.category:gsub(" ",""):find(compact,1,true)
                    local found = false
                    for _,row in ipairs(entry.rows) do
                        row.visible = row.node.Visible
                        row.show = row.visible and (whole or matches(entry.fields.." "..row.text,terms))
                        found = found or row.show
                    end
                    if found or whole then
                        entry.rank = exact and 1 or entry.name:find(query,1,true)==1 and 2 or whole and 3 or 4
                        table.insert(hits,entry)
                    end
                end
            end
            -- Preserve precise short queries such as TP and only relax an empty result.
            if #hits==0 and #terms==1 and #query>=5 and #query<=32 then
                for _,entry in ipairs(entries) do
                    local whole = near(entry.fields,query)
                    local found = false
                    for _,row in ipairs(entry.rows) do
                        row.show = row.visible and (whole or near(row.text,query))
                        found = found or row.show
                    end
                    if found then
                        entry.rank = whole and 5 or 6
                        table.insert(hits,entry)
                    end
                end
            end
            table.sort(hits,function(a,b)
                if a.rank==b.rank then return a.order<b.order end
                return a.rank<b.rank
            end)
            for _,entry in ipairs(hits) do
                entry.group.Parent = results
                entry.page.Visible = true
                for _,row in ipairs(entry.rows) do row.node.Visible = row.show end
                entry.fit()
            end
            Search.layout()
            results.CanvasPosition = Vector2.new(0,0)
            empty.Visible = #hits==0 and raw:find("%S")~=nil
        end
        function Search.owns(group) return group.Parent==results end
        Runtime:Connect(exit.MouseButton1Click,Search.close)
        Runtime:Connect(filter.Focused,function() if not results.Visible then update() end end)
        Runtime:Connect(filter.FocusLost,function() if not filter.Text:find("%S") then Search.close() end end)
        Runtime:Connect(filter:GetPropertyChangedSignal("Text"),update)
        Runtime:Connect(Main:GetPropertyChangedSignal("Visible"),function() if not Main.Visible then Search.close() end end)
    end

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
        Local={{1,1,7,7,2},{10,1,7,7,2},{1,10,7,7,2},{10,10,7,7,2}},
        Configs={{1,2,16,2},{1,8,16,2},{1,14,16,2},{4,0,4,6},{10,6,4,6},{4,12,4,6}},
    }
    local function strokePath(parent,points,thickness)
        for i=3,#points,2 do
            local x,y = points[i-2],points[i-1]
            local dx,dy = points[i]-x,points[i+1]-y
            local part = panel(parent,"Segment",Themes.TextDim,1)
            part.AnchorPoint = Vector2.new(0.5,0.5)
            part.Position = UDim2.fromOffset(x+dx/2,y+dy/2)
            part.Size = UDim2.fromOffset(math.sqrt(dx*dx+dy*dy)+0.8,thickness)
            part.Rotation = math.deg(math.atan2(dy,dx))
        end
    end

    local function iconToggle(parent,name,width,initial,callback)
        local button = Instance.new("TextButton")
        button.Name,button.Text = name,""
        button.Size = UDim2.fromOffset(width,22)
        button.AutoButtonColor,button.BorderSizePixel = false,0
        button.Parent = parent
        Instance.new("UICorner",button).CornerRadius = UDim.new(0,5)
        local boat = name=="Outline"
        local ring
        if boat then
            strokePath(button,{2,9,7,16,21,16,26,9,14,12,2,9},1.5)
            strokePath(button,{9,10.5,15,4,19,10.5},1.5)
            strokePath(button,{15,4,14,12},1.3)
        else
            local circle = panel(button,"Ring",Themes.Background,7)
            circle.Position,circle.Size = UDim2.fromOffset(5,5),UDim2.fromOffset(12,12)
            circle.BackgroundTransparency = 1
            ring = Instance.new("UIStroke",circle)
            ring.Thickness = 2
            local dot = panel(button,"Center",Themes.TextDim,2)
            dot.Position,dot.Size = UDim2.fromOffset(9,9),UDim2.fromOffset(4,4)
            for _,p in ipairs({{2,11,5,11},{17,11,20,11},{11,2,11,5},{11,17,11,20}}) do
                strokePath(button,p,2)
            end
        end
        local active,hover = initial==true,false
        local function paint()
            local role = active and (boat and "Accent" or "Danger") or hover and "Text" or "TextDim"
            Style.paint(button,"BackgroundColor3",active and (boat and "Selected" or "DangerSurface") or "Hover")
            button.BackgroundTransparency = (active or hover) and 0 or 1
            for _,part in ipairs(button:GetChildren()) do
                if part:IsA("Frame") and part.Name~="Ring" then Style.paint(part,"BackgroundColor3",role) end
            end
            if ring then Style.paint(ring,"Color",role) end
        end
        local function set(value)
            local nextValue = value==true
            local ok,err = Runtime:Try("interface",callback,nextValue)
            if not ok then return false,err end
            active = nextValue
            paint()
            if boat and favoriteViews[name] then favoriteViews[name](active) end
        end
        Runtime:Connect(button.MouseEnter,function() hover=true paint() end)
        Runtime:Connect(button.MouseLeave,function() hover=false paint() end)
        Runtime:Connect(button.MouseButton1Click,function() set(not active) end)
        paint()
        return {Frame=button,Get=function() return active end,Set=set}
    end

    -- Uma única metade espelhada nos dois eixos. A cobertura parcial suaviza
    -- as bordas em 18 px sem juntar segmentos rotacionados no centro.
    local function visualEye(icon)
        for row=0,5 do
            local y = row+0.5
            local keys = {NumberSequenceKeypoint.new(0,1)}
            for column=0,17 do
                local x = math.abs(column-8.5)
                local edge = 5.8*(1-(x/9)^2)
                local radius = math.sqrt(x*x+y*y)
                local lid = math.clamp(0.5+edge-y,0,1)
                local iris = math.clamp(radius-3.5,0,1)
                local pupil = math.clamp(2.6-radius,0,1)
                local coverage = lid*math.max(iris,pupil)
                table.insert(keys,NumberSequenceKeypoint.new((column+0.5)/18,1-coverage))
            end
            table.insert(keys,NumberSequenceKeypoint.new(1,1))
            local mask = NumberSequence.new(keys)
            for _,top in ipairs({8-row,9+row}) do
                local band = panel(icon,"Lid",Themes.TextDim)
                band.Position,band.Size = UDim2.fromOffset(0,top),UDim2.fromOffset(18,1)
                Instance.new("UIGradient",band).Transparency = mask
            end
        end
    end

    local function drawIcon(parent,name)
        local icon = panel(parent,"Index",Themes.Element)
        icon.BackgroundTransparency = 1
        icon.Size = UDim2.fromOffset(18,18)
        icon.Position = UDim2.new(0,-31,0.5,-9)
        if name=="Visual" then
            visualEye(icon)
            return icon
        end
        for _,p in ipairs(icons[name] or icons.Local) do
            local part = panel(icon,"Segment",Themes.TextDim,p[5] or 1)
            part.Position = UDim2.fromOffset(p[1],p[2])
            part.Size = UDim2.fromOffset(p[3],p[4])
            part.Rotation = p[6] or 0
        end
        return icon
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
                if group.Visible and not Search.owns(group) then sides[TabObj.Columns[group]] = true end
            end
            local split = sides[1] and sides[2]
            local left,rightInset = 2,10
            local margins = left+rightInset
            local halfOffset = (margins+gap)/2
            local nextY = {2,2}
            for _,group in ipairs(TabObj.Groups) do
                if group.Visible and not Search.owns(group) then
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
            Search.close()
            TabObj.Layout()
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
                Drawer.attach(owner.frame,owner.title,GroupFrame,owner.figure)
                table.insert(TabObj.Details[owner.frame],GroupFrame)
            else
                GroupFrame.Parent = TabPage
                TabObj.Details[GroupFrame] = {}
                TabObj.Columns[GroupFrame] = column or 1
                table.insert(TabObj.Groups,GroupFrame)
                TabObj.Layout()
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
                if owner or Search.owns(GroupFrame) then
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
                if Search.owns(GroupFrame) then Search.layout() elseif not owner then TabObj.Layout() end
            end
            if not owner then Runtime:Connect(GLayout:GetPropertyChangedSignal("AbsoluteContentSize"),fitGroup) end

            local entry = not owner and Search.register(TabObj,GroupFrame,GTitle,Container,fitGroup)
            local GroupObj = {ConfigPrefix=owner and owner.frame.Name or text}
            function GroupObj:OutlineButton(callback)
                local control = iconToggle(GroupFrame,"Outline",28,false,callback)
                AttachSocketInteractions(GTitle,"Outline")
                -- Mesmo centro horizontal do switch ESP, inclusive ao redimensionar.
                control.Frame.Position = UDim2.new(1,-39,0,0)
                GTitle.Size = UDim2.new(1,-52,0,Style.Gap.Header)
                entry.page.Position = UDim2.new(1,-138,0,0)
                env.RegisteredSockets.Outline = {type="Toggle",text="Outline",get=control.Get,set=control.Set}
                return control
            end
            function GroupObj:Lists(heading,figure)
                return TabObj:Group(heading,nil,{frame=GroupFrame,title=GTitle,figure=figure})
            end

            -- Helper for Element Backgrounds
            local function CreateElementFrame(modName)
                local EFrame = Instance.new("Frame")
                EFrame.Size = UDim2.new(1, 0, 0, 30)
                EFrame.BackgroundTransparency = 1
                EFrame.Parent = Container
                if entry then entry.last = EFrame end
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

            function GroupObj:FigurePreview()
                local row = CreateElementFrame()
                row.Name = "Silhouette"
                row.Size = UDim2.new(1,0,0,200)
                local summary = Instance.new("TextLabel")
                summary.Name = "Summary"
                summary.Size = UDim2.new(1,0,0,34)
                summary.Position = UDim2.fromOffset(0,166)
                summary.Font,summary.TextSize = Style.Font.Body,12
                summary.BackgroundTransparency = 1
                Style.paint(summary,"TextColor3","TextDim")
                summary.Parent = row
                local rects = {
                    ["Cabeça"]={-14,4,28,28},["Torso"]={-26,37,52,64},
                    ["Braço direito"]={-52,37,21,49},["Braço esquerdo"]={31,37,21,49},
                    ["Perna direita"]={-26,106,24,55},["Perna esquerda"]={2,106,24,55}
                }
                local regions = {}
                local function refresh()
                    local count = 0
                    for _,name in ipairs(AimbotCore:GetBodyPartNames()) do
                        local selected = AimbotCore:IsBodyPartSelected(name)
                        local item = regions[name]
                        if selected then count += 1 end
                        Style.paint(item.Button,"BackgroundColor3",selected and "Accent" or "Field")
                        item.Outline.Transparency = selected and 1 or 0
                    end
                    local status
                    if count==0 then
                        status = "Nenhuma parte marcada"
                    elseif getgenv().RandomParts then
                        status = string.format("%.2f%% por parte",100/count):gsub("%.00%%","%%"):gsub("%.",",")
                    else
                        status = count==1 and "1 parte marcada" or count.." partes marcadas"
                    end
                    summary.Text = status
                end
                for _,name in ipairs(AimbotCore:GetBodyPartNames()) do
                    local partName = name
                    local rect = rects[partName]
                    local part = Instance.new("TextButton")
                    part.Name,part.Text = partName,""
                    part.Size = UDim2.fromOffset(rect[3],rect[4])
                    part.Position = UDim2.new(0.5,rect[1],0,rect[2])
                    part.BorderSizePixel,part.AutoButtonColor = 0,false
                    Instance.new("UICorner",part).CornerRadius = UDim.new(0,4)
                    local outline = Instance.new("UIStroke",part)
                    outline.ApplyStrokeMode = Enum.ApplyStrokeMode.Border
                    Style.paint(outline,"Color","TextDim")
                    regions[partName] = {Button=part,Outline=outline}
                    Runtime:Connect(part.MouseEnter,function() outline.Transparency=0; outline.Thickness=2 end)
                    Runtime:Connect(part.MouseLeave,function() outline.Thickness=1; refresh() end)
                    Runtime:Connect(part.MouseButton1Click,function()
                        AimbotCore:SetBodyPartEnabled(partName,not AimbotCore:IsBodyPartSelected(partName))
                        refresh()
                    end)
                    part.Parent = row
                end
                refresh()
                return {
                    Frame=row,
                    Refresh=refresh,
                    Get=function() return AimbotCore:GetBodyParts() end,
                    Set=function(value)
                        if not AimbotCore:SetBodyParts(value) then return false end
                        refresh()
                        return true
                    end,
                    Validate=function(value) return AimbotCore:ValidateBodyParts(value) end
                }
            end

            -- Criador de Hubs Secundários (Sub-Windows/Modais Arrastáveis com Engrenagem)
            local function CreateSubWindow(titleText)
                local SubWindowFrame = Instance.new("Frame")
                SubWindowFrame.Name = "SubHub_" .. titleText:gsub("%s+", "")
                if entry then entry.dialogs[SubWindowFrame] = entry.last end
                table.insert(dialogs, SubWindowFrame)
                table.insert(TabObj.Details[GroupFrame], SubWindowFrame)
                layoutDialog(SubWindowFrame)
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
                function SubGroupObj:SetTitle(title)
                    SubTitle.Text = title
                end
                function SubGroupObj:SetWidth(width)
                    dialogWidths[SubWindowFrame] = width
                    layoutDialog(SubWindowFrame)
                end
                local function CreateSubElementFrame()
                    local SEFrame = Instance.new("Frame")
                    SEFrame.Size = UDim2.new(1, 0, 0, 32)
                    SEFrame.BackgroundTransparency = 1
                    SEFrame.ZIndex = 82
                    SEFrame.Parent = SubContent
                    local SEC = Instance.new("UICorner"); SEC.CornerRadius = UDim.new(0,Style.Radius.Control); SEC.Parent = SEFrame
                    return SEFrame
                end

