    local dots = {}
    local drag,rim
    local actions = game:GetService("ContextActionService")
    local wheelAction = "ShiKopoMinimapZoom"
    local wheelStep,edgeWidth = 10,8
    local wheelBound = false
    local forwardX,forwardZ = 0,-1
    local headingUp = env.MinimapHeadingUp==true
    local angle
    local function frame(parent,name,w,h,color,z)
        local f = Instance.new("Frame")
        f.Name,f.BorderSizePixel,f.ZIndex = name,0,z
        f.Size = UDim2.fromOffset(w,h)
        f.BackgroundColor3 = color or ink
        f.BackgroundTransparency = color and 0 or 1
        f.Parent = parent
        return f
    end
    local function outline(f,width,alpha)
        local line = Instance.new("UIStroke")
        line.Color,line.Thickness,line.Transparency = ink,width,alpha
        line.Parent = f
        return line
    end
    -- Silhueta preenchida com recorte na base. Dispensa fonte e imagem remota.
    local function arrow(parent,name,color,large)
        local w,h = large and 11 or 7,large and 13 or 6
        local body = frame(parent,name,w,h,nil,2)
        body.AnchorPoint,body.Position = centered,UDim2.fromScale(0.5,0.5)
        local function strip(x,y,n)
            local line = frame(body,"Fill",n,large and 1.4 or 1,color,1)
            line.Position = UDim2.fromOffset(x,y)
        end
        local half = (w-1)/2
        local notch = large and 3 or 1
        for y=0,h-1 do
            local r = math.floor(half*y/(h-1)+0.5)
            local cut = math.floor((y-h+1+notch)*(half-1)/notch+0.5)
            if cut<=0 then
                strip(half-r,y,r*2+1)
            else
                strip(half-r,y,r-cut+1)
                strip(half+cut,y,r-cut+1)
            end
        end
        return body
    end
    local function marker(other)
        local dot = frame(canvas,"Player"..other.UserId,5,5,white,3)
        dot.AnchorPoint = centered
        Instance.new("UICorner",dot).CornerRadius = UDim.new(1,0)
        outline(dot,1,0.2)
        local entry = {dot=dot,level=0}
        dots[other] = entry
        return entry
    end
    local function remove(other)
        if dots[other] then dots[other].dot:Destroy(); dots[other]=nil end
    end
    local function altitude(entry,value,side,shift)
        if value==entry.level and side==entry.side and shift==entry.shift then return end
        entry.level,entry.side,entry.shift = value,side,shift
        if value==0 then
            if entry.stack then entry.stack.Visible=false end
            return
        end
        local n = abs(value)
        if not entry.stack then
            entry.stack = frame(entry.dot,"Elevation",7,16,nil,2)
            entry.stack.AnchorPoint = centered
        end
        local stack = entry.stack
        stack.Visible,stack.Rotation = true,value>0 and 0 or 180
        stack.Position = UDim2.new(0.5,side*9,0.5,shift)
        for i=1,3 do
            if i<=n then
                local f = entry[i] or arrow(stack,"Arrow"..i,white,false)
                entry[i] = f
                f.Position,f.Visible = UDim2.new(0.5,0,0.5,(i-(n+1)*0.5)*5),true
            elseif entry[i] then
                entry[i].Visible=false
            end
        end
    end
    local function markers(pos,cos,sin,k)
        local radius = size*0.5
        for _,other in ipairs(Runtime:GetPlayers()) do
            if other==player then continue end
            local char = other.Character
            local root = char and (char:FindFirstChild("HumanoidRootPart") or char:FindFirstChild("Head"))
            local hum = root and char:FindFirstChildOfClass("Humanoid")
            local p = hum and hum.Health>0 and root.Position
            local entry = dots[other]
            if valid(p) then
                local dx,dz = p.X-pos.X,p.Z-pos.Z
                local x,y = (dx*cos-dz*sin)*k,(dx*sin+dz*cos)*k
                if (round and x*x+y*y<=radius*radius)
                    or (not round and max(abs(x),abs(y))<=radius) then
                    entry = entry or marker(other)
                    local delta = level(p.Y-pos.Y)
                    local edge = radius-4
                    if round then
                        local r = sqrt(x*x+y*y)
                        if r>edge then x,y=x*edge/r,y*edge/r end
                    else
                        x,y = math.clamp(x,-edge,edge),math.clamp(y,-edge,edge)
                    end
                    -- Mover apenas a coluna de setas quando ela cruzaria a borda.
                    local side,shift = 1,0
                    if delta~=0 then
                        local height = 3+(abs(delta)-1)*2.5
                        local bound = radius-1
                        if x>0 and (round and (x+13)^2+(abs(y)+height)^2>bound^2 or x+13>bound) then
                            side = -1
                        end
                        if round then bound = sqrt(max(0,bound^2-(abs(x+side*9)+4)^2)) end
                        bound = max(0,bound-height)
                        shift = math.clamp(y,-bound,bound)-y
                    end
                    local color = Runtime:MarkColor(other) or (other.Team and other.TeamColor and other.TeamColor.Color) or white
                    if entry.color~=color then entry.dot.BackgroundColor3,entry.color=color,color end
                    if x~=entry.x or y~=entry.y then
                        entry.dot.Position = UDim2.new(0.5,x,0.5,y)
                        entry.x,entry.y = x,y
                    end
                    altitude(entry,delta,side,shift)
                    if not entry.dot.Visible then entry.dot.Visible=true end
                    continue
                end
            end
            if entry and entry.dot.Visible then entry.dot.Visible=false end
        end
    end

    local function highlight(on)
        if rim then rim.Color = on and Color3.fromRGB(184,172,255) or ink end
    end
    local function releaseDrag()
        drag = nil
        highlight(false)
    end
    local savedPosition
    local function place(x,y)
        local bounds = Runtime.Gui.AbsoluteSize
        savedPosition={x=x,y=y}
        if not container or bounds.X<size or bounds.Y<size then return end
        container.Position = UDim2.fromOffset(math.clamp(x,0,bounds.X-size),math.clamp(y,0,bounds.Y-size))
    end
    -- O interior move o HUD. A borda redimensiona em torno do ponto oposto.
    local function hit(point)
        local half = size/2
        local x = point.X-container.AbsolutePosition.X-half
        local y = point.Y-container.AbsolutePosition.Y-half
        local r = round and sqrt(x*x+y*y) or max(abs(x),abs(y))
        if r>half then return end
        if r<half-edgeWidth then return 0,0 end
        if round then return x/r,y/r end
        local a = abs(x)>=half-edgeWidth and math.sign(x) or 0
        local b = abs(y)>=half-edgeWidth and math.sign(y) or 0
        return a,b
    end
    local function topmost(point)
        for _,node in ipairs(guiRoot:GetGuiObjectsAtPosition(point.X,point.Y)) do
            if node==container or node:IsDescendantOf(container) then return true end
            if node:IsDescendantOf(Runtime.Gui) then return false end
        end
        return true
    end
    local function accepts(point)
        if not enabled or not container or not container.Visible or Runtime.Gui.Enabled==false
            or not canvas.Visible or not Runtime.ConfigManager then return end
        local x,y = hit(point)
        if not x then return end
        local ok,front = pcall(topmost,point)
        if ok and not front then return end
        return x,y
    end
    local function overMap()
        return enabled and not drag and not UserInputService:GetFocusedTextBox()
            and accepts(UserInputService:GetMouseLocation())~=nil
    end
    -- A interface ativa pode consumir a roda antes da ação da câmera.
    -- Só InputChanged altera a distância, mesmo quando ambos recebem o evento.
    local function blockCameraZoom()
        return overMap() and Enum.ContextActionResult.Sink or Enum.ContextActionResult.Pass
    end
    local function scroll(delta)
        if delta==0 or not overMap() then return end
        local nextZoom = math.clamp(math.round(zoom-wheelStep*delta),map.MinZoom,map.MaxZoom)
        if nextZoom~=zoom then Runtime.ConfigManager.Controls.minimapZoom.Set(nextZoom) end
    end
    local function bindWheel(on)
        if on==wheelBound then return end
        if on then
            actions:BindActionAtPriority(wheelAction,blockCameraZoom,false,Enum.ContextActionPriority.High.Value+1,Enum.UserInputType.MouseWheel)
        else
            actions:UnbindAction(wheelAction)
        end
        wheelBound = on
    end
    local function begin(input)
        if locked or drag or input.UserInputType~=Enum.UserInputType.MouseButton1 then return end
        local a,b = accepts(input.Position)
        if not a then return end
        drag = {point=input.Position,origin=container.AbsolutePosition-Runtime.Gui.AbsolutePosition,
            size=size,a=a,b=b}
        highlight(a~=0 or b~=0)
    end
    local function inputChanged(input)
        if input.UserInputType==Enum.UserInputType.MouseWheel then
            scroll(input.Position.Z)
            return
        end
        if not drag or input.UserInputType~=Enum.UserInputType.MouseMovement then return end
        local delta = input.Position-drag.point
        local a,b = drag.a,drag.b
        if a==0 and b==0 then
            place(drag.origin.X+delta.X,drag.origin.Y+delta.Y)
            return
        end
        local change = (delta.X*a+delta.Y*b)/(a*a+b*b)
        local nextSize = math.clamp(math.round(drag.size+change),map.MinSize,map.MaxSize)
        if nextSize==size then return end
        Runtime.ConfigManager.Controls.minimapSize.Set(nextSize)
        local offset = (drag.size-size)/2
        place(math.round(drag.origin.X+offset*(1-a)),math.round(drag.origin.Y+offset*(1-b)))
    end
    local function init()
        if container then return end
        if not Runtime.Gui then return end
        container = frame(Runtime.Gui,"ShiKopoMinimap",size,size,nil,1)
        container.Active = true
        container.Position = UDim2.new(1,-size-20,0,20)
        if savedPosition then place(savedPosition.x,savedPosition.y) end
        canvas = Instance.new("CanvasGroup")
        canvas.Name,canvas.Size = "Map",UDim2.fromScale(1,1)
        canvas.BackgroundColor3,canvas.BackgroundTransparency = Color3.fromRGB(26,28,38),0.16
        canvas.BorderSizePixel,canvas.ClipsDescendants = 0,true
        canvas.Parent = container
        corner = Instance.new("UICorner",canvas)
        corner.CornerRadius = UDim.new(round and 1 or 0,0)
        rim = outline(canvas,1,0.15)
        layer = frame(canvas,"Terrain",size,size,nil,1)
        layer.AnchorPoint,layer.Position = centered,UDim2.fromScale(0.5,0.5)
        pointer = frame(canvas,"Heading",13,15,nil,5)
        pointer.AnchorPoint,pointer.Position = centered,UDim2.fromScale(0.5,0.5)
        local shadow = arrow(pointer,"Shadow",ink,true)
        shadow.Position,shadow.ZIndex = UDim2.new(0.5,0,0.5,1),1
        arrow(pointer,"Pointer",white,true)
        Runtime:Connect(container.InputBegan,begin)
        Runtime:Connect(container.InputChanged,function(input)
            if locked or drag or input.UserInputType~=Enum.UserInputType.MouseMovement then return end
            local a,b = hit(input.Position)
            highlight(a and (a~=0 or b~=0))
        end)
        Runtime:Connect(container.MouseLeave,function() if not drag then highlight(false) end end)
        Runtime:Connect(UserInputService.InputChanged,inputChanged)
        Runtime:Connect(UserInputService.InputEnded,function(input)
            if input.UserInputType==Enum.UserInputType.MouseButton1 then releaseDrag() end
        end)
        Runtime:Connect(UserInputService.WindowFocusReleased,releaseDrag)
        Runtime:Connect(Runtime.Gui:GetPropertyChangedSignal("AbsoluteSize"),function()
            releaseDrag()
            if savedPosition then place(savedPosition.x,savedPosition.y) end
        end)
    end

    local function characterRoot(owner)
        local char = owner and owner.Character
        local root = char and char:FindFirstChild("HumanoidRootPart")
        local hum = root and char:FindFirstChildOfClass("Humanoid")
        if hum and hum.Health>0 and valid(root.Position) then return root,hum end
    end
    local function localArrow(root,watching,pos,cos,sin,k)
        if not root then pointer.Visible=false return end
        local x,y,rotation = 0,0,0
        if watching then
            local dx,dz = root.Position.X-pos.X,root.Position.Z-pos.Z
            x,y = (dx*cos-dz*sin)*k,(dx*sin+dz*cos)*k
            local radius = size/2
            if (round and x*x+y*y>radius*radius) or max(abs(x),abs(y))>radius then
                pointer.Visible=false
                return
            end
        end
        if watching or not headingUp then
            local heading = root.CFrame.LookVector
            if valid(heading) and heading.X^2+heading.Z^2>0.000001 then
                rotation = math.deg(math.atan2(heading.X*cos-heading.Z*sin,-heading.X*sin-heading.Z*cos))
            end
        end
        if angle~=rotation then angle,pointer.Rotation=rotation,rotation end
        if pointer.Position.X.Offset~=x or pointer.Position.Y.Offset~=y then
            pointer.Position = UDim2.new(0.5,x,0.5,y)
        end
        if not pointer.Visible then pointer.Visible=true end
    end
    local function update()
        if not enabled then return end
        if not container then init() end
        if not container then return end
        local camera = workspace.CurrentCamera
        local mine,localHum = characterRoot(player)
        local root,hum = characterRoot(Runtime.SpectatedPlayer)
        local watching = camera and hum and camera.CameraSubject==hum
        if not watching then root,hum=mine,localHum end
        local pos = root and root.Position
        if not camera or not hum or hum.Health<=0 or not valid(pos) then
            if scanRoot then clearTerrain(false) end
            canvas.Visible=false
            return
        end
        -- Ao espectar, todas as camadas usam os eixos do mundo, com -Z para cima.
        local cos,sin = 1,0
        if not watching then
            local cameraFrame = camera.CFrame
            local look = cameraFrame.LookVector
            if not valid(look) then canvas.Visible=false return end
            local length = sqrt(look.X^2+look.Z^2)
            if length>0.001 then
                forwardX,forwardZ = look.X/length,look.Z/length
            else
                local right = cameraFrame.RightVector
                local span = sqrt(right.X^2+right.Z^2)
                if valid(right) and span>0.001 then forwardX,forwardZ=right.Z/span,-right.X/span end
            end
            cos,sin = -forwardZ,-forwardX
        end
        local k = size/(zoom*2)
        localArrow(mine,watching,pos,cos,sin,k)
        markers(pos,cos,sin,k)
        if terrain then drawTerrain(pos,ground(pos.Y,hum,root),root,cos,sin,k) end
        if not canvas.Visible then canvas.Visible=true end
    end
    local function bounded(value,default,lo,hi)
        local n = tonumber(value)
        return n and n==n and math.clamp(n,lo,hi) or default
    end
    function map:SetEnabled(value)
        enabled = value==true
        env.MinimapEnabled = enabled
        bindWheel(enabled)
        if enabled then
            init()
            if container then container.Visible=true end
            Runtime:SetJob("Minimap",true,RunService.Heartbeat,"Minimap",update)
            update()
        else
            Runtime:SetJob("Minimap",false)
            if container then container.Visible=false end
            releaseDrag()
            clearTerrain(true)
            for other in pairs(dots) do remove(other) end
        end
    end
    function map:SetSize(value)
        size = bounded(value,150,map.MinSize,map.MaxSize)
        env.MinimapSize = size
        if container then
            local old = container.Size.X.Offset
            local p = container.Position
            container.Position=UDim2.new(p.X.Scale,p.X.Offset+(old-size)*p.X.Scale,p.Y.Scale,p.Y.Offset)
            container.Size,layer.Size = UDim2.fromOffset(size,size),UDim2.fromOffset(size,size)
            if p.X.Scale==0 and not drag then place(p.X.Offset,p.Y.Offset) end
        end
    end
    function map:GetPosition()
        return savedPosition and table.clone(savedPosition) or false
    end
    function map:SetPosition(value)
        releaseDrag()
        savedPosition=nil
        if value then place(value.x,value.y)
        elseif container then container.Position=UDim2.new(1,-size-20,0,20) end
    end
    function map:SetLocked(value)
        locked = value==true
        env.MinimapLocked = locked
        if locked then releaseDrag() end
    end
    function map:IsHeadingUp() return headingUp end
    function map:SetHeadingUp(value)
        headingUp = value==true
        env.MinimapHeadingUp = headingUp
        if enabled then update() end
    end
    function map:SetRound(value)
        releaseDrag()
        round = value==true
        env.MinimapRound = round
        if corner then corner.CornerRadius=UDim.new(round and 1 or 0,0) end
        clearTerrain(false)
    end
    function map:SetTerrain(value)
        terrain = value==true
        env.MinimapTerrain = terrain
        if not terrain then clearTerrain(true) end
    end
    function map:SetZoom(value)
        local nextZoom = bounded(value,250,map.MinZoom,map.MaxZoom)
        env.MinimapZoom = nextZoom
        if nextZoom==zoom then return end
        zoom = nextZoom
        -- Reprojetar o conjunto atual até a próxima consulta terminar.
        epoch += 1
        Runtime:Cancel(worker)
        worker = nil
        due = min(due,os.clock()+0.1)
    end
    function map:SetRender(value)
        reach = bounded(value,500,100,2000)
        env.MinimapRender = reach
        clearTerrain(false)
    end
    function map:IsEnabled() return enabled end
    function map:IsTerrain() return terrain end
    function map:IsRound() return round end
    function map:IsLocked() return locked end
    function map:GetSize() return size end
    function map:GetZoom() return zoom end
    function map:GetRender() return reach end
    function map:Destroy()
        local saved = env.MinimapEnabled
        self:SetEnabled(false)
        env.MinimapEnabled = saved
        if container then container:Destroy(); container=nil end
    end
    map:SetSize(env.MinimapSize)
    map:SetRound(env.MinimapRound~=false)
    map:SetLocked(env.MinimapLocked)
    map:SetTerrain(env.MinimapTerrain)
    map:SetZoom(env.MinimapZoom)
    map:SetRender(env.MinimapRender)
    Runtime:Connect(Players.PlayerRemoving,remove)
    Runtime:AddCleanup(function() map:Destroy() end)
    return map
end)()
