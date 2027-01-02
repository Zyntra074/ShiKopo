    -- Anchoring a clone freezes its current animation frame. Rebuild the rest
    -- transforms from the root before measuring it, including accessory welds.
    local function restPose(copy)
        local links = {}
        local function connect(a,b,delta)
            links[a] = links[a] or {}
            table.insert(links[a],{part=b,delta=delta})
        end
        for _,node in ipairs(copy:GetDescendants()) do
            local a,b,delta
            if node:IsA("Motor6D") or node:IsA("Weld") or node:IsA("ManualWeld") then
                if node:IsA("Motor6D") then node.Transform = CFrame.new() end
                a,b = node.Part0,node.Part1
                delta = node.C0*node.C1:Inverse()
            elseif node:IsA("AnimationConstraint") or node:IsA("RigidConstraint") then
                if node:IsA("AnimationConstraint") then node.Transform = CFrame.new() end
                local first,second = node.Attachment0,node.Attachment1
                if first and second then
                    a,b = first.Parent,second.Parent
                    delta = first.CFrame*second.CFrame:Inverse()
                end
            elseif node:IsA("WeldConstraint") then
                a,b = node.Part0,node.Part1
                if a and b then delta = a.CFrame:Inverse()*b.CFrame end
            elseif node:IsA("Bone") then
                node.Transform = CFrame.new()
            end
            if a and b and a:IsA("BasePart") and b:IsA("BasePart")
                and a:IsDescendantOf(copy) and b:IsDescendantOf(copy) then
                connect(a,b,delta)
                connect(b,a,delta:Inverse())
            end
        end
        local root = copy.PrimaryPart
        local queue,frames = {root},{[root]=CFrame.new()}
        local index = 1
        while index<=#queue do
            local part = queue[index]
            index += 1
            part.CFrame = frames[part]
            if links[part] then
                for _,link in ipairs(links[part]) do
                    if not frames[link.part] then
                        frames[link.part] = frames[part]*link.delta
                        table.insert(queue,link.part)
                    end
                end
            end
        end
    end

    local function createAvatarPreview(host)
        local target
        local width,height,pad = 184,264,8
        local card = panel(host or ScreenGui,"AvatarPreview",Themes.Sidebar,8)
        card.Size = UDim2.fromOffset(width,height)
        card.Active,card.Visible = true,false
        if host then
            card.Position = UDim2.fromOffset(432,10)
        else
            card.ZIndex = 60
        end
        local scale = host and host:FindFirstChildOfClass("UIScale") or Instance.new("UIScale")
        if not host then
            scale.Scale = 1
            scale.Parent = card
        end
        local title = label(card,"Title","Outline",host and Style.Size.Control or Style.Size.Caption,Themes.Text)
        title.Position = UDim2.fromOffset(12,4)
        title.Size = UDim2.fromOffset(60,22)
        local name = label(card,"Player","",host and Style.Size.Control or Style.Size.Detail,Themes.TextDim)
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
        local overlay = createAvatarOverlay(rim,camera)
        local world = Instance.new("WorldModel")
        world.Name = "Scene"
        world.Parent = view
        local status = label(rim,"Status","Aguardando avatar",Style.Size.Detail,Themes.TextDim)
        status.Size = UDim2.fromScale(1,1)
        status.TextXAlignment = Enum.TextXAlignment.Center
        local active,dirty,drag,desired,model,pending,sourceRig
        local watches,characterEvents = {},{}
        local center,distance,orbit,render,spinStart
        local yaw,pitch,manualAt = 0,0,nil
        local spin,tilt = math.rad(18),math.rad(45)
        local function pose()
            local now = os.clock()
            if not manualAt then return spin*(now-spinStart),0 end
            local idle = math.max(0,now-manualAt-4)
            local t = math.min(1,idle/0.5)
            -- Integrate a linear speed ramp, then keep the angular speed constant.
            local turn = idle<0.5 and idle*idle or idle-0.25
            return yaw+spin*turn,pitch*(1-t*t*(3-2*t))
        end
        local function renderOrbit()
            if not center or not card.Visible then return end
            local a,b = pose()
            local depth = overlay.depth(distance)
            local radius = depth*math.cos(b)
            -- Orbit the camera about +Y so the avatar turns clockwise from above.
            local offset = Vector3.new(-radius*math.sin(a),depth*math.sin(b),-radius*math.cos(a))
            camera.CFrame = CFrame.lookAt(center+offset,center)
            overlay.update()
        end
        local function clear(list)
            for _,connection in ipairs(list) do Runtime:Disconnect(connection) end
            table.clear(list)
        end
        local function discard()
            Runtime:Cancel(pending)
            overlay.reset()
            center,orbit,manualAt = nil,nil,nil
            yaw,pitch = 0,0
            pending = nil
            if model then model:Destroy(); model=nil end
            status.Text,status.Visible = "Aguardando avatar",true
        end
        local function rebuild()
            pending = nil
            local source = target and target.Character
            if not active or not source or source~=sourceRig or not source:FindFirstChild("HumanoidRootPart") then return end
            local previous = source.Archivable
            source.Archivable = true
            local ok,copy = pcall(source.Clone,source)
            source.Archivable = previous
            if not ok or not copy then status.Text="Avatar indisponível"; return end
            local built,err = pcall(function()
                for _,node in ipairs(copy:GetDescendants()) do
                    if node:IsA("LuaSourceContainer") or node:IsA("Animator") or node:IsA("Tool") or node:IsA("Sound")
                        or node:IsA("LayerCollector") or node:IsA("ParticleEmitter") or node:IsA("Trail") then
                        node:Destroy()
                    elseif node:IsA("BasePart") then
                        node.Anchored,node.CanCollide,node.LocalTransparencyModifier = true,false,0
                    end
                end
                copy.PrimaryPart = assert(copy:FindFirstChild("HumanoidRootPart"))
                copy:PivotTo(CFrame.new())
                restPose(copy)
                local box,size = copy:GetBoundingBox()
                -- Fixed orbit radius covers all headings, even with wide accessories.
                local vfov = math.rad(camera.FieldOfView/2)
                local hfov = math.atan(math.tan(vfov)*160/220)
                local radial = math.sqrt(size.X^2+size.Z^2)/2
                local vertical = size.Magnitude/2/math.sin(vfov)
                local horizontal = radial/math.sin(hfov)+size.Y/2*math.sin(tilt)
                local front = size.Z/2+math.max(size.Y,size.X*220/160)*0.54/math.tan(vfov)
                local radius = math.max(front*1.14,vertical*1.02,horizontal*1.02)
                assert(radius>0 and radius<math.huge)
                copy.Parent = world
                if not center then spinStart = os.clock() end
                center,distance = box.Position,radius
                overlay.reset(box,size,target)
            end)
            if not built then
                copy:Destroy()
                status.Text="Avatar indisponível"
                warn("[ShiKopo Outline] "..tostring(err))
                return
            end
            if model then model:Destroy() end
            model,status.Visible = copy,false
            renderOrbit()
            view.ImageTransparency = 1
            TweenService:Create(view,opening,{ImageTransparency=0}):Play()
        end
        local function schedule()
            Runtime:Cancel(pending)
            pending = Runtime:Delay(0.15,rebuild)
        end
        local function character(source)
            sourceRig = source
            clear(characterEvents)
            discard()
            if not active or not source then return end
            for _,signal in ipairs({source.ChildAdded,source.ChildRemoved}) do
                table.insert(characterEvents,Runtime:Connect(signal,schedule))
            end
            rebuild()
        end
        local ownerEvents = {}
        local function bind(owner)
            clear(ownerEvents)
            target = owner
            name.Text = owner and (owner.DisplayName or owner.Name) or ""
            if owner then
                local function listen(signal,callback)
                    table.insert(ownerEvents,Runtime:Connect(signal,function(source)
                        if target==owner then callback(source) end
                    end))
                end
                listen(owner.CharacterAdded,character)
                listen(owner.CharacterRemoving,function(source)
                    if not source or sourceRig==source then character(nil) end
                end)
                if owner.CharacterAppearanceLoaded then
                    listen(owner.CharacterAppearanceLoaded,function(source)
                        if source==owner.Character then schedule() end
                    end)
                end
            end
            character(owner and owner.Character)
        end

        -- Find the nearest unobstructed rectangle. While dragging, the pointer
        -- must cross the far edge of a blocker before the preview can pass it.
        local function layout()
            if not dirty or not active or not Main.Visible then return end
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
                                    -- A grip near an edge can leave the old side closer even
                                    -- after crossing. Prefer the far side when it is free.
                                    if (acrossX and ((ly>=b.b and p.Y<=b.y and y>=b.b) or
                                        (ly+lh<=b.y and p.Y>=b.b and y+ch<=b.y)))
                                        or (acrossY and ((lx>=b.r and p.X<=b.x and x>=b.r) or
                                        (lx+lw<=b.x and p.X>=b.r and x+cw<=b.x))) then
                                        score += w*w+h*h
                                    end
                                    if (acrossY and ((lx+lw<=b.x and x>=b.r and p.X<b.r) or (lx>=b.r and x+cw<=b.x and p.X>b.x)))
                                        or (acrossX and ((ly+lh<=b.y and y>=b.b and p.Y<b.b) or (ly>=b.b and y+ch<=b.y and p.Y>b.y))) then
                                        free=false; break
                                    end
                                end
                            end
                            if free and (not best or score<best) then best,bx,by=score,x,y end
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
            drag,orbit = nil,nil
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
            local origin = host and card.AbsolutePosition-ScreenGui.AbsolutePosition
                or Vector2.new(card.Position.X.Offset,card.Position.Y.Offset)
            local offset = p-origin
            local x,y = offset.X/scale.Scale,offset.Y/scale.Scale
            if center and x>=12 and x<172 and y>=31 and y<251 then
                orbit = p
                yaw,pitch = pose()
                manualAt = os.clock()
                return
            end
            if not host then drag = {pointer=p,offset=offset} end
        end)
        Runtime:Connect(UIS.InputChanged,function(input)
            if not (drag or orbit) or input.UserInputType~=Enum.UserInputType.MouseMovement then return end
            local p = Vector2.new(input.Position.X,input.Position.Y)-ScreenGui.AbsolutePosition
            if orbit then
                local delta = p-orbit
                if delta.X==0 and delta.Y==0 then return end
                local a,b = pose()
                yaw = (a-delta.X*math.pi/(160*scale.Scale))%(2*math.pi)
                pitch = math.clamp(b-delta.Y*tilt/(110*scale.Scale),-tilt,tilt)
                orbit,manualAt = p,os.clock()
                renderOrbit()
                return
            end
            drag.pointer = p
            desired = drag.pointer-drag.offset
            invalidate()
            layout()
        end)
        local function release()
            if drag then desired=Vector2.new(card.Position.X.Offset,card.Position.Y.Offset) end
            drag,orbit=nil,nil
        end
        Runtime:Connect(UIS.InputEnded,function(input)
            if input.UserInputType==Enum.UserInputType.MouseButton1 then release() end
        end)
        Runtime:Connect(UIS.WindowFocusReleased,release)
        if host then
            return function(owner)
                if owner==target then return end
                release()
                Runtime:Disconnect(render)
                render = nil
                active = owner~=nil
                card.Visible = active
                bind(owner)
                if active then render = Runtime:Connect(RunService.RenderStepped,renderOrbit) end
            end
        end
        local requested = false
        local function syncPreview()
            local enabled = requested and Main.Visible
            if active==enabled then return end
            active=enabled
            release()
            clear(watches)
            bind(enabled and player or nil)
            Runtime:Disconnect(nextLayout)
            nextLayout = nil
            Runtime:Disconnect(render)
            render = nil
            if not enabled then card.Visible=false; return end
            render = Runtime:Connect(RunService.RenderStepped,renderOrbit)
            for _,node in ipairs(ScreenGui:GetChildren()) do watch(node) end
            watch(desk.bar.Tooltip)
            table.insert(watches,Runtime:Connect(ScreenGui.ChildAdded,watch))
            table.insert(watches,Runtime:Connect(ScreenGui.ChildRemoved,invalidate))
            table.insert(watches,Runtime:Connect(ScreenGui:GetPropertyChangedSignal("AbsoluteSize"),invalidate))
            layout()
            renderOrbit()
        end
        Runtime:Connect(Main:GetPropertyChangedSignal("Visible"),syncPreview)
        function Window:PreviewAvatar(enabled)
            requested = enabled==true
            syncPreview()
        end
    end
    createAvatarPreview()
