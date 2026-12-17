-- [3.5] AUTO SHOT CORE (TRIGGERBOT & AUTO-CLICKER)
local AutoShotCore = (function()
    local Core = {}
    local enabled, holding, busy, generation = false, false, false, 0
    local clickTask
    local teamCheck = getgenv().AutoShotTeamCheck ~= false
    local interval, lastClick = 0.05, 0
    local ignoredPlayers, ignoredTeams = {}, {}
    local mouse, inputManager = player:GetMouse(), nil
    pcall(function() inputManager=game:GetService("VirtualInputManager") end)
    local params=RaycastParams.new()
    params.FilterType,params.IgnoreWater=Enum.RaycastFilterType.Exclude,true
    local function press(value)
        if inputManager then
            local p=UserInputService:GetMouseLocation()
            inputManager:SendMouseButtonEvent(p.X,p.Y,0,value,game,0)
        elseif value and mouse1press then mouse1press()
        elseif not value and mouse1release then mouse1release()
        elseif value and mouse1click then mouse1click() end
        holding=value
    end
    local function targetValid(part)
        if not part or not part.Parent then return false end
        local character=part.Parent
        if not character:FindFirstChildOfClass("Humanoid") then character=character.Parent end
        if not character then return false end
        local target=Players:GetPlayerFromCharacter(character)
        local hum=character:FindFirstChildOfClass("Humanoid")
        if not target or target==player or not hum or hum.Health<=0 then return false end
        if teamCheck and TeamManager.IsAlly(target) then return false end
        if ignoredPlayers[target.Name] or ignoredPlayers[target.DisplayName] then return false end
        if ignoredPlayers["Amigos"] and Runtime:IsFriend(target) then return false end
        if target.Team and ignoredTeams[target.Team.Name] then return false end
        if target.TeamColor and ignoredTeams[tostring(target.TeamColor)] then return false end
        local camera=workspace.CurrentCamera
        if not camera then return false end
        local exclude={camera}
        if player.Character then table.insert(exclude,player.Character) end
        params.FilterDescendantsInstances=exclude
        local hit=workspace:Raycast(camera.CFrame.Position,part.Position-camera.CFrame.Position,params)
        return not hit or (hit.Instance and hit.Instance:IsDescendantOf(character))
    end
    local function release()
        generation=generation+1
        Runtime:Cancel(clickTask); clickTask=nil
        if holding or busy then press(false) end
        busy=false
    end
    local nextCheck, valid, lastPart = 0, false, nil
    local function update()
        local now,part=os.clock(),mouse.Target
        if part~=lastPart or now>=nextCheck then
            valid,lastPart,nextCheck=targetValid(part),part,now+1/60
        end
        if not valid then release(); return end
        if busy then return end
        if not holding then press(true); lastClick=now; return end
        if now-lastClick<interval then return end
        busy,lastClick=true,now
        local token=generation
        clickTask=Runtime:Spawn(function()
            local ok,err=pcall(function()
                press(false)
                task.wait(0.01)
                if Runtime.Alive and enabled and token==generation then
                    -- Revalidar após a espera: não atirar num alvo perdido durante o pulso.
                    if targetValid(mouse.Target) then press(true) end
                end
            end)
            busy=false
            if not ok then pcall(press,false); Runtime:Report("AutoShot entrada",err) end
        end)
    end
    function Core:SetEnabled(value)
        enabled=value==true; getgenv().AutoShotEnabled=enabled
        if not enabled then release() end
        nextCheck=0
        Runtime:SetJob("AutoShot",enabled,RunService.Heartbeat,0,update)
    end
    function Core:IsEnabled() return enabled end
    function Core:SetTeamCheck(value) teamCheck=value==true; getgenv().AutoShotTeamCheck=teamCheck; nextCheck=0 end
    function Core:IsTeamCheck() return teamCheck end
    function Core:SetIntervalMS(value) interval=math.clamp(tonumber(value) or 50,1,10000)/1000 end
    function Core:GetIntervalMS() return math.floor(interval*1000+0.5) end
    function Core:IgnorePlayer(name) ignoredPlayers[name]=true; nextCheck=0 end
    function Core:UnignorePlayer(name) ignoredPlayers[name]=nil; nextCheck=0 end
    function Core:IgnoreTeam(name) ignoredTeams[name]=true; nextCheck=0 end
    function Core:UnignoreTeam(name) ignoredTeams[name]=nil; nextCheck=0 end
    function Core:GetFilters() return {Players=ignoredPlayers,Teams=ignoredTeams} end
    function Core:SetFilters(value) ignoredPlayers=value.Players or {}; ignoredTeams=value.Teams or {}; nextCheck=0 end
    Runtime:Connect(UserInputService.WindowFocusReleased,release)
    Runtime:AddCleanup(function() enabled=false; release() end)
    return Core
end)()

