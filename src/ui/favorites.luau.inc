    local function SaveFavoritesToFile()
        pcall(function()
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
    end

    local function LoadFavoritesFromFile()
        pcall(function()
            if isfile and readfile and isfile("ShiKopo/Favorites.json") then
                local dataStr = readfile("ShiKopo/Favorites.json")
                local decoded = game:GetService("HttpService"):JSONDecode(dataStr)
                if type(decoded) == "table" then
                    if decoded.Order and type(decoded.Order) == "table" then
                        getgenv().FavoritedOrder = decoded.Order
                        getgenv().FavoritedMods = decoded.Mods or {}
                    else
                        getgenv().FavoritedMods = decoded
                        getgenv().FavoritedOrder = {}
                        for k, v in pairs(decoded) do
                            if v then table.insert(getgenv().FavoritedOrder, k) end
                        end
                    end
                end
            end
        end)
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
    local FavStroke = Instance.new("UIStroke"); Style.paint(FavStroke,"Color","Accent"); FavStroke.Thickness = 1; FavStroke.Transparency = 0.4; FavStroke.Parent = FavHUDFrame

    -- Header do HUD
    local FavHeader = Instance.new("Frame")
    FavHeader.Size = UDim2.new(1, 0, 0, 36)
    FavHeader.BackgroundColor3 = Themes.Sidebar
    FavHeader.BorderSizePixel = 0
    FavHeader.ZIndex = 888881
    FavHeader.Parent = FavHUDFrame
    local FHC = Instance.new("UICorner"); FHC.CornerRadius = UDim.new(0, 10); FHC.Parent = FavHeader
    local FHF = Instance.new("Frame"); FHF.Size = UDim2.new(1, 0, 0, 10); FHF.Position = UDim2.new(0, 0, 1, -10); FHF.BackgroundColor3 = Themes.Sidebar; FHF.BorderSizePixel = 0; FHF.ZIndex = 888881; FHF.Parent = FavHeader

    MakeDraggable(FavHeader, FavHUDFrame)

    local FavTitle = Instance.new("TextLabel")
    FavTitle.Text = "★ Acesso Rápido (Favoritos)"
    FavTitle.Font = Style.Font.Title
    FavTitle.TextSize = Style.Size.Body
    Style.paint(FavTitle,"TextColor3","Accent")
    FavTitle.Size = UDim2.new(1, -50, 1, 0)
    FavTitle.Position = UDim2.new(0, 12, 0, 0)
    FavTitle.BackgroundTransparency = 1
    FavTitle.TextXAlignment = Enum.TextXAlignment.Left
    FavTitle.ZIndex = 888882
    FavTitle.Parent = FavHeader

    -- Botão X de Fechar
    local FavCloseBtn = Instance.new("TextButton")
    FavCloseBtn.Text = "X"
    FavCloseBtn.Font = Style.Font.Title
    FavCloseBtn.TextSize = Style.Size.Detail
    FavCloseBtn.TextColor3 = Themes.Danger
    FavCloseBtn.BackgroundColor3 = Themes.DangerSurface
    FavCloseBtn.Size = UDim2.new(0, 22, 0, 22)
    FavCloseBtn.Position = UDim2.new(1, -28, 0.5, -11)
    FavCloseBtn.ZIndex = 888883
    FavCloseBtn.Parent = FavHeader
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
    local isResizing = false
    local startMousePos, startSize

    Runtime:Connect(ResizeGrip.InputBegan, function(input)
        if input.UserInputType == Enum.UserInputType.MouseButton1 then
            desk.raise(FavHUDFrame)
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
        end
    end)

    Runtime:Connect(UserInputService.InputEnded, function(input)
        if input.UserInputType == Enum.UserInputType.MouseButton1 then
            isResizing = false
        end
    end)

    Runtime:Connect(UIS.WindowFocusReleased,function() isResizing = false end)
    Runtime:Connect(FavHUDFrame:GetPropertyChangedSignal("Visible"),function() isResizing = false end)

    getgenv().RegisteredSockets = {}

    local favoriteViews = {}

    -- Função para atualizar a lista do HUD Acesso Rápido (Favoritos) com suporte a Drag & Drop Reorder
    local function RefreshFavHUD()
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

                local isReordering = false
                local dragConn, endConn
                Runtime:Once(ItemFrame.Destroying,function()
                    isReordering=false
                    Runtime:Disconnect(dragConn)
                    Runtime:Disconnect(endConn)
                end)

                Runtime:Connect(DragHandle.InputBegan, function(input)
                    if input.UserInputType == Enum.UserInputType.MouseButton1 then
                        isReordering = true
                        ItemFrame.ZIndex = 888890
                        local stroke = Instance.new("UIStroke"); stroke.Name = "DragStroke"; Style.paint(stroke,"Color","Accent"); stroke.Thickness = 1.5; stroke.Parent = ItemFrame
                        
                        dragConn = Runtime:Connect(UserInputService.InputChanged, function(mInput)
                            if isReordering and mInput.UserInputType == Enum.UserInputType.MouseMovement then
                                local mouseY = mInput.Position.Y
                                local allFrames = {}
                                for _, child in ipairs(FavContent:GetChildren()) do
                                    if child:IsA("Frame") and child:FindFirstChild("ModNameVal") then
                                        table.insert(allFrames, child)
                                    end
                                end
                                table.sort(allFrames, function(a, b) return a.LayoutOrder < b.LayoutOrder end)

                                for currentPos, childFrame in ipairs(allFrames) do
                                    local topY = childFrame.AbsolutePosition.Y
                                    local meY = childFrame.AbsoluteSize.Y
                                    if mouseY >= topY and mouseY <= (topY + meY) then
                                        local oldPos = ItemFrame.LayoutOrder
                                        if oldPos ~= currentPos then
                                            local movedMod = table.remove(getgenv().FavoritedOrder, oldPos)
                                            table.insert(getgenv().FavoritedOrder, currentPos, movedMod)

                                            for newIdx, nameInOrd in ipairs(getgenv().FavoritedOrder) do
                                                for _, f in ipairs(allFrames) do
                                                    if f.ModNameVal.Value == nameInOrd then
                                                        f.LayoutOrder = newIdx
                                                    end
                                                end
                                            end
                                        end
                                        break
                                    end
                                end
                            end
                        end)
                    end
                end)

                endConn=Runtime:Connect(UserInputService.InputEnded, function(input)
                    if input.UserInputType == Enum.UserInputType.MouseButton1 then
                        if isReordering then
                            isReordering = false
                            ItemFrame.ZIndex = 888882
                            if ItemFrame:FindFirstChild("DragStroke") then ItemFrame.DragStroke:Destroy() end
                            if dragConn then Runtime:Disconnect(dragConn); dragConn = nil end
                            SaveFavoritesToFile()
                        end
                    end
                end)

                if desc and desc.type == "Toggle" then
                    local hasExtra = desc.extraBtnText and type(desc.extraBtnCallback) == "function"
                    local hasExtra2 = desc.extraBtn2Text and type(desc.extraBtn2Callback) == "function"

                    local rightWidth = 46
                    if hasExtra then rightWidth = rightWidth + 66 end
                    if hasExtra2 then rightWidth = rightWidth + 76 end

                    local ItemLab = Instance.new("TextLabel")
                    ItemLab.Text = modName
                    DragHandle.Size = UDim2.new(1,-rightWidth,1,0)
                    ItemLab.Size = UDim2.new(1, -(rightWidth + 10), 1, 0)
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
                    Style.paint(TBtn,"BackgroundColor3",isCurrentlyOn and "Action" or "Track")
                    TBtn.Text = ""
                    TBtn.ZIndex = 888884
                    TBtn.Parent = ItemFrame
                    local TBC = Instance.new("UICorner"); TBC.CornerRadius = UDim.new(1, 0); TBC.Parent = TBtn

                    local circle = Instance.new("Frame")
                    circle.Size = UDim2.new(0, 14, 0, 14)
                    circle.Position = isCurrentlyOn and UDim2.new(1, -19, 0.5, -7) or UDim2.new(0, 5, 0.5, -7)
                    circle.BackgroundColor3 = Themes.White
                    circle.ZIndex = 888885
                    circle.Parent = TBtn
                    local CC = Instance.new("UICorner"); CC.CornerRadius = UDim.new(1, 0); CC.Parent = circle

                    favoriteViews[modName] = function(state)
                        circle.Position = state and UDim2.new(1,-19,0.5,-7) or UDim2.new(0,5,0.5,-7)
                        Style.paint(TBtn,"BackgroundColor3",state and "Action" or "Track")
                    end
                    Runtime:Connect(TBtn.MouseButton1Click, function()
                        desc.set(not desc.get())
                    end)

                    currOffset = currOffset + 10

                    if hasExtra then
                        currOffset = currOffset + 60
                        local ExtraBtn = Instance.new("TextButton")
                        ExtraBtn.Size = UDim2.new(0, 56, 0, 20)
                        ExtraBtn.Position = UDim2.new(1, -currOffset, 0.5, -10)
                        Style.paint(ExtraBtn,"BackgroundColor3","Action")
                        ExtraBtn.Text = desc.extraBtnText
                        ExtraBtn.Font = Style.Font.Title
                        ExtraBtn.TextColor3 = Themes.White
                        ExtraBtn.TextSize = Style.Size.Micro
                        ExtraBtn.ZIndex = 888884
                        ExtraBtn.Parent = ItemFrame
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
                        ExtraBtn2.Text = desc.extraBtn2Text
                        ExtraBtn2.Font = Style.Font.Title
                        Style.paint(ExtraBtn2,"TextColor3","Accent")
                        ExtraBtn2.TextSize = Style.Size.Micro
                        ExtraBtn2.ZIndex = 888884
                        ExtraBtn2.Parent = ItemFrame
                        local EBC2 = Instance.new("UICorner"); EBC2.CornerRadius = UDim.new(0, 5); EBC2.Parent = ExtraBtn2
                        local EBS2 = Instance.new("UIStroke"); Style.paint(EBS2,"Color","Accent"); EBS2.Thickness = 1; EBS2.Transparency = 0.6; EBS2.Parent = ExtraBtn2

                        Runtime:Connect(ExtraBtn2.MouseButton1Click, function()
                            pcall(desc.extraBtn2Callback, ExtraBtn2)
                        end)
                    end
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

        if count == 0 then
            local EmptyLab = Instance.new("TextLabel")
            EmptyLab.Text = "Nenhum mod favoritado ainda!\n(Clique com o Botão Direito em qualquer mod para favoritar)"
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
    ContextMenuFrame.Parent = ScreenGui

    local ContextCorner = Instance.new("UICorner"); ContextCorner.CornerRadius = UDim.new(0,Style.Radius.Panel); ContextCorner.Parent = ContextMenuFrame
    local ContextStroke = Instance.new("UIStroke"); Style.paint(ContextStroke,"Color","Accent"); ContextStroke.Thickness = 1; ContextStroke.Transparency = 0.4; ContextStroke.Parent = ContextMenuFrame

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
    StarBtn.Size = UDim2.new(0, 26, 0, 26)
    StarBtn.Position = UDim2.new(1, -34, 0.5, -13)
    StarBtn.BackgroundTransparency = 1
    StarBtn.Text = "★"
    StarBtn.Font = Style.Font.Title
    StarBtn.TextSize = 18
    StarBtn.TextColor3 = Themes.TextDim -- Estrelinha cinza por padrão!
    StarBtn.ZIndex = 999991
    StarBtn.Parent = ContextMenuFrame

    local currentSocketModName = nil
    local isHoveringMenu = false

    Runtime:Connect(ContextMenuFrame.MouseEnter, function()
        isHoveringMenu = true
    end)

    Runtime:Connect(ContextMenuFrame.MouseLeave, function()
        isHoveringMenu = false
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

    -- Fechar o menu de contexto APENAS se o usuário clicar FORA da aba (seja dentro do HUB ou na tela do jogo)
    Runtime:Connect(UserInputService.InputBegan, function(input, gpe)
        if ContextMenuFrame.Visible then
            if input.UserInputType == Enum.UserInputType.MouseButton1 or input.UserInputType == Enum.UserInputType.MouseButton2 then
                if not isHoveringMenu then
                    ContextMenuFrame.Visible = false
                end
            end
        end
    end)

    local function AttachSocketInteractions(EFrame, modName)
        local SocketTrigger = Instance.new("TextButton")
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

            local mousePos = UserInputService:GetMouseLocation()
            local origin = ScreenGui.AbsolutePosition
            contain(ContextMenuFrame, mousePos.X-origin.X+5, mousePos.Y-origin.Y-20)
            ContextMenuFrame.Visible = true
        end)
    end

