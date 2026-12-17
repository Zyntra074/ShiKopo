function VoidLib:CreateWindow()
    if game:GetService("CoreGui"):FindFirstChild("ShiKopoGui") then game:GetService("CoreGui").ShiKopoGui:Destroy() end

    local ScreenGui = Runtime:Own(Instance.new("ScreenGui"))
    ScreenGui.Name = "ShiKopoGui"
    Runtime.Gui=ScreenGui
    ScreenGui.IgnoreGuiInset = true
    ScreenGui.Parent = game:GetService("CoreGui")
    if getgenv().MinimapEnabled then MinimapCore:SetEnabled(true) end
    ScreenGui.ZIndexBehavior = Enum.ZIndexBehavior.Sibling
    ScreenGui.DisplayOrder = 999999
    ScreenGui.ResetOnSpawn = false
    
    local guiService = game:GetService("GuiService")
    local UIS = game:GetService("UserInputService")

    local function viewport()
        local size = ScreenGui.AbsoluteSize
        if size.X < 240 or size.Y < 150 then
            local camera = workspace.CurrentCamera
            size = camera and camera.ViewportSize or Vector2.new(800,600)
        end
        return size.X, size.Y
    end

    local desk = {top=56, order={}, moved={}}
    local function contain(frame, x, y)
        local w,h = viewport()
        local scale = frame:FindFirstChildOfClass("UIScale")
        local factor = scale and scale.Scale or 1
        local width,height = frame.Size.X.Offset*factor,frame.Size.Y.Offset*factor
        frame.Position = UDim2.fromOffset(math.clamp(x,0,math.max(0,w-width)), math.clamp(y,desk.top,math.max(desk.top,h-height)))
    end

    local function center(frame, width, height)
        local w,h = viewport()
        width,height = math.min(w-16,width),math.min(h-desk.top-8,height)
        frame.Size = UDim2.fromOffset(width,height)
        if desk.moved[frame] then
            contain(frame,frame.Position.X.Offset,frame.Position.Y.Offset)
        else
            contain(frame,math.floor((w-width)/2),math.floor((h+desk.top-height)/2))
        end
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
        item.Font = Style.Font.Title
        item.TextSize = size
        item.TextColor3 = color
        item.TextXAlignment = Enum.TextXAlignment.Left
        item.BackgroundTransparency = 1
        item.TextTruncate = Enum.TextTruncate.AtEnd
        item.Parent = parent
        return item
    end

    -- Main stays at the bottom. A covered frame can receive the same press as
    -- the foreground window, so ownership must not depend on callback order.
    function desk.accepts(frame,input)
        if not frame.Visible or input.UserInputType~=Enum.UserInputType.MouseButton1 then return false end
        if desk.drag then return desk.drag.frame==frame end
        local p = input.Position
        for i=#desk.order,1,-1 do
            local other = desk.order[i]
            if other==frame then return true end
            if other.Visible then
                local a,b = other.AbsolutePosition,other.AbsoluteSize
                if p.X>=a.X and p.X<a.X+b.X and p.Y>=a.Y and p.Y<a.Y+b.Y then
                    return false
                end
            end
        end
        return false
    end

    function desk.raise(frame)
        local index = table.find(desk.order,frame)
        if not index or frame==desk.base or index==#desk.order then return end
        table.remove(desk.order,index)
        local owner = desk.drag and desk.drag.frame
        local position = owner and owner~=desk.base and owner~=frame and #desk.order or #desk.order+1
        table.insert(desk.order,position,frame)
        for i,item in ipairs(desk.order) do item.ZIndex = i end
    end

    function desk.stop()
        desk.drag = nil
        getgenv().CurrentlyDraggingObj = nil
    end
    Runtime:Connect(UIS.WindowFocusReleased,desk.stop)
    Runtime:Connect(UIS.InputEnded,function(input)
        if input.UserInputType == Enum.UserInputType.MouseButton1 then desk.stop() end
    end)
    Runtime:Connect(UIS.InputChanged,function(input)
        local drag = desk.drag
        if not drag or input.UserInputType ~= Enum.UserInputType.MouseMovement then return end
        local delta = input.Position - drag.mouse
        desk.moved[drag.frame] = true
        contain(drag.frame,drag.x+delta.X,drag.y+delta.Y)
    end)

    local function MakeDraggable(handle, frame)
        frame = frame or handle
        table.insert(desk.order,frame)
        frame.ZIndex = #desk.order
        frame.Active = true
        if frame.Visible then desk.raise(frame) end
        Runtime:Connect(frame:GetPropertyChangedSignal("Visible"),function()
            if frame.Visible then
                desk.raise(frame)
            else
                if desk.drag and desk.drag.frame == frame then desk.stop() end
                for _,item in ipairs(frame:GetDescendants()) do
                    if item:IsA("TextBox") and item:IsFocused() then item:ReleaseFocus() end
                end
            end
        end)
        Runtime:Connect(frame.InputBegan,function(input)
            if desk.accepts(frame,input) then desk.raise(frame) end
        end)
        Runtime:Connect(handle.InputBegan,function(input)
            if desk.drag or not desk.accepts(frame,input) then return end
            desk.raise(frame)
            local w,h = viewport()
            local p = frame.Position
            desk.drag = {frame=frame,mouse=input.Position,x=w*p.X.Scale+p.X.Offset,y=h*p.Y.Scale+p.Y.Offset}
            getgenv().CurrentlyDraggingObj = frame
        end)
    end

    local dialogs = {}
    local function showDialog(selected)
        for _,dialog in ipairs(dialogs) do
            dialog.Visible = dialog == selected and not dialog.Visible
        end
    end

    local Main = Instance.new("Frame")
    Main.Name = "Main"
    desk.base = Main
    local desktopScale = Instance.new("UIScale")
    desktopScale.Parent = Main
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
    MainTopDragBar.Size = UDim2.new(1,-248,0,42)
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
        Snow.BackgroundColor3 = Themes.White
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
    ModalOverlay.ZIndex = 300
    ModalOverlay.Parent = ScreenGui
    
    local ModalFrame = Instance.new("Frame")
    center(ModalFrame,400,220)
    ModalOverlay.Active = true
    ModalFrame.BackgroundColor3 = Themes.Background
    ModalFrame.BorderSizePixel = 0
    ModalFrame.Parent = ModalOverlay
    local MCorner = Instance.new("UICorner"); MCorner.CornerRadius = UDim.new(0, 12); MCorner.Parent = ModalFrame
    local MStroke = Instance.new("UIStroke"); Style.paint(MStroke,"Color","Accent"); MStroke.Thickness = 1; MStroke.Parent = ModalFrame

    local MTitle = Instance.new("TextLabel")
    MTitle.Text = "Bem-vindo ao ShiKopo"
    MTitle.Font = Style.Font.Title
    MTitle.TextSize = 20
    Style.paint(MTitle,"TextColor3","Accent")
    MTitle.Size = UDim2.new(1, 0, 0, 50)
    MTitle.BackgroundTransparency = 1
    MTitle.Parent = ModalFrame

    local MDesc = Instance.new("TextLabel")
    MDesc.Text = "Use Right Shift para mostrar ou ocultar o painel. Clique com o botão direito no nome de um controle para adicioná-lo aos favoritos."
    MDesc.Font = Style.Font.Body
    MDesc.TextSize = Style.Size.Control
    MDesc.TextColor3 = Themes.Text
    MDesc.Size = UDim2.new(1, -40, 0, 100)
    MDesc.Position = UDim2.new(0, 20, 0, 50)
    MDesc.BackgroundTransparency = 1
    MDesc.TextWrapped = true
    MDesc.Parent = ModalFrame

    local MBtn = Instance.new("TextButton")
    MBtn.Text = "ENTENDI"
    MBtn.Font = Style.Font.Title
    MBtn.TextSize = Style.Size.Control
    MBtn.TextColor3 = Themes.Text
    Style.paint(MBtn,"BackgroundColor3","Action")
    MBtn.Size = UDim2.new(0, 120, 0, 35)
    MBtn.Position = UDim2.new(0.5, -60, 1, -50)
    MBtn.Parent = ModalFrame
    local MBtnCorner = Instance.new("UICorner"); MBtnCorner.CornerRadius = UDim.new(0,Style.Radius.Control); MBtnCorner.Parent = MBtn

    Runtime:Connect(MBtn.MouseButton1Click, function()
        welcomed = true
        ModalOverlay:Destroy()
        Main.Visible = true
        desk.bar.Visible = true
    end)

    local Header = panel(Main,"Header",Themes.Sidebar,10)
    Header.Size = UDim2.new(1,0,0,42)
    local rule = panel(Header,"Divider",Themes.Border)
    rule.Size = UDim2.new(1,0,0,1)
    rule.Position = UDim2.new(0,0,1,-1)
    local Brand = panel(Header,"Brand",Themes.Action,8)
    Style.paint(Brand,"BackgroundColor3","Action")
    Brand.Position = UDim2.fromOffset(12,8)
    Brand.Size = UDim2.fromOffset(26,26)
    for i=0,1 do
        local slash = panel(Brand,"Slash",i==0 and Themes.Text or Themes.Accent,2)
        Style.paint(slash,"BackgroundColor3",i==0 and "Text" or "Accent")
        slash.Position = UDim2.fromOffset(8+i*7,6)
        slash.Size = UDim2.fromOffset(3,14)
        slash.Rotation = 24
    end
    local Title = label(Header,"Title","ShiKopo",Style.Size.Brand,Themes.Text)
    Title.Position = UDim2.fromOffset(46,6)
    Title.Size = UDim2.fromOffset(80,30)
    local version = label(Header,"Version","v" .. Runtime.Version,Style.Size.Caption,Themes.TextDim)
    version.Position = UDim2.fromOffset(128,13)
    version.Size = UDim2.fromOffset(64,16)
    local TabContainer = panel(Main,"Tabs",Themes.Sidebar)
    TabContainer.BackgroundTransparency = 1

    -- Profile Section
    local Profile = Instance.new("Frame")
    Profile.Name = "Profile"
    Profile.Size = UDim2.fromOffset(150,40)
    Profile.Position = UDim2.new(1,-403,0,1)
    Profile.BackgroundTransparency = 1
    Profile.BorderSizePixel = 0
    Profile.ClipsDescendants = true
    Profile.Parent = Header
    local ProfCorner = Instance.new("UICorner"); ProfCorner.CornerRadius = UDim.new(0,Style.Radius.Panel); ProfCorner.Parent = Profile
    
    local ProfImg = Instance.new("ImageLabel")
    ProfImg.Size = UDim2.new(0, 30, 0, 30)
    ProfImg.Position = UDim2.new(0, 7, 0.5, -15)
    ProfImg.BackgroundColor3 = Themes.Field
    ProfImg.Parent = Profile
    local ImgCorner = Instance.new("UICorner"); ImgCorner.CornerRadius = UDim.new(1, 0); ImgCorner.Parent = ProfImg
    Runtime:Spawn(function()
        local content = Players:GetUserThumbnailAsync(player.UserId, Enum.ThumbnailType.HeadShot, Enum.ThumbnailSize.Size48x48)
        ProfImg.Image = content
    end)
    
    local ProfName = Instance.new("TextLabel")
    ProfName.Text = player.DisplayName
    ProfName.Size = UDim2.new(1, -47, 0.5, 0)
    ProfName.Position = UDim2.new(0, 44, 0, 1)
    ProfName.BackgroundTransparency = 1
    ProfName.Font = Style.Font.Title
    ProfName.TextSize = Style.Size.Detail
    ProfName.TextColor3 = Themes.Text
    ProfName.TextXAlignment = Enum.TextXAlignment.Left
    ProfName.TextTruncate = Enum.TextTruncate.AtEnd
    ProfName.Parent = Profile
    
    local ProfSub = Instance.new("TextLabel")
    ProfSub.Text = "@" .. player.Name
    ProfSub.Size = UDim2.new(1, -47, 0.5, 0)
    ProfSub.Position = UDim2.new(0, 44, 0.5, -1)
    ProfSub.BackgroundTransparency = 1
    ProfSub.Font = Style.Font.Body
    ProfSub.TextSize = Style.Size.Micro
    ProfSub.TextColor3 = Themes.TextDim
    ProfSub.TextXAlignment = Enum.TextXAlignment.Left
    ProfSub.TextTruncate = Enum.TextTruncate.AtEnd
    ProfSub.Parent = Profile

    local Pages = panel(Main,"Pages",Themes.Background)
    local Window = {Tabs = {}}
    local count = label(Main,"GroupCount","",Style.Size.Caption,Themes.Accent)
    Style.paint(count,"TextColor3","Accent")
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
    filter.Font = Style.Font.Control
    filter.TextSize = Style.Size.Body
    filter.Parent = Main
    local fc = Instance.new("UICorner")
    fc.CornerRadius = UDim.new(0,Style.Radius.Panel)
    fc.Parent = filter
    local focus = Instance.new("UIStroke")
    focus.Name = "FocusRing"
    focus.ApplyStrokeMode = Enum.ApplyStrokeMode.Border
    Style.paint(focus,"Color","Accent")
    focus.Enabled = false
    focus.Parent = filter
    Runtime:Connect(filter.Focused,function() focus.Enabled = true end)
    Runtime:Connect(filter.FocusLost,function() focus.Enabled = false end)
    local minimize = Instance.new("TextButton")
    minimize.Name = "Minimize"
    minimize.Text = "−"
    minimize.Font = Style.Font.Title
    minimize.TextSize = Style.Size.Heading
    minimize.TextColor3 = Themes.TextDim
    minimize.BackgroundColor3 = Themes.Element
    minimize.Size = UDim2.fromOffset(32,32)
    minimize.Parent = Main
    local mc = Instance.new("UICorner")
    mc.CornerRadius = UDim.new(0,Style.Radius.Panel)
    mc.Parent = minimize
    local empty = panel(Pages,"Empty",Themes.GroupDB,Style.Radius.Panel)
    empty.Position = UDim2.fromOffset(6,2)
    empty.Size = UDim2.new(1,-22,0,116)
    empty.Visible = false
    empty.ZIndex = 5
    local emptyTitle = label(empty,"Title","Nenhum grupo encontrado",Style.Size.Control,Themes.Text)
    emptyTitle.Size = UDim2.new(1,-24,0,20)
    emptyTitle.Position = UDim2.fromOffset(12,15)
    emptyTitle.TextXAlignment = Enum.TextXAlignment.Center
    local hint = label(empty,"Hint","Tente outro termo ou volte a ver todos os grupos desta aba.",Style.Size.Detail,Themes.TextDim)
    hint.Size = UDim2.new(1,-24,0,18)
    hint.Position = UDim2.fromOffset(12,38)
    hint.TextXAlignment = Enum.TextXAlignment.Center
    local clear = Instance.new("TextButton")
    clear.Name = "Clear"
    clear.Text = "Limpar filtro"
    clear.Font = Style.Font.Control
    clear.TextSize = Style.Size.Body
    clear.TextColor3 = Themes.White
    clear.Size = UDim2.fromOffset(124,30)
    clear.Position = UDim2.new(0.5,-62,0,68)
    clear.BorderSizePixel = 0
    Style.paint(clear,"BackgroundColor3","Action")
    clear.Parent = empty
    local clearCorner = Instance.new("UICorner")
    clearCorner.CornerRadius = UDim.new(0,Style.Radius.Control)
    clearCorner.Parent = clear
    Runtime:Connect(clear.MouseButton1Click,function()
        filter.Text = ""
        filter:CaptureFocus()
    end)

    TabContainer.Size = UDim2.new(1,-104,0,28)
    TabContainer.Position = UDim2.fromOffset(12,46)
    Pages.Position = UDim2.fromOffset(6,80)
    Pages.Size = UDim2.new(1,-8,1,-80)
    count.Position = UDim2.new(1,-86,0,46)
    count.Size = UDim2.fromOffset(70,28)
    count.TextXAlignment = Enum.TextXAlignment.Right
    filter.Size = UDim2.fromOffset(188,28)
    filter.Position = UDim2.new(1,-242,0,7)
    minimize.Position = UDim2.new(1,-46,0,5)

    -- Keep the tab row still while the lower edge follows the active page.
    function Window.FitPage(contentHeight)
        local height = math.clamp(contentHeight+90,216,Window.MaxHeight)
        if height==Main.Size.Y.Offset then return end
        Main.Size = UDim2.fromOffset(Main.Size.X.Offset,height)
        contain(Main,Main.Position.X.Offset,Main.Position.Y.Offset)
    end

    local function reflow()
        local w,h = viewport()
        local scale = math.min(1,(w-16)/620,(h-desk.top-8)/416)
        local width = math.clamp(math.floor((w-16)/scale),620,764)
        local height = math.clamp(math.floor((h-desk.top-8)/scale),416,440)
        Window.MaxHeight = height
        desktopScale.Scale = scale
        Main.Size = UDim2.fromOffset(width,height)
        Window.Wide = w>=776
        for _,tab in ipairs(Window.Tabs) do tab.Layout() end
        if desk.moved[Main] then
            contain(Main,Main.Position.X.Offset,Main.Position.Y.Offset)
        else
            contain(Main,math.floor((w-width*scale)/2),math.floor((h+desk.top-height*scale)/2))
        end
        if desk.mini then
            center(desk.mini,220,100)
            if not desk.moved[desk.mini] then contain(desk.mini,math.floor((w-220)/2),desk.top) end
        end
        for _,dialog in ipairs(dialogs) do center(dialog,414,352) end
        if not welcomed then
            center(ModalFrame,400,220)
            MDesc.Size = UDim2.new(1,-40,1,-108)
        end
    end

    function Window.Draggable(frame)
        desk.mini = frame
        MakeDraggable(frame)
        local w = viewport()
        contain(frame,math.floor((w-220)/2),desk.top)
    end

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

