    local parts,byPart,free,shown = {},{},{},{}
    local center,scanFeet,scanRoot,worker
    local due,epoch,limit,serial = 0,0,0,0
    local originX,originZ = 0,0
    local lastX,lastY,lastAngle
    local function visible(part)
        return part.Parent and part.Transparency<1 and (part.LocalTransparencyModifier or 0)<1
    end
    local function structure(part)
        if not visible(part) or part:IsA("Terrain") then return false end
        local parent = part.Parent
        while parent and parent~=workspace do
            if parent:IsA("Accessory") or parent:IsA("Tool") or parent:IsA("Hat")
                or parent:IsA("Model") and parent:FindFirstChildOfClass("Humanoid") then return false end
            parent = parent.Parent
        end
        return parent==workspace
    end
    local function recycle(d)
        local f = d.frame
        if not f then return end
        f.Visible = false
        table.insert(free,f)
        d.frame = nil
        shown[d] = nil
    end
    local function clearTerrain(release)
        epoch += 1
        Runtime:Cancel(worker)
        worker,center,scanRoot,due = nil,nil,nil,0
        for d in pairs(shown) do recycle(d) end
        table.clear(parts)
        table.clear(byPart)
        if release then
            for _,f in ipairs(free) do f:Destroy() end
            table.clear(free)
        end
    end
    local function nearFirst(a,b)
        if a.dist==b.dist then return a.order<b.order end
        return a.dist<b.dist
    end
    local function collect(token,pos,feet,root,radius,budget)
        local params = OverlapParams.new()
        params.FilterType = Enum.RaycastFilterType.Exclude
        local excluded = {}
        for _,other in ipairs(Runtime:GetPlayers()) do
            if other.Character then table.insert(excluded,other.Character) end
        end
        params.FilterDescendantsInstances = excluded
        local box = CFrame.new(pos.X,feet-3,pos.Z)
        local batch = min(160,budget)
        local fresh,seen = {},{}
        local function sample(r,cap)
            params.MaxParts = cap
            local candidates = workspace:GetPartBoundsInBox(box,Vector3.new(2*r,24,2*r),params)
            for i,part in ipairs(candidates) do
                if i>cap or epoch~=token then break end
                if not seen[part] and structure(part) then
                    seen[part] = true
                    local d = byPart[part]
                    if not d or d.parent~=part.Parent or d.cf~=part.CFrame or d.size~=part.Size then
                        d = {part=part,parent=part.Parent}
                        if not bounds(d,part.CFrame,part.Size) then d=nil end
                    end
                    if d and classify(d,feet) then
                        local dist = distance2(d,d.x-pos.X,d.z-pos.Z)
                        if dist<=radius*radius then
                            d.order,d.dist = #fresh+1,dist
                            table.insert(fresh,d)
                        end
                    end
                end
                if i%batch==0 then task.wait() end
            end
            return #candidates>=cap
        end
        -- A consulta do motor não promete ordem por distância quando satura.
        if sample(radius,budget*4) and token==epoch then
            sample(min(radius*0.3,48),budget)
        end
        if token~=epoch or root~=scanRoot then return end
        table.sort(fresh,nearFirst)
        table.clear(byPart)
        while #fresh>budget*2 do table.remove(fresh) end
        for _,d in ipairs(fresh) do byPart[d.part]=d end
        for d in pairs(shown) do
            if byPart[d.part]~=d then recycle(d) end
        end
        parts = fresh
        center,scanFeet = pos,feet
        due = os.clock()+(#fresh==0 and 1 or 0.5)
    end
    local function survey(pos,feet,root)
        local range = min(reach,round and zoom or zoom*math.sqrt(2))
        local margin = min(24,range*0.16)
        if scanRoot~=root or limit~=Runtime.MaxMapParts or center and
            (abs(feet-scanFeet)>7 or abs(pos.X-center.X)>range or abs(pos.Z-center.Z)>range) then
            clearTerrain(false)
            limit,scanRoot = Runtime.MaxMapParts,root
            originX,originZ = pos.X,pos.Z
        end
        if worker then return end
        if center and os.clock()<due and abs(feet-scanFeet)<3
            and (pos.X-center.X)^2+(pos.Z-center.Z)^2<margin*margin then return end
        local token = epoch
        local finished = false
        local handle = Runtime:Spawn(function()
            local ok,err = pcall(collect,token,pos,feet,root,range+margin,limit)
            finished = true
            if token~=epoch then return end
            worker = nil
            if not ok then
                center,scanFeet,due = pos,feet,os.clock()+1
                Runtime:Report("minimapa: consulta espacial",err)
            end
        end)
        if not finished then worker=handle end
    end

    -- O reaproveitamento é imediato. Apenas a criação de instâncias é parcelada.
    local creationLimit = 48
    local function tile(d,kind,depth,k)
        local f = d.frame
        if not f then
            f = table.remove(free)
            if not f then
                f = Instance.new("Frame")
                f.AnchorPoint,f.BorderSizePixel = centered,0
                f.Parent = layer
            end
            d.frame,d.kind,d.scale = f,nil,nil
            shown[d] = true
        end
        if kind~=d.kind then
            f.Name,f.BackgroundColor3,f.ZIndex = kind,colors[kind],depth
            f.BackgroundTransparency = depth<=3 and 0.14 or 0.02
            d.kind = kind
        end
        if k~=d.scale or d.version~=serial then
            f.Position = UDim2.new(0.5,(d.x-originX)*k,0.5,(d.z-originZ)*k)
            f.Size = UDim2.fromOffset(max(1.4,2*d.u*k),max(1.4,2*d.v*k))
            f.Rotation = d.angle
            d.scale,d.version = k,serial
        end
        if not f.Visible then f.Visible=true end
    end
    local function drawTerrain(pos,feet,root,cos,sin,k)
        survey(pos,feet,root)
        if abs(originX-pos.X)>512 or abs(originZ-pos.Z)>512 then
            originX,originZ,serial = pos.X,pos.Z,serial+1
        end
        -- Só o contêiner comum se move com o jogador e a câmera.
        local dx,dz = originX-pos.X,originZ-pos.Z
        local x,y = (dx*cos-dz*sin)*k,(dx*sin+dz*cos)*k
        if x~=lastX or y~=lastY then
            lastX,lastY = x,y
            layer.Position = UDim2.new(0.5,x,0.5,y)
        end
        local rotation = math.deg(math.atan2(sin,cos))
        if rotation~=lastAngle then lastAngle,layer.Rotation=rotation,rotation end
        local count,created = 0,0
        for _,d in ipairs(parts) do
            local p = d.part
            local kind,depth
            if count<limit and visible(p) and p.Parent==d.parent and p:IsDescendantOf(workspace) then
                local cf,s = p.CFrame,p.Size
                local current = d.cf==cf and d.size==s
                if not current then
                    current = bounds(d,cf,s)
                    d.scale = nil
                end
                if current and intersects(d,d.x-pos.X,d.z-pos.Z,cos,sin) then
                    kind,depth = classify(d,feet)
                end
            end
            if kind then
                count += 1
                if not d.frame and #free==0 then
                    if created>=creationLimit then continue end
                    created += 1
                end
                tile(d,kind,depth,k)
            elseif d.frame then
                recycle(d)
            end
        end
        while #free+count>limit do table.remove(free):Destroy() end
    end
