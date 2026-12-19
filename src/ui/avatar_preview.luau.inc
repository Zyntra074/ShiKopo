    -- Local avatar only. The preview never shares a camera or rig with the game.
    do
        local width,height,pad = 184,264,8
        local card = panel(ScreenGui,"AvatarPreview",Themes.Sidebar,8)
        card.Size = UDim2.fromOffset(width,height)
        card.Active,card.Visible = true,false
        card.ZIndex = 60
        local scale = Instance.new("UIScale")
        scale.Scale = 1
        scale.Parent = card
        local title = label(card,"Title","Outline",Style.Size.Caption,Themes.Text)
        title.Position = UDim2.fromOffset(12,4)
        title.Size = UDim2.fromOffset(60,22)
        local name = label(card,"Player",player.DisplayName or player.Name,Style.Size.Detail,Themes.TextDim)
        name.Font = Style.Font.Body
        name.TextXAlignment = Enum.TextXAlignment.Right
        name.Position = UDim2.fromOffset(74,4)
        name.Size = UDim2.fromOffset(98,22)
        local rim = panel(card,"Outline",Themes.Background,2)
        rim.Position = UDim2.fromOffset(12,31)
        rim.Size = UDim2.fromOffset(160,220)
        local line = Instance.new("UIStroke")
        line.Thickness,line.Color,line.Transparency = 1,Color3.fromRGB(225,228,242),0.22
        line.Parent = rim
        local view = Instance.new("ViewportFrame")
        view.Name = "Avatar"
        view.BackgroundTransparency = 1
        view.Size = UDim2.fromScale(1,1)
        view.Ambient = Color3.fromRGB(172,175,191)
        view.LightColor = Color3.fromRGB(255,248,239)
        view.LightDirection = Vector3.new(0.45,-0.75,1)
        view.Parent = rim
        local camera = Instance.new("Camera")
        camera.FieldOfView = 26
        camera.Parent = view
        view.CurrentCamera = camera
        local world = Instance.new("WorldModel")
        world.Name = "Scene"
        world.Parent = view
        local status = label(rim,"Status","Aguardando avatar",Style.Size.Detail,Themes.TextDim)
        status.Size = UDim2.fromScale(1,1)
        status.TextXAlignment = Enum.TextXAlignment.Center
        local active,dirty,drag,desired,model,pending
        local watches,characterEvents = {},{}
        local function clear(list)
            for _,connection in ipairs(list) do Runtime:Disconnect(connection) end
            table.clear(list)
        end
        local function discard()
            Runtime:Cancel(pending)
            pending = nil
            if model then model:Destroy(); model=nil end
            status.Text,status.Visible = "Aguardando avatar",true
        end
        local function rebuild()
            pending = nil
            local source = player.Character
            if not active or not source or not source:FindFirstChild("HumanoidRootPart") then return end
            local previous = source.Archivable
            source.Archivable = true
            local ok,copy = pcall(source.Clone,source)
            source.Archivable = previous
            if not ok or not copy then status.Text="Avatar indisponível"; return end
            local built,err = pcall(function()
                for _,node in ipairs(copy:GetDescendants()) do
                    if node:IsA("LuaSourceContainer") or node:IsA("Tool") or node:IsA("Sound")
                        or node:IsA("LayerCollector") or node:IsA("ParticleEmitter") or node:IsA("Trail") then
                        node:Destroy()
                    elseif node:IsA("BasePart") then
                        node.Anchored,node.CanCollide,node.LocalTransparencyModifier = true,false,0
                    end
                end
                copy.PrimaryPart = assert(copy:FindFirstChild("HumanoidRootPart"))
                copy:PivotTo(CFrame.new())
                local box,size = copy:GetBoundingBox()
                local center = box.Position
                -- Vertical FOV, including depth and the narrower horizontal field.
                local half = math.max(size.Y,size.X*220/160)/2
                local distance = size.Z/2+half*1.08/math.tan(math.rad(camera.FieldOfView/2))
                assert(distance>0 and distance<math.huge)
                camera.CFrame = CFrame.lookAt(center-Vector3.new(0,0,distance),center)
                copy.Parent = world
            end)
            if not built then
                copy:Destroy()
                status.Text="Avatar indisponível"
                warn("[ShiKopo Outline] "..tostring(err))
                return
            end
            if model then model:Destroy() end
            model,status.Visible = copy,false
            view.ImageTransparency = 1
            TweenService:Create(view,opening,{ImageTransparency=0}):Play()
        end
        local function schedule()
            Runtime:Cancel(pending)
            pending = Runtime:Delay(0.15,rebuild)
        end
        local function character(source)
            clear(characterEvents)
            discard()
            if not active or not source then return end
            for _,signal in ipairs({source.ChildAdded,source.ChildRemoved}) do
                table.insert(characterEvents,Runtime:Connect(signal,schedule))
            end
            rebuild()
        end
        Runtime:Connect(player.CharacterAdded,character)
        Runtime:Connect(player.CharacterRemoving,function() character(nil) end)
        if player.CharacterAppearanceLoaded then
            Runtime:Connect(player.CharacterAppearanceLoaded,function(source)
                if active and source==player.Character then schedule() end
            end)
        end

        -- Find the nearest unobstructed rectangle. While dragging, the pointer
        -- must cross the far edge of a blocker before the preview can pass it.
        local function layout()
            if not dirty then return end
            dirty = false
            local w,h = viewport()
            local origin = ScreenGui.AbsolutePosition
            local blocks = {}
            local function obstacle(node)
                if node and node~=card and node:IsA("GuiObject") and node.Visible then
                    local p,s = node.AbsolutePosition-origin,node.AbsoluteSize
                    table.insert(blocks,{x=p.X,y=p.Y,r=p.X+s.X,b=p.Y+s.Y})
                end
            end
            for _,node in ipairs(ScreenGui:GetChildren()) do obstacle(node) end
            if desk.bar.Visible then obstacle(desk.bar:FindFirstChild("Tooltip")) end
            local target = desired or Vector2.new(Main.AbsolutePosition.X-origin.X-width-pad,Main.AbsolutePosition.Y-origin.Y)
            local last = card.Position
            local lx,ly = last.X.Offset,last.Y.Offset
            local lw,lh = width*scale.Scale,height*scale.Scale
            for _,k in ipairs({1,0.85,0.7}) do
                local cw,ch = width*k,height*k
                local xmax,ymax = w-cw-pad,h-ch-pad
                if xmax>=pad and ymax>=desk.top then
                    local xs,ys = {math.clamp(target.X,pad,xmax)}, {math.clamp(target.Y,desk.top,ymax)}
                    for _,b in ipairs(blocks) do
                        table.insert(xs,b.x-pad-cw)
                        table.insert(xs,b.r+pad)
                        table.insert(ys,b.y-pad-ch)
                        table.insert(ys,b.b+pad)
                    end
                    local best,bx,by
                    for _,x in ipairs(xs) do
                        for _,y in ipairs(ys) do
                            if x<pad or y<desk.top or x>xmax or y>ymax then continue end
                            local score = (x-target.X)^2+(y-target.Y)^2
                            if best and score>=best then continue end
                            local free = true
                            for _,b in ipairs(blocks) do
                                local acrossX = x<b.r+pad and x+cw>b.x-pad
                                local acrossY = y<b.b+pad and y+ch>b.y-pad
                                if acrossX and acrossY then free=false; break end
                                if drag then
                                    local p = drag.pointer
                                    if (acrossY and ((lx+lw<=b.x and x>=b.r and p.X<b.r) or (lx>=b.r and x+cw<=b.x and p.X>b.x)))
                                        or (acrossX and ((ly+lh<=b.y and y>=b.b and p.Y<b.b) or (ly>=b.b and y+ch<=b.y and p.Y>b.y))) then
                                        free=false; break
                                    end
                                end
                            end
                            if free then best,bx,by=score,x,y end
                        end
                    end
                    if best then
                        scale.Scale = k
                        card.Position = UDim2.fromOffset(math.round(bx),math.round(by))
                        card.Visible = true
                        return
                    end
                end
            end
            card.Visible = false
            drag = nil
        end
        local nextLayout
        local function invalidate()
            dirty = true
            if active and not nextLayout then
                nextLayout = Runtime:Once(RunService.RenderStepped,function()
                    nextLayout = nil
                    layout()
                end)
            end
        end
        local function watch(node)
            if node==card or not node:IsA("GuiObject") then return end
            for _,key in ipairs({"Visible","AbsolutePosition","AbsoluteSize"}) do
                table.insert(watches,Runtime:Connect(node:GetPropertyChangedSignal(key),invalidate))
            end
            invalidate()
        end
        Runtime:Connect(card.InputBegan,function(input)
            if not card.Visible or input.UserInputType~=Enum.UserInputType.MouseButton1 then return end
            local p = Vector2.new(input.Position.X,input.Position.Y)-ScreenGui.AbsolutePosition
            drag = {pointer=p,offset=p-Vector2.new(card.Position.X.Offset,card.Position.Y.Offset)}
        end)
        Runtime:Connect(UIS.InputChanged,function(input)
            if not drag or input.UserInputType~=Enum.UserInputType.MouseMovement then return end
            drag.pointer = Vector2.new(input.Position.X,input.Position.Y)-ScreenGui.AbsolutePosition
            desired = drag.pointer-drag.offset
            invalidate()
            layout()
        end)
        local function release()
            if drag then desired=Vector2.new(card.Position.X.Offset,card.Position.Y.Offset) end
            drag=nil
        end
        Runtime:Connect(UIS.InputEnded,function(input)
            if input.UserInputType==Enum.UserInputType.MouseButton1 then release() end
        end)
        Runtime:Connect(UIS.WindowFocusReleased,release)
        function Window:PreviewAvatar(enabled)
            if active==enabled then return end
            active=enabled
            release()
            clear(watches)
            character(enabled and player.Character or nil)
            Runtime:Disconnect(nextLayout)
            nextLayout = nil
            if not enabled then card.Visible=false; return end
            for _,node in ipairs(ScreenGui:GetChildren()) do watch(node) end
            watch(desk.bar.Tooltip)
            table.insert(watches,Runtime:Connect(ScreenGui.ChildAdded,watch))
            table.insert(watches,Runtime:Connect(ScreenGui.ChildRemoved,invalidate))
            table.insert(watches,Runtime:Connect(ScreenGui:GetPropertyChangedSignal("AbsoluteSize"),invalidate))
            layout()
        end
    end
