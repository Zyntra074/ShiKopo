function VoidLib:CreateWindow()
    if game:GetService("CoreGui"):FindFirstChild("ShiKopoGui") then game:GetService("CoreGui").ShiKopoGui:Destroy() end

    local ScreenGui = Runtime:Own(Instance.new("ScreenGui"))
    ScreenGui.Name = "ShiKopoGui"
    Runtime.Gui=ScreenGui
    ScreenGui.Parent = game:GetService("CoreGui")
    if getgenv().MinimapEnabled then MinimapCore:SetEnabled(true) end
    ScreenGui.ZIndexBehavior = Enum.ZIndexBehavior.Sibling
    ScreenGui.DisplayOrder = 999999
    ScreenGui.ResetOnSpawn = false
    
    local UIS = game:GetService("UserInputService")
    local isMobile = UIS.TouchEnabled

    local function viewport()
        local size = ScreenGui.AbsoluteSize
        if size.X < 240 or size.Y < 150 then
            local camera = workspace.CurrentCamera
            size = camera and camera.ViewportSize or Vector2.new(800,600)
        end
        return size.X, size.Y
    end

    local function contain(frame, x, y)
        local w,h = viewport()
        local width,height = frame.Size.X.Offset,frame.Size.Y.Offset
        frame.Position = UDim2.fromOffset(math.clamp(x,0,math.max(0,w-width)), math.clamp(y,0,math.max(0,h-height)))
    end

    local function center(frame, width, height)
        local w,h = viewport()
        width,height = math.min(w-16,width),math.min(h-16,height)
        frame.Size = UDim2.fromOffset(width,height)
        contain(frame, math.floor((w-width)/2), math.floor((h-height)/2))
    end

    local function panel(parent, name, color, radius)
        local frame = Instance.new("Frame")
        frame.Name = name
        frame.BorderSizePixel = 0
        frame.BackgroundColor3 = color
        frame.Parent = parent
        if radius then
            local corner = Instance.new("UICorner")
            corner.CornerRadius = UDim.new(0,radius)
            corner.Parent = frame
        end
        return frame
    end

    local function label(parent, name, text, size, color)
        local item = Instance.new("TextLabel")
        item.Name = name
        item.Text = text
        item.Font = Enum.Font.GothamBold
        item.TextSize = size
        item.TextColor3 = color
        item.TextXAlignment = Enum.TextXAlignment.Left
        item.BackgroundTransparency = 1
        item.TextTruncate = Enum.TextTruncate.AtEnd
        item.Parent = parent
        return item
    end

    local dialogs = {}
    local function showDialog(selected)
        for _,dialog in ipairs(dialogs) do
            dialog.Visible = dialog == selected and not dialog.Visible
        end
    end

    -- Mobile & Desktop Draggable Helper com Trava Única de Arraste por Header/Barra
    local function MakeDraggable(dragHandle, targetFrame)
        targetFrame = targetFrame or dragHandle
        local dragging, dragInput, dragStart, startPos
        
        Runtime:Connect(dragHandle.InputBegan, function(input)
            if input.UserInputType == Enum.UserInputType.MouseButton1 or input.UserInputType == Enum.UserInputType.Touch then
                if getgenv().CurrentlyDraggingObj == nil or getgenv().CurrentlyDraggingObj == targetFrame then
                    getgenv().CurrentlyDraggingObj = targetFrame
                    dragging = true
                    dragStart = input.Position
                    startPos = targetFrame.Position
                    
                    local conn
                    conn = Runtime:Connect(input.Changed, function()
                        if input.UserInputState == Enum.UserInputState.End then
                            dragging = false
                            if getgenv().CurrentlyDraggingObj == targetFrame then
                                getgenv().CurrentlyDraggingObj = nil
                            end
                            if conn then Runtime:Disconnect(conn) end
                        end
                    end)
                end
            end
        end)
        
        Runtime:Connect(dragHandle.InputChanged, function(input)
            if input.UserInputType == Enum.UserInputType.MouseMovement or input.UserInputType == Enum.UserInputType.Touch then
                dragInput = input
            end
        end)
        
        Runtime:Connect(UIS.InputChanged, function(input)
            if input == dragInput and dragging and getgenv().CurrentlyDraggingObj == targetFrame then
                local delta = input.Position - dragStart
                local w,h = viewport()
                contain(targetFrame, w*startPos.X.Scale + startPos.X.Offset + delta.X,
                    h*startPos.Y.Scale + startPos.Y.Offset + delta.Y)
            end
        end)

        Runtime:Connect(UIS.InputEnded, function(input)
            if input.UserInputType == Enum.UserInputType.MouseButton1 or input.UserInputType == Enum.UserInputType.Touch then
                if getgenv().CurrentlyDraggingObj == targetFrame then
                    dragging = false
                    getgenv().CurrentlyDraggingObj = nil
                end
            end
        end)
    end

    local ToggleBtn
    if isMobile then
        ToggleBtn = Instance.new("ImageButton")
        ToggleBtn.Name = "MobileToggle"
        ToggleBtn.Size = UDim2.new(0, 50, 0, 50)
        ToggleBtn.Position = UDim2.new(1, -70, 0.5, -25) -- Right Center
        ToggleBtn.BackgroundColor3 = Themes.Background
        ToggleBtn.Image = "rbxassetid://6031091004" -- Menu Icon
        ToggleBtn.ZIndex = 50
        ToggleBtn.Visible = false
        ToggleBtn.Parent = ScreenGui
        local TC = Instance.new("UICorner"); TC.CornerRadius = UDim.new(1, 0); TC.Parent = ToggleBtn
        local TS = Instance.new("UIStroke"); TS.Color = Themes.Accent; TS.Thickness = 2; TS.Parent = ToggleBtn
        
        Runtime:Connect(ToggleBtn.MouseButton1Click, function()
            local MainFrame = ScreenGui:FindFirstChild("Main")
            if MainFrame and Runtime.ToggleMenu then Runtime.ToggleMenu() end
        end)
        
        MakeDraggable(ToggleBtn) -- Make it draggable!
    end

    local Main = Instance.new("Frame")
    Main.Name = "Main"
    center(Main,760,550)
    Main.BackgroundColor3 = Themes.Background
    Main.BorderSizePixel = 0
    Main.Parent = ScreenGui
    
    local MainCorner = Instance.new("UICorner")
    MainCorner.CornerRadius = UDim.new(0, 10)
    MainCorner.Parent = Main

    local MainStroke = Instance.new("UIStroke")
    MainStroke.Color = Themes.Border
    MainStroke.Transparency = 0
    MainStroke.Thickness = 1
    MainStroke.Parent = Main
    
    -- Barra de Arraste Superior Exclusiva do Main HUB (Sem botões X/Minimizar)
    local MainTopDragBar = Instance.new("Frame")
    MainTopDragBar.Name = "MainTopDragBar"
    MainTopDragBar.Size = UDim2.new(1, 0, 0, 32)
    MainTopDragBar.Position = UDim2.new(0, 0, 0, 0)
    MainTopDragBar.BackgroundTransparency = 1
    MainTopDragBar.ZIndex = 95
    MainTopDragBar.Parent = Main

    MakeDraggable(MainTopDragBar, Main)

    -- Snowfall Effect (Enhanced)
    local SnowContainer = Instance.new("Frame")
    SnowContainer.Name = "SnowContainer"
    SnowContainer.Size = UDim2.new(1, 0, 1, 0)
    SnowContainer.BackgroundTransparency = 1
    SnowContainer.ClipsDescendants = true
    SnowContainer.Parent = Main
    
    local function CreateSnow()
        local Snow = Instance.new("Frame")
        local size = math.random(2, 5)
        Snow.Size = UDim2.new(0, size, 0, size)
        Snow.Position = UDim2.new(math.random(), 0, -0.1, 0)
        Snow.BackgroundColor3 = Color3.fromRGB(255, 255, 255)
        Snow.BackgroundTransparency = 0.4+math.random()*0.4
        Snow.BorderSizePixel = 0
        Snow.Parent = SnowContainer
        local Corner = Instance.new("UICorner"); Corner.CornerRadius = UDim.new(1,0); Corner.Parent = Snow
        
        local duration = math.random(4, 9)
        local drift = math.random(-30, 30) / 100 -- More drift
        local endPos = UDim2.new(Snow.Position.X.Scale + drift, 0, 1.1, 0)
        
        local Tween = TweenService:Create(Snow, TweenInfo.new(duration, Enum.EasingStyle.Linear), {Position = endPos})
        Tween:Play()
        Runtime:Once(Tween.Completed, function() Snow:Destroy() end)
    end
    Runtime.SetDecorations=function(value)
        Runtime.Decorations=value==true
        Runtime:SetJob("Decoracao",Runtime.Decorations,RunService.Heartbeat,0.25,function()
            if Main.Visible and #SnowContainer:GetChildren()<30 then CreateSnow() end
        end)
        if not Runtime.Decorations then SnowContainer:ClearAllChildren() end
    end

    Main.Visible = false
    local welcomed = false

    -- >>> WELCOME MODAL
    local ModalOverlay = Instance.new("Frame")
    ModalOverlay.Name = "WelcomeOverlay"
    ModalOverlay.Size = UDim2.new(1, 0, 1, 0)
    ModalOverlay.BackgroundColor3 = Color3.fromRGB(0, 0, 0)
    ModalOverlay.BackgroundTransparency = 0.3
    ModalOverlay.ZIndex = 100
    ModalOverlay.Parent = ScreenGui
    
    local ModalFrame = Instance.new("Frame")
    center(ModalFrame,400,220)
    ModalOverlay.Active = true
    ModalFrame.BackgroundColor3 = Themes.Background
    ModalFrame.BorderSizePixel = 0
    ModalFrame.Parent = ModalOverlay
    local MCorner = Instance.new("UICorner"); MCorner.CornerRadius = UDim.new(0, 12); MCorner.Parent = ModalFrame
    local MStroke = Instance.new("UIStroke"); MStroke.Color = Themes.Accent; MStroke.Thickness = 1; MStroke.Parent = ModalFrame

    local MTitle = Instance.new("TextLabel")
    MTitle.Text = "Bem-vindo ao ShiKopo"
    MTitle.Font = Enum.Font.GothamBold
    MTitle.TextSize = 20
    MTitle.TextColor3 = Themes.Accent
    MTitle.Size = UDim2.new(1, 0, 0, 50)
    MTitle.BackgroundTransparency = 1
    MTitle.Parent = ModalFrame

    local MDesc = Instance.new("TextLabel")
    MDesc.Text = isMobile and "Toque no ícone de menu para mostrar ou ocultar o painel." or "Use Right Shift para mostrar ou ocultar o painel. Clique com o botão direito no nome de um controle para adicioná-lo aos favoritos."
    MDesc.Font = Enum.Font.Gotham
    MDesc.TextSize = 14
    MDesc.TextColor3 = Themes.Text
    MDesc.Size = UDim2.new(1, -40, 0, 100)
    MDesc.Position = UDim2.new(0, 20, 0, 50)
    MDesc.BackgroundTransparency = 1
    MDesc.TextWrapped = true
    MDesc.Parent = ModalFrame

    local MBtn = Instance.new("TextButton")
    MBtn.Text = "ENTENDI"
    MBtn.Font = Enum.Font.GothamBold
    MBtn.TextSize = 14
    MBtn.TextColor3 = Themes.Text
    MBtn.BackgroundColor3 = Themes.Action
    MBtn.Size = UDim2.new(0, 120, 0, 35)
    MBtn.Position = UDim2.new(0.5, -60, 1, -50)
    MBtn.Parent = ModalFrame
    local MBtnCorner = Instance.new("UICorner"); MBtnCorner.CornerRadius = UDim.new(0, 6); MBtnCorner.Parent = MBtn

    Runtime:Connect(MBtn.MouseButton1Click, function()
        welcomed = true
        ModalOverlay:Destroy()
        Main.Visible = true
        if ToggleBtn then ToggleBtn.Visible = false end
    end)

    local Sidebar = panel(Main,"Sidebar",Themes.Sidebar,10)
    local Brand = panel(Sidebar,"Brand",Themes.Action,8)
    Brand.Position = UDim2.fromOffset(16,18)
    Brand.Size = UDim2.fromOffset(32,32)
    for i=0,1 do
        local slash = panel(Brand,"Slash",i==0 and Themes.Text or Themes.Accent,2)
        slash.Position = UDim2.fromOffset(10+i*8,7)
        slash.Size = UDim2.fromOffset(4,18)
        slash.Rotation = 24
    end
    local Title = label(Sidebar,"Title","  ShiKopo",19,Themes.Text)
    Title.Position = UDim2.fromOffset(49,8)
    Title.Size = UDim2.fromOffset(112,30)
    local version = label(Sidebar,"Version","v" .. Runtime.Version,11,Themes.TextDim)
    version.Position = UDim2.fromOffset(59,34)
    version.Size = UDim2.fromOffset(98,16)
    local navTitle = label(Sidebar,"Navigation","NAVEGAÇÃO",10,Themes.TextDim)
    navTitle.Size = UDim2.fromOffset(120,18)
    navTitle.Position = UDim2.fromOffset(19,78)
    local TabContainer = panel(Sidebar,"Tabs",Themes.Sidebar)
    TabContainer.BackgroundTransparency = 1

    -- Profile Section
    local Profile = Instance.new("Frame")
    Profile.Size = UDim2.new(1, -20, 0, 50)
    Profile.Position = UDim2.new(0, 10, 1, -60)
    Profile.BackgroundColor3 = Themes.Element
    Profile.BorderSizePixel = 0
    Profile.ClipsDescendants = true
    Profile.Parent = Sidebar
    local ProfCorner = Instance.new("UICorner"); ProfCorner.CornerRadius = UDim.new(0, 8); ProfCorner.Parent = Profile
    
    local ProfImg = Instance.new("ImageLabel")
    ProfImg.Size = UDim2.new(0, 36, 0, 36)
    ProfImg.Position = UDim2.new(0, 7, 0.5, -18)
    ProfImg.BackgroundColor3 = Color3.fromRGB(50,50,50)
    ProfImg.Parent = Profile
    local ImgCorner = Instance.new("UICorner"); ImgCorner.CornerRadius = UDim.new(1, 0); ImgCorner.Parent = ProfImg
    Runtime:Spawn(function()
        local content = Players:GetUserThumbnailAsync(player.UserId, Enum.ThumbnailType.HeadShot, Enum.ThumbnailSize.Size48x48)
        ProfImg.Image = content
    end)
    
    local ProfName = Instance.new("TextLabel")
    ProfName.Text = player.DisplayName
    ProfName.Size = UDim2.new(1, -55, 0.5, 0)
    ProfName.Position = UDim2.new(0, 50, 0, 5)
    ProfName.BackgroundTransparency = 1
    ProfName.Font = Enum.Font.GothamBold
    ProfName.TextSize = 12
    ProfName.TextColor3 = Themes.Text
    ProfName.TextXAlignment = Enum.TextXAlignment.Left
    ProfName.TextTruncate = Enum.TextTruncate.AtEnd
    ProfName.Parent = Profile
    
    local ProfSub = Instance.new("TextLabel")
    ProfSub.Text = "@" .. player.Name
    ProfSub.Size = UDim2.new(1, -55, 0.5, 0)
    ProfSub.Position = UDim2.new(0, 50, 0.5, -2)
    ProfSub.BackgroundTransparency = 1
    ProfSub.Font = Enum.Font.Gotham
    ProfSub.TextSize = 10
    ProfSub.TextColor3 = Themes.TextDim
    ProfSub.TextXAlignment = Enum.TextXAlignment.Left
    ProfSub.TextTruncate = Enum.TextTruncate.AtEnd
    ProfSub.Parent = Profile

    local Pages = panel(Main,"Pages",Themes.Background)
    local Window = {Tabs = {}, Rows = {}}
    local heading = label(Main,"Section","",21,Themes.Text)
    local count = label(Main,"GroupCount","",11,Themes.Accent)
    local filter = Instance.new("TextBox")
    filter.Name = "Filter"
    filter.BackgroundColor3 = Themes.Element
    filter.TextColor3 = Themes.Text
    filter.PlaceholderColor3 = Themes.TextDim
    filter.PlaceholderText = "Filtrar nesta aba"
    filter.Text = ""
    filter.ClipsDescendants = true
    filter.TextTruncate = Enum.TextTruncate.AtEnd
    filter.ClearTextOnFocus = false
    filter.Font = Enum.Font.GothamMedium
    filter.TextSize = 13
    filter.Parent = Main
    local fc = Instance.new("UICorner")
    fc.CornerRadius = UDim.new(0,8)
    fc.Parent = filter
    local minimize = Instance.new("TextButton")
    minimize.Name = "Minimize"
    minimize.Text = "−"
    minimize.Font = Enum.Font.GothamBold
    minimize.TextSize = 21
    minimize.TextColor3 = Themes.TextDim
    minimize.BackgroundColor3 = Themes.Element
    minimize.Size = UDim2.fromOffset(32,32)
    minimize.Parent = Main
    local mc = Instance.new("UICorner")
    mc.CornerRadius = UDim.new(0,8)
    mc.Parent = minimize
    local empty = label(Pages,"Empty","Nenhum grupo encontrado",14,Themes.TextDim)
    empty.Position = UDim2.fromOffset(12,12)
    empty.Size = UDim2.new(1,-24,0,32)
    empty.Visible = false

    local function reflow()
        center(Main,760,550)
        local w,h = Main.Size.X.Offset,Main.Size.Y.Offset
        local compact = w < 620 or h < 416
        Window.Compact = compact
        local left,top = compact and 0 or 174,compact and 94 or 68
        Sidebar.Size = compact and UDim2.new(1,0,0,42) or UDim2.new(0,left,1,0)
        for _,item in ipairs({Brand,Title,version,navTitle,Profile}) do item.Visible = not compact end
        TabContainer.Size = compact and UDim2.new(1,-8,1,0) or UDim2.new(1,-24,1,-178)
        TabContainer.Position = compact and UDim2.fromOffset(4,0) or UDim2.fromOffset(12,104)
        for i,t in ipairs(Window.Tabs) do
            local n = #Window.Tabs
            t.Btn.Position = compact and UDim2.new((i-1)/n,1,0,4) or UDim2.fromOffset(0,(i-1)*46)
            t.Btn.Size = compact and UDim2.new(1/n,-2,0,34) or UDim2.new(1,0,0,40)
            t.Btn.TextSize = compact and (w<350 and 10 or 12) or 14
            t.Btn.TextXAlignment = compact and Enum.TextXAlignment.Center or Enum.TextXAlignment.Left
            t.Pad.PaddingLeft = UDim.new(0,compact and 0 or 44)
            t.Index.Visible = not compact
            t.Line.Visible = t == Window.Active and not compact
        end
        Pages.Position = UDim2.fromOffset(left+4,top)
        Pages.Size = UDim2.new(1,-left-8,1,-top)
        heading.Position = UDim2.fromOffset(left+18,10)
        heading.Size = UDim2.new(1,-left-286,0,30)
        count.Position = UDim2.fromOffset(left+19,39)
        count.Size = UDim2.fromOffset(150,18)
        heading.Visible = not compact
        count.Visible = not compact
        local y = compact and 50 or 18
        local fieldWidth = compact and w-64 or 188
        filter.Size = UDim2.fromOffset(fieldWidth,32)
        filter.Position = UDim2.fromOffset(w-fieldWidth-54,y)
        minimize.Position = UDim2.new(1,-46,0,y)
        MainTopDragBar.Position = UDim2.fromOffset(0,compact and 42 or 0)
        MainTopDragBar.Size = UDim2.fromOffset(compact and 0 or w-252,compact and 0 or 62)
        for _,dialog in ipairs(dialogs) do center(dialog,414,352) end
        for _,resize in ipairs(Window.Rows) do resize(compact) end
        if not welcomed then
            center(ModalFrame,400,220)
            MDesc.Size = UDim2.new(1,-40,1,-108)
        end
        if ToggleBtn then ToggleBtn.Position = UDim2.new(1,-66,0.5,-25) end
    end

    Window.Reflow = reflow
    Window.Draggable = MakeDraggable

    -- Persistência de Favoritos e Ordem Personalizada (ShiKopo/Favorites.json)
    getgenv().FavoritedMods = getgenv().FavoritedMods or {}
    getgenv().FavoritedOrder = getgenv().FavoritedOrder or {}

    local function EnsureFavoritedOrder()
        getgenv().FavoritedOrder = getgenv().FavoritedOrder or {}
        for modName, isFav in pairs(getgenv().FavoritedMods) do
            if isFav and not table.find(getgenv().FavoritedOrder, modName) then
                table.insert(getgenv().FavoritedOrder, modName)
            end
        end
        for i = #getgenv().FavoritedOrder, 1, -1 do
            local mName = getgenv().FavoritedOrder[i]
            if not getgenv().FavoritedMods[mName] then
                table.remove(getgenv().FavoritedOrder, i)
            end
        end
    end

