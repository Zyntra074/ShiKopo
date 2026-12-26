    local function SaveFavoritesToFile()
        local ok,err=pcall(function()
            if writefile then
                if isfolder and makefolder and not isfolder("ShiKopo") then
                    makefolder("ShiKopo")
                end
                EnsureFavoritedOrder()
                local payload = {
                    Mods = getgenv().FavoritedMods or {},
                    Order = getgenv().FavoritedOrder or {}
                }
                local dataStr = game:GetService("HttpService"):JSONEncode(payload)
                writefile("ShiKopo/Favorites.json", dataStr)
            end
        end)
        if not ok then
            Runtime:Report("gravação de favoritos",err)
            Notify("Não foi possível salvar os favoritos.")
        end
    end

    local function LoadFavoritesFromFile()
        if not (isfile and readfile) then return end
        local ok,err=pcall(function()
            local path="ShiKopo/Favorites.json"
            if not isfile(path) then return end
            local raw=readfile(path)
            assert(#raw<=1024*1024,"Arquivo de favoritos muito grande")
            local data=game:GetService("HttpService"):JSONDecode(raw)
            assert(type(data)=="table","Favoritos inválidos")
            local mods,order=data,{}
            if data.Order~=nil or data.Mods~=nil then
                mods,order=data.Mods,data.Order
                assert(type(mods)=="table" and type(order)=="table","Estrutura de favoritos inválida")
            end
            local names,seen,sorted={},{},{}
            for name,enabled in pairs(mods) do
                assert(type(name)=="string" and type(enabled)=="boolean","Favorito inválido")
                if enabled then table.insert(names,name) end
            end
            for index,name in pairs(order) do
                assert(type(index)=="number" and index%1==0 and index>=1 and index<=#order and type(name)=="string","Ordem inválida")
            end
            for _,name in ipairs(order) do
                if mods[name] and not seen[name] then
                    table.insert(sorted,name)
                    seen[name]=true
                end
            end
            table.sort(names)
            for _,name in ipairs(names) do
                if not seen[name] then table.insert(sorted,name) end
            end
            getgenv().FavoritedMods,getgenv().FavoritedOrder=mods,sorted
        end)
        if not ok then
            getgenv().FavoritedMods,getgenv().FavoritedOrder={},{}
            Runtime:Report("leitura de favoritos",err)
            Notify("Favoritos inválidos. A lista abriu vazia.")
        end
    end

    LoadFavoritesFromFile()

    -- HUD Flutuante Redimensionável dos Mods Favoritos
    local FavHUDFrame = Instance.new("Frame")
    FavHUDFrame.Name = "ShiKopoFavHUD"
    FavHUDFrame.Size = UDim2.new(0, 320, 0, 240)
    FavHUDFrame.Position = UDim2.new(0.5, -160, 0.4, -120)
    FavHUDFrame.BackgroundColor3 = Themes.Background
    FavHUDFrame.BorderSizePixel = 0
    FavHUDFrame.Visible = false
    FavHUDFrame.Parent = ScreenGui

    local FavCorner = Instance.new("UICorner"); FavCorner.CornerRadius = UDim.new(0, 10); FavCorner.Parent = FavHUDFrame
    local FavStroke = Instance.new("UIStroke"); Style.paint(FavStroke,"Color","Border"); FavStroke.Thickness = 1; FavStroke.Transparency = 0.4; FavStroke.Parent = FavHUDFrame

    -- Header do HUD
    local FavHeader = Instance.new("Frame")
    FavHeader.Name = "Header"
    FavHeader.Size = UDim2.new(1, 0, 0, 36)
    FavHeader.BackgroundColor3 = Themes.Sidebar
    FavHeader.BorderSizePixel = 0
    FavHeader.ZIndex = 888881
    FavHeader.Parent = FavHUDFrame
    local FHC = Instance.new("UICorner"); FHC.CornerRadius = UDim.new(0, 10); FHC.Parent = FavHeader
    local FHF = Instance.new("Frame"); FHF.Size = UDim2.new(1, 0, 0, 10); FHF.Position = UDim2.new(0, 0, 1, -10); FHF.BackgroundColor3 = Themes.Sidebar; FHF.BorderSizePixel = 0; FHF.ZIndex = 888881; FHF.Parent = FavHeader

    MakeDraggable(FavHeader, FavHUDFrame)

    local FavTitle = Instance.new("TextLabel")
    FavTitle.Name = "Title"
    FavTitle.Text = "Favoritos"
    FavTitle.Font = Style.Font.Title
    FavTitle.TextSize = Style.Size.Body
    Style.paint(FavTitle,"TextColor3","Text")
    FavTitle.Size = UDim2.new(1,-94,1,0)
    FavTitle.Position = UDim2.new(0, 12, 0, 0)
    FavTitle.BackgroundTransparency = 1
    FavTitle.TextXAlignment = Enum.TextXAlignment.Left
    FavTitle.ZIndex = 888882
    FavTitle.Parent = FavHeader
    local badge = panel(FavHeader,"Badge",Themes.Selected,6)
    Style.paint(badge,"BackgroundColor3","Selected")
    badge.Size = UDim2.fromOffset(34,24)
    badge.Position = UDim2.new(1,-74,0,6)
    badge.ZIndex = FavTitle.ZIndex
    local amount = label(badge,"Count","0",Style.Size.Detail,Themes.Accent)
    Style.paint(amount,"TextColor3","Accent")
    amount.Size = UDim2.new(1,0,1,0)
    amount.TextXAlignment = Enum.TextXAlignment.Center

    -- Botão X de Fechar
    local FavCloseBtn = Instance.new("TextButton")
    FavCloseBtn.Text = "X"
    FavCloseBtn.Font = Style.Font.Title
    FavCloseBtn.TextSize = Style.Size.Detail
    FavCloseBtn.TextColor3 = Themes.TextDim
    FavCloseBtn.BackgroundColor3 = Themes.Field
    FavCloseBtn.Size = UDim2.fromOffset(24,24)
    FavCloseBtn.Position = UDim2.new(1,-32,0,6)
    FavCloseBtn.ZIndex = 888883
    FavCloseBtn.Parent = FavHeader
    Parts.feedback(FavCloseBtn)
    local FCC = Instance.new("UICorner"); FCC.CornerRadius = UDim.new(0,Style.Radius.Control); FCC.Parent = FavCloseBtn
    Runtime:Connect(FavCloseBtn.MouseButton1Click, function() FavHUDFrame.Visible = false end)

    -- Container de Rolagem dos Elementos Favoritados
    local FavContent = Instance.new("ScrollingFrame")
    FavContent.Size = UDim2.new(1, -16, 1, -62)
    FavContent.Position = UDim2.new(0, 8, 0, 40)
    FavContent.BackgroundTransparency = 1
    FavContent.BorderSizePixel = 0
    FavContent.ScrollBarThickness = 2
    Style.paint(FavContent,"ScrollBarImageColor3","Accent")
    FavContent.ZIndex = 888881
    FavContent.Parent = FavHUDFrame

    local FavLayout = Instance.new("UIListLayout"); FavLayout.Padding = UDim.new(0, 6); FavLayout.SortOrder = Enum.SortOrder.LayoutOrder; FavLayout.Parent = FavContent
    local FavPad = Instance.new("UIPadding"); FavPad.PaddingTop = UDim.new(0, 4); FavPad.PaddingBottom = UDim.new(0, 8); FavPad.PaddingLeft = UDim.new(0, 4); FavPad.PaddingRight = UDim.new(0, 8); FavPad.Parent = FavContent

    Runtime:Connect(FavLayout:GetPropertyChangedSignal("AbsoluteContentSize"), function()
        FavContent.CanvasSize = UDim2.new(0, 0, 0, FavLayout.AbsoluteContentSize.Y + 12)
    end)

    -- 2 Rabiscos // no canto inferior direito para redimensionar
    local ResizeGrip = Instance.new("TextButton")
    ResizeGrip.Text = "//"
    ResizeGrip.Font = Style.Font.Title
    ResizeGrip.TextSize = Style.Size.Detail
    Style.paint(ResizeGrip,"TextColor3","Accent")
    ResizeGrip.Size = UDim2.new(0, 20, 0, 20)
    ResizeGrip.Position = UDim2.new(1, -20, 1, -20)
    ResizeGrip.BackgroundTransparency = 1
    ResizeGrip.ZIndex = 888885
    ResizeGrip.Parent = FavHUDFrame

    -- Lógica de Redimensionamento ao arrastar os 2 rabiscos (ResizeGrip)
    local preferredSize = FavHUDFrame.Size
    local isResizing = false
    local startMousePos, startSize

    Runtime:Connect(ResizeGrip.InputBegan, function(input)
        if desk.accepts(FavHUDFrame,input) then
            desk.raise(FavHUDFrame)
            settle(FavHUDFrame)
            isResizing = true
            startMousePos = UserInputService:GetMouseLocation()
            startSize = FavHUDFrame.AbsoluteSize
        end
    end)

    Runtime:Connect(UserInputService.InputChanged, function(input)
        if isResizing and input.UserInputType == Enum.UserInputType.MouseMovement then
            local currentMouse = UserInputService:GetMouseLocation()
            local deltaX = currentMouse.X - startMousePos.X
            local deltaY = currentMouse.Y - startMousePos.Y

            local newW = math.max(294, startSize.X + deltaX)
            local newH = math.max(140, startSize.Y + deltaY)

            local w,h = viewport()
            local pos = FavHUDFrame.Position
            desk.moved[FavHUDFrame] = true
            FavHUDFrame.Size = UDim2.fromOffset(math.min(w-pos.X.Offset,newW), math.min(h-pos.Y.Offset,newH))
            preferredSize = FavHUDFrame.Size
        end
    end)

    -- Reordering uses the persisted indices, including unavailable entries.
    local reordering
    local function finishReorder()
        local item = reordering
        if not item then return end
        reordering = nil
        item.ZIndex = 888882
        local stroke = item:FindFirstChild("DragStroke")
        if stroke then stroke:Destroy() end
        SaveFavoritesToFile()
    end
    local function stopFavorites()
        isResizing = false
        finishReorder()
    end
    Runtime:Connect(UIS.WindowFocusReleased,stopFavorites)
    Runtime:Connect(FavHUDFrame:GetPropertyChangedSignal("Visible"),stopFavorites)
    Runtime:Connect(UIS.InputEnded,function(input)
        if input.UserInputType==Enum.UserInputType.MouseButton1 then stopFavorites() end
    end)
    Runtime:Connect(UIS.InputChanged,function(input)
        if not reordering or input.UserInputType~=Enum.UserInputType.MouseMovement then return end
        local pos = input.Position
        local start,size = FavContent.AbsolutePosition,FavContent.AbsoluteSize
        if size.X>0 and (pos.X<start.X or pos.X>start.X+size.X) then return end
        if size.Y>0 and (pos.Y<start.Y or pos.Y>start.Y+size.Y) then return end
        local rows = FavContent:GetChildren()
        for _,row in ipairs(rows) do
            if row:IsA("Frame") and row:FindFirstChild("ModNameVal") then
                local top = row.AbsolutePosition.Y
                if pos.Y>=top and pos.Y<top+row.AbsoluteSize.Y then
                    local from,to = reordering.LayoutOrder,row.LayoutOrder
                    if from==to then return end
                    local order = getgenv().FavoritedOrder
                    table.insert(order,to,table.remove(order,from))
                    local indices = {}
                    for i,name in ipairs(order) do indices[name] = i end
                    for _,item in ipairs(rows) do
                        local name = item:FindFirstChild("ModNameVal")
                        if name then item.LayoutOrder = indices[name.Value] end
                    end
                    return
                end
            end
        end
    end)

    getgenv().RegisteredSockets = {}

    local favoriteViews = {}

    -- Função para atualizar a lista do HUD Acesso Rápido (Favoritos) com suporte a Drag & Drop Reorder
    local function RefreshFavHUD()
        finishReorder()
        table.clear(favoriteViews)
        for _, c in pairs(FavContent:GetChildren()) do
            if c:IsA("Frame") or c:IsA("TextLabel") then c:Destroy() end
        end

        EnsureFavoritedOrder()

        local count = 0
        for idx, modName in ipairs(getgenv().FavoritedOrder or {}) do
            if getgenv().FavoritedMods[modName] and getgenv().RegisteredSockets[modName] then
                count = count + 1
                local desc = getgenv().RegisteredSockets[modName]

                local ItemFrame = Instance.new("Frame")
                ItemFrame.Name = "FavItem_" .. modName:gsub("%s+", "")
                ItemFrame.Size = UDim2.new(1, 0, 0, 36)
                ItemFrame.BackgroundColor3 = Themes.Element
                ItemFrame.ClipsDescendants = true
                ItemFrame.LayoutOrder = idx
                ItemFrame.ZIndex = 888882
                ItemFrame.Parent = FavContent
                local IFC = Instance.new("UICorner"); IFC.CornerRadius = UDim.new(0,Style.Radius.Control); IFC.Parent = ItemFrame

                local ModNameVal = Instance.new("StringValue")
                ModNameVal.Name = "ModNameVal"
                ModNameVal.Value = modName
                ModNameVal.Parent = ItemFrame

                -- Gatilho de Drag-to-Reorder na área de texto/título
                local DragHandle = Instance.new("TextButton")
                DragHandle.Size = UDim2.new(1, -120, 1, 0)
                DragHandle.Position = UDim2.new(0, 0, 0, 0)
                DragHandle.BackgroundTransparency = 1
                DragHandle.Text = ""
                DragHandle.ZIndex = 888883
                DragHandle.Parent = ItemFrame

                DragHandle.Name = "Reorder"
                Runtime:Connect(DragHandle.InputBegan,function(input)
                    if reordering or isResizing or not desk.accepts(FavHUDFrame,input) then return end
                    reordering = ItemFrame
                    ItemFrame.ZIndex = 888890
                    local stroke = Instance.new("UIStroke")
                    stroke.Name = "DragStroke"
                    Style.paint(stroke,"Color","Accent")
                    stroke.Thickness = 1.5
                    stroke.Parent = ItemFrame
                end)

                if desc and desc.type == "Toggle" then
                    local hasExtra = desc.extraBtnText and type(desc.extraBtnCallback) == "function"
                    local hasExtra2 = desc.extraBtn2Text and type(desc.extraBtn2Callback) == "function"

                    local ItemLab = Instance.new("TextLabel")
                    ItemLab.Text = modName
                    ItemLab.Position = UDim2.new(0, 10, 0, 0)
                    ItemLab.BackgroundTransparency = 1
                    ItemLab.Font = Style.Font.Control
                    ItemLab.TextColor3 = Themes.Text
                    ItemLab.TextSize = Style.Size.Detail
                    ItemLab.TextXAlignment = Enum.TextXAlignment.Left
                    ItemLab.TextTruncate = Enum.TextTruncate.AtEnd
                    ItemLab.ZIndex = 888883
                    ItemLab.Parent = ItemFrame

                    local currOffset = 44

                    -- Toggle Switch Principal
                    local TBtn = Instance.new("TextButton")
                    TBtn.Size = UDim2.new(0, 36, 0, 24)
                    TBtn.Position = UDim2.new(1, -currOffset, 0.5, -12)
                    local isCurrentlyOn = desc.get()
                    TBtn.Text = ""
                    TBtn.ZIndex = 888884
                    TBtn.Parent = ItemFrame

                    local drawSwitch = Parts.switch(TBtn,isCurrentlyOn)

                    favoriteViews[modName] = drawSwitch
                    Runtime:Connect(TBtn.MouseButton1Click, function()
                        desc.set(not desc.get())
                    end)

                    currOffset = currOffset + 10

                    if hasExtra then
                        currOffset = currOffset + 60
                        local ExtraBtn = Instance.new("TextButton")
                        ExtraBtn.Size = UDim2.new(0, 56, 0, 20)
                        ExtraBtn.Position = UDim2.new(1, -currOffset, 0.5, -10)
                        Style.paint(ExtraBtn,"BackgroundColor3","Field")
                        Style.caption(ExtraBtn,desc.extraBtnText)
                        ExtraBtn.Font = Style.Font.Control
                        ExtraBtn.TextColor3 = Themes.White
                        ExtraBtn.TextSize = Style.Size.Micro
                        ExtraBtn.ZIndex = 888884
                        ExtraBtn.Parent = ItemFrame
                        Parts.feedback(ExtraBtn,"action")
                        local EBC = Instance.new("UICorner"); EBC.CornerRadius = UDim.new(0, 5); EBC.Parent = ExtraBtn

                        Runtime:Connect(ExtraBtn.MouseButton1Click, function()
                            pcall(desc.extraBtnCallback)
                        end)
                        currOffset = currOffset + 6
                    end

                    if hasExtra2 then
                        currOffset = currOffset + 70
                        local ExtraBtn2 = Instance.new("TextButton")
                        ExtraBtn2.Size = UDim2.new(0, 66, 0, 20)
                        ExtraBtn2.Position = UDim2.new(1, -currOffset, 0.5, -10)
                        ExtraBtn2.BackgroundColor3 = Themes.Field
                        Style.caption(ExtraBtn2,desc.extraBtn2Text)
                        ExtraBtn2.Font = Style.Font.Control
                        Style.paint(ExtraBtn2,"TextColor3","Text")
                        ExtraBtn2.TextSize = Style.Size.Micro
                        ExtraBtn2.ZIndex = 888884
                        ExtraBtn2.Parent = ItemFrame
                        Parts.feedback(ExtraBtn2)
                        local EBC2 = Instance.new("UICorner"); EBC2.CornerRadius = UDim.new(0, 5); EBC2.Parent = ExtraBtn2

                        Runtime:Connect(ExtraBtn2.MouseButton1Click, function()
                            pcall(desc.extraBtn2Callback, ExtraBtn2)
                        end)
                    end
                    local reserved = currOffset+4
                    DragHandle.Size = UDim2.new(1,-reserved,1,0)
                    ItemLab.Size = UDim2.new(1,-reserved-10,1,0)
                else
                    -- Fallback genérico para soquetes simples
                    local ItemLab = Instance.new("TextLabel")
                    ItemLab.Text = modName
                    ItemLab.Size = UDim2.new(1, -20, 1, 0)
                    ItemLab.TextTruncate = Enum.TextTruncate.AtEnd
                    ItemLab.Position = UDim2.new(0, 10, 0, 0)
                    ItemLab.BackgroundTransparency = 1
                    ItemLab.Font = Style.Font.Control
                    ItemLab.TextColor3 = Themes.Text
                    ItemLab.TextSize = Style.Size.Detail
                    ItemLab.TextXAlignment = Enum.TextXAlignment.Left
                    ItemLab.ZIndex = 888883
                    ItemLab.Parent = ItemFrame
                end
            end
        end

        amount.Text = tostring(count)
        if count == 0 then
            local EmptyLab = Instance.new("TextLabel")
            EmptyLab.Text = "Nenhum favorito ainda\nClique com o botão direito no nome de um interruptor e selecione a estrela."
            EmptyLab.Size = UDim2.new(1, 0, 0, 80)
            EmptyLab.BackgroundTransparency = 1
            EmptyLab.Font = Style.Font.Body
            EmptyLab.TextColor3 = Themes.TextDim
            EmptyLab.TextSize = Style.Size.Detail
            EmptyLab.TextWrapped = true
            EmptyLab.ZIndex = 888882
            EmptyLab.Parent = FavContent
        end
    end

    function Window:ToggleFavHUD()
        FavHUDFrame.Visible = not FavHUDFrame.Visible
        if FavHUDFrame.Visible then
            RefreshFavHUD()
        end
    end
    getgenv().ToggleFavHUD = function() Window:ToggleFavHUD() end

    -- Menu de Contexto de Botão Direito (Favoritar)
    local ContextMenuFrame = Instance.new("Frame")
    ContextMenuFrame.Name = "ShiKopoContextMenu"
    ContextMenuFrame.Size = UDim2.new(0, 160, 0, 42)
    ContextMenuFrame.BackgroundColor3 = Themes.GroupDB
    ContextMenuFrame.BorderSizePixel = 0
    ContextMenuFrame.ZIndex = 90
    ContextMenuFrame.Visible = false
    pop(ContextMenuFrame,0.94,slide)
    ContextMenuFrame.Parent = ScreenGui

    local ContextCorner = Instance.new("UICorner"); ContextCorner.CornerRadius = UDim.new(0,Style.Radius.Panel); ContextCorner.Parent = ContextMenuFrame
    local ContextStroke = Instance.new("UIStroke"); Style.paint(ContextStroke,"Color","Border"); ContextStroke.Thickness = 1; ContextStroke.Transparency = 0.4; ContextStroke.Parent = ContextMenuFrame

    local ContextLab = Instance.new("TextLabel")
    ContextLab.Text = "Favoritar"
    ContextLab.Size = UDim2.new(0, 95, 1, 0)
    ContextLab.Position = UDim2.new(0, 12, 0, 0)
    ContextLab.BackgroundTransparency = 1
    ContextLab.Font = Style.Font.Title
    ContextLab.TextColor3 = Themes.Text
    ContextLab.TextSize = Style.Size.Body
    ContextLab.TextXAlignment = Enum.TextXAlignment.Left
    ContextLab.ZIndex = 999991
    ContextLab.Parent = ContextMenuFrame

    local StarBtn = Instance.new("TextButton")
    local starSize,starInset = 36,4
    StarBtn.Size = UDim2.fromOffset(starSize,starSize)
    StarBtn.Position = UDim2.new(1,-starSize-starInset,0.5,-starSize/2)
    StarBtn.AutoButtonColor = false
    StarBtn.BorderSizePixel = 0
    StarBtn.BackgroundColor3 = Themes.Background
    StarBtn.BackgroundTransparency = 1
    StarBtn.Text = "★"
    StarBtn.Font = Style.Font.Title
    StarBtn.TextSize = 18
    StarBtn.TextColor3 = Themes.TextDim -- Estrelinha cinza por padrão!
    StarBtn.ZIndex = 999991
    StarBtn.Parent = ContextMenuFrame

    local currentSocketModName = nil
    local starCorner = Instance.new("UICorner")
    starCorner.CornerRadius = UDim.new(0,Style.Radius.Panel)
    starCorner.Parent = StarBtn
    local highlight
    local function shade(alpha)
        if highlight then highlight:Cancel() end
        highlight = TweenService:Create(StarBtn,Style.Motion,{BackgroundTransparency=alpha})
        highlight:Play()
    end
    Runtime:Connect(StarBtn.MouseEnter,function() shade(0.25) end)
    Runtime:Connect(StarBtn.MouseLeave,function() shade(1) end)
    Runtime:Connect(StarBtn.MouseButton1Down,function() shade(0) end)
    Runtime:Connect(StarBtn.MouseButton1Up,function() shade(0.25) end)
    Runtime:Connect(ContextMenuFrame:GetPropertyChangedSignal("Visible"),function()
        if not ContextMenuFrame.Visible then
            if highlight then highlight:Cancel() end
            StarBtn.BackgroundTransparency = 1
        end
    end)

    Runtime:Connect(StarBtn.MouseButton1Click, function()
        if currentSocketModName then
            ContextMenuFrame.Visible = false
            local isFav = not (getgenv().FavoritedMods[currentSocketModName] or false)
            getgenv().FavoritedMods[currentSocketModName] = isFav
            
            StarBtn.TextColor3 = isFav and Themes.Favorite or Themes.TextDim
            SaveFavoritesToFile()
            if FavHUDFrame.Visible then RefreshFavHUD() end

            game:GetService("StarterGui"):SetCore("SendNotification", {
                Title = "ShiKopo",
                Text = isFav and ("★ " .. currentSocketModName .. " favoritado!") or ("☆ " .. currentSocketModName .. " removido dos favoritos!"),
                Duration = 2
            })
        end
    end)

    -- The desktop ignores the top inset. Use screen pixels for placement
    -- and reserve the full hit area throughout the opening animation.
    local function placeContextMenu()
        local cursor = UserInputService:GetMouseLocation()
        local _,height = viewport()
        local size = ContextMenuFrame.Size
        local gap = 6
        local x = cursor.X - (size.X.Offset-starInset-starSize/2)
        local y = cursor.Y + gap
        if y+size.Y.Offset>height then y = cursor.Y-gap-size.Y.Offset end
        contain(ContextMenuFrame,x,y)
    end

    Runtime:Connect(UserInputService.InputBegan,function(input)
        if not ContextMenuFrame.Visible then return end
        local kind = input.UserInputType
        if kind~=Enum.UserInputType.MouseButton1 and kind~=Enum.UserInputType.MouseButton2 then return end
        local cursor = UserInputService:GetMouseLocation()
        local pos,size = ContextMenuFrame.Position,ContextMenuFrame.Size
        local x,y = cursor.X-pos.X.Offset,cursor.Y-pos.Y.Offset
        if x<0 or y<0 or x>=size.X.Offset or y>=size.Y.Offset then
            ContextMenuFrame.Visible = false
        end
    end)

    local function AttachSocketInteractions(EFrame, modName)
        local SocketTrigger = Instance.new("TextButton")
        SocketTrigger.Name = "FavoriteTarget"
        SocketTrigger.Size = UDim2.new(1, 0, 1, 0)
        SocketTrigger.BackgroundTransparency = 1
        SocketTrigger.Text = ""
        SocketTrigger.ZIndex = 81
        SocketTrigger.Parent = EFrame

        Runtime:Connect(SocketTrigger.MouseEnter, function()
            pcall(function()
                game:GetService("Players").LocalPlayer:GetMouse().Icon = "rbxasset://textures/Cursors/KeyboardMouse/ArrowFarCursor.png"
            end)
        end)

        Runtime:Connect(SocketTrigger.MouseLeave, function()
            pcall(function()
                game:GetService("Players").LocalPlayer:GetMouse().Icon = ""
            end)
        end)

        Runtime:Connect(SocketTrigger.MouseButton2Click, function()
            currentSocketModName = modName or "Mod"
            local isFav = getgenv().FavoritedMods[currentSocketModName] or false
            StarBtn.TextColor3 = isFav and Themes.Favorite or Themes.TextDim

            placeContextMenu()
            ContextMenuFrame.Visible = true
        end)
    end

