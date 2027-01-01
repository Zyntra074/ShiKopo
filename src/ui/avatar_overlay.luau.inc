    -- All coordinates are local to the 160 x 220 viewport, before desktop scaling.
    local function createAvatarOverlay(parent,camera)
        local target
        local layer = panel(parent,"PreviewESP",Themes.Background)
        layer.Size = UDim2.fromScale(1,1)
        layer.BackgroundTransparency = 1
        layer.Visible = false
        layer.ClipsDescendants = true
        layer.ZIndex = 3
        local white = Color3.new(1,1,1)
        local tracer = panel(layer,"Tracer",white)
        tracer.AnchorPoint = Vector2.new(0.5,0.5)
        local box = panel(layer,"Box",white)
        box.BackgroundTransparency = 1
        local stroke = Instance.new("UIStroke")
        stroke.Thickness = 2
        stroke.Parent = box
        local tag = label(layer,"NameTag","",12,white)
        tag.TextXAlignment = Enum.TextXAlignment.Center
        tag.TextStrokeTransparency = 0.12
        tag.TextStrokeColor3 = Color3.new(0,0,0)
        local health = panel(layer,"HealthBar",Color3.fromRGB(255,0,0))
        health.BackgroundTransparency = 1
        local lost = panel(health,"Lost",Color3.fromRGB(255,0,0))
        lost.BackgroundTransparency = 0.4
        local fill = panel(health,"Remaining",Color3.fromRGB(0,255,0))
        fill.AnchorPoint = Vector2.new(0,1)
        fill.Position = UDim2.fromScale(0,1)
        fill.BackgroundTransparency = 0.4
        local inventory = panel(layer,"Inventory",white)
        inventory.BackgroundTransparency = 1
        inventory.Size = UDim2.fromOffset(160,18)
        local slots,items,nextScan = {},{},0
        local function scan(now)
            table.clear(items)
            for _,source in ipairs({target.Character,target:FindFirstChild("Backpack")}) do
                for _,item in ipairs(source:GetChildren()) do
                    if item:IsA("Tool") then table.insert(items,item) end
                    if #items==9 then break end
                end
                if #items==9 then break end
            end
            local step = math.min(24,math.floor(160/math.max(1,#items)))
            for i,item in ipairs(items) do
                local cell = slots[i]
                if not cell then
                    cell = label(inventory,"Slot"..i,"",10,white)
                    cell.TextXAlignment = Enum.TextXAlignment.Center
                    cell.TextStrokeTransparency = 0.1
                    cell.BorderSizePixel = 0
                    cell.BackgroundTransparency = 0.15
                    slots[i] = cell
                end
                local held = item.Parent==target.Character
                cell.Visible = true
                cell.BackgroundColor3 = held and Color3.fromRGB(255,200,0) or Color3.fromRGB(35,35,45)
                cell.TextColor3 = held and white or Color3.fromRGB(200,200,210)
                cell.Text = item.Name:sub(1,(utf8.offset(item.Name,4) or (#item.Name+1))-1)
                cell.TextSize = step<21 and 8 or 10
                cell.Size = UDim2.fromOffset(step-2,18)
                cell.Position = UDim2.fromOffset(math.floor((160-#items*step)/2)+(i-1)*step+1,0)
            end
            for i=#items+1,#slots do slots[i].Visible=false end
            nextScan = now+0.5
        end
        local corners = {}
        local radius = 0
        local focal = 110/math.tan(math.rad(camera.FieldOfView/2))
        local function project(point)
            local p = camera.CFrame:PointToObjectSpace(point)
            local k = focal/-p.Z
            return 80+p.X*k,110-p.Y*k
        end
        local overlay = {}
        function overlay.reset(bounds,size,owner)
            target = owner
            tag.Text = owner and owner.Name or ""
            layer.Visible=false
            table.clear(corners)
            table.clear(items)
            nextScan=0
            if not bounds then return end
            radius = size.Magnitude/2
            for i=0,7 do
                corners[i+1]=bounds:PointToWorldSpace(Vector3.new(
                    (i%2-0.5)*size.X,(math.floor(i/2)%2-0.5)*size.Y,(math.floor(i/4)-0.5)*size.Z))
            end
        end
        local fontSize = 12
        function overlay.depth(base)
            if not ESPCore:IsEnabled() then return base end
            local reserve = math.max(env.ESPNames and fontSize+6 or 0,env.ESPInventory and 25 or 0)
            -- Fit the bounding sphere inside the remaining vertical field at all pitches.
            local required = radius*math.sqrt(1+(focal/(110-reserve))^2)
            return math.max(required,env.ESPHealth and base*1.08 or base)
        end
        local last = -1
        function overlay.update()
            if not ESPCore:IsEnabled() or #corners==0 then
                if layer.Visible then layer.Visible=false; nextScan=0 end
                return
            end
            local now = os.clock()
            if layer.Visible and now-last<1/60-1e-6 then return end
            last=now
            local character = target.Character
            local humanoid = character and character:FindFirstChildOfClass("Humanoid")
            layer.Visible = humanoid~=nil and humanoid.Health>0
            if not layer.Visible then return end
            local top,bottom = 220,0
            for _,corner in ipairs(corners) do
                local _,y = project(corner)
                top,bottom = math.min(top,y),math.max(bottom,y)
            end
            box.Visible = env.ESPBox==true
            top,bottom = math.max(2,math.floor(top)),math.min(218,math.ceil(bottom))
            -- Match the ESP aspect ratio even when the rig turns sideways.
            local rootX,rootY = project(Vector3.new(0,0,0))
            local width = math.round((bottom-top)*0.6)
            local left = math.clamp(math.round(rootX-width/2),2,(env.ESPHealth and 152 or 158)-width)
            local right = left+width
            local teamColor = ESPCore.TeamColor(target)
            stroke.Color = teamColor or env.ESPBoxColor
            box.Position = UDim2.fromOffset(left,top)
            box.Size = UDim2.fromOffset(width,bottom-top)
            tag.Visible = env.ESPNames==true
            if tag.Visible then
                tag.TextSize = fontSize
                tag.TextColor3 = teamColor or env.ESPNamesColor
                tag.Size = UDim2.fromOffset(156,tag.TextSize+3)
                tag.Position = UDim2.fromOffset(2,math.max(0,top-tag.TextSize-5))
            end
            health.Visible = env.ESPHealth==true
            if health.Visible then
                health.Position = UDim2.fromOffset(math.min(157,right+4),top)
                health.Size = UDim2.fromOffset(3,bottom-top)
                local ratio = humanoid.MaxHealth>0 and math.clamp(humanoid.Health/humanoid.MaxHealth,0,1) or 0
                fill.Size = UDim2.new(1,0,ratio,0)
                lost.Size = UDim2.new(1,0,1-ratio,0)
            end
            tracer.Visible = env.ESPTracers==true
            if tracer.Visible then
                local dx,dy = rootX-80,rootY-220
                tracer.BackgroundColor3 = teamColor or env.ESPTracersColor
                tracer.Position = UDim2.fromOffset(80+dx/2,220+dy/2)
                tracer.Size = UDim2.fromOffset(math.sqrt(dx*dx+dy*dy),1.5)
                tracer.Rotation = math.deg(math.atan2(dy,dx))
            end
            if env.ESPInventory then
                if now>=nextScan then scan(now) end
                inventory.Visible = #items>0
                inventory.Position = UDim2.fromOffset(0,math.min(201,bottom+5))
            else
                inventory.Visible=false
                nextScan=0
            end
        end
        return overlay
    end
