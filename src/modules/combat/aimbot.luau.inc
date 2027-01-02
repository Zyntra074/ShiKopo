-- [2] AIMBOT CORE
local AimbotCore = (function()
    local Core = {}
    local spectating = false
    local enabled, active, assist = false, false, false
    local aimKey = Runtime:Binding(getgenv().AimbotInput, Enum.UserInputType.MouseButton2)
    local currentTarget, currentPart = nil, nil
    local ignoredPlayers, ignoredTeams = {}, {}
    local circle, nextScan, nextSwitch = nil, 0, 0
    local lastRandom = false
    local assistKey = Enum.UserInputType.MouseButton2
    local smoothness = 3
    local function trigger() return assist and assistKey or aimKey end
    local visibility = setmetatable({}, {__mode="k"})
    local params = RaycastParams.new()
    params.FilterType = Enum.RaycastFilterType.Exclude
    params.IgnoreWater = true
    local bodyRegions = {
        {Name="Cabeça", Parts={"Head"}},
        {Name="Torso", Parts={"Torso","UpperTorso","LowerTorso"}},
        {Name="Braço direito", Parts={"Right Arm","RightUpperArm","RightLowerArm","RightHand"}},
        {Name="Braço esquerdo", Parts={"Left Arm","LeftUpperArm","LeftLowerArm","LeftHand"}},
        {Name="Perna direita", Parts={"Right Leg","RightUpperLeg","RightLowerLeg","RightFoot"}},
        {Name="Perna esquerda", Parts={"Left Leg","LeftUpperLeg","LeftLowerLeg","LeftFoot"}},
    }
    local regionByName = {}
    for _, region in ipairs(bodyRegions) do
        region.Selected = true
        regionByName[region.Name] = region
    end
    local function invalidateTarget()
        currentTarget, currentPart = nil, nil
        nextScan = 0
    end
    local function visible(part, character, camera)
        if not part or not part.Parent or not camera then return false end
        local cached, now = visibility[part], os.clock()
        if cached and cached.Character == character and cached.Camera == camera and now - cached.Time < 0.05 then return cached.Value end
        local _, onScreen = camera:WorldToViewportPoint(part.Position)
        local value = false
        if onScreen then
            local exclude = {camera}
            if player.Character then table.insert(exclude, player.Character) end
            params.FilterDescendantsInstances = exclude
            local hit = workspace:Raycast(camera.CFrame.Position, part.Position-camera.CFrame.Position, params)
            value = hit == nil or (hit.Instance and hit.Instance:IsDescendantOf(character)) or false
        end
        visibility[part] = {Time=now, Camera=camera, Character=character, Value=value}
        return value
    end
    local function allowed(target)
        if not target or target == player or not target.Parent then return false end
        if Runtime.Marks[target]=="Aliado" then return false end
        if ignoredPlayers[target.Name] or ignoredPlayers[target.DisplayName] then return false end
        if target.Team and ignoredTeams[target.Team.Name] then return false end
        if target.TeamColor and ignoredTeams[tostring(target.TeamColor)] then return false end
        if ignoredPlayers["Amigos"] and Runtime:IsFriend(target) then return false end
        local char = target.Character
        if not char or not char:IsDescendantOf(workspace) then return false end
        local hum = char:FindFirstChildOfClass("Humanoid")
        return hum ~= nil and hum.Health > 0
    end
    local function project(part,camera,center,fov)
        local point,onScreen = camera:WorldToViewportPoint(part.Position)
        if not onScreen or point.Z<=0 then return nil end
        local delta = Vector2.new(point.X,point.Y)-center
        if delta.Magnitude<=fov then return delta end
    end
    local function nearestProjected(character, camera, center, fov)
        local nearest
        for _, region in ipairs(bodyRegions) do
            if region.Selected then
                for _, name in ipairs(region.Parts) do
                    local part = character:FindFirstChild(name)
                    if part and part:IsA("BasePart") then
                        local delta = project(part,camera,center,fov)
                        if delta and (not nearest or delta.Magnitude<nearest) then
                            nearest = delta.Magnitude
                        end
                    end
                end
            end
        end
        return nearest
    end
    local function projectedCandidates(character, camera, center, fov)
        local candidates = {}
        for _, region in ipairs(bodyRegions) do
            if region.Selected then
                for _, name in ipairs(region.Parts) do
                    local part = character:FindFirstChild(name)
                    if part and part:IsA("BasePart") then
                        local delta = project(part,camera,center,fov)
                        if delta then
                            table.insert(candidates,{Part=part,Distance=delta.Magnitude,Region=region,Order=#candidates+1})
                        end
                    end
                end
            end
        end
        table.sort(candidates,function(a,b)
            if a.Distance==b.Distance then return a.Order<b.Order end
            return a.Distance<b.Distance
        end)
        return candidates
    end
    local function choosePart(character, camera, center, fov)
        local candidates = projectedCandidates(character,camera,center,fov)
        if #candidates == 0 then return nil end
        if not getgenv().RandomParts then
            -- Sem Random Parts: parte marcada visível mais próxima do centro da mira.
            for _, candidate in ipairs(candidates) do
                if visible(candidate.Part, character, camera) then return candidate.Part end
            end
            return nil
        end
        -- Com Random Parts: cada região marcada com parte visível no FOV tem a mesma chance.
        local regions, picks = {}, {}
        for _, candidate in ipairs(candidates) do
            local region = candidate.Region
            if not picks[region] and visible(candidate.Part, character, camera) then
                picks[region] = candidate.Part
                table.insert(regions, region)
            end
        end
        if #regions == 0 then return nil end
        return picks[regions[math.random(1, #regions)]]
    end
    local function findTarget(camera,center,fov,enemiesOnly)
        local candidates = {}
        for _,target in pairs(enemiesOnly and Runtime.Enemies or Runtime:GetPlayers()) do
            if allowed(target) then
                local distance = nearestProjected(target.Character,camera,center,fov)
                if distance then table.insert(candidates,{Target=target,Distance=distance}) end
            end
        end
        table.sort(candidates,function(a,b)
            local enemyA,enemyB = Runtime.Enemies[a.Target],Runtime.Enemies[b.Target]
            if (enemyA~=nil) ~= (enemyB~=nil) then return enemyA~=nil end
            if a.Distance==b.Distance then return a.Target.UserId<b.Target.UserId end
            return a.Distance<b.Distance
        end)
        for _,candidate in ipairs(candidates) do
            local part = choosePart(candidate.Target.Character,camera,center,fov)
            if part then return candidate.Target,part end
        end
        return nil,nil
    end
    local function ensureCircle()
        if circle or not Drawing then return end
        local ok, value = pcall(Drawing.new, "Circle")
        if ok and value then
            circle = Runtime:Own(value, "Remove")
            circle.Thickness, circle.Color, circle.Transparency, circle.Filled = 2, Color3.new(1,1,1), 0.5, false
        end
    end
    local function draw(camera)
        if enabled and not spectating then ensureCircle() end
        if circle then
            circle.Visible = enabled and not spectating and camera ~= nil
            if camera then circle.Position, circle.Radius = camera.ViewportSize/2, Core:GetFOV() end
        end
    end
    local function release()
        active, currentTarget, currentPart = false, nil, nil
    end
    local function update(dt)
        if spectating then return end
        local camera = workspace.CurrentCamera
        draw(camera)
        if not active or not camera then return end
        local random = getgenv().RandomParts and true or false
        if random ~= lastRandom then
            -- Trocar Random Parts em uso descarta a parte atual para reaplicar a regra nova.
            lastRandom = random
            currentTarget, currentPart = nil, nil
            nextScan = 0
        end
        local now,center,fov = os.clock(),camera.ViewportSize/2,Core:GetFOV()
        local delta
        if currentTarget then
            local character = currentTarget.Character
            if allowed(currentTarget) and currentPart and currentPart:IsDescendantOf(character) then
                delta = project(currentPart,camera,center,fov)
            end
            if not delta then currentTarget,currentPart = nil,nil end
        end
        if now>=nextScan then
            nextScan = now+0.1
            local valid = currentTarget and visible(currentPart,currentTarget.Character,camera)
            local target,part
            if not valid then
                target,part = findTarget(camera,center,fov)
            elseif not Runtime.Enemies[currentTarget] and next(Runtime.Enemies) then
                target,part = findTarget(camera,center,fov,true)
            end
            if not valid or target then
                currentTarget,currentPart = target,part
                delta = nil
                if currentTarget and getgenv().RandomParts then
                    nextSwitch = now+0.15+math.random()*0.25
                end
            end
        end
        if not currentTarget then return end
        if now>=nextSwitch and getgenv().RandomParts then
            currentPart = choosePart(currentTarget.Character,camera,center,fov)
            nextSwitch = now+0.15+math.random()*0.25
            if not currentPart then currentTarget=nil; return end
            delta = nil
        end
        delta = delta or project(currentPart,camera,center,fov)
        if not delta or spectating or not active then return end
        local smooth = assist and 1/smoothness or 2/(smoothness+1)
        -- Normaliza a suavização para o tempo de quadro (referência de 60 Hz).
        smooth = 1-(1-smooth)^(math.min(dt,0.1)*60)
        camera.CFrame = camera.CFrame:Lerp(CFrame.lookAt(camera.CFrame.Position,currentPart.Position),smooth)
    end
    local function sync()
        Runtime:SetJob("Aimbot",enabled and not spectating,RunService.RenderStepped,0,update)
        draw(workspace.CurrentCamera)
    end
    function Core:SetSpectating(value)
        if spectating==value then return end
        spectating=value
        release()
        if Runtime.Alive then sync() end
    end
    function Core:SetEnabled(value,asAssist)
        local mode = asAssist==true
        if not value and mode~=assist then return end
        if not value or mode~=assist then release() end
        enabled,assist = value==true,mode
        nextScan = 0
        sync()
    end
    function Core:IsEnabled(asAssist) return enabled and assist==(asAssist==true) end
    function Core:SetTriggerKey(key,asAssist)
        local binding = Runtime:Binding(key,Enum.UserInputType.MouseButton2)
        if asAssist then assistKey=binding else aimKey=binding; getgenv().AimbotInput=binding.Name end
        if self:IsEnabled(asAssist) then release() end
    end
    function Core:GetTriggerKey(asAssist) return asAssist and assistKey or aimKey end
    function Core:SetFOV(value)
        getgenv().AimbotFOV = math.clamp(tonumber(value) or 100,20,500)
        draw(workspace.CurrentCamera)
    end
    function Core:GetFOV() return math.clamp(tonumber(getgenv().AimbotFOV) or 100,20,500) end
    function Core:GetSmoothness() return smoothness end
    function Core:SetSmoothness(value) smoothness=math.clamp(value,1,20) end
    function Core:GetBodyPartNames()
        local names = {}
        for _,region in ipairs(bodyRegions) do table.insert(names,region.Name) end
        return names
    end
    function Core:GetBodyParts()
        local selected = {}
        for _,region in ipairs(bodyRegions) do
            if region.Selected then table.insert(selected,region.Name) end
        end
        return selected
    end
    function Core:ValidateBodyParts(value)
        if type(value)~="table" then return false end
        local seen,count = {},0
        for key,name in pairs(value) do
            count += 1
            if type(key)~="number" or key%1~=0 or key<1 or key>#value then return false end
            if type(name)~="string" or seen[name] or not regionByName[name] then return false end
            seen[name] = true
        end
        return count==#value
    end
    function Core:SetBodyParts(value)
        if not Core:ValidateBodyParts(value) then return false end
        local wanted = {}
        for _,name in ipairs(value) do wanted[name] = true end
        for _,region in ipairs(bodyRegions) do
            region.Selected = wanted[region.Name]==true
        end
        invalidateTarget()
        return true
    end
    function Core:SetBodyPartEnabled(name,enabled)
        local region = regionByName[name]
        if not region then return false end
        enabled = enabled==true
        if region.Selected==enabled then return true end
        region.Selected = enabled
        invalidateTarget()
        return true
    end
    function Core:IsBodyPartSelected(name)
        local region = regionByName[name]
        return region~=nil and region.Selected
    end
    function Core:IgnorePlayer(name) ignoredPlayers[name]=true; nextScan=0 end
    function Core:UnignorePlayer(name) ignoredPlayers[name]=nil; nextScan=0 end
    function Core:IgnoreTeam(name) ignoredTeams[name]=true; nextScan=0 end
    function Core:UnignoreTeam(name) ignoredTeams[name]=nil; nextScan=0 end
    function Core:GetFilters() return {Players=ignoredPlayers,Teams=ignoredTeams} end
    function Core:SetFilters(value) ignoredPlayers=value.Players or {}; ignoredTeams=value.Teams or {}; currentTarget,currentPart=nil,nil; nextScan=0 end
    Runtime:Connect(UserInputService.InputBegan,function(input,gpe)
        if spectating or gpe or getgenv().IsBindingKey or not enabled then return end
        if Runtime:Matches(input,trigger()) then
            active, nextScan = true, 0
        end
    end)
    Runtime:Connect(UserInputService.InputEnded,function(input) if Runtime:Matches(input,trigger()) then release() end end)
    Runtime:Connect(UserInputService.WindowFocusReleased,function() release() end)
    Runtime:AddCleanup(release)
    return Core
end)()


