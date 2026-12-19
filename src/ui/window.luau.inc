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
    -- Motion never owns visibility. Interrupting an entrance restores the
    -- resting geometry before dragging, resizing or starting another tween.
    local motion = {}
    local opening = TweenInfo.new(0.20,Enum.EasingStyle.Quart,Enum.EasingDirection.Out)
    local slide = TweenInfo.new(0.16,Enum.EasingStyle.Cubic,Enum.EasingDirection.Out)
    local function settle(frame)
        local state = motion[frame]
        if not state then return end
        motion[frame] = nil
        state.tween:Cancel()
        state.target[state.key] = state.goal
    end
    local function enter(frame,target,key,start,goal,timing)
        target[key] = start
        local tween = TweenService:Create(target,timing,{[key]=goal})
        motion[frame] = {tween=tween,target=target,key=key,goal=goal}
        tween:Play()
    end
    local function pop(frame,ratio,timing)
        local scale = frame:FindFirstChildOfClass("UIScale")
        if not scale then
            scale = Instance.new("UIScale")
            scale.Scale = 1
            scale.Parent = frame
        end
        Runtime:Connect(frame:GetPropertyChangedSignal("Visible"),function()
            settle(frame)
            if frame.Visible then
                enter(frame,scale,"Scale",scale.Scale*ratio,scale.Scale,timing or opening)
            end
        end)
    end
    local function revealRow(frame,dy)
        local rest = frame.Position
        Runtime:Connect(frame:GetPropertyChangedSignal("Visible"),function()
            settle(frame)
            if frame.Visible then
                enter(frame,frame,"Position",rest+UDim2.fromOffset(0,dy),rest,slide)
            end
        end)
    end
    Runtime:AddCleanup(function()
        for frame in pairs(motion) do settle(frame) end
    end)

    local function contain(frame, x, y)
        local w,h = viewport()
        settle(frame)
        local scale = frame:FindFirstChildOfClass("UIScale")
        local factor = scale and scale.Scale or 1
        local width,height = frame.Size.X.Offset*factor,frame.Size.Y.Offset*factor
        local left,right = 0,math.max(0,w-width)
        if frame==desk.base and desk.side then
            local extra = desk.drawerWidth*factor
            if desk.side<0 then left=extra else right=right-extra end
        end
        frame.Position = UDim2.fromOffset(math.clamp(x,left,math.max(left,right)), math.clamp(y,desk.top,math.max(desk.top,h-height)))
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
                local picker = other:FindFirstChild("ColorPicker")
                if picker and picker.Visible then
                    local a,b = picker.AbsolutePosition,picker.AbsoluteSize
                    if p.X>=a.X and p.X<a.X+b.X and p.Y>=a.Y and p.Y<a.Y+b.Y then return false end
                end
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
        pop(frame,0.965)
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
            settle(frame)
            desk.raise(frame)
            local w,h = viewport()
            local p = frame.Position
            desk.drag = {frame=frame,mouse=input.Position,x=w*p.X.Scale+p.X.Offset,y=h*p.Y.Scale+p.Y.Offset}
            getgenv().CurrentlyDraggingObj = frame
        end)
    end

    local dialogs = {}
    local dialogWidths = {}
    local function layoutDialog(dialog)
        center(dialog,dialogWidths[dialog] or 414,352)
    end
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
    Main.Visible = false
    Main.Parent = ScreenGui
    
    local MainCorner = Instance.new("UICorner")
    MainCorner.CornerRadius = UDim.new(0, 10)
    MainCorner.Parent = Main

    local MainStroke = Instance.new("UIStroke")
    MainStroke.Color = Themes.Border
    MainStroke.Transparency = 0.5
    MainStroke.Thickness = 1
    MainStroke.Parent = Main
    
    -- Barra de Arraste Superior Exclusiva do Main HUB (Sem botões X/Minimizar)
    local MainTopDragBar = Instance.new("Frame")
    MainTopDragBar.Name = "MainTopDragBar"
    MainTopDragBar.Size = UDim2.new(1,-170,0,36)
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

    local ready = false

    -- Run-length rectangles sampled from the supplied stickerman on a 64 px grid.
    -- Keep the silhouette offline and frame the head more tightly in the header.
    local function brand(parent,size,compact)
        local tile = panel(parent,"Brand",Color3.fromHex("#FAF8F7"),compact and 7 or 13)
        tile.Size = UDim2.fromOffset(size,size)
        local ink = {Color3.fromHex("#0B0B0D"),Color3.fromHex("#B12D38")}
        local runs = {
            33,5,1,1,1,
            34,6,1,1,1,
            26,7,1,1,1,
            35,7,4,1,1,
            27,8,2,1,1,
            32,8,3,1,1,
            37,8,3,1,1,
            28,9,13,1,1,
            29,10,12,1,1,
            42,10,1,1,1,
            28,11,2,1,1,
            30,11,3,1,2,
            33,11,10,1,1,
            26,12,3,1,1,
            29,12,2,1,2,
            31,12,13,1,1,
            21,13,1,1,1,
            25,13,3,1,1,
            28,13,1,1,2,
            29,13,16,1,1,
            22,14,24,1,1,
            24,15,21,1,1,
            46,15,1,2,1,
            22,16,19,1,1,
            41,16,1,1,2,
            42,16,3,1,1,
            16,17,18,1,1,
            36,17,9,1,1,
            15,18,2,1,1,
            19,18,15,1,1,
            36,18,10,1,1,
            14,19,2,1,1,
            21,19,9,1,1,
            31,19,3,1,1,
            36,19,1,1,1,
            38,19,8,2,1,
            19,20,10,1,1,
            30,20,3,2,1,
            18,21,11,1,1,
            39,21,6,3,1,
            17,22,9,1,1,
            27,22,1,1,1,
            29,22,3,1,1,
            37,22,1,1,1,
            17,23,3,1,1,
            21,23,5,1,1,
            29,23,1,2,1,
            31,23,1,1,1,
            16,24,2,1,1,
            20,24,6,1,1,
            39,24,2,1,1,
            42,24,2,2,1,
            15,25,2,1,1,
            19,25,8,1,1,
            28,25,1,1,1,
            38,25,3,1,1,
            19,26,3,1,1,
            23,26,4,1,1,
            38,26,2,1,1,
            41,26,3,1,1,
            19,27,2,1,1,
            22,27,7,1,1,
            37,27,2,1,1,
            41,27,1,2,1,
            19,28,1,1,1,
            22,28,2,1,1,
            25,28,6,1,1,
            36,28,4,1,1,
            18,29,1,1,1,
            21,29,1,3,1,
            24,29,8,1,1,
            34,29,8,1,1,
            24,30,3,1,1,
            28,30,8,1,1,
            39,30,4,1,1,
            24,31,2,1,1,
            28,31,2,1,1,
            31,31,4,1,1,
            39,31,5,2,1,
            23,32,2,2,1,
            27,32,1,1,1,
            39,33,3,1,1,
            43,33,2,1,1,
            23,34,1,1,1,
            40,34,2,1,1,
            44,34,1,1,1,
            41,35,1,4,1,
            44,35,2,2,1,
            45,37,2,1,1,
            46,38,1,1,1,
            41,39,2,4,1,
            46,39,2,2,1,
            47,41,2,2,1,
            42,43,1,1,1,
            48,43,2,6,1,
            42,44,2,3,1,
            41,47,3,1,1,
            41,48,2,4,1,
            47,49,3,2,1,
            47,51,2,1,1,
            41,52,1,4,1,
            46,52,2,4,1,
            40,56,2,2,1,
            46,56,1,1,1,
            45,57,2,3,1,
            40,58,1,3,1,
            39,61,2,2,1
        }
        local origin,extent = compact and 10 or 0,compact and 44 or 64
        for i=1,#runs,5 do
            local x,y,w,h = runs[i]-origin,runs[i+1],runs[i+2],runs[i+3]
            if y<extent then
                local pixel = panel(tile,"Ink",ink[runs[i+4]])
                pixel.Position = UDim2.new(x/extent,0,y/extent,0)
                pixel.Size = UDim2.new(w/extent,0,math.min(h,extent-y)/extent,0)
            end
        end
        return tile
    end

    local function loadingCard()
        local card = panel(ScreenGui,"Loading",Themes.Sidebar,15)
        card.ZIndex = 300
        card.Size = UDim2.fromOffset(336,106)
        local border = Instance.new("UIStroke")
        border.Color = Themes.Border
        border.Parent = card
        local scale = Instance.new("UIScale")
        scale.Parent = card
        local logo = brand(card,64,false)
        logo.Position = UDim2.fromOffset(14,13)
        local function caption(name,text,x,y,width,size,color)
            local item = label(card,name,text,size,color)
            item.Position = UDim2.fromOffset(x,y)
            item.Size = UDim2.fromOffset(width,20)
            return item
        end
        caption("Title","ShiKopo",92,13,132,17,Themes.Text)
        local percent = caption("Percent","0%",256,13,64,13,Themes.Accent)
        percent.TextXAlignment = Enum.TextXAlignment.Right
        local stage = caption("Stage","Preparando interface",92,37,228,12,Themes.Text)
        stage.Font = Style.Font.Control
        local detail = caption("Detail","v"..Runtime.Version,92,56,228,11,Themes.TextDim)
        detail.Font = Style.Font.Body
        local track = panel(card,"Track",Themes.Field,3)
        track.Position = UDim2.fromOffset(15,87)
        track.Size = UDim2.fromOffset(306,5)
        local fill = panel(track,"Progress",Themes.Accent,3)
        fill.Size = UDim2.new(0,0,1,0)
        local function move(object,seconds,goal)
            TweenService:Create(object,TweenInfo.new(seconds,Enum.EasingStyle.Quad,Enum.EasingDirection.Out),goal):Play()
        end
        local function place(offset,duration)
            local w,h = viewport()
            local k = math.min(1,(w-16)/336,(h-32)/106)
            scale.Scale = k
            local pos = UDim2.new(0.5,-168*k,0.5,(-53+offset)*k)
            if duration then move(card,duration,{Position=pos}) else card.Position=pos end
        end
        local function present(tabs)
            place(14)
            place(0,0.18)
            logo.Rotation = -6
            move(logo,0.24,{Rotation=0})
            local count = 0
            -- Budget the five stages and the final card transition together.
            local exitHold,exitMotion = 0.22,0.12
            local step = Music.sound and math.max(0.12,(Music.introDuration-exitHold-exitMotion)/#tabs) or 0.12
            for i,tab in ipairs(tabs) do
                tab.Layout()
                for _,item in ipairs(tab.Page:GetDescendants()) do
                    if item:IsA("TextButton") or item:IsA("ImageButton") or item:IsA("TextBox") then
                        count += 1
                    end
                end
                stage.Text = "Organizando "..tab.Btn.Name
                detail.Text = string.format("%d de %d abas  ·  %d controles",i,#tabs,count)
                local fraction = i/(#tabs+1)
                percent.Text = math.floor(fraction*100).."%"
                move(fill,step-0.01,{Size=UDim2.new(fraction,0,1,0)})
                task.wait(step)
            end
            stage.Text = "Interface pronta"
            detail.Text = "Menu  ·  barra superior"
            percent.Text = "100%"
            move(fill,0.12,{Size=UDim2.new(1,0,1,0)})
            task.wait(exitHold)
            place(-10,exitMotion)
            move(border,exitMotion,{Transparency=1})
            task.wait(exitMotion)
        end
        return {card=card,place=place,present=present}
    end
    local loading = loadingCard()

    local Header = panel(Main,"Header",Themes.Sidebar,10)
    Header.Size = UDim2.new(1,0,0,36)
    local rule = panel(Header,"Divider",Themes.Border)
    rule.Size = UDim2.new(1,0,0,1)
    rule.Position = UDim2.new(0,0,1,-1)
    local Brand = brand(Header,26,true)
    Brand.Position = UDim2.fromOffset(8,5)
    local Title = label(Header,"Title","ShiKopo",Style.Size.Brand,Themes.Text)
    Title.Position = UDim2.fromOffset(40,3)
    Title.Size = UDim2.fromOffset(80,30)
    local version = label(Header,"Version","v" .. Runtime.Version,Style.Size.Caption,Themes.TextDim)
    version.Position = UDim2.fromOffset(119,10)
    version.Size = UDim2.fromOffset(46,16)
    local TabContainer = panel(Main,"Tabs",Themes.Sidebar)
    TabContainer.BackgroundTransparency = 1

    -- Profile Section
    local Profile = Instance.new("Frame")
    Profile.Name = "Profile"
    Profile.Size = UDim2.fromOffset(120,34)
    Profile.Position = UDim2.new(1,-290,0,1)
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
    local filter = Instance.new("TextBox")
    filter.Name = "Filter"
    filter.BackgroundColor3 = Themes.Element
    filter.TextColor3 = Themes.Text
    filter.PlaceholderColor3 = Themes.TextDim
    filter.PlaceholderText = "Buscar no Hub"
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
    minimize.Size = UDim2.fromOffset(26,26)
    minimize.Parent = Main
    local mc = Instance.new("UICorner")
    mc.CornerRadius = UDim.new(0,Style.Radius.Panel)
    mc.Parent = minimize
    local empty = panel(Pages,"Empty",Themes.GroupDB,Style.Radius.Panel)
    empty.Position = UDim2.fromOffset(6,2)
    empty.Size = UDim2.new(1,-22,0,116)
    empty.Visible = false
    revealRow(empty,5)
    empty.ZIndex = 5
    local emptyTitle = label(empty,"Title","Nenhum resultado",Style.Size.Control,Themes.Text)
    emptyTitle.Size = UDim2.new(1,-24,0,20)
    emptyTitle.Position = UDim2.fromOffset(12,15)
    emptyTitle.TextXAlignment = Enum.TextXAlignment.Center
    local hint = label(empty,"Hint","Tente outro nome, categoria ou página.",Style.Size.Detail,Themes.TextDim)
    hint.Size = UDim2.new(1,-24,0,18)
    hint.Position = UDim2.fromOffset(12,38)
    hint.TextXAlignment = Enum.TextXAlignment.Center
    local clear = Instance.new("TextButton")
    clear.Name = "Clear"
    clear.Text = "Limpar busca"
    clear.Font = Style.Font.Control
    clear.TextSize = Style.Size.Body
    clear.TextColor3 = Themes.White
    clear.Size = UDim2.fromOffset(124,30)
    clear.Position = UDim2.new(0.5,-62,0,68)
    clear.BorderSizePixel = 0
    Style.paint(clear,"BackgroundColor3","Field")
    clear.Parent = empty
    local clearCorner = Instance.new("UICorner")
    clearCorner.CornerRadius = UDim.new(0,Style.Radius.Control)
    clearCorner.Parent = clear
    Runtime:Connect(clear.MouseButton1Click,function()
        filter.Text = ""
        filter:CaptureFocus()
    end)

    TabContainer.Size = UDim2.new(1,-20,0,28)
    TabContainer.Position = UDim2.fromOffset(12,38)
    Pages.BackgroundTransparency = 1
    Pages.Position = UDim2.fromOffset(3,68)
    Pages.Size = UDim2.new(1,-4,1,-68)
    filter.Size = UDim2.fromOffset(124,24)
    filter.Position = UDim2.new(1,-164,0,6)
    minimize.Position = UDim2.new(1,-34,0,5)

    -- Only the viewport sizes the panel. Content changes affect the scroll canvas.
    local function reflow()
        local w,h = viewport()
        local width = 456
        local available = math.max(1,h-desk.top-8)
        local height = math.clamp(math.min(available,math.floor(h*0.84)),416,700)
        local scale = math.min(1,(w-16)/(width+(desk.side and desk.drawerWidth or 0)),available/416)
        settle(Main)
        desktopScale.Scale = scale
        Main.Size = UDim2.fromOffset(width,height)
        for _,tab in ipairs(Window.Tabs) do tab.Layout() end
        if desk.moved[Main] then
            contain(Main,Main.Position.X.Offset,Main.Position.Y.Offset)
        else
            local x = w-width*scale-16
            contain(Main,math.floor(x),math.floor((h+desk.top-height*scale)/2))
        end
        if desk.mini then
            center(desk.mini,220,100)
            if not desk.moved[desk.mini] then contain(desk.mini,math.floor((w-220)/2),desk.top) end
        end
        for _,dialog in ipairs(dialogs) do layoutDialog(dialog) end
        if loading then loading.place(0) end
    end

    function Window.Reveal()
        Runtime:Spawn(function()
            -- A cosmetic failure must never leave the desktop locked.
            Runtime:Try("abertura",loading.present,Window.Tabs)
            if not Runtime.Alive then return end
            loading.card:Destroy()
            loading = nil
            ready = true
            Main.Visible = true
            desk.bar.Visible = true
            Music:fadeTo(10,3.5)
            if Runtime.Jobs.MusicWaitVolume then
                Notify("Roblox no mudo. Aumente o volume do jogo para ouvir a abertura ou use o Player em Configs.")
            else
                Notify("ShiKopo " .. Runtime.Version .. " pronto. Use Menu na barra superior.")
            end
        end)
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

