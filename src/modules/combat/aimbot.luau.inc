-- [2] AIMBOT CORE
local AimbotCore = (function()
    local Core = {}
    local enabled, active, assist = false, false, false
    local aimKey = Runtime:Binding(getgenv().AimbotInput, Enum.UserInputType.MouseButton2)
    local currentTarget, currentPart = nil, nil
    local ignoredPlayers, ignoredTeams = {}, {}
    local circle, nextScan, nextSwitch = nil, 0, 0
    local assistKey = Enum.UserInputType.MouseButton2
    local assistFOV, smoothness = 100, 10
    local function trigger() return assist and assistKey or aimKey end
    local visibility = setmetatable({}, {__mode="k"})
    local params = RaycastParams.new()
    params.FilterType = Enum.RaycastFilterType.Exclude
    params.IgnoreWater = true
    local parts = {"Head","HumanoidRootPart","Torso","UpperTorso","LowerTorso","Left Arm","Right Arm","Left Leg","Right Leg","LeftUpperArm","RightUpperArm","LeftHand","RightHand","LeftFoot","RightFoot"}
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
    local function choosePart(character, camera, center, fov)
        local candidates = {}
        local random = not assist and getgenv().RandomParts
        for _, name in ipairs(parts) do
            local part = character:FindFirstChild(name)
            if part and part:IsA("BasePart") and project(part,camera,center,fov) and visible(part, character, camera) then
                if not random then return part end
                table.insert(candidates, part)
            end
        end
        if #candidates == 0 then return nil end
        local head = character:FindFirstChild("Head")
        if head and table.find(candidates,head) and math.random() < 0.35 then return head end
        return candidates[math.random(1, #candidates)]
    end
    local function findTarget(camera,center,fov,enemiesOnly)
        local candidates = {}
        for _,target in pairs(enemiesOnly and Runtime.Enemies or Runtime:GetPlayers()) do
            if allowed(target) then
                local character = target.Character
                local part = character:FindFirstChild("Head") or character:FindFirstChild("HumanoidRootPart")
                local delta = part and part:IsA("BasePart") and project(part,camera,center,fov)
                if delta then table.insert(candidates,{Target=target,Distance=delta.Magnitude}) end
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
        if enabled then ensureCircle() end
        if circle then
            circle.Visible = enabled and camera ~= nil
            if camera then circle.Position, circle.Radius = camera.ViewportSize/2, Core:GetFOV(assist) end
        end
    end
    local function release()
        active, currentTarget, currentPart = false, nil, nil
    end
    local function update(dt)
        local camera = workspace.CurrentCamera
        draw(camera)
        if not active or not camera then return end
        local now,center,fov = os.clock(),camera.ViewportSize/2,Core:GetFOV(assist)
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
                if currentTarget and not assist and getgenv().RandomParts then
                    nextSwitch = now+0.15+math.random()*0.25
                end
            end
        end
        if not currentTarget then return end
        if now>=nextSwitch and not assist and getgenv().RandomParts then
            currentPart = choosePart(currentTarget.Character,camera,center,fov)
            nextSwitch = now+0.15+math.random()*0.25
            if not currentPart then currentTarget=nil; return end
            delta = nil
        end
        delta = delta or project(currentPart,camera,center,fov)
        if not delta then return end
        local smooth = assist and 1/smoothness
            or math.clamp(tonumber(getgenv().AimbotEasing) or 1,0.01,1)
        -- Normaliza a suavização para o tempo de quadro (referência de 60 Hz).
        smooth = 1-(1-smooth)^(math.min(dt,0.1)*60)
        camera.CFrame = camera.CFrame:Lerp(CFrame.lookAt(camera.CFrame.Position,currentPart.Position),smooth)
    end
    function Core:SetEnabled(value,asAssist)
        local mode = asAssist==true
        if not value and mode~=assist then return end
        if not value or mode~=assist then release() end
        enabled,assist = value==true,mode
        nextScan = 0
        Runtime:SetJob("Aimbot",enabled,RunService.RenderStepped,0,update)
        draw(workspace.CurrentCamera)
    end
    function Core:IsEnabled(asAssist) return enabled and assist==(asAssist==true) end
    function Core:SetTriggerKey(key,asAssist)
        local binding = Runtime:Binding(key,Enum.UserInputType.MouseButton2)
        if asAssist then assistKey=binding else aimKey=binding; getgenv().AimbotInput=binding.Name end
        if self:IsEnabled(asAssist) then release() end
    end
    function Core:GetTriggerKey(asAssist) return asAssist and assistKey or aimKey end
    function Core:SetFOV(value,asAssist)
        local radius = math.clamp(tonumber(value) or 100,20,500)
        if asAssist then assistFOV=radius else getgenv().AimbotFOV=radius end
        draw(workspace.CurrentCamera)
    end
    function Core:GetFOV(asAssist)
        return asAssist and assistFOV or math.clamp(tonumber(getgenv().AimbotFOV) or 100,20,500)
    end
    function Core:SetSmoothness(value) smoothness=math.clamp(value,1,20) end
    function Core:IgnorePlayer(name) ignoredPlayers[name]=true; nextScan=0 end
    function Core:UnignorePlayer(name) ignoredPlayers[name]=nil; nextScan=0 end
    function Core:IgnoreTeam(name) ignoredTeams[name]=true; nextScan=0 end
    function Core:UnignoreTeam(name) ignoredTeams[name]=nil; nextScan=0 end
    function Core:GetFilters() return {Players=ignoredPlayers,Teams=ignoredTeams} end
    function Core:SetFilters(value) ignoredPlayers=value.Players or {}; ignoredTeams=value.Teams or {}; currentTarget,currentPart=nil,nil; nextScan=0 end
    Runtime:Connect(UserInputService.InputBegan,function(input,gpe)
        if gpe or getgenv().IsBindingKey or not enabled then return end
        if Runtime:Matches(input,trigger()) then
            active, nextScan = true, 0
        end
    end)
    Runtime:Connect(UserInputService.InputEnded,function(input) if Runtime:Matches(input,trigger()) then release() end end)
    Runtime:Connect(UserInputService.WindowFocusReleased,function() release() end)
    Runtime:AddCleanup(release)
    return Core
end)()


