-- [2] AIMBOT CORE
local AimbotCore = (function()
    local Core = {}
    local enabled, active, cursor = false, false, false
    local aimKey = Runtime:Binding(getgenv().AimbotInput, Enum.UserInputType.MouseButton2)
    local currentTarget, currentPart = nil, nil
    local ignoredPlayers, ignoredTeams = {}, {}
    local circle, nextScan, nextSwitch = nil, 0, 0
    local ContextActionService = game:GetService("ContextActionService")
    local inputManager
    pcall(function() inputManager = game:GetService("VirtualInputManager") end)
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
        if getgenv().TeamCheck and TeamManager.IsAlly(target) then return false end
        if ignoredPlayers[target.Name] or ignoredPlayers[target.DisplayName] then return false end
        if target.Team and ignoredTeams[target.Team.Name] then return false end
        if target.TeamColor and ignoredTeams[tostring(target.TeamColor)] then return false end
        if ignoredPlayers["Amigos"] and Runtime:IsFriend(target) then return false end
        local char = target.Character
        if not char or not char:IsDescendantOf(workspace) then return false end
        local hum = char:FindFirstChildOfClass("Humanoid")
        return hum ~= nil and hum.Health > 0
    end
    local function origin(camera)
        return cursor and UserInputService:GetMouseLocation() or camera.ViewportSize/2
    end
    local function project(part,camera,center,fov)
        local point,onScreen = camera:WorldToViewportPoint(part.Position)
        if not onScreen or point.Z<=0 then return nil end
        local delta = Vector2.new(point.X,point.Y)-center
        if delta.Magnitude<=fov then return delta end
    end
    local function choosePart(character, camera, center, fov)
        local candidates = {}
        local random = getgenv().RandomParts or getgenv().LegitMode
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
            if camera then circle.Position, circle.Radius = origin(camera), Core:GetFOV() end
        end
    end
    local function release()
        active, currentTarget, currentPart = false, nil, nil
        ContextActionService:UnbindAction("ShiKopoBlockCamDrag")
    end
    local function update(dt)
        local camera = workspace.CurrentCamera
        draw(camera)
        if not active or not camera then return end
        local now,center,fov = os.clock(),origin(camera),Core:GetFOV()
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
                if currentTarget and (getgenv().RandomParts or getgenv().LegitMode) then
                    nextSwitch = now+0.15+math.random()*0.25
                end
            end
        end
        if not currentTarget then return end
        if now>=nextSwitch and (getgenv().RandomParts or getgenv().LegitMode) then
            currentPart = choosePart(currentTarget.Character,camera,center,fov)
            nextSwitch = now+0.15+math.random()*0.25
            if not currentPart then currentTarget=nil; return end
            delta = nil
        end
        delta = delta or project(currentPart,camera,center,fov)
        if not delta then return end
        local smooth = getgenv().AimAssistMode and 1/math.max(1,tonumber(getgenv().AimbotSmoothness) or 10)
            or math.clamp(tonumber(getgenv().AimbotEasing) or 1,0.01,1)
        -- Normaliza a suavização para o tempo de quadro (referência de 60 Hz).
        smooth = 1-(1-smooth)^(math.min(dt,0.1)*60)
        if cursor then
            delta = delta*smooth
            if mousemoverel then mousemoverel(delta.X,delta.Y)
            elseif mousemoveabs then mousemoveabs(center.X+delta.X,center.Y+delta.Y)
            elseif inputManager then inputManager:SendMouseMoveEvent(center.X+delta.X,center.Y+delta.Y,game) end
        else
            camera.CFrame = camera.CFrame:Lerp(CFrame.lookAt(camera.CFrame.Position,currentPart.Position),smooth)
        end
    end
    function Core:SetEnabled(value)
        enabled = value == true
        if not enabled then release() end
        nextScan = 0
        Runtime:SetJob("Aimbot",enabled,RunService.RenderStepped,0,update)
        draw(workspace.CurrentCamera)
    end
    function Core:IsEnabled() return enabled end
    function Core:SetTriggerKey(key) aimKey=Runtime:Binding(key,Enum.UserInputType.MouseButton2); getgenv().AimbotInput=aimKey.Name; release() end
    function Core:GetTriggerKey() return aimKey end
    function Core:SetCursorAim(value)
        cursor=value==true; getgenv().CursorAim=cursor
        ContextActionService:UnbindAction("ShiKopoBlockCamDrag")
        draw(workspace.CurrentCamera)
    end
    function Core:IsCursorAim() return cursor end
    function Core:SetFOV(value) getgenv().AimbotFOV=math.clamp(tonumber(value) or 100,20,500); draw(workspace.CurrentCamera) end
    function Core:GetFOV() return math.clamp(tonumber(getgenv().AimbotFOV) or 100,20,500) end
    function Core:IgnorePlayer(name) ignoredPlayers[name]=true; nextScan=0 end
    function Core:UnignorePlayer(name) ignoredPlayers[name]=nil; nextScan=0 end
    function Core:IgnoreTeam(name) ignoredTeams[name]=true; nextScan=0 end
    function Core:UnignoreTeam(name) ignoredTeams[name]=nil; nextScan=0 end
    function Core:GetFilters() return {Players=ignoredPlayers,Teams=ignoredTeams} end
    function Core:SetFilters(value) ignoredPlayers=value.Players or {}; ignoredTeams=value.Teams or {}; currentTarget,currentPart=nil,nil; nextScan=0 end
    Runtime:Connect(UserInputService.InputBegan,function(input,gpe)
        if gpe or getgenv().IsBindingKey or not enabled then return end
        if Runtime:Matches(input,aimKey) then
            active, nextScan = true, 0
            if cursor and input.UserInputType==Enum.UserInputType.MouseButton2 then
                ContextActionService:BindActionAtPriority("ShiKopoBlockCamDrag",function() return Enum.ContextActionResult.Sink end,false,Enum.ContextActionPriority.High.Value+1000,Enum.UserInputType.MouseButton2)
            end
        end
    end)
    Runtime:Connect(UserInputService.InputEnded,function(input) if Runtime:Matches(input,aimKey) then release() end end)
    Runtime:Connect(UserInputService.WindowFocusReleased,function() release() end)
    Runtime:AddCleanup(release)
    return Core
end)()


