-- ShiKopo.lua
-- Interface desktop do ShiKopo
-- Universal Hub

local Players = game:GetService("Players")
local TweenService = game:GetService("TweenService")
local UserInputService = game:GetService("UserInputService")
local RunService = game:GetService("RunService")
local studioOK, inStudio = pcall(function() return RunService:IsStudio() end)
local studioTest = studioOK and inStudio == true

-- Compatibility for Executors without getgenv
local getgenv = getgenv or function() return _G end

local player = Players.LocalPlayer
if not player then return end

local playerGui = player:WaitForChild("PlayerGui", 10)
if not playerGui then return end
local guiRoot = studioTest and playerGui or game:GetService("CoreGui")

-- Ciclo de vida e orçamento de trabalho compartilhados (sem dependências remotas).
local env = getgenv()
-- Compatibilidade apenas com instâncias e arquivos da marca anterior.
local Legacy = { RuntimeKey="DreeZyRuntime", LoadedKey="DreeZyHubLoaded", Folder="DreeZyHub" }
local previous = env.ShiKopoRuntime or env[Legacy.RuntimeKey]
if previous and previous.Alive then
    if previous.Initializing then warn("ShiKopo ainda está iniciando."); return end
    previous:Destroy()
elseif env.ShiKopoLoaded or env[Legacy.LoadedKey] then
    warn("Uma versão antiga está ativa. Reconecte ao jogo antes de carregar esta versão.")
    return
end
local Runtime = {
    Version = "2.28.3", Marks = {}, Enemies = {}, Alive = true, Initializing = true,
    Connections = {}, Resources = {}, Tasks = {}, Cleanups = {}, Jobs = {},
    Errors = {}, FailureSerial = 0, Stats = {}, Modules = {}, FriendCache = {},
    PlayerCache = nil, Profile = "Equilibrado", Profiling = false,
    Intervals = { ESP = 1/30, Minimap = 1/20, Hitbox = 0.1 },
    MaxMapParts = 300, MaxInventoryDistance = 500,
}
env[Legacy.RuntimeKey], env[Legacy.LoadedKey] = nil, nil
env.ShiKopoRuntime = Runtime
env.ShiKopoLoaded = false
env.RegisteredSockets = {}
env.IsBindingKey = false
env.CurrentlyDraggingObj = nil
function Runtime:Report(context, err)
    self.FailureSerial = self.FailureSerial + 1
    local now = os.clock()
    local message = tostring(context) .. ": " .. tostring(err)
    if #self.Errors >= 30 then table.remove(self.Errors, 1) end
    table.insert(self.Errors, message)
    if not self.LastWarning or now - self.LastWarning > 2 then
        self.LastWarning = now
        warn("[ShiKopo] " .. message)
    end
end
function Runtime:Try(context, callback, ...)
    local result = table.pack(pcall(callback, ...))
    if not result[1] then self:Report(context, result[2]) end
    return table.unpack(result, 1, result.n)
end
function Runtime:Connect(signal, callback)
    if not self.Alive then return nil end
    local connection = signal:Connect(function(...)
        if self.Alive then return callback(...) end
    end)
    self.Connections[connection] = true
    self.ConnectionAdds = (self.ConnectionAdds or 0) + 1
    if self.ConnectionAdds % 64 == 0 then
        for c in pairs(self.Connections) do
            if not c.Connected then self.Connections[c] = nil end
        end
    end
    return connection
end
function Runtime:Once(signal,callback)
    local connection
    connection=self:Connect(signal,function(...)
        self:Disconnect(connection)
        return callback(...)
    end)
    return connection
end
function Runtime:InputEnd(input,callback)
    local connection
    connection=self:Connect(input.Changed,function()
        if input.UserInputState==Enum.UserInputState.End then
            self:Disconnect(connection)
            callback()
        end
    end)
    return connection
end
function Runtime:Disconnect(connection)
    if connection then
        self.Connections[connection] = nil
        pcall(function() connection:Disconnect() end)
    end
end
function Runtime:Own(resource, method)
    if resource then self.Resources[resource] = method or "Destroy" end
    return resource
end
function Runtime:Release(resource, method)
    if not resource then return end
    local action = method or self.Resources[resource] or "Destroy"
    self.Resources[resource] = nil
    pcall(function() resource[action](resource) end)
end
function Runtime:AddCleanup(callback)
    table.insert(self.Cleanups, callback)
end
function Runtime:Spawn(callback, ...)
    if not self.Alive then return nil end
    local args, handle, completed = table.pack(...), nil, false
    handle = task.spawn(function()
        if self.Alive then self:Try("tarefa", callback, table.unpack(args, 1, args.n)) end
        completed = true
        if handle then self.Tasks[handle] = nil end
    end)
    if handle and not completed then self.Tasks[handle] = true end
    return handle
end
function Runtime:Cancel(handle)
    if not handle then return end
    self.Tasks[handle]=nil
    if task.cancel and handle~=coroutine.running() then pcall(task.cancel,handle) end
end
function Runtime:Delay(seconds, callback)
    if not self.Alive then return nil end
    local handle, completed
    handle = task.delay(seconds, function()
        if self.Alive then self:Try("tarefa adiada", callback) end
        completed = true
        if handle then self.Tasks[handle] = nil end
    end)
    if handle and not completed then self.Tasks[handle] = true end
    return handle
end
function Runtime:SetJob(name, enabled, signal, interval, callback)
    local existing = self.Jobs[name]
    if not enabled or not self.Alive then
        if existing then self:Disconnect(existing.Connection); self.Jobs[name] = nil end
        return
    end
    if existing then return end
    local job = { Elapsed = 0, Callback = callback, Interval = interval, Busy = false }
    self.Jobs[name] = job
    self.Stats[name] = self.Stats[name] or { Calls = 0, TotalMs = 0, MaxMs = 0, ProfiledCalls = 0 }
    job.Connection = self:Connect(signal, function(first, second)
        local dt = second or first or 1/60
        job.Elapsed = job.Elapsed + dt
        local step = type(job.Interval) == "string" and self.Intervals[job.Interval] or job.Interval
        step = step or 0
        if job.Busy or job.Elapsed + 0.000001 < step then return end
        local elapsed = job.Elapsed
        job.Elapsed = step > 0 and math.min(step,math.max(0,job.Elapsed-step)) or 0
        job.Busy = true
        local start = self.Profiling and os.clock()
        local profile = self.Profiling and debug and debug.profilebegin and debug.profileend
        if profile then debug.profilebegin("ShiKopo/" .. name) end
        self:Try(name, callback, elapsed)
        if profile then debug.profileend() end
        local stat = self.Stats[name]
        stat.Calls = stat.Calls + 1
        if start then
            local ms = (os.clock() - start) * 1000
            stat.ProfiledCalls=stat.ProfiledCalls+1
            stat.TotalMs = stat.TotalMs + ms
            stat.MaxMs = math.max(stat.MaxMs, ms)
        end
        job.Busy = false
    end)
end
function Runtime:SetProfile(name)
    local profiles = {
        ["Econômico"] = { ESP=1/20, Minimap=1/10, Hitbox=0.15, Map=150 },
        ["Equilibrado"] = { ESP=1/30, Minimap=1/20, Hitbox=0.1, Map=300 },
        ["Alta atualização"] = { ESP=1/60, Minimap=1/30, Hitbox=0.05, Map=600 },
    }
    local config = profiles[name]
    assert(config, "Perfil de desempenho inválido")
    self.Profile = name
    for key, value in pairs(config) do
        if key == "Map" then self.MaxMapParts = value else self.Intervals[key] = value end
    end
end
function Runtime:GetPlayers()
    if not self.PlayerCache then self.PlayerCache = Players:GetPlayers() end
    return self.PlayerCache
end
function Runtime:IsFriend(target)
    local id, now = target.UserId, os.clock()
    local entry = self.FriendCache[id]
    if not entry or (now - entry.Time > 60 and not entry.Pending) then
        entry = entry or { Value = true }
        entry.Pending, entry.Time = true, now
        self.FriendCache[id] = entry
        self:Spawn(function()
            local ok, value = pcall(function() return player:IsFriendsWith(id) end)
            if self.Alive and self.FriendCache[id] == entry then
                -- Em erro, preservar o filtro conservador e tentar novamente depois.
                entry.Value, entry.Pending, entry.Time = ok and value or true, false, os.clock()
                if ok and value == false then entry.Value = false end
            end
        end)
    end
    return entry.Value
end
function Runtime:Key(value, fallback)
    local name = type(value) == "string" and value or (value and value.Name)
    local aliases = {RightClick="MouseButton2", LeftClick="MouseButton1", MiddleClick="MouseButton3", M1="MouseButton1", M2="MouseButton2", M3="MouseButton3"}
    local numbers={ ["0"]="Zero",["1"]="One",["2"]="Two",["3"]="Three",["4"]="Four",["5"]="Five",["6"]="Six",["7"]="Seven",["8"]="Eight",["9"]="Nine" }
    name = numbers[name] or aliases[name] or name
    if name == "MouseButton1" or name == "MouseButton2" or name == "MouseButton3" then
        return Enum.UserInputType[name]
    end
    if name then
        local ok, key = pcall(function() return Enum.KeyCode[name] end)
        if ok and key and key ~= Enum.KeyCode.Unknown then return key end
    end
    return fallback
end
-- A cleared binding is distinct from an absent setting in a legacy save.
Runtime.Unbound = {Name="Unbound"}
function Runtime:Binding(value,fallback)
    if value==self.Unbound or value=="Unbound" then return self.Unbound end
    return self:Key(value,fallback)
end
function Runtime:Matches(input, key)
    if key==self.Unbound then return false end
    key = self:Key(key)
    return key ~= nil and (input.KeyCode == key or input.UserInputType == key)
end
function Runtime:KeyDown(key)
    if key==self.Unbound then return false end
    key = self:Key(key)
    if not key then return false end
    if key.Name == "MouseButton1" or key.Name == "MouseButton2" or key.Name == "MouseButton3" then
        return UserInputService:IsMouseButtonPressed(key)
    end
    return UserInputService:IsKeyDown(key)
end
function Runtime:GetDiagnostics()
    local result = { Version=self.Version, Profile=self.Profile, Jobs={}, Connections=0, Tasks=0, Resources=0, Errors=self.Errors, Stats=self.Stats }
    for name in pairs(self.Jobs) do result.Jobs[name] = self.Stats[name] end
    for connection in pairs(self.Connections) do if connection.Connected then result.Connections = result.Connections + 1 end end
    for _ in pairs(self.Tasks) do result.Tasks = result.Tasks + 1 end
    for _ in pairs(self.Resources) do result.Resources = result.Resources + 1 end
    return result
end
function Runtime:Destroy()
    if not self.Alive then return end
    self.Alive, self.Initializing = false, false
    for connection in pairs(self.Connections) do pcall(function() connection:Disconnect() end) end
    self.Connections = {}
    for handle in pairs(self.Tasks) do
        if task.cancel and handle ~= coroutine.running() then pcall(task.cancel, handle) end
    end
    self.Tasks, self.Jobs = {}, {}
    for i = #self.Cleanups, 1, -1 do self:Try("encerramento", self.Cleanups[i]) end
    self.Cleanups = {}
    for resource, method in pairs(self.Resources) do pcall(function() resource[method](resource) end) end
    self.Resources, self.FriendCache, self.PlayerCache = {}, {}, nil
    if env.ShiKopoRuntime == self then
        env.ShiKopoRuntime, env.ShiKopoLoaded = nil, false
        env.ToggleFreeShiftLockUI, env.ToggleFavHUD = nil, nil
        env.RegisteredSockets, env.IsBindingKey, env.CurrentlyDraggingObj = {}, false, nil
    end
end
Runtime:Connect(Players.PlayerAdded, function() Runtime.PlayerCache = nil end)
Runtime:Connect(Players.PlayerRemoving, function(target)
    Runtime.PlayerCache = nil
    Runtime.FriendCache[target.UserId] = nil
end)
Runtime:Connect(guiRoot.ChildRemoved, function(child)
    if child == Runtime.Gui then Runtime:Destroy() end
end)

local function Bootstrap()


-- ==========================================
-- GLOBAL CONFIG INITIALIZATION
-- ==========================================
if not getgenv().AimbotInput then getgenv().AimbotInput = "RightClick" end
if not getgenv().AimbotFOV then getgenv().AimbotFOV = 100 end

if getgenv().KillAuraEnabled == nil then getgenv().KillAuraEnabled = false end -- Kill Aura
if getgenv().ESPHealth == nil then getgenv().ESPHealth = false end
if getgenv().ESPEnabled == nil then getgenv().ESPEnabled = false end
if getgenv().ESPNames == nil then getgenv().ESPNames = false end
if getgenv().ESPTracers == nil then getgenv().ESPTracers = false end
if type(getgenv().UnlockMouseKey)=="table" and getgenv().UnlockMouseKey.Name=="Unbound" then
    getgenv().UnlockMouseKey=Runtime.Unbound
elseif not getgenv().UnlockMouseKey then
    getgenv().UnlockMouseKey=Enum.KeyCode.P
end

if getgenv().MinimapEnabled == nil then getgenv().MinimapEnabled = false end
if not getgenv().MinimapSize then getgenv().MinimapSize = 150 end
if getgenv().MinimapRound == nil then getgenv().MinimapRound = true end
if not getgenv().MinimapZoom then getgenv().MinimapZoom = 250 end

-- ==========================================
-- BUNDLED MODULES (LÓGICA PRESERVADA)
-- ==========================================

local Music = {
    soundId = "rbxassetid://126967842691483",
    startSeconds = 13, fadeSeconds = 16.5, stopSeconds = 19,
    introDuration = 1.5,
    volume = 10,
}
do
    local function smooth(t)
        return t*t*(3-2*t)
    end

    function Music:stop()
        Runtime:SetJob("MusicFade",false)
        Runtime:SetJob("MusicExit",false)
        local sound = self.sound
        self.sound,self.exitLevel = nil,nil
        self.volume = 0
        if not sound then return end
        sound.Volume = 0
        if sound.IsPlaying then sound:Stop() end
        Runtime:Release(sound)
    end

    -- A restricted settings API must never prevent normal playback.
    local function masterVolume()
        return UserSettings():GetService("UserGameSettings").MasterVolume
    end
    function Music:muted()
        local ok,value = pcall(masterVolume)
        return ok and value==0
    end

    function Music:start()
        if self.sound or not Runtime.Alive then return end
        local opened = os.clock()
        local sound = Runtime:Own(Instance.new("Sound"))
        local started = pcall(function()
            sound.Name = "ShiKopoMusic"
            sound.Looped = false
            sound.Volume = self.volume/100
            sound.SoundId = self.soundId
            sound.Parent = game:GetService("SoundService")
        end)
        if not started then
            Runtime:Release(sound)
            return
        end
        self.sound = sound
        local playing = false
        local function update()
            local elapsed = os.clock()-opened
            if elapsed>=self.stopSeconds-self.startSeconds then
                self:stop()
                return
            end
            if not playing then
                if elapsed>=self.introDuration then
                    self:stop()
                    return
                end
                if not sound.IsLoaded then return end
                local ok = pcall(function()
                    sound.TimePosition = self.startSeconds+elapsed
                    sound:Play()
                end)
                if not ok then self:stop(); return end
                playing = true
            end
            local position = math.max(sound.TimePosition,self.startSeconds+elapsed)
            if position>=self.stopSeconds then
                self:stop()
                return
            end
            if position<self.fadeSeconds then return end
            if not self.exitLevel then
                Runtime:SetJob("MusicFade",false)
                self.exitLevel = self.volume
            end
            local remaining = (self.stopSeconds-position)/(self.stopSeconds-self.fadeSeconds)
            self.volume = self.exitLevel*smooth(remaining)
            sound.Volume = self.volume/100
        end
        Runtime:SetJob("MusicExit",true,RunService.Heartbeat,0,update)
        update()
    end

    function Music:fadeTo(target,duration)
        if self.exitLevel then return end
        Runtime:SetJob("MusicFade",false)
        if not self.sound then
            self.volume = target
            return
        end
        local initial,elapsed = self.volume,0
        Runtime:SetJob("MusicFade",true,RunService.Heartbeat,0,function(dt)
            elapsed += dt
            local t = elapsed+1e-6>=duration and 1 or elapsed/duration
            -- Smoothstep keeps the slope continuous at both ends.
            local blend = smooth(t)
            self.volume = initial+(target-initial)*blend
            self.sound.Volume = self.volume/100
            if t==1 then Runtime:SetJob("MusicFade",false) end
        end)
    end

    if not Music:muted() then
        Music:start()
        if Music.sound then Music:fadeTo(30,Music.introDuration) end
    end
end
-- [0] MOUSE UNLOCKER CORE (Aggressive Modal Fix)
local MouseUnlocker = (function()
    local MouseUnlocker = {}
    local RunService = game:GetService("RunService")
    local UserInputService = game:GetService("UserInputService")
    local Players = game:GetService("Players")
    
    -- "Modal Trick" Button setup
    local modalButton = Instance.new("TextButton")
    modalButton.Name = "MouseForceModal"
    modalButton.Text = ""
    modalButton.BackgroundTransparency = 1
    modalButton.Modal = true 
    modalButton.Visible = false
    
    local playerGui = Players.LocalPlayer:WaitForChild("PlayerGui", 10)
    if playerGui then
        local screenGui = Runtime:Own(Instance.new("ScreenGui"))
        screenGui.Name = "MouseUnlockGui"
        screenGui.ResetOnSpawn = false
        screenGui.IgnoreGuiInset = true
        screenGui.DisplayOrder = 999999 
        screenGui.Parent = game:GetService("CoreGui")
        modalButton.Parent = screenGui
    end

    local isUnlocked = false
    local connection = nil
    
    function MouseUnlocker:SetUnlocked(unlocked)
        isUnlocked = unlocked
        if unlocked then
            if not connection then
                RunService:BindToRenderStep("ShiKopoMouseUnlock", Enum.RenderPriority.Camera.Value + 10000, function()
                    local rightClick = UserInputService:IsMouseButtonPressed(Enum.UserInputType.MouseButton2)
                    if not rightClick then
                        UserInputService.MouseBehavior = Enum.MouseBehavior.Default
                        UserInputService.MouseIconEnabled = true 
                        if modalButton then modalButton.Visible = true end
                    else
                         if modalButton then modalButton.Visible = false end
                    end
                end)
            end
            connection = true 
        else
            if connection then
                RunService:UnbindFromRenderStep("ShiKopoMouseUnlock")
                connection = nil
            end
            if modalButton then modalButton.Visible = false end
            -- UserInputService.MouseBehavior = Enum.MouseBehavior.LockCenter -- Fix: Removido para evitar conflito com ShiftLock (deixa o Roblox gerenciar)
        end
    end
    function MouseUnlocker:IsUnlocked() return isUnlocked end
    
    Runtime:Connect(UserInputService.InputBegan, function(input, gameProcessed)
        local binding = getgenv().IsBindingKey
        if not gameProcessed and Runtime:Matches(input,getgenv().UnlockMouseKey) and (not binding) then
             MouseUnlocker:SetUnlocked(not isUnlocked)
        end
    end)
    local oldBehavior, oldIcon = UserInputService.MouseBehavior, UserInputService.MouseIconEnabled
    Runtime:AddCleanup(function()
        MouseUnlocker:SetUnlocked(false)
        UserInputService.MouseBehavior, UserInputService.MouseIconEnabled = oldBehavior, oldIcon
    end)
    return MouseUnlocker
end)()

-- [1] RESPAWN CORE
local RespawnCore = (function()
    local Core = { OnDeath=Runtime:Own(Instance.new("BindableEvent")), OnRespawned=Runtime:Own(Instance.new("BindableEvent")) }
    local enabled, position, generation, died = false, nil, 0, nil
    function Core:SetEnabled(value)
        enabled = value == true
        generation = generation + 1
        if not enabled then position = nil end
    end
    function Core:IsEnabled() return enabled end
    function Core:GetLastPosition() return position end
    local function onCharacter(character)
        generation = generation + 1
        local token, destination = generation, position
        Runtime:Disconnect(died)
        Runtime:Spawn(function()
            local hum = character:WaitForChild("Humanoid",10)
            local root = character:WaitForChild("HumanoidRootPart",10)
            if not Runtime.Alive or player.Character ~= character or not hum or not root then return end
            died = Runtime:Connect(hum.Died,function()
                if enabled and player.Character==character then generation=generation+1; position=root.CFrame; Core.OnDeath:Fire() end
            end)
            if not enabled or not destination then return end
            task.wait(0.2)
            local start = os.clock()
            while Runtime.Alive and enabled and generation==token and player.Character==character
                and root.Parent and hum.Health>0 and os.clock()-start<1.5 do
                root.CFrame=destination
                root.AssemblyLinearVelocity,root.AssemblyAngularVelocity=Vector3.new(),Vector3.new()
                task.wait(0.05)
            end
            if Runtime.Alive and enabled and generation==token then position=nil; Core.OnRespawned:Fire() end
        end)
    end
    Runtime:Connect(player.CharacterAdded,onCharacter)
    if player.Character then onCharacter(player.Character) end
    Runtime:AddCleanup(function() Core:SetEnabled(false); Runtime:Disconnect(died) end)
    return Core
end)()

-- A referência do Infinite Yield (latest.lua, bd7d651) usa Stepped antes da física.
-- O TP cobre filhos diretos. O Noclip também cobre acessórios e ferramentas.
local AvatarCollision = (function()
    local saved = {}
    local activeCharacter
    local full, direct = false, false

    local function restore()
        for part,value in pairs(saved) do part.CanCollide = value end
        table.clear(saved)
        activeCharacter = nil
    end

    local function step()
        local character = player.Character
        if character ~= activeCharacter then restore() end
        if not character or not (full or direct) then return end
        local humanoid = character:FindFirstChildOfClass("Humanoid")
        local allParts = full and humanoid and humanoid.Health > 0
        if not (allParts or direct) then restore() return end
        activeCharacter = character
        for part,value in pairs(saved) do
            if not ((direct and part.Parent == character) or (allParts and part:IsDescendantOf(character))) then
                part.CanCollide = value
                saved[part] = nil
            end
        end
        local parts = allParts and character:GetDescendants() or character:GetChildren()
        for _,part in ipairs(parts) do
            if part:IsA("BasePart") then
                if saved[part] == nil then saved[part] = part.CanCollide end
                if part.CanCollide then part.CanCollide = false end
            end
        end
    end

    local function configure()
        Runtime:SetJob("Noclip",full,RunService.Stepped,0,step)
        Runtime:SetJob("TpPlayerColisao",direct and not full,RunService.Stepped,0,step)
        if full or direct then step() else restore() end
    end

    Runtime:Connect(player.CharacterRemoving,function(character)
        if character == activeCharacter then restore() end
    end)
    Runtime:AddCleanup(function()
        full,direct = false,false
        restore()
    end)
    return {
        setNoclip = function(enabled)
            full = enabled == true
            configure()
        end,
        setTP = function(enabled)
            direct = enabled == true
            configure()
        end,
    }
end)()

-- Desktop flight. The slider is logarithmic, velocity is in studs/second.
local Flight = (function()
    local core = {}
    local zero = Vector3.new(0,0,0)
    local rig
    local speed = 65
    local focused = true
    local keys = Enum.KeyCode

    function core.speedAt(level)
        return math.round(65 * 2 ^ ((level-50)/25))
    end
    function core.levelAt(speed)
        speed = math.round(math.clamp(speed,core.speedAt(0),core.speedAt(100)))
        if speed==core.speedAt(0) then return 0 end
        return 50+25*math.log(speed/65)/math.log(2)
    end
    function core.setLevel(level)
        speed = core.speedAt(level)
    end
    function core.canReceiveInput()
        return focused and not env.IsBindingKey and not UserInputService:GetFocusedTextBox()
    end

    local function release()
        local old = rig
        if not old then return end
        rig = nil
        old.drive:Destroy()
        old.turn:Destroy()
        old.anchor:Destroy()
        if old.root.Parent and not old.root.Anchored and not old.hum.Sit then
            old.root.AssemblyLinearVelocity = zero
            old.root.AssemblyAngularVelocity = zero
        end
        if old.hum.Parent then old.hum.PlatformStand = old.stand end
    end

    local function attach(root,hum)
        local anchor = Instance.new("Attachment")
        local drive = Instance.new("LinearVelocity")
        local turn = Instance.new("AlignOrientation")
        rig = {root=root,hum=hum,stand=hum.PlatformStand,anchor=anchor,drive=drive,turn=turn,
            currentSpeed=0}
        anchor.Name = "FlightAnchor"
        anchor.Parent = root
        drive.Name = "FlightVelocity"
        drive.Attachment0 = anchor
        drive.RelativeTo = Enum.ActuatorRelativeTo.World
        drive.VelocityConstraintMode = Enum.VelocityConstraintMode.Vector
        drive.ForceLimitsEnabled = false
        drive.VectorVelocity = zero
        drive.Parent = root
        turn.Name = "FlightFacing"
        turn.Attachment0 = anchor
        turn.Mode = Enum.OrientationAlignmentMode.OneAttachment
        turn.Responsiveness = 32
        turn.MaxTorque = 1000000
        turn.MaxAngularVelocity = 18
        turn.CFrame = root.CFrame
        turn.Parent = root
        hum.PlatformStand = true
    end

    local function down(key)
        return UserInputService:IsKeyDown(key)
    end
    local function axis(a,b)
        return (down(a) and 1 or 0) - (down(b) and 1 or 0)
    end
    local function brake()
        if rig then
            rig.currentSpeed = 0
            rig.drive.VectorVelocity = zero
        end
    end
    local function step(dt)
        local char = player.Character
        local hum = char and char:FindFirstChildOfClass("Humanoid")
        local root = char and char:FindFirstChild("HumanoidRootPart")
        if not hum or not root or hum.Health<=0 or hum.Sit or root.Anchored then
            release()
            return
        end
        if rig and (root~=rig.root or hum~=rig.hum or rig.anchor.Parent~=root
            or rig.drive.Parent~=root or rig.turn.Parent~=root) then release() end
        if not rig then attach(root,hum) end
        local camera = workspace.CurrentCamera
        if not camera or not core.canReceiveInput() then brake() return end
        -- Use the camera basis directly, including pitch at the vertical poles.
        local view = camera.CFrame
        rig.turn.CFrame = view
        local direction = view.LookVector*axis(keys.W,keys.S) + view.RightVector*axis(keys.D,keys.A)
        if direction.Magnitude==0 then brake() return end
        local boost = down(keys.LeftShift) or down(keys.RightShift)
        local target = speed*(boost and 2 or 1)
        -- Smooth speed only. A camera turn must not retain the previous heading.
        rig.currentSpeed += (target-rig.currentSpeed)*(1-math.exp(-24*dt))
        rig.drive.VectorVelocity = direction.Unit*rig.currentSpeed
    end

    function core.enable(active)
        Runtime:SetJob("Flight",active,RunService.Stepped,0,step)
        if not active then release() end
    end
    Runtime:Connect(UserInputService.WindowFocusReleased,function() focused=false brake() end)
    Runtime:Connect(UserInputService.WindowFocused,function() focused=true end)
    Runtime:Connect(player.CharacterRemoving,function(char)
        if rig and rig.root.Parent==char then release() end
    end)
    Runtime:AddCleanup(release)
    return core
end)()
-- Local avatar only. Sample after physics, without changing other rigs or collisions.
local enableAntiFling = (function()
    local previousRoot,previousVelocity
    local zero = Vector3.new(0,0,0)
    local function reset()
        previousRoot,previousVelocity = nil,nil
    end
    local function sample(dt)
        local character = player.Character
        local root = character and character:FindFirstChild("HumanoidRootPart")
        local hum = character and character:FindFirstChildOfClass("Humanoid")
        if not root or not hum or hum.Health<=0 or root.Anchored or hum.Sit or hum.SeatPart
            or root:FindFirstChild("FlightVelocity") or dt>0.2 then
            reset()
            return
        end
        local assembly = root.AssemblyRootPart
        if assembly and not assembly:IsDescendantOf(character) then reset() return end
        local velocity,spin = root.AssemblyLinearVelocity,root.AssemblyAngularVelocity
        if not velocity or not spin then reset() return end
        if root==previousRoot then
            -- Heuristics in studs/s and radians/s. Ignore gradual acceleration and landings.
            local impulse = (velocity-previousVelocity).Magnitude
            if velocity.Magnitude>=135 and impulse>=120 and (spin.Magnitude>=32 or impulse>=300) then
                root.AssemblyLinearVelocity = previousVelocity
                root.AssemblyAngularVelocity = zero
                return
            end
        end
        previousRoot,previousVelocity = root,velocity
    end
    Runtime:AddCleanup(reset)
    return function(enabled)
        reset()
        Runtime:SetJob("AntiFling",enabled,RunService.Heartbeat,0,sample)
    end
end)()
-- Fling por caminhada (walkfling), somente cliente.
-- O avatar local continua normal: sem noclip, densidade, Massless ou giro.
-- O mecanismo segue o walkfling usado em scripts da comunidade: a cada
-- Heartbeat aplica um pulso breve de AssemblyLinearVelocity no HumanoidRootPart
-- (ou Torso/UpperTorso), restaura o valor original no RenderStepped e aplica
-- um pequeno acrescimo vertical alternado no Stepped. O pulso e o contato
-- resultante arremessam outros jogadores sem deixar residuo no avatar local.
-- Referencia comunitaria: 18drsl-bot/walkfling-gui e o prototipo local
-- fling-basico.lua. O Infinite Yield oficial nao possui comando walkfling.
local FlingCore = (function()
    local core = {}
    local POWER = 50000
    local UPWARD = Vector3.new(0, 50000, 0)
    local FLIP = 0.1

    local active = false
    local pulse = nil
    local settle = nil
    local flipSign = 1

    local function getRoot(char)
        return char:FindFirstChild("HumanoidRootPart")
            or char:FindFirstChild("Torso")
            or char:FindFirstChild("UpperTorso")
    end

    local function setVelocity(part, velocity)
        if part and part.Parent then
            pcall(function() part.AssemblyLinearVelocity = velocity end)
        end
    end

    local function validRoot(char)
        if not char or not char.Parent then return nil end
        local hum = char:FindFirstChildOfClass("Humanoid")
        local root = getRoot(char)
        if not hum or not hum.Parent or not root or root.Parent ~= char then return nil end
        if hum.Health <= 0 then return nil end
        return root
    end

    local function dropPulse(restore)
        local p = pulse
        pulse = nil
        if restore and p and p.Root.Parent then
            setVelocity(p.Root, p.Original)
        end
        return p
    end

    local function dropSettle(restore)
        local s = settle
        settle = nil
        if restore and s and s.Root.Parent then
            setVelocity(s.Root, s.Original)
        end
        return s
    end

    local function release()
        dropPulse(true)
        dropSettle(true)
        flipSign = 1
    end

    local function stepPulse()
        if not active then return end
        local char = player.Character
        local root = validRoot(char)
        if pulse and (not root or pulse.Char ~= char or pulse.Root ~= root) then
            dropPulse(true)
        end
        if settle and (not root or settle.Char ~= char or settle.Root ~= root) then
            dropSettle(true)
        end
        if not root or root.Anchored then
            dropPulse(true)
            dropSettle(true)
            return
        end
        if pulse then return end
        local base = root.AssemblyLinearVelocity
        if settle then
            -- Remove apenas o acrescimo vertical aplicado pelo proprio Fling.
            if settle.Delta then
                base = base - Vector3.new(0, settle.Delta, 0)
            end
            settle = nil
        end
        pulse = { Char = char, Root = root, Original = base }
        setVelocity(root, base * POWER + UPWARD)
    end

    local function stepRestore()
        if not active then return end
        local p = pulse
        if not p then return end
        pulse = nil
        if p.Root.Parent then setVelocity(p.Root, p.Original) end
        local char = player.Character
        local root = validRoot(char)
        if root and root == p.Root and char == p.Char and not root.Anchored then
            settle = { Char = p.Char, Root = p.Root, Original = p.Original, Delta = nil }
        end
    end

    local function stepFlip()
        if not active then return end
        local s = settle
        if not s or s.Delta ~= nil then return end
        local char = player.Character
        local root = validRoot(char)
        if not root or root ~= s.Root or char ~= s.Char or root.Anchored then
            settle = nil
            return
        end
        local delta = FLIP * flipSign
        flipSign = -flipSign
        setVelocity(s.Root, s.Original + Vector3.new(0, delta, 0))
        s.Delta = delta
    end

    local function releaseCharacter(char)
        if pulse and pulse.Char == char then dropPulse(true) end
        if settle and settle.Char == char then dropSettle(true) end
    end

    function core:SetEnabled(enabled)
        enabled = enabled == true
        if active == enabled then return end
        active = enabled
        if active then
            flipSign = 1
            Runtime:SetJob("Fling", true, RunService.Heartbeat, 0, stepPulse)
            Runtime:SetJob("FlingRestore", true, RunService.RenderStepped, 0, stepRestore)
            Runtime:SetJob("FlingFlip", true, RunService.Stepped, 0, stepFlip)
        else
            Runtime:SetJob("Fling", false, RunService.Heartbeat, 0, stepPulse)
            Runtime:SetJob("FlingRestore", false, RunService.RenderStepped, 0, stepRestore)
            Runtime:SetJob("FlingFlip", false, RunService.Stepped, 0, stepFlip)
            release()
        end
    end
    function core:IsEnabled() return active end

    Runtime:Connect(player.CharacterRemoving, function(char)
        releaseCharacter(char)
    end)
    Runtime:Connect(player.CharacterAdded, function()
        if not active then return end
        local char = player.Character
        if pulse and pulse.Char ~= char then dropPulse(true) end
        if settle and settle.Char ~= char then dropSettle(true) end
    end)
    Runtime:AddCleanup(function()
        active = false
        release()
    end)
    return core
end)()
local enableFling = function(enabled) FlingCore:SetEnabled(enabled) end
-- ============================================
-- [1.5] GLOBAL DYNAMIC TEAM & FFA MANAGER
-- ============================================
local TeamManager = (function()
    local Players = game:GetService("Players")
    local Teams = game:GetService("Teams")
    local LocalPlayer = Players.LocalPlayer

    -- Valida se o time do jogador é uma instância real e ativa dentro do serviço Teams
    local function GetValidTeam(p)
        if not p then return nil end
        if p.Neutral then return nil end
        local t = p.Team
        if t and typeof(t) == "Instance" and t:IsA("Team") and t.Parent == Teams then
            return t
        end
        return nil
    end

    -- Detecta se o jogo está em modo FFA / Todos contra Todos (pasta Teams vazia ou com <= 1 time)
    local cachedFfa, cacheUntil = true, 0
    local function refreshTeams() cacheUntil=0 end
    Runtime:Connect(Teams.ChildAdded,refreshTeams)
    Runtime:Connect(Teams.ChildRemoved,refreshTeams)
    local function IsFFAMode()
        if os.clock()<cacheUntil then return cachedFfa end
        cacheUntil=os.clock()+1
        local success, allTeams = pcall(function() return Teams:GetTeams() end)
        if not success or not allTeams or #allTeams <= 1 then
            cachedFfa=true; return cachedFfa
        end

        local activeTeamsCount = 0
        for _, t in ipairs(allTeams) do
            if t.Parent == Teams then
                activeTeamsCount = activeTeamsCount + 1
            end
        end

        cachedFfa=activeTeamsCount<=1; return cachedFfa
    end

    local function IsAlly(targetPlayer)
        if not targetPlayer or targetPlayer == LocalPlayer then return true end
        
        -- Se a pasta Teams foi deletada ou só tem 1 time: é FFA (ninguém é aliado exceto você!)
        if IsFFAMode() then
            return false
        end

        local myTeam = GetValidTeam(LocalPlayer)
        local targetTeam = GetValidTeam(targetPlayer)

        -- 1. Se ambos têm times ativos e válidos dentro de Teams
        if myTeam and targetTeam then
            return myTeam == targetTeam
        end

        -- 2. Suporte para jogos que usam player.TeamColor diretamente (sem instâncias em Teams)
        if not LocalPlayer.Neutral and not targetPlayer.Neutral then
            if LocalPlayer.TeamColor and targetPlayer.TeamColor then
                return LocalPlayer.TeamColor == targetPlayer.TeamColor
            end
        end

        -- Se algum jogador não tem time dentro de Teams e não tem a mesma cor de time, é neutro/inimigo
        return false
    end

    local function GetPlayerColor(targetPlayer)
        if not targetPlayer then return Color3.fromRGB(255, 255, 255) end

        -- 1. Se estiver em modo Solo / FFA (pasta Teams vazia/deletada):
        -- Ignora cores antigas residuais que ficaram na memória e aplica cor limpa padrão para todos
        if IsFFAMode() then
            return Color3.fromRGB(255, 255, 255)
        end

        -- 2. Se estiver em modo de Times (Teams possui 2 ou mais times):
        local validTeam = GetValidTeam(targetPlayer)
        if validTeam then
            if validTeam.TeamColor and validTeam.TeamColor.Color then
                return validTeam.TeamColor.Color
            end
            if targetPlayer.TeamColor and targetPlayer.TeamColor.Color then
                return targetPlayer.TeamColor.Color
            end
        end

        -- 3. Fallback para jogadores sem time ativo
        return Color3.fromRGB(255, 255, 255)
    end

    return {
        GetValidTeam = GetValidTeam,
        IsFFAMode = IsFFAMode,
        IsAlly = IsAlly,
        IsEnemy = function(p) return not IsAlly(p) end,
        GetPlayerColor = GetPlayerColor
    }
end)()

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


-- [2.5] KILL AURA CORE
local KillAuraCore = (function()
    local Players = game:GetService("Players")
    local RunService = game:GetService("RunService")
    local KillAura = {}
    local player = Players.LocalPlayer
    local isEnabled = false
    local targetMode = "Todos" -- "Todos", "Amigos", "PlayerName"
    local teamTargetMode = "Nada" -- "Nada" or TeamName
    local tpPositionMode = "Em Cima" -- "Em Cima" (padrão), "Atrás", "Dentro"

    local function getCFrameOffset()
        if tpPositionMode == "Atrás" then
            return CFrame.new(0, 0, 4)
        elseif tpPositionMode == "Dentro" then
            return CFrame.new(0, 0, 0)
        else -- "Em Cima" (Padrão)
            return CFrame.new(0, 4.5, 0)
        end
    end

    local function isSameTeam(targetPlayer)
        if targetMode ~= "Todos" then return false end
        if not getgenv().TeamCheck then return false end
        return TeamManager.IsAlly(targetPlayer)
    end

    local function isTeamMatch(targetPlayer)
        if teamTargetMode == "Nada" then return true end
        if targetPlayer.Team and targetPlayer.Team.Name == teamTargetMode then return true end
        -- Fallback for TeamColor if needed, but usually Team Name is enough
        return false
    end

    local function findNearestTarget()
        local nearestTarget = nil
        local nearestDistance = math.huge
        local myRoot = player.Character and player.Character:FindFirstChild("HumanoidRootPart")
        if not myRoot then return nil end

        for _, targetPlayer in pairs(Runtime:GetPlayers()) do
            if targetPlayer ~= player then
                local shouldCheck = false
                
                -- FILTERING LOGIC
                if targetMode == "Todos" then
                    if not isSameTeam(targetPlayer) and isTeamMatch(targetPlayer) then shouldCheck = true end
                elseif targetMode == "Amigos" then
                    if Runtime:IsFriend(targetPlayer) and isTeamMatch(targetPlayer) then shouldCheck = true end
                else
                    -- Specific Player (modified: MUST MATCH TEAM if one is selected)
                    if (targetPlayer.Name == targetMode or targetPlayer.DisplayName == targetMode) and isTeamMatch(targetPlayer) then
                        shouldCheck = true 
                    end
                end

                if shouldCheck then
                    local char = targetPlayer.Character
                    if char and char:FindFirstChild("HumanoidRootPart") and char:FindFirstChild("Humanoid") and char.Humanoid.Health > 0 then
                        local dist = (char.HumanoidRootPart.Position - myRoot.Position).Magnitude
                        -- For specific player, distance doesn't matter (we always want them), but used for nearest if multiple match (unlikely)
                        if dist < nearestDistance then
                            nearestDistance = dist
                            nearestTarget = targetPlayer
                        end
                    end
                end
            end
        end
        return nearestTarget
    end

    local currentTarget = nil
    local function update()
        if not isEnabled then 
            currentTarget = nil
            return 
        end

        -- Check if current target is still valid
        if currentTarget then
            local char = currentTarget.Character
            if not char or not char:FindFirstChild("HumanoidRootPart") or not char:FindFirstChild("Humanoid") or char.Humanoid.Health <= 0 then
                currentTarget = nil
            end
            -- Validte Team in Real-Time (e.g. Prison Life arrest)
            if currentTarget and (not isTeamMatch(currentTarget) or isSameTeam(currentTarget)) then
                currentTarget = nil
            end
        end

        -- Find new target if we don't have one
        if not currentTarget then
            currentTarget = findNearestTarget()
        end

        -- Teleport execution
        if currentTarget and currentTarget.Character and currentTarget.Character:FindFirstChild("HumanoidRootPart") then
            if player.Character and player.Character:FindFirstChild("HumanoidRootPart") then
                local targetRoot = currentTarget.Character.HumanoidRootPart
                local newCFrame = targetRoot.CFrame * getCFrameOffset()
                player.Character.HumanoidRootPart.CFrame = newCFrame
            end
        end
    end

    function KillAura:TeleportOnce()
        local target = findNearestTarget()
        if target and target.Character and target.Character:FindFirstChild("HumanoidRootPart") then
            if player.Character and player.Character:FindFirstChild("HumanoidRootPart") then
                local targetRoot = target.Character.HumanoidRootPart
                local newCFrame = targetRoot.CFrame * getCFrameOffset()
                player.Character.HumanoidRootPart.CFrame = newCFrame
                return target
            end
        end
        return nil
    end

    function KillAura:SetEnabled(enabled)
        isEnabled = enabled==true
        currentTarget=nil
        Runtime:SetJob("TpPlayer",isEnabled,RunService.Heartbeat,0,update)
        AvatarCollision.setTP(isEnabled)
        if getgenv then getgenv().KillAuraEnabled = isEnabled end
    end
    function KillAura:SetTargetMode(mode)
        targetMode = mode or "Todos"
        currentTarget = nil -- Reset target logic to force rescanning
    end
    function KillAura:SetTeamTarget(teamName)
        teamTargetMode = teamName or "Nada"
        currentTarget = nil
    end
    function KillAura:SetPositionMode(posMode)
        tpPositionMode = posMode or "Em Cima"
    end
    function KillAura:GetPositionMode()
        return tpPositionMode
    end
    function KillAura:IsEnabled() return isEnabled end
    if getgenv then isEnabled = getgenv().KillAuraEnabled or false else isEnabled = false end

    local initial=isEnabled
    isEnabled=false
    KillAura:SetEnabled(initial)
    Runtime:AddCleanup(function() KillAura:SetEnabled(false) end)
    return KillAura
end)()

-- [3] HITBOX EXPAND
local HitboxExpand = (function()
    local Players = game:GetService("Players")
    local RunService = game:GetService("RunService")
    local HitboxExpand = {}
    local player = Players.LocalPlayer

    local Config = { Size = 10, Disabled = true }
    local selectedParts = {} -- Ex: { ["Cabeça"] = true, ["HumanoidRootPart"] = true }
    local originalProperties = setmetatable({}, {__mode="k"})
    local update

    -- Mapeamento amigável de partes do corpo para os nomes padrão em R6 e R15
    local PartMappings = {
        ["Cabeça"] = {"Head"},
        ["Tronco"] = {"Torso", "UpperTorso", "LowerTorso"},
        ["Braço Esquerdo"] = {"Left Arm", "LeftUpperArm", "LeftLowerArm", "LeftHand"},
        ["Braço Direito"] = {"Right Arm", "RightUpperArm", "RightLowerArm", "RightHand"},
        ["Perna Esquerda"] = {"Left Leg", "LeftUpperLeg", "LeftLowerLeg", "LeftFoot"},
        ["Perna Direita"] = {"Right Leg", "RightUpperLeg", "RightLowerLeg", "RightFoot"}
    }

    function HitboxExpand:RestoreParts()
        for part, props in pairs(originalProperties) do
            if part and part.Parent then
                pcall(function()
                    part.Size = props.Size
                    part.Transparency = props.Transparency
                    part.CanCollide = props.CanCollide
                    part.Massless = props.Massless
                end)
            end
        end
        originalProperties = setmetatable({}, {__mode="k"})
    end

    function HitboxExpand:SetEnabled(enabled)
        Config.Disabled = not enabled
        if not enabled then self:RestoreParts() end
        Runtime:SetJob("Hitbox",enabled,RunService.Heartbeat,"Hitbox",update)
    end
    function HitboxExpand:IsEnabled() return not Config.Disabled end

    function HitboxExpand:SetSize(size) Config.Size=math.clamp(tonumber(size) or 10,1,30) end
    function HitboxExpand:GetSize() return Config.Size end

    function HitboxExpand:AddPart(friendlyName)
        selectedParts[friendlyName] = true
    end

    function HitboxExpand:RemovePart(friendlyName)
        selectedParts[friendlyName] = nil
        self:RestoreParts()
    end

    function HitboxExpand:SetSelectedParts(value)
        self:RestoreParts()
        selectedParts=value
    end

    function HitboxExpand:GetSelectedParts()
        return selectedParts
    end

    update=function()
        if not Config.Disabled then
            for _, v in pairs(Runtime:GetPlayers()) do
                if v ~= player and v.Character then
                    pcall(function()
                        local char = v.Character
                        -- Se nenhuma parte específica for escolhida na lista, expande por padrão a Cabeça
                        local activeMappings = selectedParts
                        if next(activeMappings) == nil then
                            activeMappings = { ["Cabeça"] = true }
                        end

                        for friendlyName, _ in pairs(activeMappings) do
                            local realPartNames = PartMappings[friendlyName]
                            if realPartNames then
                                for _, partName in ipairs(realPartNames) do
                                    local part = char:FindFirstChild(partName)
                                    if part and part:IsA("BasePart") then
                                        if not originalProperties[part] then
                                            originalProperties[part] = {
                                                Size = part.Size,
                                                Transparency = part.Transparency,
                                                CanCollide = part.CanCollide,
                                                Massless = part.Massless
                                            }
                                        end
                                        local size=Vector3.new(Config.Size,Config.Size,Config.Size)
                                        if part.Size~=size then part.Size=size end
                                        if part.Transparency~=0.7 then part.Transparency=0.7 end
                                        if part.CanCollide then part.CanCollide=false end
                                        if not part.Massless then part.Massless=true end
                                    end
                                end
                            end
                        end
                    end)
                end
            end
        end
    end
    Runtime:AddCleanup(function() HitboxExpand:SetEnabled(false) end)
    return HitboxExpand
end)()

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

-- [3.6] AUTO CLICKER CORE
local AutoClickerCore = (function()
    local Core={}
    local enabled,active,busy=false,false,false
    local clickTask
    local triggerKey,clickTarget=Enum.KeyCode.E,"MouseButton1"
    local interval,lastClick,generation=0.05,0,0
    local inputManager
    pcall(function() inputManager=game:GetService("VirtualInputManager") end)
    local heldMouse,heldKey
    local function releaseHeld()
        if inputManager then
            local p=UserInputService:GetMouseLocation()
            if heldMouse~=nil then inputManager:SendMouseButtonEvent(p.X,p.Y,heldMouse,false,game,0) end
            if heldKey then inputManager:SendKeyEvent(false,heldKey,false,game) end
        end
        heldMouse,heldKey=nil,nil
    end
    local function perform()
        local p=UserInputService:GetMouseLocation()
        local buttons={MouseButton1=0,MouseButton2=1,MouseButton3=2}
        local button=buttons[clickTarget]
        if inputManager then
            if button~=nil then
                heldMouse=button
                inputManager:SendMouseButtonEvent(p.X,p.Y,button,true,game,0)
            else
                heldKey=Runtime:Key(clickTarget)
                if heldKey then inputManager:SendKeyEvent(true,heldKey,false,game) end
            end
            task.wait(0.01)
            releaseHeld()
        elseif clickTarget=="MouseButton1" and mouse1click then mouse1click()
        elseif clickTarget=="MouseButton2" and mouse2click then mouse2click() end
    end
    local function update()
        local now=os.clock()
        if busy or now-lastClick<interval then return end
        busy,lastClick=true,now
        local token=generation
        clickTask=Runtime:Spawn(function()
            -- Não aceitar eventos sintéticos de nosso próprio clique como novo atalho.
            Core.SuppressInput=true
            local ok,err=pcall(perform)
            Core.SuppressInput=false
            if token==generation then busy=false end
            if not ok then pcall(releaseHeld); Runtime:Report("Auto Click entrada",err) end
        end)
    end
    local function sync()
        Runtime:SetJob("AutoClick",enabled and active,RunService.Heartbeat,0,update)
    end
    function Core:SetMainEnabled(value)
        enabled=value==true
        if not enabled then Runtime:Cancel(clickTask); clickTask=nil; Core.SuppressInput=false; active=false; generation=generation+1; busy=false; releaseHeld() end
        sync()
    end
    function Core:IsMainEnabled() return enabled end
    function Core:SetTriggerKey(value)
        triggerKey=Runtime:Binding(value,Enum.KeyCode.E)
        if triggerKey==Runtime.Unbound then active=false; releaseHeld(); sync() end
    end
    function Core:GetTriggerKey() return triggerKey end
    function Core:SetClickTarget(value)
        local key=Runtime:Key(value)
        assert(key,"Alvo de clique inválido")
        clickTarget=key.Name
    end
    function Core:GetClickTarget() return clickTarget end
    function Core:SetIntervalMS(value) interval=math.clamp(tonumber(value) or 50,1,10000)/1000 end
    function Core:GetIntervalMS() return math.floor(interval*1000+0.5) end
    Runtime:Connect(UserInputService.InputBegan,function(input,gpe)
        if gpe or not enabled or getgenv().IsBindingKey or Core.SuppressInput then return end
        if Runtime:Matches(input,triggerKey) then active=not active; sync() end
    end)
    Runtime:Connect(UserInputService.WindowFocusReleased,function() active=false; releaseHeld(); sync() end)
    Runtime:AddCleanup(function() Core:SetMainEnabled(false) end)
    return Core
end)()


-- [4] ESP CORE
local ESPCore = (function()
    if not Drawing then return {
        SetEnabled=function(_,value) assert(not value,"API Drawing indisponível neste executor") end,
        IsEnabled=function() return false end
    } end
    local RunService = game:GetService("RunService")
    local Players = game:GetService("Players")
    local LocalPlayer = Players.LocalPlayer
    local ESPCore = {}
    local isEnabled = false
    local neutral = Color3.new(1,1,1)
    function ESPCore.TeamColor(target)
        if not getgenv().ESPTeamColors then return nil end
        local team = TeamManager.GetValidTeam(target)
        return team and team.TeamColor and team.TeamColor.Color or neutral
    end

    local drawingPool = {Boxes = {}, NameTags = {}, HealthBars = {}, Tracers = {}}
    local playerDrawings = {}

    local function GetDrawingFromPool(type)
        local pool
        if type == "Square" then pool = drawingPool.Boxes
        elseif type == "Text" then pool = drawingPool.NameTags
        elseif type == "HealthBar" then pool = drawingPool.HealthBars
        elseif type == "Line" then pool = drawingPool.Tracers end
        
        if pool and #pool > 0 then return table.remove(pool) end
        
        local drawType = (type == "HealthBar") and "Square" or type
        local drawing = Runtime:Own(Drawing.new(drawType), "Remove")
        drawing.Visible = false
        drawing.Transparency = 1
        if type == "Square" then
            drawing.Color = Color3.new(1, 1, 1)
            drawing.Thickness = 2
            drawing.Filled = false
        elseif type == "Text" then
            drawing.Center = true
            drawing.Outline = true
            drawing.OutlineColor = Color3.new(0, 0, 0)
            drawing.Size = 14
        elseif type == "HealthBar" then
            drawing.Filled = true
            drawing.Thickness = 0 -- No outline for the bar itself
            drawing.Transparency = 0.6
        elseif type == "Line" then
            drawing.Thickness = 1.5
            drawing.Transparency = 1
        end
        return drawing
    end

    local function ReturnDrawingToPool(type, drawing)
        if not drawing then return end
        drawing.Visible = false
        local pool
        if type == "Square" then pool = drawingPool.Boxes
        elseif type == "Text" then pool = drawingPool.NameTags
        elseif type == "HealthBar" then pool = drawingPool.HealthBars
        elseif type == "Line" then pool = drawingPool.Tracers end
        
        if pool and #pool<32 then table.insert(pool,drawing)
        else Runtime:Release(drawing,"Remove") end
    end

    local function CreateDrawings(playerName)
        if playerDrawings[playerName] then return playerDrawings[playerName] end
        local invSlots = {}
        local invTexts = {}
        local drawings = {
            Box = GetDrawingFromPool("Square"), 
            NameTag = GetDrawingFromPool("Text"),
            HealthBg = GetDrawingFromPool("HealthBar"),
            HealthFg = GetDrawingFromPool("HealthBar"),
            Tracer = GetDrawingFromPool("Line"),
            InvSlots = invSlots,
            InvTexts = invTexts
        }
        playerDrawings[playerName] = drawings
        return drawings
    end

    local function RemoveDrawings(playerName)
        local drawings = playerDrawings[playerName]
        if drawings then
            if drawings.Box then ReturnDrawingToPool("Square", drawings.Box) end
            if drawings.NameTag then ReturnDrawingToPool("Text", drawings.NameTag) end
            if drawings.HealthBg then ReturnDrawingToPool("HealthBar", drawings.HealthBg) end
            if drawings.HealthFg then ReturnDrawingToPool("HealthBar", drawings.HealthFg) end
            if drawings.Tracer then ReturnDrawingToPool("Line", drawings.Tracer) end
            if drawings.InvSlots then
                for _, s in ipairs(drawings.InvSlots) do pcall(function() Runtime:Release(s, "Remove") end) end
            end
            if drawings.InvTexts then
                for _, t in ipairs(drawings.InvTexts) do pcall(function() Runtime:Release(t, "Remove") end) end
            end
            playerDrawings[playerName] = nil
        end
    end

    local function UpdateESP()
        if not isEnabled then
            for _, drawings in pairs(playerDrawings) do 
                drawings.Box.Visible = false
                drawings.NameTag.Visible = false
                drawings.HealthBg.Visible = false
                drawings.HealthFg.Visible = false
                drawings.Tracer.Visible = false
                if drawings.InvSlots then
                    for i = 1, #drawings.InvSlots do
                        drawings.InvSlots[i].Visible = false
                        drawings.InvTexts[i].Visible = false
                    end
                end
            end
            return
        end
        local camera = workspace.CurrentCamera
        if not camera then return end

        for _, player in pairs(Runtime:GetPlayers()) do
            if player ~= LocalPlayer then
                local character = player.Character
                local drawings = playerDrawings[player.Name]
                if character then
                    local root = character:FindFirstChild("HumanoidRootPart")
                    local head = character:FindFirstChild("Head")
                    local humanoid = character:FindFirstChild("Humanoid")
                    if root and head and humanoid and humanoid.Health>0 then
                        if not drawings then drawings = CreateDrawings(player.Name) end
                        local rootPos, rootVis = camera:WorldToViewportPoint(root.Position)
                        if rootVis then
                            local headPos, _ = camera:WorldToViewportPoint(head.Position + Vector3.new(0, 0.5, 0))
                            local legPos, _ = camera:WorldToViewportPoint(root.Position - Vector3.new(0, 3, 0))
                            local boxHeight = math.abs(headPos.Y - legPos.Y)
                            local boxWidth = boxHeight * 0.6
                            local boxPos = Vector2.new(rootPos.X - boxWidth/2, headPos.Y)
                            local env = getgenv()
                            local teamColor = ESPCore.TeamColor(player)
                            drawings.Box.Visible = env.ESPBox==true
                            if drawings.Box.Visible then
                                drawings.Box.Color = teamColor or env.ESPBoxColor
                                drawings.Box.Size = Vector2.new(boxWidth, boxHeight)
                                drawings.Box.Position = boxPos
                            end
                            if getgenv().ESPNames then
                                local nameFontSize = 12
                                drawings.NameTag.Visible = true
                                drawings.NameTag.Text = player.Name
                                drawings.NameTag.Size = nameFontSize
                                drawings.NameTag.Color = teamColor or env.ESPNamesColor
                                drawings.NameTag.Position = Vector2.new(rootPos.X, headPos.Y - (nameFontSize + 3))
                            else
                                drawings.NameTag.Visible = false
                            end
                            
                            if getgenv().ESPHealth then
                                local healthPercent = math.clamp(humanoid.Health / humanoid.MaxHealth, 0, 1)
                                local barWidth = 3
                                local barOffset = 4
                                local barFullHeight = boxHeight
                                local barHeight = barFullHeight * healthPercent
                                local barLostHeight = barFullHeight - barHeight
                                
                                drawings.HealthBg.Visible = barLostHeight > 1 -- Only show if there is significant lost health
                                drawings.HealthBg.Color = Color3.fromRGB(255, 0, 0)
                                drawings.HealthBg.Size = Vector2.new(barWidth, barLostHeight)
                                drawings.HealthBg.Position = Vector2.new(boxPos.X + boxWidth + barOffset, boxPos.Y)
                                
                                drawings.HealthFg.Visible = barHeight > 1 -- Only show if there is health
                                drawings.HealthFg.Color = Color3.fromRGB(0, 255, 0)
                                drawings.HealthFg.Size = Vector2.new(barWidth, barHeight)
                                -- Grow from bottom
                                drawings.HealthFg.Position = Vector2.new(boxPos.X + boxWidth + barOffset, (boxPos.Y + boxHeight) - barHeight)
                            else
                                drawings.HealthBg.Visible = false
                                drawings.HealthFg.Visible = false
                            end

                            -- HAKI DA OBSERVAÇÃO V2 / ESP INVENTÁRIO (BLOXI FRUITS STYLE)
                            if getgenv().ESPInventory and (root.Position-camera.CFrame.Position).Magnitude<=Runtime.MaxInventoryDistance then
                                if #drawings.InvSlots==0 then
                                    local invSlots,invTexts=drawings.InvSlots,drawings.InvTexts
        for i = 1, 9 do
            local sq = Runtime:Own(Drawing.new("Square"), "Remove")
            sq.Visible = false
            sq.Thickness = 1
            sq.Filled = true
            table.insert(invSlots, sq)

            local txt = Runtime:Own(Drawing.new("Text"), "Remove")
            txt.Visible = false
            txt.Center = true
            txt.Outline = true
            txt.OutlineColor = Color3.new(0, 0, 0)
            txt.Size = 10
            table.insert(invTexts, txt)
        end

                                end

                                local items=drawings.Items or {}
                                if os.clock()>=(drawings.NextItems or 0) then
                                items={}
                                pcall(function()
                                    -- 1. Item na mão (Tool equipada)
                                    for _, child in pairs(character:GetChildren()) do
                                        if child:IsA("Tool") then
                                            table.insert(items, {Name = child.Name, Equipped = true})
                                        end
                                    end
                                    -- 2. Itens no Backpack (Mochila / Barra rápida)
                                    local backpack = player:FindFirstChild("Backpack")
                                    if backpack then
                                        for _, item in pairs(backpack:GetChildren()) do
                                            if item:IsA("Tool") and #items < 9 then
                                                table.insert(items, {Name = item.Name, Equipped = false})
                                            end
                                        end
                                    end
                                end)

                                drawings.Items,drawings.NextItems=items,os.clock()+0.5
                                end
                                local slotSize = 22
                                local slotSpacing = 4
                                local totalWidth = (#items * slotSize) + (math.max(0, #items - 1) * slotSpacing)
                                local startX = rootPos.X - (totalWidth / 2)
                                local startY = (boxPos.Y + boxHeight) + 8 -- Abaixo do pé do jogador

                                for i = 1, #drawings.InvSlots do
                                    local slotBox = drawings.InvSlots[i]
                                    local slotText = drawings.InvTexts[i]

                                    if i <= #items then
                                        local itemData = items[i]
                                        local posX = startX + (i - 1) * (slotSize + slotSpacing)

                                        slotBox.Visible = true
                                        slotBox.Size = Vector2.new(slotSize, slotSize)
                                        slotBox.Position = Vector2.new(posX, startY)
                                        slotBox.Color = itemData.Equipped and Color3.fromRGB(255, 200, 0) or Color3.fromRGB(35, 35, 45)
                                        slotBox.Transparency = 0.85
                                        slotBox.Filled = true

                                        slotText.Visible = true
                                        slotText.Text = string.sub(itemData.Name, 1, 3) -- 3 primeiras letras do item (ex: M9, Tas, Col)
                                        slotText.Size = 10
                                        slotText.Color = itemData.Equipped and Color3.fromRGB(255, 255, 255) or Color3.fromRGB(200, 200, 210)
                                        slotText.Position = Vector2.new(posX + (slotSize / 2), startY + 5)
                                    else
                                        slotBox.Visible = false
                                        slotText.Visible = false
                                    end
                                end
                            else
                                for i = 1, #drawings.InvSlots do
                                    drawings.InvSlots[i].Visible = false
                                    drawings.InvTexts[i].Visible = false
                                end
                            end

                            if getgenv().ESPTracers then
                                drawings.Tracer.Visible = true
                                drawings.Tracer.Color = teamColor or env.ESPTracersColor
                                drawings.Tracer.From = Vector2.new(camera.ViewportSize.X / 2, camera.ViewportSize.Y) -- Bottom Center
                                drawings.Tracer.To = Vector2.new(rootPos.X, rootPos.Y) -- To RootPart
                            else
                                drawings.Tracer.Visible = false
                            end

                        else
                            if drawings then 
                                drawings.Box.Visible = false; drawings.NameTag.Visible = false 
                                drawings.HealthBg.Visible = false; drawings.HealthFg.Visible = false
                                drawings.Tracer.Visible = false
                                for i = 1, #drawings.InvSlots do drawings.InvSlots[i].Visible = false; drawings.InvTexts[i].Visible = false end
                            end
                        end
                    else
                        if drawings then 
                            drawings.Box.Visible = false; drawings.NameTag.Visible = false 
                            drawings.HealthBg.Visible = false; drawings.HealthFg.Visible = false
                            drawings.Tracer.Visible = false
                            for i = 1, #drawings.InvSlots do drawings.InvSlots[i].Visible = false; drawings.InvTexts[i].Visible = false end
                        end
                    end
                else
                    if drawings then 
                        drawings.Box.Visible = false; drawings.NameTag.Visible = false 
                        drawings.HealthBg.Visible = false; drawings.HealthFg.Visible = false
                        drawings.Tracer.Visible = false
                        for i = 1, #drawings.InvSlots do drawings.InvSlots[i].Visible = false; drawings.InvTexts[i].Visible = false end
                    end
                end
            end
        end
    end

    function ESPCore:SetEnabled(enabled)
        isEnabled = enabled
        Runtime:SetJob("ESP",enabled,RunService.Heartbeat,"ESP",UpdateESP)
        if getgenv then getgenv().ESPEnabled = enabled end
        if not enabled then for player, _ in pairs(playerDrawings) do RemoveDrawings(player) end end
    end
    function ESPCore:IsEnabled() return isEnabled end
    if getgenv then isEnabled = getgenv().ESPEnabled or false else isEnabled = false end
    Runtime:Connect(Players.PlayerRemoving, function(player) RemoveDrawings(player.Name) end)
    ESPCore:SetEnabled(isEnabled)
    Runtime:AddCleanup(function() ESPCore:SetEnabled(false) end)
    return ESPCore
end)()

do
    local markers = {}
    local colors = {Aliado=Color3.fromRGB(40,135,255), Inimigo=Color3.fromRGB(255,45,45)}
    local params = RaycastParams.new()
    params.FilterType = Enum.RaycastFilterType.Exclude
    params.IgnoreWater = true

    local function visibleTorso(character,camera,throughWalls)
        if not camera or not character or not character:IsDescendantOf(workspace) then return end
        local humanoid = character:FindFirstChildOfClass("Humanoid")
        if not humanoid or humanoid.Health<=0 then return end
        local torso = character:FindFirstChild("UpperTorso") or character:FindFirstChild("Torso")
            or character:FindFirstChild("HumanoidRootPart")
        if not torso or not torso:IsA("BasePart") then return end
        local point,onScreen = camera:WorldToViewportPoint(torso.Position)
        if not onScreen or point.Z<=0 then return end
        if not throughWalls then
            local origin = camera.CFrame.Position
            local hit = workspace:Raycast(origin,torso.Position-origin,params)
            if hit and not hit.Instance:IsDescendantOf(character) then return end
        end
        return torso
    end

    local function update()
        local camera,throughWalls = workspace.CurrentCamera,ESPCore:IsEnabled()
        if camera and not throughWalls then params.FilterDescendantsInstances = {camera,player.Character} end
        for target,gui in pairs(markers) do
            local torso = visibleTorso(target.Character,camera,throughWalls)
            gui.Adornee = torso
            gui.Enabled = torso~=nil
        end
    end

    function Runtime:MarkColor(target)
        return colors[self.Marks[target]]
    end

    function Runtime:SetMark(target,mark)
        if target==player or self.Marks[target]==mark then return end
        self.Marks[target] = mark
        self.Enemies[target] = mark=="Inimigo" and target or nil
        local gui = markers[target]
        if not mark then
            self:Release(gui)
            markers[target] = nil
        else
            if not gui then
                gui = self:Own(Instance.new("BillboardGui"))
                gui.Name = "ShiKopoMark"..target.UserId
                gui.Size = UDim2.fromOffset(8,8)
                gui.Enabled,gui.AlwaysOnTop,gui.ResetOnSpawn = false,true,false
                gui.LightInfluence = 0
                local dot = Instance.new("Frame")
                dot.Name,dot.Size,dot.BorderSizePixel = "Dot",UDim2.fromScale(1,1),0
                Instance.new("UICorner",dot).CornerRadius = UDim.new(1,0)
                dot.Parent = gui
                gui.Parent = playerGui
                markers[target] = gui
            end
            gui.Dot.BackgroundColor3 = self:MarkColor(target)
        end
        self:SetJob("PlayerMarkers",next(markers)~=nil,RunService.Heartbeat,"ESP",update)
    end
end
-- Minimap: XZ em studs, Y para cima. A frente da câmera aponta para o topo.
local MinimapCore = (function()
    local map = {MinSize=100,MaxSize=300,MinZoom=50,MaxZoom=500}
    local enabled,terrain,locked,round = false,false,false,true
    local size,zoom,reach = 150,250,500
    local container,canvas,corner,pointer,layer
    local abs,min,max,sqrt = math.abs,math.min,math.max,math.sqrt
    local centered = Vector2.new(0.5,0.5)
    local white = Color3.fromRGB(253,253,255)
    local ink = Color3.fromRGB(16,18,27)
    local elevation = {6,14,28}
    local colors = {
        Lower=Color3.fromRGB(49,53,66), Floor=Color3.fromRGB(69,74,90),
        Raised=Color3.fromRGB(93,98,118), Ramp=Color3.fromRGB(115,122,141),
        Wall=Color3.fromRGB(151,157,177), Object=Color3.fromRGB(122,128,148),
    }
    local function valid(v)
        return v and abs(v.X)<1e8 and abs(v.Y)<1e8 and abs(v.Z)<1e8
    end
    local function ground(y,hum,root)
        local hip = hum.HipHeight or 0
        if hum.RigType==Enum.HumanoidRigType.R6 or hip<=0 then
            local leg = root.Parent:FindFirstChild("Left Leg")
            hip = hip + (leg and leg.Size.Y or 2)
        end
        return y-hip-root.Size.Y*0.5
    end
    local function level(delta)
        local h = abs(delta)
        local n = h>=elevation[3] and 3 or h>=elevation[2] and 2 or h>=elevation[1] and 1 or 0
        return delta<0 and -n or n
    end

    -- Retângulo orientado pelo eixo dominante da projeção. Inclui a espessura
    -- projetada em rampas e peças erguidas sobre o eixo local X ou Z.
    local function bounds(d,cf,s)
        local p = cf.Position
        if not valid(p) or not valid(s) or min(s.X,s.Y,s.Z)<=0 then return false end
        local a,b,c = cf.RightVector,cf.UpVector,cf.LookVector
        local ax,ay,az = a.X*s.X,a.Y*s.X,a.Z*s.X
        local bx,by,bz = b.X*s.Y,b.Y*s.Y,b.Z*s.Y
        local cx,cy,cz = c.X*s.Z,c.Y*s.Z,c.Z*s.Z
        local l,m,n = ax*ax+az*az,bx*bx+bz*bz,cx*cx+cz*cz
        local x,z = ax,az
        if m>l and m>=n then x,z=bx,bz elseif n>l then x,z=cx,cz end
        local len = sqrt(max(l,m,n))
        if not (len>0 and len<1e8) then return false end
        x,z = x/len,z/len
        local u = (abs(ax*x+az*z)+abs(bx*x+bz*z)+abs(cx*x+cz*z))*0.5
        local v = (abs(az*x-ax*z)+abs(bz*x-bx*z)+abs(cz*x-cx*z))*0.5
        local h = (abs(ay)+abs(by)+abs(cy))*0.5
        if not (h>0 and u>0 and v>0) then return false end
        d.cf,d.size,d.x,d.z,d.u,d.v = cf,s,p.X,p.Z,u,v
        d.low,d.high,d.angle = p.Y-h,p.Y+h,math.deg(math.atan2(z,x))
        d.ax,d.az = x,z
        d.slope = (abs(b.Y)>0.15 and abs(b.Y)<0.995 and s.Y<min(s.X,s.Z))
            or d.part:IsA("WedgePart")
        return true
    end
    local function classify(d,feet)
        local top,bottom = d.high-feet,d.low-feet
        if top < -12 or bottom > 5.5 then return end
        local narrow = min(d.u,d.v)
        local wide = max(d.u,d.v)
        if wide<0.5 then return end
        if d.slope and narrow>=0.6 then return "Ramp",4 end
        if top<=1 or (top-bottom<=2 and narrow>=1.5) then
            if top>3 or narrow<0.4 then return end
            if top < -2 then return "Lower",1 end
            if top > 1 then return "Raised",3 end
            return "Floor",2
        end
        if bottom>3 then return end
        if top>=3 and wide>=1.5 then return "Wall",6 end
        return "Object",5
    end

    -- Distância ao ponto mais próximo da peça, não ao centro. No modo
    -- quadrado os quatro eixos separadores incluem cantos e paredes oblíquas.
    local function distance2(d,dx,dz)
        local a = max(0,abs(dx*d.ax+dz*d.az)-d.u)
        local b = max(0,abs(dz*d.ax-dx*d.az)-d.v)
        return a*a+b*b
    end
    local function intersects(d,dx,dz,cos,sin)
        local limit = round and min(zoom,reach) or reach
        if distance2(d,dx,dz)>limit*limit then return false end
        if round then return true end
        local x,y = dx*cos-dz*sin,dx*sin+dz*cos
        local u,v = abs(d.ax*cos-d.az*sin),abs(d.ax*sin+d.az*cos)
        local span = zoom*(u+v)
        return abs(x)<=zoom+d.u*u+d.v*v and abs(y)<=zoom+d.u*v+d.v*u
            and abs(dx*d.ax+dz*d.az)<=d.u+span and abs(dz*d.ax-dx*d.az)<=d.v+span
    end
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
-- [2.14] FREE SHIFT LOCK CORE (DESBLOQUEIO DE CORPO NO SHIFTLOCK)
local FreeShiftLockCore = (function()
    local isEnabled = false
    local connection = nil
    local crosshairDot = nil
    local triggerKey = Enum.KeyCode.LeftAlt
    local showCrosshair = true
    local humanoidOriginal=setmetatable({}, {__mode="k"})
    local mouseOriginal=nil
    local RunService = game:GetService("RunService")
    local UserInputService = game:GetService("UserInputService")
    local Players = game:GetService("Players")
    local LocalPlayer = Players.LocalPlayer

    local function getCrosshair()
        if not crosshairDot or not crosshairDot.Parent then
            local sg = LocalPlayer:FindFirstChildOfClass("PlayerGui") or game:GetService("CoreGui")
            local gui = Runtime:Own(Instance.new("ScreenGui"))
            gui.Name = "ShiKopoFreeShiftLockGui"
            gui.ResetOnSpawn = false
            gui.ZIndexBehavior = Enum.ZIndexBehavior.Sibling

            local dot = Instance.new("ImageLabel")
            dot.Name = "Crosshair"
            dot.Size = UDim2.new(0, 16, 0, 16)
            dot.Position = UDim2.new(0.5, -8, 0.5, -8)
            dot.BackgroundTransparency = 1
            dot.Image = "rbxasset://textures/MouseLockedCursor.png"
            dot.ImageColor3 = Color3.fromRGB(255, 255, 255)
            dot.Visible = false
            dot.Parent = gui

            pcall(function()
                if syn and syn.protect_gui then syn.protect_gui(gui) end
                gui.Parent = sg
            end)
            crosshairDot = dot
        end
        return crosshairDot
    end

    local function EnableFreeShiftLock()
        if connection then Runtime:Disconnect(connection) end
        if mouseOriginal==nil then mouseOriginal=UserInputService.MouseBehavior end
        local dot = getCrosshair()
        dot.Visible = showCrosshair

        connection = Runtime:Connect(RunService.RenderStepped, function()
            if not isEnabled then return end
            
            local char = LocalPlayer.Character
            if char then
                local hum = char:FindFirstChildOfClass("Humanoid")
                if hum then
                    if not humanoidOriginal[hum] then humanoidOriginal[hum]={CameraOffset=hum.CameraOffset,AutoRotate=hum.AutoRotate} end
                    -- Aplica o deslocamento de ombro (Offset padrão 1.75 ou personalizado)
                    local offsetVal = getgenv().FreeShiftLockOffset or 1.75
                    hum.CameraOffset = Vector3.new(offsetVal, 0.25, 0)
                    -- DESBLOQUEIO TOTAL DE CORPO: Força AutoRotate = true para o player virar e correr em 360° livremente
                    hum.AutoRotate = true
                end
            end

            -- Trava o mouse no centro da tela para movimentar a câmera diretamente com o mouse
            if UserInputService.MouseBehavior ~= Enum.MouseBehavior.LockCenter then
                UserInputService.MouseBehavior = Enum.MouseBehavior.LockCenter
            end
        end)
    end

    local function DisableFreeShiftLock()
        if connection then
            Runtime:Disconnect(connection)
            connection = nil
        end
        if crosshairDot then
            crosshairDot.Visible = false
        end
        if mouseOriginal~=nil then UserInputService.MouseBehavior=mouseOriginal; mouseOriginal=nil end
        for hum,props in pairs(humanoidOriginal) do
            if hum.Parent then hum.CameraOffset=props.CameraOffset; hum.AutoRotate=props.AutoRotate end
        end
        humanoidOriginal=setmetatable({}, {__mode="k"})
    end

    local Core = {}
    -- Listener de tecla rápida para ativar/desativar em jogo
    Runtime:Connect(UserInputService.InputBegan, function(input, gpe)
        if gpe or getgenv().IsBindingKey then return end
        if triggerKey and Runtime:Matches(input,triggerKey) then
            if getgenv().ToggleFreeShiftLockUI then
                getgenv().ToggleFreeShiftLockUI()
            else
                Core:SetEnabled(not isEnabled)
            end
        end
    end)

    function Core:SetEnabled(state)
        isEnabled = state
        if getgenv then getgenv().FreeShiftLockEnabled = state end
        if state then
            EnableFreeShiftLock()
        else
            DisableFreeShiftLock()
        end
    end
    function Core:IsEnabled()
        return isEnabled
    end
    function Core:SetTriggerKey(key)
        triggerKey = Runtime:Binding(key,Enum.KeyCode.LeftAlt)
    end
    function Core:GetTriggerKey()
        return triggerKey or Enum.KeyCode.LeftAlt
    end
    function Core:SetShowCrosshair(state)
        showCrosshair = state
        if crosshairDot and isEnabled then
            crosshairDot.Visible = state
        end
    end
    function Core:GetShowCrosshair()
        return showCrosshair
    end

    Runtime:AddCleanup(function() Core:SetEnabled(false) end)
    return Core
end)()

-- ==========================================
-- VOIDWARE UI LIBRARY
-- ==========================================
local VoidLib = {}
local function Notify(msg)
    pcall(function()
        game:GetService("StarterGui"):SetCore("SendNotification", {Title="ShiKopo", Text=tostring(msg), Duration=3})
    end)
end

-- Shared desktop styles. Only explicit roles change when switching palettes.
local Style = {
    Font = {Body=Enum.Font.Roboto, Control=Enum.Font.Roboto, Title=Enum.Font.GothamMedium},
    Size = {Micro=10, Caption=12, Detail=12, Body=12, Control=13, Brand=15, Heading=21},
    Radius = {Panel=4, Control=3},
    Gap = {Row=1, Section=6, Inset=4, Header=22},
    Motion = TweenInfo.new(0.11, Enum.EasingStyle.Quad, Enum.EasingDirection.Out),
    Names = {"Iris", "Jade", "Rosa"},
    Palettes = {
        Iris = {Accent="#B8ACFF", Action="#6649C5", Selected="#302949", Hover="#303139"},
        Jade = {Accent="#72E4C6", Action="#116F60", Selected="#183D37", Hover="#303139"},
        Rosa = {Accent="#FFA9CB", Action="#AB346A", Selected="#472338", Hover="#303139"},
    },
    Bindings = setmetatable({}, {__mode="k"}),
}
local Themes = {
    Background = Color3.fromHex("#101115"),
    Sidebar = Color3.fromHex("#15161B"),
    GroupDB = Color3.fromHex("#1A1B21"),
    Element = Color3.fromHex("#1E2027"),
    Field = Color3.fromHex("#2B2D37"),
    Border = Color3.fromHex("#32343F"),
    Track = Color3.fromHex("#626778"),
    Text = Color3.fromHex("#F5F5FA"),
    White = Color3.fromHex("#FFFFFF"),
    Danger = Color3.fromHex("#FF8999"),
    DangerSurface = Color3.fromHex("#40212B"),
    MultiSelected = Color3.fromHex("#FF77C6"),
    Favorite = Color3.fromHex("#FFD66B"),
    TextDim = Color3.fromHex("#B1B4C4"),
}

-- Keep original names in persisted settings, favorites and search.
local captions = {
    ["Click TP PL"]="Escolher alvo", ["Click TP"]="Ir ao alvo", ["Ativar Minimapa"]="Ativar",
    ["Reload no Server"]="Servidor",
    ["Reload"]="Reconectar", ["Salvar Configurações"]="Salvar ajustes",
    ["Carregar Configurações"]="Carregar ajustes", ["Descarregar HUB"]="Fechar ShiKopo",
    ["Resetar Cursor (Emergência)"]="Restaurar cursor", ["Tecla Soltar Cursor"]="Soltar cursor",
    ["Aimbot Principal"]="Aim", ["Ativar Aimbot"]="Aimbot", ["Ativar AutoShot"]="Ativar",
    ["Ativar Anti-AFK"]="Ativar", ["Selecionar/Ativar Auto Click"]="Ativar",
    ["Shift Lock Livre (Corpo Desbloqueado)"]="Shift Lock",
    ["Ativar ESP (Box)"]="ESP", ["Minimapa (Radar)"]="Minimapa",
    ["Respawn Onde Morreu"]="Renascer no local", ["TP Time"]="Equipe",
    ["Tp player"]="TP de jogador", ["TP Click"]="TP por clique",
    ["Partes do Corpo"]="Partes do corpo", ["Perfil de desempenho"]="Perfil",
    ["Exceção Jogadores"]="Ignorar jogadores", ["Exceção Times"]="Ignorar equipes",
}
local originalLabels = setmetatable({}, {__mode="k"})
function Style.caption(node,text)
    originalLabels[node] = captions[text] and text or nil
    node.Text = captions[text] or text
end

function Style.paint(node, property, role)
    local roles = Style.Bindings[node]
    if Style.Palettes.Iris[role] then
        roles = roles or {}
        Style.Bindings[node] = roles
        roles[property] = role
    elseif roles then
        roles[property] = nil
    end
    node[property] = Themes[role]
end

function Style.apply(name)
    for role,hex in pairs(Style.Palettes[name]) do
        Themes[role] = Color3.fromHex(hex)
    end
    for node,roles in pairs(Style.Bindings) do
        if node.Parent then
            for property,role in pairs(roles) do node[property] = Themes[role] end
        end
    end
end
Style.apply(Style.Names[1])

local HttpService = game:GetService("HttpService")
local FOLDER_NAME = "ShiKopo"
local FILE_PATH = FOLDER_NAME .. "/Config.json"

local function EnsureFolder()
    if isfolder and makefolder then
        pcall(function()
            if not isfolder(FOLDER_NAME) then
                makefolder(FOLDER_NAME)
            end
        end)
    end
end

-- Importa sem apagar os originais nem sobrescrever arquivos já existentes.
local function ImportLegacyData()
    if not (isfile and readfile and writefile) then return end
    EnsureFolder()
    for _, name in ipairs({"Config.json", "Config.json.bak", "Favorites.json"}) do
        local ok, err = pcall(function()
            local destination = FOLDER_NAME .. "/" .. name
            local source = Legacy.Folder .. "/" .. name
            if not isfile(destination) and isfile(source) then
                local content = readfile(source)
                assert(#content <= 1024*1024, "Arquivo legado muito grande")
                writefile(destination, content)
                assert(readfile(destination) == content, "Importação incompleta")
            end
        end)
        if not ok then Runtime:Report("importação de " .. name, err) end
    end
end
ImportLegacyData()

local function DecodeData(data)
    local b64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"
    data = string.gsub(data, '[^'..b64..'=]', '')
    return (data:gsub('.', function(x)
        if (x == '=') then return '' end
        local r,b='',b64:find(x)-1
        for i=6,1,-1 do r=r..(b%2^i-b%2^(i-1)>0 and '1' or '0') end
        return r
    end):gsub('%d%d%d%d%d%d%d%d', function(x)
        local c=0
        for i=1,8 do c=c+(x:sub(i,i)=='1' and 2^(8-i) or 0) end
        return string.char(c)
    end))
end

local ConfigManager = {Controls={}, LastError=nil, LastRecovery=false}
function ConfigManager:Register(key, control)
    assert(type(key)=="string" and control and type(control.Get)=="function" and type(control.Set)=="function","Contrato de configuração inválido: "..tostring(key))
    assert(not self.Controls[key],"Chave de configuração duplicada: "..key)
    self.Controls[key]=control
end
local function validData(value, depth)
    depth=depth or 0
    local kind=type(value)
    if kind=="boolean" then return true end
    if kind=="number" then return value==value and math.abs(value)<10000000 end
    if kind=="string" then return #value<=256 end
    if kind~="table" or depth>5 then return false end
    local count=0
    for key,item in pairs(value) do
        count=count+1
        if count>300 or (type(key)~="string" and type(key)~="number") or not validData(item,depth+1) then return false end
    end
    return true
end
function ConfigManager:Validate(key,value)
    local control=self.Controls[key]
    if not control then return true end
    if not validData(value) then return false end
    if control.Validate then return control.Validate(value) end
    local readOk,current=pcall(control.Get)
    if not readOk then return false end
    local expected=type(current)
    return type(value)==expected
end
local function transient(key)
    return key=="tpTarget" or key=="tpTeam" or key:match("^lista:.*:Exceção Times$")
end
local function playerList(key)
    return key:match("^lista:.*:Exceção Jogadores$")
end
local function sameData(a,b)
    if a==b then return true end
    if type(a)~="table" or type(b)~="table" then return false end
    for k,v in pairs(a) do if not sameData(v,b[k]) then return false end end
    for k in pairs(b) do if a[k]==nil then return false end end
    return true
end
local autoPath = FOLDER_NAME.."/Automatic.json"
function ConfigManager:Save(path)
    path=path or FILE_PATH
    self.LastError=nil
    if not writefile then self.LastError="Executor sem escrita de arquivos"; return false end
    local data={SchemaVersion=2,Controls={},Keys={},UnlockKey=getgenv().UnlockMouseKey.Name}
    for key,control in pairs(self.Controls) do
        if transient(key) then continue end
        local ok,value=pcall(control.Get)
        if not ok or not self:Validate(key,value) then self.LastError="Não foi possível ler "..key; return false end
        if playerList(key) then value=table.find(value,"Amigos") and {"Amigos"} or {} end
        data.Controls[key]=value
        if control.GetKey then
            local keyOk,binding=pcall(control.GetKey)
            if not keyOk or not binding or not Runtime:Binding(binding) then self.LastError="Atalho inválido: "..key; return false end
            data.Keys[key]=binding.Name
        end
    end
    data.Desktop=self.ReadDesktop()
    if path==autoPath and sameData(data,self.LastAuto) then return true end
    EnsureFolder()
    local ok,encoded=pcall(function() return HttpService:JSONEncode(data) end)
    if not ok then self.LastError=tostring(encoded); return false end
    local ready,reason=self:Prepare(encoded)
    if not ready then self.LastError=reason; return false end
    local saved,err=pcall(function()
        if isfile and readfile and isfile(path) then
            local previous=readfile(path)
            if previous==encoded then return end
            local valid,reason,unsupported=self:Prepare(previous)
            if unsupported then error(reason) end
            if valid then
                writefile(path..".bak",previous)
                assert(readfile(path..".bak")==previous,"Backup incompleto")
            end
        end
        -- Staging e backup: não assumir renamefile/atomicidade em APIs de executor.
        writefile(path..".tmp",encoded)
        if readfile then assert(readfile(path..".tmp")==encoded,"Verificação da escrita falhou") end
        writefile(path,encoded)
        if readfile then assert(readfile(path)==encoded,"Arquivo final incompleto") end
        if delfile then pcall(delfile,path..".tmp") end
    end)
    if not saved then self.LastError=tostring(err) end
    if saved and path==autoPath then self.LastAuto=HttpService:JSONDecode(encoded) end
    return saved
end
function ConfigManager:Prepare(content)
    local ok,result,reason,unsupported=pcall(function()
        assert(#content<=1024*1024,"Arquivo de configuração muito grande")
        local decoded,data=pcall(function() return HttpService:JSONDecode(content) end)
        if not decoded then data=HttpService:JSONDecode(DecodeData(content)) end
        assert(type(data)=="table","Configuração precisa ser um objeto")
        local values,bindings,unlock=data,{},data.UnlockKey
        if data.SchemaVersion==2 then
            values=data.Controls
            if data.Keys~=nil then bindings=data.Keys end
        elseif data.SchemaVersion~=nil then
            return nil,"Versão de configuração não suportada",true
        else
            assert(data.Controls==nil and data.Keys==nil,"Versão de configuração ausente")
            if unlock==nil then unlock=data.unlockKey end
        end
        assert(type(values)=="table" and type(bindings)=="table","Estrutura de configuração inválida")
        if values.aimbotAimAssist~=nil and values.aimAssistEnabled==nil then
            values.aimAssistEnabled = values.aimbotAimAssist==true and values.aimbotEnabled==true
            if values.aimAssistEnabled then values.aimbotEnabled=false end
            values.aimAssistFOV = values.aimbotFOV
            values.aimAssistSmoothness = values.aimbotSmoothness
            bindings.aimAssistEnabled = bindings.aimbotEnabled
        end
        if values.aimSmoothness==nil then
            if values.aimAssistEnabled==true or values.aimbotFOV==nil then
                values.aimbotFOV = values.aimAssistFOV or values.aimbotFOV
            end
            if values.aimbotEasing~=nil and values.aimAssistEnabled~=true then
                assert(type(values.aimbotEasing)=="number","Suavização inválida")
                values.aimSmoothness = math.round(20/math.clamp(values.aimbotEasing,1,10)-1)
            else
                values.aimSmoothness = values.aimAssistSmoothness
            end
        end
        if type(values.espNames)=="table" and type(values.espNames.Enabled)=="boolean" then
            values.espNames=values.espNames.Enabled
        end
        if unlock~=nil then
            assert(type(unlock)=="string" and Runtime:Binding(unlock),"Tecla de cursor inválida (UnlockKey)")
        end
        if data.Desktop~=nil then self.CheckDesktop(data.Desktop) end
        local ordered={}
        for key,value in pairs(values) do
            assert(type(key)=="string","Nome de controle inválido")
            if self.Controls[key] and not transient(key) then
                if playerList(key) then
                    assert(type(value)=="table","Lista inválida")
                    local keep=table.find(value,"Amigos") and {"Amigos"} or {}
                    for _,item in ipairs(self.Controls[key].Get()) do
                        if item~="Amigos" then table.insert(keep,item) end
                    end
                    values[key],value=keep,keep
                end
                assert(self:Validate(key,value),"Tipo ou valor inválido em "..key)
                table.insert(ordered,key)
            end
        end
        local hasBinding=false
        for key,value in pairs(bindings) do
            assert(type(key)=="string" and type(value)=="string","Atalho inválido em "..tostring(key))
            local control=self.Controls[key]
            if control then
                assert(control.SetKey and Runtime:Binding(value),"Atalho inválido em "..key)
                hasBinding=true
            end
        end
        assert(#ordered>0 or unlock~=nil or hasBinding,"Configuração sem ajustes reconhecidos")
        return {Values=values,Bindings=bindings,Unlock=unlock,Ordered=ordered,Desktop=data.Desktop}
    end)
    if not ok then return nil,tostring(result) end
    return result,reason,unsupported
end
function ConfigManager:Decode(path)
    local ok,content=pcall(function()
        assert(isfile and readfile and isfile(path),"Arquivo não encontrado")
        return readfile(path)
    end)
    if not ok then return nil,tostring(content) end
    return self:Prepare(content)
end
function ConfigManager:Load(path)
    path=path or FILE_PATH
    self.LastError,self.LastRecovery=nil,false
    local plan,err,unsupported=self:Decode(path)
    local recovery=false
    if not plan and not unsupported then
        plan=self:Decode(path..".bak")
        recovery=plan~=nil
    end
    if not plan then self.LastError=err; return false end
    local values,bindings,unlock,ordered=plan.Values,plan.Bindings,plan.Unlock,plan.Ordered
    local old,oldKeys={},{}
    table.sort(ordered,function(a,b)
        local function rank(key)
            if key=="performanceProfile" then return 0 end
            if key:match("Enabled$") then return 2 end
            return 1
        end
        if rank(a)==rank(b) then return a<b end
        return rank(a)<rank(b)
    end)
    for key,control in pairs(self.Controls) do
        local ok,value=pcall(control.Get)
        if not ok then self.LastError="Não foi possível ler estado anterior de "..key; return false end
        old[key]=value
        if control.GetKey then oldKeys[key]=control.GetKey() end
    end
    local oldUnlock=getgenv().UnlockMouseKey
    local oldDesktop=plan.Desktop and self.ReadDesktop()
    local function apply(control,value)
        local failures=Runtime.FailureSerial
        local ok,result=pcall(control.Set,value)
        assert(ok and result~=false and Runtime.FailureSerial==failures,"Falha ao aplicar controle")
    end
    local ok,failure=pcall(function()
        for key,control in pairs(self.Controls) do
            if key:match("Enabled$") and type(old[key])=="boolean" then apply(control,false) end
        end
        for key,value in pairs(bindings) do
            local control=self.Controls[key]
            if control then control.SetKey(Runtime:Binding(value)) end
        end
        for _,key in ipairs(ordered) do apply(self.Controls[key],values[key]) end
        -- Os toggles que não estavam no arquivo mantêm o estado anterior.
        for key,value in pairs(old) do
            if key:match("Enabled$") and values[key]==nil then apply(self.Controls[key],value) end
        end
        if unlock then
            getgenv().UnlockMouseKey=Runtime:Binding(unlock)
            if self.ShowCursorKey then self.ShowCursorKey(getgenv().UnlockMouseKey) end
        end
        if plan.Desktop then self.ApplyDesktop(plan.Desktop) end
    end)
    if not ok then
        if oldDesktop then pcall(self.ApplyDesktop,oldDesktop) end
        for key,value in pairs(old) do
            if key:match("Enabled$") and type(value)=="boolean" then pcall(self.Controls[key].Set,false) end
        end
        for key,value in pairs(oldKeys) do pcall(self.Controls[key].SetKey,value) end
        for _,key in ipairs(ordered) do pcall(self.Controls[key].Set,old[key]) end
        for key,value in pairs(old) do if values[key]==nil then pcall(self.Controls[key].Set,value) end end
        getgenv().UnlockMouseKey=oldUnlock
        if self.ShowCursorKey then self.ShowCursorKey(oldUnlock) end
        self.LastError=tostring(failure)
        return false
    end
    self.LastRecovery=recovery
    return true
end

do
    local prefix = FOLDER_NAME.."/Perfil-"
    local flag = FOLDER_NAME.."/Automatic.txt"
    local timer,enabled,starting=nil,false,false
    -- listfiles pode continuar retornando um caminho que isfile já confirmou ausente.
    local deleted={}
    local function normalizeName(name)
        if type(name)~="string" then return end
        name=name:match("^%s*(.-)%s*$")
        if name=="" or #name>96 or not utf8.len(name) or utf8.len(name)>40
            or name:find('[%c<>:"/\\|?*]') or name:find("..",1,true) or name:sub(-1)=="." then return end
        return name
    end
    function ConfigManager:Profiles()
        if not listfiles then return {},"Digite o nome para carregar" end
        EnsureFolder()
        local ok,paths=pcall(listfiles,FOLDER_NAME)
        if not ok or type(paths)~="table" then return {},"Falha ao listar saves" end
        local names,stale={},{}
        for _,path in ipairs(paths) do
            local file=path:gsub("\\","/"):match("([^/]+)$")
            local name=file and file:match("^Perfil%-(.+)%.json$")
            if name and name==normalizeName(name) then
                local key=name:lower()
                if deleted[key] then
                    local checked,exists=pcall(isfile,prefix..name..".json")
                    if not checked or not exists then stale[key]=true; continue end
                end
                table.insert(names,name)
            end
        end
        deleted=stale
        table.sort(names)
        return names
    end
    function ConfigManager:Profile(name,writing,overwrite)
        name=normalizeName(name)
        if not name then return false,"Use um nome válido de até 40 caracteres" end
        if not (isfile and readfile) then return false,"Leitura de arquivos indisponível" end
        local path=prefix..name..".json"
        if writing then
            local ok,exists=pcall(isfile,path)
            if not ok then return false,"Falha ao consultar o perfil" end
            if exists and not overwrite then return false,"Confirme a substituição",true end
            if self:Save(path) then
                deleted[name:lower()]=nil
                return true,"Perfil salvo"
            end
        elseif self:Load(path) then
            return true,self.LastRecovery and "Backup carregado" or "Perfil carregado"
        end
        return false,self.LastError
    end
    function ConfigManager:DeleteProfile(name,confirmed)
        name=normalizeName(name)
        if not name then return false,"Escolha um save válido" end
        if not (isfile and delfile) then return false,"Exclusão indisponível" end
        local path=prefix..name..".json"
        local ok,removed=pcall(function()
            local found=false
            -- O principal fica por último para evitar que o backup ressuscite o perfil.
            for _,suffix in ipairs({".tmp",".bak",""}) do
                local file=path..suffix
                if isfile(file) then
                    if confirmed~=name then return "confirm" end
                    delfile(file)
                    assert(not isfile(file))
                    found=true
                end
            end
            return found
        end)
        if not ok then return false,"Falha ao excluir o save" end
        if removed=="confirm" then return false,"Excluir "..name.."?",name end
        deleted[name:lower()]=true
        if not removed then return false,"Save não encontrado",nil,name end
        return true,"Save excluído",nil,name
    end
    local function alert(message)
        pcall(function()
            game:GetService("StarterGui"):SetCore("SendNotification",{Title="ShiKopo",Text=message,Duration=5})
        end)
    end
    function ConfigManager:Flush()
        if not enabled or self.Flushing then return true end
        self.Flushing=true
        local ok,result=pcall(self.Save,self,autoPath)
        self.Flushing=false
        if not ok or not result then
            if not self.AutoError then alert("Falha ao salvar sessão. "..tostring(ok and self.LastError or result)) end
            self.AutoError=true
            return false
        end
        self.AutoError=nil
        return true
    end
    local function poll()
        if not enabled or not Runtime.Alive then return end
        ConfigManager:Flush()
        if enabled and Runtime.Alive then timer=Runtime:Delay(2,poll) end
    end
    function ConfigManager:SetAutomatic(on)
        if enabled==on then return true end
        if not starting then
            local ok,err=pcall(function()
                assert(readfile and isfile and writefile,"O executor precisa ler e gravar arquivos")
                EnsureFolder()
                if on then
                    self.LastAuto=nil
                    assert(self:Save(autoPath),self.LastError)
                end
                local value=on and "1" or "0"
                writefile(flag,value)
                assert(readfile(flag)==value,"Preferência não confirmada")
            end)
            if not ok then alert(tostring(err)); return false end
        end
        Runtime:Cancel(timer)
        enabled=on
        if on then timer=Runtime:Delay(2,poll) end
        return true
    end
    function ConfigManager:StartAutomatic()
        Runtime:AddCleanup(function() self:Flush() end)
        Runtime:Connect(Players.PlayerRemoving,function(other)
            if other==player then self:Flush() end
        end)
        if not (isfile and readfile) then return end
        local ok,state=pcall(function() return isfile(flag) and readfile(flag) end)
        if not ok then alert("Falha ao ler a preferência de salvamento"); return end
        if state~="1" then return end
        local loaded,success=pcall(self.Load,self,autoPath)
        if not loaded or not success then
            alert("Sessão não carregada. Salvamento pausado. "..tostring(loaded and self.LastError or success))
            return
        end
        if self.LastRecovery then alert("Sessão recuperada do backup") end
        starting=true
        self.Automatic.Set(true)
        starting=false
    end
end
function VoidLib:CreateWindow()
    if guiRoot:FindFirstChild("ShiKopoGui") then guiRoot.ShiKopoGui:Destroy() end

    local ScreenGui = Runtime:Own(Instance.new("ScreenGui"))
    ScreenGui.Name = "ShiKopoGui"
    Runtime.Gui=ScreenGui
    ScreenGui.IgnoreGuiInset = true
    ScreenGui.Parent = guiRoot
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
            Notify("ShiKopo " .. Runtime.Version .. " pronto. Use Menu na barra superior.")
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

    -- Shared visuals. The controls keep ownership of values, callbacks and persistence.
    local Parts = {}
    local function edge(node,role,alpha)
        local stroke = Instance.new("UIStroke")
        stroke.Name = "Outline"
        stroke.ApplyStrokeMode = Enum.ApplyStrokeMode.Border
        Style.paint(stroke,"Color",role)
        stroke.Transparency = alpha
        stroke.Parent = node
        return stroke
    end

    function Parts.feedback(button,kind,list)
        button.AutoButtonColor = false
        local box = button:FindFirstChild("CheckBox")
        local target = box or button
        local hover,down = false,false
        local function update()
            local locked = (kind=="key" and button.Text=="...") or (list and list.Visible)
            local rest = box and 0.15 or kind=="more" and 1 or 0.28
            local alpha = down and 0.65 or (hover or locked) and 0 or rest
            if kind=="action" then
                Style.paint(button,"BackgroundColor3",hover and "Hover" or "Field")
            end
            TweenService:Create(target,Style.Motion,{BackgroundTransparency=alpha}):Play()
        end
        Runtime:Connect(button.MouseEnter,function() hover=true update() end)
        Runtime:Connect(button.MouseLeave,function() hover=false down=false update() end)
        Runtime:Connect(button.MouseButton1Down,function() down=true update() end)
        Runtime:Connect(button.MouseButton1Up,function() down=false update() end)
        if kind=="key" then
            local function listen()
                Style.paint(button,"BackgroundColor3",button.Text=="..." and "Selected" or "Field")
                update()
            end
            Runtime:Connect(button:GetPropertyChangedSignal("Text"),listen)
            listen()
        else
            update()
        end
        return update
    end

    Parts.feedback(clear,"action")
    Parts.feedback(minimize)

    -- Only one pending key capture. Detach before invoking a callback that may yield.
    local capture
    local actions = game:GetService("ContextActionService")
    local clearAction = "ShiKopoClearBinding"
    function Parts.cancelCapture()
        if not capture then return end
        local pending = capture
        capture = nil
        Parts.hideMouse()
        Runtime:Disconnect(pending.connection)
        actions:UnbindAction(clearAction)
        getgenv().IsBindingKey = false
        pending.button.Text = pending.original
        Style.paint(pending.button,"TextColor3","Text")
    end
    local keyHint = label(ScreenGui,"KeyHint","Esquerdo edita   ·   Direito remove",Style.Size.Detail,Themes.Text)
    keyHint.Visible = false
    keyHint.Size = UDim2.fromOffset(228,26)
    keyHint.TextXAlignment = Enum.TextXAlignment.Center
    keyHint.Font = Style.Font.Body
    keyHint.BackgroundColor3 = Themes.Field
    keyHint.BackgroundTransparency = 0
    keyHint.BorderSizePixel = 0
    keyHint.ZIndex = 98
    local hintCorner = Instance.new("UICorner")
    hintCorner.CornerRadius = UDim.new(0,Style.Radius.Panel)
    hintCorner.Parent = keyHint
    local hintOwner
    local function hideHint()
        hintOwner = nil
        keyHint.Visible = false
    end
    function Parts.bind(button,accept)
        button.Name = "KeyBinding"
        Runtime:Connect(button.MouseEnter,function()
            if capture then return end
            hintOwner = button
            local p = button.AbsolutePosition-ScreenGui.AbsolutePosition
            local w,h = viewport()
            local x = p.X+(button.AbsoluteSize.X-keyHint.Size.X.Offset)/2
            local y = p.Y-32
            if y<desk.top then y=p.Y+button.AbsoluteSize.Y+6 end
            keyHint.Position = UDim2.fromOffset(math.clamp(x,0,w-keyHint.Size.X.Offset),math.clamp(y,0,h-keyHint.Size.Y.Offset))
            keyHint.Visible = true
        end)
        Runtime:Connect(button.MouseLeave,function()
            if hintOwner==button then hideHint() end
        end)
        local function clearBinding()
            hideHint()
            Parts.cancelCapture()
            accept(Runtime.Unbound)
        end
        Runtime:Connect(button.MouseButton2Click,clearBinding)
        Runtime:Connect(button.MouseButton1Click,function()
            hideHint()
            if getgenv().IsBindingKey then return end
            getgenv().IsBindingKey = true
            local pending = {button=button,original=button.Text}
            capture = pending
            button.Text = "..."
            Style.paint(button,"TextColor3","Accent")
            Parts.showMouse(function(key)
                if capture~=pending then return end
                Parts.cancelCapture()
                accept(key)
            end)
            local function remove()
                if capture==pending then clearBinding() end
            end
            -- Core UI can process Escape first. Also handle processed input below.
            actions:BindActionAtPriority(clearAction,function(_,state)
                if state==Enum.UserInputState.Begin then remove() end
                return Enum.ContextActionResult.Sink
            end,false,Enum.ContextActionPriority.High.Value+1,Enum.KeyCode.Escape,Enum.KeyCode.Backspace)
            pending.connection = Runtime:Connect(UIS.InputBegan,function(input,processed)
                if capture~=pending then return end
                local kind = input.UserInputType
                local mouse = kind==Enum.UserInputType.MouseButton1 or kind==Enum.UserInputType.MouseButton2 or kind==Enum.UserInputType.MouseButton3
                if not mouse and kind~=Enum.UserInputType.Keyboard then return end
                if input.KeyCode==Enum.KeyCode.Escape or input.KeyCode==Enum.KeyCode.Backspace then
                    remove()
                    return
                end
                -- Let the illustrated button finish its click before ending capture.
                if mouse and Parts.overMouse(input.Position) then return end
                Parts.cancelCapture()
                if processed then return end
                local key = mouse and kind or input.KeyCode
                if key~=Enum.KeyCode.Unknown then accept(key) end
            end)
        end)
    end
    Runtime:AddCleanup(Parts.cancelCapture)
    Runtime:Connect(filter.Focused,Parts.cancelCapture)

    function Parts.switch(button,value)
        button.Name = "Switch"
        button.BackgroundTransparency = 1
        local box = panel(button,"CheckBox",Themes.Field,3)
        box.Size = UDim2.fromOffset(14,14)
        box.Position = UDim2.new(0.5,-7,0.5,-7)
        local check = panel(box,"Check",Themes.Background,1)
        check.Size = UDim2.fromOffset(6,6)
        check.Position = UDim2.fromOffset(4,4)
        Parts.feedback(button)
        local function render(on)
            Style.paint(box,"BackgroundColor3",on and "Accent" or "Track")
            if on and not check.Visible then
                check.Position = UDim2.fromOffset(6,6)
                check.Size = UDim2.fromOffset(2,2)
                TweenService:Create(check,Style.Motion,{
                    Position=UDim2.fromOffset(4,4),Size=UDim2.fromOffset(6,6)
                }):Play()
            end
            check.Visible = on
        end
        render(value)
        return render
    end

    function Parts.more(button)
        button.Image = ""
        button.BackgroundColor3 = Themes.Field
        for x=6,16,5 do
            local dot = panel(button,"Dot",Themes.TextDim,1)
            dot.Size = UDim2.fromOffset(2,2)
            dot.Position = UDim2.fromOffset(x,11)
        end
        Parts.feedback(button,"more")
    end

    -- A single mouse can move only one slider. Stop if its page or window closes.
    local activeSlider
    local function moveSlider(x,y)
        local drag = activeSlider
        if not drag then return end
        local node = drag.rail
        while node and node~=ScreenGui do
            if not node.Visible then activeSlider=nil return end
            node = node.Parent
        end
        if not node then activeSlider=nil return end
        local width = drag.rail.AbsoluteSize.X
        if width>0 then
            local height = drag.rail.AbsoluteSize.Y
            local vertical = height>0 and math.clamp((y-drag.rail.AbsolutePosition.Y)/height,0,1) or 0
            drag.update(math.clamp((x-drag.rail.AbsolutePosition.X)/width,0,1),vertical)
        end
    end
    Runtime:Connect(UIS.InputChanged,function(input)
        if activeSlider and input.UserInputType==Enum.UserInputType.MouseMovement then moveSlider(input.Position.X,input.Position.Y) end
    end)
    Runtime:Connect(UIS.InputEnded,function(input)
        if input.UserInputType==Enum.UserInputType.MouseButton1 then activeSlider=nil end
    end)
    function Parts.stopInteraction()
        hideHint()
        activeSlider = nil
        Parts.cancelCapture()
    end
    Runtime:Connect(UIS.WindowFocusReleased,Parts.stopInteraction)
    Runtime:Connect(Main:GetPropertyChangedSignal("Visible"),Parts.stopInteraction)
    function Parts.drag(button,update,rail)
        Runtime:Connect(button.InputBegan,function(input)
            if input.UserInputType~=Enum.UserInputType.MouseButton1 then return end
            activeSlider = {rail=rail or button.Rail,update=update}
            moveSlider(input.Position.X,input.Position.Y)
        end)
    end

    function Parts.slider(row,text,low,high,default,callback,formatValue,fromDisplay)
        local layer = row.ZIndex+1
        row.Size = UDim2.new(1,0,0,50)
        local label = Instance.new("TextLabel")
        label.Text,label.Size,label.Position = text,UDim2.new(1,-82,0,20),UDim2.fromOffset(10,5)
        label.BackgroundTransparency,label.ZIndex = 1,layer
        label.Font,label.TextSize,label.TextXAlignment = Style.Font.Control,Style.Size.Body,Enum.TextXAlignment.Left
        Style.paint(label,"TextColor3","Text")
        label.Parent = row

        local box = Instance.new("TextBox")
        box.Name,box.ClearTextOnFocus,box.MultiLine = "Value",false,false
        box.Size,box.Position = UDim2.fromOffset(60,24),UDim2.new(1,-70,0,3)
        box.BackgroundTransparency,box.BorderSizePixel,box.ZIndex = 1,0,layer
        box.Font,box.TextSize,box.TextXAlignment = Style.Font.Body,Style.Size.Detail,Enum.TextXAlignment.Right
        box.ClipsDescendants = true
        Style.paint(box,"TextColor3","Accent")
        box.Parent = row

        local button = Instance.new("TextButton")
        button.Name,button.Text,button.AutoButtonColor = "Track","",false
        button.Size,button.Position = UDim2.new(1,-20,0,24),UDim2.fromOffset(10,26)
        button.BackgroundTransparency,button.ZIndex,button.Parent = 1,layer,row
        local rail = panel(button,"Rail",Themes.Track,3)
        rail.Size,rail.Position,rail.ZIndex = UDim2.new(1,0,0,6),UDim2.fromOffset(0,9),layer
        Style.paint(rail,"BackgroundColor3","Track")
        local outline = edge(rail,"Accent",1)
        Runtime:Connect(button.MouseEnter,function() outline.Transparency=0.4 end)
        Runtime:Connect(button.MouseLeave,function() outline.Transparency=1 end)
        local fill = panel(rail,"Progress",Themes.Accent,3)
        fill.Size,fill.ZIndex = UDim2.fromScale(1,1),layer+1
        Style.paint(fill,"BackgroundColor3","Accent")
        local mask = Instance.new("UIGradient",fill)
        mask.Name = "Boundary"
        mask.Transparency = NumberSequence.new({
            NumberSequenceKeypoint.new(0,0),NumberSequenceKeypoint.new(0.4999,0),
            NumberSequenceKeypoint.new(0.5001,1),NumberSequenceKeypoint.new(1,1)
        })

        local current = math.clamp(default,low,high)
        local display = formatValue or tostring
        local function render()
            box.Text = display(current)
            fill.Visible = current>low
            mask.Enabled = current<high
            mask.Offset = Vector2.new((current-low)/(high-low)-0.5,0)
        end
        local function set(value)
            current = math.clamp(value,low,high)
            render()
            Runtime:Try("interface",callback,current)
        end
        -- O cursor nativo pode ser recortado na borda direita do TextBox.
        local endCaret = panel(row,"EndCaret",Themes.Accent)
        endCaret.Size = UDim2.fromOffset(2,14)
        endCaret.Position = UDim2.new(1,-9,0,8)
        endCaret.ZIndex,endCaret.Visible = layer+1,false
        Style.paint(endCaret,"BackgroundColor3","Accent")
        local original
        local function syncCaret()
            local cursor,selection = box.CursorPosition,box.SelectionStart
            endCaret.Visible = original~=nil and cursor==#box.Text+1
                and (selection==-1 or selection==cursor)
        end
        for _,property in ipairs({"CursorPosition","SelectionStart","Text"}) do
            Runtime:Connect(box:GetPropertyChangedSignal(property),syncCaret)
        end
        Runtime:Connect(box.Focused,function()
            activeSlider = nil
            original = display(current):match("^[^/]+")
            if box.Text~=original then
                local caret = box.CursorPosition
                box.Text = original
                if caret>0 then box.CursorPosition = math.min(caret,#original+1) end
            end
            syncCaret()
        end)
        Runtime:Connect(box.FocusLost,function(_,input)
            local raw = box.Text:match("^%s*(.-)%s*$")
            local unchanged = raw==original
            original = nil
            syncCaret()
            if unchanged or (input and input.KeyCode==Enum.KeyCode.Escape) then render() return end
            local value = tonumber((raw:gsub(",",".")))
            if not value or value~=value or not raw:match("^[+-]?%d*[,%.]?%d*$") then render() return end
            set(fromDisplay and fromDisplay(value) or math.round(math.clamp(value,low,high)))
        end)
        Parts.drag(button,function(percent) set(math.floor(low+(high-low)*percent)) end)
        render()
        return {Frame=row,Get=function() return current end,Set=set}
    end

    function Parts.input(box)
        local line = edge(box,"Accent",1)
        Runtime:Connect(box.Focused,function() line.Transparency=0 end)
        Runtime:Connect(box.FocusLost,function() line.Transparency=1 end)
    end

    local function decorateOption(button,selected,multi)
        button.Name = "Option"
        button.AutoButtonColor = false
        button.BorderSizePixel = 0
        local corner = Instance.new("UICorner")
        corner.CornerRadius = UDim.new(0,Style.Radius.Control)
        corner.Parent = button
        local pad = Instance.new("UIPadding")
        pad.PaddingLeft = UDim.new(0,12)
        pad.PaddingRight = UDim.new(0,6)
        pad.Parent = button
        -- GuiButton.Selected is a boolean, not the row marker.
        local mark = panel(button,"SelectionMark",Themes.Accent,2)
        Style.paint(mark,"BackgroundColor3","Accent")
        mark.Size = UDim2.fromOffset(3,14)
        mark.Position = UDim2.new(0,-9,0.5,-7)
        mark.Visible = selected
        local function paint(hover)
            Style.paint(button,"BackgroundColor3",mark.Visible and "Selected" or "Hover")
            button.BackgroundTransparency = (mark.Visible or hover) and 0 or 1
            button.TextColor3 = multi and mark.Visible and Themes.MultiSelected
                or (mark.Visible or hover) and Themes.Text or Themes.TextDim
        end
        paint(false)
        Runtime:Connect(button.MouseEnter,function() paint(true) end)
        Runtime:Connect(button.MouseLeave,function() paint(false) end)
        Runtime:Connect(mark:GetPropertyChangedSignal("Visible"),function() paint(false) end)
    end

    function Parts.dropdown(button,list,readValue,multi)
        button.TextColor3 = Themes.Text
        local arrow = Instance.new("TextLabel")
        arrow.Name = "Chevron"
        arrow.Text = ""
        arrow.Size = UDim2.fromOffset(14,14)
        arrow.Position = UDim2.new(1,0,0.5,-7)
        arrow.BackgroundTransparency = 1
        arrow.Parent = button
        for i=0,1 do
            local arm = panel(arrow,"Arm",Themes.TextDim,1)
            arm.Size = UDim2.fromOffset(7,2)
            arm.Position = UDim2.fromOffset(1+i*5,6)
            arm.Rotation = 40-i*80
        end
        revealRow(list,-4)
        local refresh = Parts.feedback(button,"choice",list)
        local function syncSelection()
            if multi then return end
            local selected = tostring(readValue())
            for _,option in ipairs(list:GetChildren()) do
                if option.Name=="Option" then
                    local marker = option:FindFirstChild("SelectionMark")
                    if marker then marker.Visible = option.Text==selected end
                end
            end
        end
        Runtime:Connect(list:GetPropertyChangedSignal("Visible"),function()
            local open = list.Visible
            Style.paint(button,"BackgroundColor3",open and "Selected" or "Field")
            TweenService:Create(arrow,Style.Motion,{Rotation=open and 180 or 0}):Play()
            refresh()
            if open then syncSelection() end
        end)
        Runtime:Connect(button:GetPropertyChangedSignal("Text"),syncSelection)
        return function(option)
            decorateOption(option,not multi and option.Text==tostring(readValue()),multi)
        end
    end
    local function SaveFavoritesToFile()
        local ok,err=pcall(function()
            if writefile then
                if isfolder and makefolder and not isfolder("ShiKopo") then
                    makefolder("ShiKopo")
                end
                EnsureFavoritedOrder()
                local payload = {
                    Mods = getgenv().FavoritedMods or {},
                    Order = getgenv().FavoritedOrder or {}
                }
                local dataStr = game:GetService("HttpService"):JSONEncode(payload)
                writefile("ShiKopo/Favorites.json", dataStr)
            end
        end)
        if not ok then
            Runtime:Report("gravação de favoritos",err)
            Notify("Não foi possível salvar os favoritos.")
        end
    end

    local function LoadFavoritesFromFile()
        if not (isfile and readfile) then return end
        local ok,err=pcall(function()
            local path="ShiKopo/Favorites.json"
            if not isfile(path) then return end
            local raw=readfile(path)
            assert(#raw<=1024*1024,"Arquivo de favoritos muito grande")
            local data=game:GetService("HttpService"):JSONDecode(raw)
            assert(type(data)=="table","Favoritos inválidos")
            local mods,order=data,{}
            if data.Order~=nil or data.Mods~=nil then
                mods,order=data.Mods,data.Order
                assert(type(mods)=="table" and type(order)=="table","Estrutura de favoritos inválida")
            end
            local names,seen,sorted={},{},{}
            for name,enabled in pairs(mods) do
                assert(type(name)=="string" and type(enabled)=="boolean","Favorito inválido")
                if enabled then table.insert(names,name) end
            end
            for index,name in pairs(order) do
                assert(type(index)=="number" and index%1==0 and index>=1 and index<=#order and type(name)=="string","Ordem inválida")
            end
            for _,name in ipairs(order) do
                if mods[name] and not seen[name] then
                    table.insert(sorted,name)
                    seen[name]=true
                end
            end
            table.sort(names)
            for _,name in ipairs(names) do
                if not seen[name] then table.insert(sorted,name) end
            end
            getgenv().FavoritedMods,getgenv().FavoritedOrder=mods,sorted
        end)
        if not ok then
            getgenv().FavoritedMods,getgenv().FavoritedOrder={},{}
            Runtime:Report("leitura de favoritos",err)
            Notify("Favoritos inválidos. A lista abriu vazia.")
        end
    end

    LoadFavoritesFromFile()

    -- HUD Flutuante Redimensionável dos Mods Favoritos
    local FavHUDFrame = Instance.new("Frame")
    FavHUDFrame.Name = "ShiKopoFavHUD"
    FavHUDFrame.Size = UDim2.new(0, 320, 0, 240)
    FavHUDFrame.Position = UDim2.new(0.5, -160, 0.4, -120)
    FavHUDFrame.BackgroundColor3 = Themes.Background
    FavHUDFrame.BorderSizePixel = 0
    FavHUDFrame.Visible = false
    FavHUDFrame.Parent = ScreenGui

    local FavCorner = Instance.new("UICorner"); FavCorner.CornerRadius = UDim.new(0, 10); FavCorner.Parent = FavHUDFrame
    local FavStroke = Instance.new("UIStroke"); Style.paint(FavStroke,"Color","Border"); FavStroke.Thickness = 1; FavStroke.Transparency = 0.4; FavStroke.Parent = FavHUDFrame

    -- Header do HUD
    local FavHeader = Instance.new("Frame")
    FavHeader.Name = "Header"
    FavHeader.Size = UDim2.new(1, 0, 0, 36)
    FavHeader.BackgroundColor3 = Themes.Sidebar
    FavHeader.BorderSizePixel = 0
    FavHeader.ZIndex = 888881
    FavHeader.Parent = FavHUDFrame
    local FHC = Instance.new("UICorner"); FHC.CornerRadius = UDim.new(0, 10); FHC.Parent = FavHeader
    local FHF = Instance.new("Frame"); FHF.Size = UDim2.new(1, 0, 0, 10); FHF.Position = UDim2.new(0, 0, 1, -10); FHF.BackgroundColor3 = Themes.Sidebar; FHF.BorderSizePixel = 0; FHF.ZIndex = 888881; FHF.Parent = FavHeader

    MakeDraggable(FavHeader, FavHUDFrame)

    local FavTitle = Instance.new("TextLabel")
    FavTitle.Name = "Title"
    FavTitle.Text = "Favoritos"
    FavTitle.Font = Style.Font.Title
    FavTitle.TextSize = Style.Size.Body
    Style.paint(FavTitle,"TextColor3","Text")
    FavTitle.Size = UDim2.new(1,-94,1,0)
    FavTitle.Position = UDim2.new(0, 12, 0, 0)
    FavTitle.BackgroundTransparency = 1
    FavTitle.TextXAlignment = Enum.TextXAlignment.Left
    FavTitle.ZIndex = 888882
    FavTitle.Parent = FavHeader
    local badge = panel(FavHeader,"Badge",Themes.Selected,6)
    Style.paint(badge,"BackgroundColor3","Selected")
    badge.Size = UDim2.fromOffset(34,24)
    badge.Position = UDim2.new(1,-74,0,6)
    badge.ZIndex = FavTitle.ZIndex
    local amount = label(badge,"Count","0",Style.Size.Detail,Themes.Accent)
    Style.paint(amount,"TextColor3","Accent")
    amount.Size = UDim2.new(1,0,1,0)
    amount.TextXAlignment = Enum.TextXAlignment.Center

    -- Botão X de Fechar
    local FavCloseBtn = Instance.new("TextButton")
    FavCloseBtn.Text = "X"
    FavCloseBtn.Font = Style.Font.Title
    FavCloseBtn.TextSize = Style.Size.Detail
    FavCloseBtn.TextColor3 = Themes.TextDim
    FavCloseBtn.BackgroundColor3 = Themes.Field
    FavCloseBtn.Size = UDim2.fromOffset(24,24)
    FavCloseBtn.Position = UDim2.new(1,-32,0,6)
    FavCloseBtn.ZIndex = 888883
    FavCloseBtn.Parent = FavHeader
    Parts.feedback(FavCloseBtn)
    local FCC = Instance.new("UICorner"); FCC.CornerRadius = UDim.new(0,Style.Radius.Control); FCC.Parent = FavCloseBtn
    Runtime:Connect(FavCloseBtn.MouseButton1Click, function() FavHUDFrame.Visible = false end)

    -- Container de Rolagem dos Elementos Favoritados
    local FavContent = Instance.new("ScrollingFrame")
    FavContent.Size = UDim2.new(1, -16, 1, -62)
    FavContent.Position = UDim2.new(0, 8, 0, 40)
    FavContent.BackgroundTransparency = 1
    FavContent.BorderSizePixel = 0
    FavContent.ScrollBarThickness = 2
    Style.paint(FavContent,"ScrollBarImageColor3","Accent")
    FavContent.ZIndex = 888881
    FavContent.Parent = FavHUDFrame

    local FavLayout = Instance.new("UIListLayout"); FavLayout.Padding = UDim.new(0, 6); FavLayout.SortOrder = Enum.SortOrder.LayoutOrder; FavLayout.Parent = FavContent
    local FavPad = Instance.new("UIPadding"); FavPad.PaddingTop = UDim.new(0, 4); FavPad.PaddingBottom = UDim.new(0, 8); FavPad.PaddingLeft = UDim.new(0, 4); FavPad.PaddingRight = UDim.new(0, 8); FavPad.Parent = FavContent

    Runtime:Connect(FavLayout:GetPropertyChangedSignal("AbsoluteContentSize"), function()
        FavContent.CanvasSize = UDim2.new(0, 0, 0, FavLayout.AbsoluteContentSize.Y + 12)
    end)

    -- 2 Rabiscos // no canto inferior direito para redimensionar
    local ResizeGrip = Instance.new("TextButton")
    ResizeGrip.Text = "//"
    ResizeGrip.Font = Style.Font.Title
    ResizeGrip.TextSize = Style.Size.Detail
    Style.paint(ResizeGrip,"TextColor3","Accent")
    ResizeGrip.Size = UDim2.new(0, 20, 0, 20)
    ResizeGrip.Position = UDim2.new(1, -20, 1, -20)
    ResizeGrip.BackgroundTransparency = 1
    ResizeGrip.ZIndex = 888885
    ResizeGrip.Parent = FavHUDFrame

    -- Lógica de Redimensionamento ao arrastar os 2 rabiscos (ResizeGrip)
    local preferredSize = FavHUDFrame.Size
    local isResizing = false
    local startMousePos, startSize

    Runtime:Connect(ResizeGrip.InputBegan, function(input)
        if desk.accepts(FavHUDFrame,input) then
            desk.raise(FavHUDFrame)
            settle(FavHUDFrame)
            isResizing = true
            startMousePos = UserInputService:GetMouseLocation()
            startSize = FavHUDFrame.AbsoluteSize
        end
    end)

    Runtime:Connect(UserInputService.InputChanged, function(input)
        if isResizing and input.UserInputType == Enum.UserInputType.MouseMovement then
            local currentMouse = UserInputService:GetMouseLocation()
            local deltaX = currentMouse.X - startMousePos.X
            local deltaY = currentMouse.Y - startMousePos.Y

            local newW = math.max(294, startSize.X + deltaX)
            local newH = math.max(140, startSize.Y + deltaY)

            local w,h = viewport()
            local pos = FavHUDFrame.Position
            desk.moved[FavHUDFrame] = true
            FavHUDFrame.Size = UDim2.fromOffset(math.min(w-pos.X.Offset,newW), math.min(h-pos.Y.Offset,newH))
            preferredSize = FavHUDFrame.Size
        end
    end)

    -- Reordering uses the persisted indices, including unavailable entries.
    local reordering
    local function finishReorder()
        local item = reordering
        if not item then return end
        reordering = nil
        item.ZIndex = 888882
        local stroke = item:FindFirstChild("DragStroke")
        if stroke then stroke:Destroy() end
        SaveFavoritesToFile()
    end
    local function stopFavorites()
        isResizing = false
        finishReorder()
    end
    Runtime:Connect(UIS.WindowFocusReleased,stopFavorites)
    Runtime:Connect(FavHUDFrame:GetPropertyChangedSignal("Visible"),stopFavorites)
    Runtime:Connect(UIS.InputEnded,function(input)
        if input.UserInputType==Enum.UserInputType.MouseButton1 then stopFavorites() end
    end)
    Runtime:Connect(UIS.InputChanged,function(input)
        if not reordering or input.UserInputType~=Enum.UserInputType.MouseMovement then return end
        local pos = input.Position
        local start,size = FavContent.AbsolutePosition,FavContent.AbsoluteSize
        if size.X>0 and (pos.X<start.X or pos.X>start.X+size.X) then return end
        if size.Y>0 and (pos.Y<start.Y or pos.Y>start.Y+size.Y) then return end
        local rows = FavContent:GetChildren()
        for _,row in ipairs(rows) do
            if row:IsA("Frame") and row:FindFirstChild("ModNameVal") then
                local top = row.AbsolutePosition.Y
                if pos.Y>=top and pos.Y<top+row.AbsoluteSize.Y then
                    local from,to = reordering.LayoutOrder,row.LayoutOrder
                    if from==to then return end
                    local order = getgenv().FavoritedOrder
                    table.insert(order,to,table.remove(order,from))
                    local indices = {}
                    for i,name in ipairs(order) do indices[name] = i end
                    for _,item in ipairs(rows) do
                        local name = item:FindFirstChild("ModNameVal")
                        if name then item.LayoutOrder = indices[name.Value] end
                    end
                    return
                end
            end
        end
    end)

    getgenv().RegisteredSockets = {}

    local favoriteViews = {}

    -- Função para atualizar a lista do HUD Acesso Rápido (Favoritos) com suporte a Drag & Drop Reorder
    local function RefreshFavHUD()
        finishReorder()
        table.clear(favoriteViews)
        for _, c in pairs(FavContent:GetChildren()) do
            if c:IsA("Frame") or c:IsA("TextLabel") then c:Destroy() end
        end

        EnsureFavoritedOrder()

        local count = 0
        for idx, modName in ipairs(getgenv().FavoritedOrder or {}) do
            if getgenv().FavoritedMods[modName] and getgenv().RegisteredSockets[modName] then
                count = count + 1
                local desc = getgenv().RegisteredSockets[modName]

                local ItemFrame = Instance.new("Frame")
                ItemFrame.Name = "FavItem_" .. modName:gsub("%s+", "")
                ItemFrame.Size = UDim2.new(1, 0, 0, 36)
                ItemFrame.BackgroundColor3 = Themes.Element
                ItemFrame.ClipsDescendants = true
                ItemFrame.LayoutOrder = idx
                ItemFrame.ZIndex = 888882
                ItemFrame.Parent = FavContent
                local IFC = Instance.new("UICorner"); IFC.CornerRadius = UDim.new(0,Style.Radius.Control); IFC.Parent = ItemFrame

                local ModNameVal = Instance.new("StringValue")
                ModNameVal.Name = "ModNameVal"
                ModNameVal.Value = modName
                ModNameVal.Parent = ItemFrame

                -- Gatilho de Drag-to-Reorder na área de texto/título
                local DragHandle = Instance.new("TextButton")
                DragHandle.Size = UDim2.new(1, -120, 1, 0)
                DragHandle.Position = UDim2.new(0, 0, 0, 0)
                DragHandle.BackgroundTransparency = 1
                DragHandle.Text = ""
                DragHandle.ZIndex = 888883
                DragHandle.Parent = ItemFrame

                DragHandle.Name = "Reorder"
                Runtime:Connect(DragHandle.InputBegan,function(input)
                    if reordering or isResizing or not desk.accepts(FavHUDFrame,input) then return end
                    reordering = ItemFrame
                    ItemFrame.ZIndex = 888890
                    local stroke = Instance.new("UIStroke")
                    stroke.Name = "DragStroke"
                    Style.paint(stroke,"Color","Accent")
                    stroke.Thickness = 1.5
                    stroke.Parent = ItemFrame
                end)

                if desc and desc.type == "Toggle" then
                    local hasExtra = desc.extraBtnText and type(desc.extraBtnCallback) == "function"
                    local hasExtra2 = desc.extraBtn2Text and type(desc.extraBtn2Callback) == "function"

                    local ItemLab = Instance.new("TextLabel")
                    ItemLab.Text = modName
                    ItemLab.Position = UDim2.new(0, 10, 0, 0)
                    ItemLab.BackgroundTransparency = 1
                    ItemLab.Font = Style.Font.Control
                    ItemLab.TextColor3 = Themes.Text
                    ItemLab.TextSize = Style.Size.Detail
                    ItemLab.TextXAlignment = Enum.TextXAlignment.Left
                    ItemLab.TextTruncate = Enum.TextTruncate.AtEnd
                    ItemLab.ZIndex = 888883
                    ItemLab.Parent = ItemFrame

                    local currOffset = 44

                    -- Toggle Switch Principal
                    local TBtn = Instance.new("TextButton")
                    TBtn.Size = UDim2.new(0, 36, 0, 24)
                    TBtn.Position = UDim2.new(1, -currOffset, 0.5, -12)
                    local isCurrentlyOn = desc.get()
                    TBtn.Text = ""
                    TBtn.ZIndex = 888884
                    TBtn.Parent = ItemFrame

                    local drawSwitch = Parts.switch(TBtn,isCurrentlyOn)

                    favoriteViews[modName] = drawSwitch
                    Runtime:Connect(TBtn.MouseButton1Click, function()
                        desc.set(not desc.get())
                    end)

                    currOffset = currOffset + 10

                    if hasExtra then
                        currOffset = currOffset + 60
                        local ExtraBtn = Instance.new("TextButton")
                        ExtraBtn.Size = UDim2.new(0, 56, 0, 20)
                        ExtraBtn.Position = UDim2.new(1, -currOffset, 0.5, -10)
                        Style.paint(ExtraBtn,"BackgroundColor3","Field")
                        Style.caption(ExtraBtn,desc.extraBtnText)
                        ExtraBtn.Font = Style.Font.Control
                        ExtraBtn.TextColor3 = Themes.White
                        ExtraBtn.TextSize = Style.Size.Micro
                        ExtraBtn.ZIndex = 888884
                        ExtraBtn.Parent = ItemFrame
                        Parts.feedback(ExtraBtn,"action")
                        local EBC = Instance.new("UICorner"); EBC.CornerRadius = UDim.new(0, 5); EBC.Parent = ExtraBtn

                        Runtime:Connect(ExtraBtn.MouseButton1Click, function()
                            pcall(desc.extraBtnCallback)
                        end)
                        currOffset = currOffset + 6
                    end

                    if hasExtra2 then
                        currOffset = currOffset + 70
                        local ExtraBtn2 = Instance.new("TextButton")
                        ExtraBtn2.Size = UDim2.new(0, 66, 0, 20)
                        ExtraBtn2.Position = UDim2.new(1, -currOffset, 0.5, -10)
                        ExtraBtn2.BackgroundColor3 = Themes.Field
                        Style.caption(ExtraBtn2,desc.extraBtn2Text)
                        ExtraBtn2.Font = Style.Font.Control
                        Style.paint(ExtraBtn2,"TextColor3","Text")
                        ExtraBtn2.TextSize = Style.Size.Micro
                        ExtraBtn2.ZIndex = 888884
                        ExtraBtn2.Parent = ItemFrame
                        Parts.feedback(ExtraBtn2)
                        local EBC2 = Instance.new("UICorner"); EBC2.CornerRadius = UDim.new(0, 5); EBC2.Parent = ExtraBtn2

                        Runtime:Connect(ExtraBtn2.MouseButton1Click, function()
                            pcall(desc.extraBtn2Callback, ExtraBtn2)
                        end)
                    end
                    local reserved = currOffset+4
                    DragHandle.Size = UDim2.new(1,-reserved,1,0)
                    ItemLab.Size = UDim2.new(1,-reserved-10,1,0)
                else
                    -- Fallback genérico para soquetes simples
                    local ItemLab = Instance.new("TextLabel")
                    ItemLab.Text = modName
                    ItemLab.Size = UDim2.new(1, -20, 1, 0)
                    ItemLab.TextTruncate = Enum.TextTruncate.AtEnd
                    ItemLab.Position = UDim2.new(0, 10, 0, 0)
                    ItemLab.BackgroundTransparency = 1
                    ItemLab.Font = Style.Font.Control
                    ItemLab.TextColor3 = Themes.Text
                    ItemLab.TextSize = Style.Size.Detail
                    ItemLab.TextXAlignment = Enum.TextXAlignment.Left
                    ItemLab.ZIndex = 888883
                    ItemLab.Parent = ItemFrame
                end
            end
        end

        amount.Text = tostring(count)
        if count == 0 then
            local EmptyLab = Instance.new("TextLabel")
            EmptyLab.Text = "Nenhum favorito ainda\nClique com o botão direito no nome de um interruptor e selecione a estrela."
            EmptyLab.Size = UDim2.new(1, 0, 0, 80)
            EmptyLab.BackgroundTransparency = 1
            EmptyLab.Font = Style.Font.Body
            EmptyLab.TextColor3 = Themes.TextDim
            EmptyLab.TextSize = Style.Size.Detail
            EmptyLab.TextWrapped = true
            EmptyLab.ZIndex = 888882
            EmptyLab.Parent = FavContent
        end
    end

    function Window:ToggleFavHUD()
        FavHUDFrame.Visible = not FavHUDFrame.Visible
        if FavHUDFrame.Visible then
            RefreshFavHUD()
        end
    end
    getgenv().ToggleFavHUD = function() Window:ToggleFavHUD() end

    -- Menu de Contexto de Botão Direito (Favoritar)
    local ContextMenuFrame = Instance.new("Frame")
    ContextMenuFrame.Name = "ShiKopoContextMenu"
    ContextMenuFrame.Size = UDim2.new(0, 160, 0, 42)
    ContextMenuFrame.BackgroundColor3 = Themes.GroupDB
    ContextMenuFrame.BorderSizePixel = 0
    ContextMenuFrame.ZIndex = 90
    ContextMenuFrame.Visible = false
    pop(ContextMenuFrame,0.94,slide)
    ContextMenuFrame.Parent = ScreenGui

    local ContextCorner = Instance.new("UICorner"); ContextCorner.CornerRadius = UDim.new(0,Style.Radius.Panel); ContextCorner.Parent = ContextMenuFrame
    local ContextStroke = Instance.new("UIStroke"); Style.paint(ContextStroke,"Color","Border"); ContextStroke.Thickness = 1; ContextStroke.Transparency = 0.4; ContextStroke.Parent = ContextMenuFrame

    local ContextLab = Instance.new("TextLabel")
    ContextLab.Text = "Favoritar"
    ContextLab.Size = UDim2.new(0, 95, 1, 0)
    ContextLab.Position = UDim2.new(0, 12, 0, 0)
    ContextLab.BackgroundTransparency = 1
    ContextLab.Font = Style.Font.Title
    ContextLab.TextColor3 = Themes.Text
    ContextLab.TextSize = Style.Size.Body
    ContextLab.TextXAlignment = Enum.TextXAlignment.Left
    ContextLab.ZIndex = 999991
    ContextLab.Parent = ContextMenuFrame

    local StarBtn = Instance.new("TextButton")
    local starSize,starInset = 36,4
    StarBtn.Size = UDim2.fromOffset(starSize,starSize)
    StarBtn.Position = UDim2.new(1,-starSize-starInset,0.5,-starSize/2)
    StarBtn.AutoButtonColor = false
    StarBtn.BorderSizePixel = 0
    StarBtn.BackgroundColor3 = Themes.Background
    StarBtn.BackgroundTransparency = 1
    StarBtn.Text = "★"
    StarBtn.Font = Style.Font.Title
    StarBtn.TextSize = 18
    StarBtn.TextColor3 = Themes.TextDim -- Estrelinha cinza por padrão!
    StarBtn.ZIndex = 999991
    StarBtn.Parent = ContextMenuFrame

    local currentSocketModName = nil
    local starCorner = Instance.new("UICorner")
    starCorner.CornerRadius = UDim.new(0,Style.Radius.Panel)
    starCorner.Parent = StarBtn
    local highlight
    local function shade(alpha)
        if highlight then highlight:Cancel() end
        highlight = TweenService:Create(StarBtn,Style.Motion,{BackgroundTransparency=alpha})
        highlight:Play()
    end
    Runtime:Connect(StarBtn.MouseEnter,function() shade(0.25) end)
    Runtime:Connect(StarBtn.MouseLeave,function() shade(1) end)
    Runtime:Connect(StarBtn.MouseButton1Down,function() shade(0) end)
    Runtime:Connect(StarBtn.MouseButton1Up,function() shade(0.25) end)
    Runtime:Connect(ContextMenuFrame:GetPropertyChangedSignal("Visible"),function()
        if not ContextMenuFrame.Visible then
            if highlight then highlight:Cancel() end
            StarBtn.BackgroundTransparency = 1
        end
    end)

    Runtime:Connect(StarBtn.MouseButton1Click, function()
        if currentSocketModName then
            ContextMenuFrame.Visible = false
            local isFav = not (getgenv().FavoritedMods[currentSocketModName] or false)
            getgenv().FavoritedMods[currentSocketModName] = isFav
            
            StarBtn.TextColor3 = isFav and Themes.Favorite or Themes.TextDim
            SaveFavoritesToFile()
            if FavHUDFrame.Visible then RefreshFavHUD() end

            game:GetService("StarterGui"):SetCore("SendNotification", {
                Title = "ShiKopo",
                Text = isFav and ("★ " .. currentSocketModName .. " favoritado!") or ("☆ " .. currentSocketModName .. " removido dos favoritos!"),
                Duration = 2
            })
        end
    end)

    -- The desktop ignores the top inset. Use screen pixels for placement
    -- and reserve the full hit area throughout the opening animation.
    local function placeContextMenu()
        local cursor = UserInputService:GetMouseLocation()
        local _,height = viewport()
        local size = ContextMenuFrame.Size
        local gap = 6
        local x = cursor.X - (size.X.Offset-starInset-starSize/2)
        local y = cursor.Y + gap
        if y+size.Y.Offset>height then y = cursor.Y-gap-size.Y.Offset end
        contain(ContextMenuFrame,x,y)
    end

    Runtime:Connect(UserInputService.InputBegan,function(input)
        if not ContextMenuFrame.Visible then return end
        local kind = input.UserInputType
        if kind~=Enum.UserInputType.MouseButton1 and kind~=Enum.UserInputType.MouseButton2 then return end
        local cursor = UserInputService:GetMouseLocation()
        local pos,size = ContextMenuFrame.Position,ContextMenuFrame.Size
        local x,y = cursor.X-pos.X.Offset,cursor.Y-pos.Y.Offset
        if x<0 or y<0 or x>=size.X.Offset or y>=size.Y.Offset then
            ContextMenuFrame.Visible = false
        end
    end)

    local function AttachSocketInteractions(EFrame, modName)
        local SocketTrigger = Instance.new("TextButton")
        SocketTrigger.Name = "FavoriteTarget"
        SocketTrigger.Size = UDim2.new(1, 0, 1, 0)
        SocketTrigger.BackgroundTransparency = 1
        SocketTrigger.Text = ""
        SocketTrigger.ZIndex = 81
        SocketTrigger.Parent = EFrame

        Runtime:Connect(SocketTrigger.MouseEnter, function()
            pcall(function()
                game:GetService("Players").LocalPlayer:GetMouse().Icon = "rbxasset://textures/Cursors/KeyboardMouse/ArrowFarCursor.png"
            end)
        end)

        Runtime:Connect(SocketTrigger.MouseLeave, function()
            pcall(function()
                game:GetService("Players").LocalPlayer:GetMouse().Icon = ""
            end)
        end)

        Runtime:Connect(SocketTrigger.MouseButton2Click, function()
            currentSocketModName = modName or "Mod"
            local isFav = getgenv().FavoritedMods[currentSocketModName] or false
            StarBtn.TextColor3 = isFav and Themes.Favorite or Themes.TextDim

            placeContextMenu()
            ContextMenuFrame.Visible = true
        end)
    end

    -- One clipped viewport behind Main. Each owner keeps its own live controls.
    local Drawer = {}
    do
        local listWidth,width = 232,232
        desk.drawerWidth = width
        local mask = panel(ScreenGui,"Drawer",Themes.Background)
        mask.BackgroundTransparency = 1
        mask.ClipsDescendants = true
        mask.ZIndex = 0
        mask.Visible = false
        local scale = Instance.new("UIScale")
        scale.Scale = 1
        scale.Parent = mask
        local current,wanted,tween,connection
        local round = MainCorner.CornerRadius
        local square = UDim.new(0,0)
        local headerCorner = Header:FindFirstChildOfClass("UICorner")
        local function join(side,shell)
            -- Only the upper corner facing the drawer is covered on the HUD.
            for _,corner in ipairs({MainCorner,headerCorner}) do
                corner.TopLeftRadius = side==-1 and square or round
                corner.TopRightRadius = side==1 and square or round
            end
            if shell then
                local corner = shell:FindFirstChildOfClass("UICorner")
                corner.TopLeftRadius = side==-1 and round or square
                corner.BottomLeftRadius = corner.TopLeftRadius
                corner.TopRightRadius = side==1 and round or square
                corner.BottomRightRadius = corner.TopRightRadius
            end
        end
        local slideIn = TweenInfo.new(0.21,Enum.EasingStyle.Quart,Enum.EasingDirection.Out)
        local slideOut = TweenInfo.new(0.14,Enum.EasingStyle.Cubic,Enum.EasingDirection.In)

        local function layout()
            if not current then return end
            local k = desktopScale.Scale
            scale.Scale = k
            local x = desk.side<0 and -width or Main.Size.X.Offset
            mask.Position = Main.Position + UDim2.fromOffset(x*k,0)
            local height = current.body.Size.Y.Offset+12
            mask.Size = UDim2.fromOffset(width,math.min(height,Main.Size.Y.Offset))
            if current.scroll then current.scroll.CanvasSize = UDim2.fromOffset(0,height-12) end
        end
        Runtime:Connect(Main:GetPropertyChangedSignal("Position"),layout)
        Runtime:Connect(Main:GetPropertyChangedSignal("Size"),layout)
        Runtime:Connect(desktopScale:GetPropertyChangedSignal("Scale"),layout)

        local function stop()
            Runtime:Disconnect(connection)
            connection = nil
            if tween then tween:Cancel(); tween=nil end
        end
        Runtime:AddCleanup(stop)
        local function paint(item)
            if not item.eye then return end
            local active = item==wanted
            Style.paint(item.eye,"BackgroundColor3",active and not item.hover and "Selected" or "Background")
            TweenService:Create(item.eye,Style.Motion,{BackgroundTransparency=item.hover and 0.18 or active and 0 or 1}):Play()
            for _,part in ipairs(item.lids) do
                Style.paint(part,"BackgroundColor3",active and "Accent" or "TextDim")
            end
        end
        local function request(nextItem,immediate)
            local old = wanted
            wanted = nextItem
            if old and old~=wanted then paint(old) end
            if wanted then paint(wanted) end
            stop()
            local function swap()
                if current then current.shell.Visible=false end
                current = wanted
                mask.Visible = current~=nil
                if not current then
                    if desk.side then join(nil); desk.side=nil; reflow() end
                    return
                end
                local previous = width
                width = current.width or listWidth
                desk.drawerWidth = width
                if not desk.side or previous~=width then
                    settle(Main)
                    local w = viewport()
                    local left = Main.Position.X.Offset
                    local right = w-left-Main.Size.X.Offset*desktopScale.Scale
                    desk.side = (left>=width*desktopScale.Scale or left>=right) and -1 or 1
                    reflow()
                end
                join(desk.side,current.shell)
                layout()
                current.shell.Position = UDim2.new(-desk.side,0,0,0)
                current.shell.Visible = true
                tween = TweenService:Create(current.shell,slideIn,{Position=UDim2.fromOffset(0,0)})
                tween:Play()
            end
            if not current or immediate then swap(); return end
            if wanted==current then
                tween = TweenService:Create(current.shell,slideIn,{Position=UDim2.fromOffset(0,0)})
            else
                local outgoing = TweenService:Create(current.shell,slideOut,{Position=UDim2.new(-desk.side,0,0,0)})
                tween = outgoing
                connection = Runtime:Once(outgoing.Completed,function(state)
                    if tween==outgoing and state==Enum.PlaybackState.Completed then swap() end
                end)
            end
            tween:Play()
        end
        function Drawer.close(owner)
            if not owner or (current and current.owner==owner) or (wanted and wanted.owner==owner) then
                request(nil,true)
            end
        end
        Runtime:Connect(Main:GetPropertyChangedSignal("Visible"),function()
            if not Main.Visible then Drawer.close() end
        end)

        --[[
Bootstrap Icons eye-fill — https://icons.getbootstrap.com/icons/eye-fill/
The MIT License (MIT)

Copyright (c) 2019-2024 The Bootstrap Authors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
        ]]
        -- Bootstrap Icons eye-fill, adapted to local 18 x 12 spans.
        local function drawEye(button)
            local icon = panel(button,"EyeFill",Themes.Background)
            icon.BackgroundTransparency = 1
            icon.Position = UDim2.fromOffset(4,5)
            icon.Size = UDim2.fromOffset(18,12)
            local lids = {}
            for row,span in ipairs({6,10,12,14,16,18}) do
                local band = panel(icon,"Lid",Themes.TextDim,1)
                band.Position = UDim2.fromOffset((18-span)/2,row-1)
                band.Size = UDim2.fromOffset(span,14-row*2)
                table.insert(lids,band)
            end
            local iris = panel(icon,"Iris",Themes.Background,4)
            iris.ZIndex = 2
            iris.Position = UDim2.fromOffset(5,2)
            iris.Size = UDim2.fromOffset(8,8)
            local pupil = panel(iris,"Pupil",Themes.White,2)
            pupil.Position = UDim2.fromOffset(2,2)
            pupil.Size = UDim2.fromOffset(4,4)
            return lids
        end

        -- One illustrated selector for every binding, sharing the list drawer's seam and slide.
        do
            local shell = panel(mask,"MousePicker",Themes.Sidebar,0)
            shell.Visible = false
            shell.Size = UDim2.fromScale(1,1)
            local body = panel(shell,"Mouse",Themes.Field,30)
            body.Position = UDim2.fromOffset(22,6)
            body.Size = UDim2.fromOffset(66,96)
            local item = {shell=shell,body=body,width=110}
            local choose
            local function half(name,x,key)
                local button = Instance.new("TextButton")
                button.Name = name
                button.Text = name
                button.Font = Style.Font.Control
                button.TextSize = Style.Size.Detail
                button.BorderSizePixel = 0
                button.Position = UDim2.fromOffset(x,0)
                button.Size = UDim2.fromOffset(32,44)
                button.AutoButtonColor = false
                button.Parent = body
                local corner = Instance.new("UICorner")
                corner.CornerRadius = square
                if x==0 then corner.TopLeftRadius=UDim.new(0,26) else corner.TopRightRadius=UDim.new(0,26) end
                corner.Parent = button
                local function tint(hover)
                    Style.paint(button,"BackgroundColor3",hover and "Selected" or "Hover")
                    Style.paint(button,"TextColor3",hover and "Accent" or "Text")
                end
                tint(false)
                Runtime:Connect(button.MouseEnter,function() tint(true) end)
                Runtime:Connect(button.MouseLeave,function() tint(false) end)
                Runtime:Connect(button.MouseButton1Click,function()
                    tint(false)
                    if choose and wanted==item and current==item then choose(key) end
                end)
            end
            half("M1",0,Enum.UserInputType.MouseButton1)
            half("M2",34,Enum.UserInputType.MouseButton2)
            local wheel = panel(body,"Wheel",Themes.TextDim,3)
            wheel.Position = UDim2.fromOffset(30,13)
            wheel.Size = UDim2.fromOffset(6,18)
            wheel.ZIndex = 3
            function Parts.showMouse(callback)
                choose = callback
                request(item)
            end
            function Parts.hideMouse()
                choose = nil
                if wanted==item then request(nil) end
            end
            function Parts.overMouse(p)
                if current~=item or wanted~=item then return false end
                local pos,size = mask.AbsolutePosition,mask.AbsoluteSize
                return p.X>=pos.X and p.X<pos.X+size.X and p.Y>=pos.Y and p.Y<pos.Y+size.Y
            end
        end

        local function figureIcon(button)
            local pieces = {}
            for _,rect in ipairs({{11,2,4,4},{10,7,6,7},{7,7,2,6},{17,7,2,6},{10,15,2,5},{14,15,2,5}}) do
                local part = panel(button,"Segment",Themes.TextDim,1)
                part.Position = UDim2.fromOffset(rect[1],rect[2])
                part.Size = UDim2.fromOffset(rect[3],rect[4])
                table.insert(pieces,part)
            end
            return pieces
        end

        function Drawer.attach(owner,title,body,figure)
            -- UICorner belongs to the sliding shell. Keep scrolling inside its rim.
            local shell = panel(mask,(figure and "Figure_" or "Lists_")..owner.Name,figure and Themes.Background or Themes.Sidebar,0)
            if figure then body.BackgroundTransparency=1 end
            shell.Visible = false
            shell.Size = UDim2.new(1,0,1,0)
            local scroll = Instance.new("ScrollingFrame")
            scroll.Name = "Content"
            scroll.Position = UDim2.fromOffset(0,6)
            scroll.Size = UDim2.new(1,0,1,-12)
            scroll.BackgroundTransparency = 1
            scroll.BorderSizePixel = 0
            scroll.ScrollBarThickness = 3
            Style.paint(scroll,"ScrollBarImageColor3","Accent")
            scroll.Parent = shell
            body.Parent = scroll
            body.Position = UDim2.fromOffset(6,0)
            body.Size = UDim2.new(1,-12,0,Style.Gap.Header+Style.Gap.Inset)
            local eye = Instance.new("TextButton")
            eye.Name = figure and "Figure" or "Eye"
            eye.Text = ""
            eye.Size = UDim2.fromOffset(26,22)
            eye.BackgroundTransparency = 1
            eye.AutoButtonColor = false
            eye.BorderSizePixel = 0
            eye.Parent = owner
            local corner = Instance.new("UICorner")
            corner.CornerRadius = UDim.new(0,4)
            corner.Parent = eye
            local function align()
                eye.Position = figure and UDim2.new(1,-38,0,0) or UDim2.fromOffset(14+math.min(title.TextBounds.X,154),0)
            end
            Runtime:Connect(title:GetPropertyChangedSignal("TextBounds"),align)
            align()
            local item = {owner=owner,body=body,shell=shell,scroll=scroll,eye=eye,width=figure and 184 or nil,lids=figure and figureIcon(eye) or drawEye(eye)}
            paint(item)
            Runtime:Connect(body:GetPropertyChangedSignal("Size"),function()
                if current==item then layout() end
            end)
            Runtime:Connect(eye.MouseEnter,function() item.hover=true; paint(item) end)
            Runtime:Connect(eye.MouseLeave,function() item.hover=false; paint(item) end)
            Runtime:Connect(eye.MouseButton1Click,function()
                Parts.stopInteraction()
                showDialog(nil)
                ContextMenuFrame.Visible = false
                if wanted==item then request(nil) else request(item) end
            end)
        end
    end
    local accents = {
        ["á"]="a",["à"]="a",["ã"]="a",["â"]="a",["Á"]="a",["À"]="a",["Ã"]="a",["Â"]="a",
        ["é"]="e",["ê"]="e",["É"]="e",["Ê"]="e",["í"]="i",["Í"]="i",["ó"]="o",["Ó"]="o",
        ["õ"]="o",["Õ"]="o",["ô"]="o",["Ô"]="o",["ú"]="u",["Ú"]="u",["ç"]="c",["Ç"]="c",
    }
    local function normalize(value)
        return (value:lower():gsub(utf8.charpattern,accents))
    end

    local Search = {}
    do
        local results = Instance.new("ScrollingFrame")
        results.Name = "Results"
        results.Position = UDim2.fromOffset(0,36)
        results.Size = UDim2.new(1,0,1,-36)
        results.BackgroundColor3 = Color3.fromRGB(0,0,0)
        results.BorderSizePixel = 0
        results.ScrollBarThickness = 4
        Style.paint(results,"ScrollBarImageColor3","Accent")
        results.Visible = false
        results.Parent = Main
        empty.Parent = results
        local exit = Instance.new("TextButton")
        exit.Name = "ExitSearch"
        exit.Text = "×"
        exit.Size = UDim2.fromOffset(24,24)
        exit.Position = UDim2.new(1,-64,0,6)
        exit.Font = Style.Font.Control
        exit.TextSize = 17
        Style.paint(exit,"TextColor3","Text")
        exit.BackgroundTransparency = 1
        exit.Visible = false
        exit.Parent = Main
        local entries,hits = {},{}
        local aliases = {
            TP="teleporte teleport", Voo="voar fly", AutoShot="disparo automatico",
            ["Anti-AFK"]="inatividade", ["Auto Click"]="clique automatico",
            Desempenho="performance fps", ["Aparência"]="cores",
            ["Minimapa (Radar)"]="mapa mira orientação direção",
            ["ESP Jogadores"]="outline barquinho",
        }
        local function clean(text)
            return (normalize(text):gsub("[^a-z0-9]+"," "):match("^%s*(.-)%s*$"))
        end
        local function words(root)
            local parts = {}
            for _,node in ipairs(root:GetDescendants()) do
                if node:IsA("TextLabel") or node:IsA("TextButton") then
                    table.insert(parts,node.Text)
                    if originalLabels[node] then table.insert(parts,originalLabels[node]) end
                end
            end
            return clean(table.concat(parts," "))
        end
        function Search.register(tab,group,title,container,fit)
            local page = label(group,"Origin",tab.Btn.Name,Style.Size.Detail,Themes.TextDim)
            page.TextXAlignment = Enum.TextXAlignment.Right
            page.Position = UDim2.new(1,-104,0,0)
            page.Size = UDim2.fromOffset(94,Style.Gap.Header)
            page.Visible = false
            local entry = {group=group,tab=tab,page=page,container=container,fit=fit,
                name=clean(title.Text),order=#entries+1,rows={},dialogs={}}
            table.insert(entries,entry)
            return entry
        end
        local function index(entry)
            if entry.fields then return end
            local group = entry.group
            local fields = {entry.name,group.Name,aliases[group.Name] or ""}
            for _,detail in ipairs(entry.tab.Details[group]) do
                if not entry.dialogs[detail] then table.insert(fields,words(detail)) end
            end
            entry.category = clean(table.concat(fields," "))
            entry.fields = clean(entry.page.Text.." "..entry.category)
            for _,row in ipairs(entry.container:GetChildren()) do
                if row:IsA("Frame") then
                    local text = words(row)
                    for dialog,parent in pairs(entry.dialogs) do
                        if parent==row then text = text.." "..words(dialog) end
                    end
                    table.insert(entry.rows,{node=row,text=text})
                end
            end
        end
        local function matches(text,terms)
            for _,term in ipairs(terms) do
                if not text:find(term,1,true) then return false end
            end
            return true
        end
        -- One substitution, insertion, deletion or adjacent transposition.
        local function closeWord(a,b)
            if math.abs(#a-#b)>1 then return false end
            if #a>#b then a,b=b,a end
            local i=1
            while i<=#a and a:byte(i)==b:byte(i) do i+=1 end
            if #a<#b then return a:sub(i)==b:sub(i+1) end
            return a:sub(i+1)==b:sub(i+1) or
                (a:byte(i)==b:byte(i+1) and a:byte(i+1)==b:byte(i) and a:sub(i+2)==b:sub(i+2))
        end
        local function near(text,term)
            for word in text:gmatch("%S+") do
                if closeWord(word,term) then return true end
            end
            return false
        end
        function Search.layout()
            local y = 8
            for _,entry in ipairs(hits) do
                local group = entry.group
                group.Position = UDim2.fromOffset(10,y)
                group.Size = UDim2.new(1,-22,0,group.Size.Y.Offset)
                y += group.Size.Y.Offset+6
            end
            results.CanvasSize = UDim2.fromOffset(0,y)
        end
        local scroll = {}
        local function restore()
            local previous = hits
            hits = {}
            for _,entry in ipairs(previous) do
                entry.page.Visible = false
                entry.group.Parent = entry.tab.Page
                for _,row in ipairs(entry.rows) do row.node.Visible = row.visible end
                entry.fit()
            end
        end
        function Search.close()
            if not results.Visible then return end
            Parts.stopInteraction()
            Drawer.close()
            showDialog(nil)
            results.Visible,exit.Visible = false,false
            empty.Visible = false
            restore()
            for tab,position in pairs(scroll) do
                tab.Layout()
                tab.Page.CanvasPosition = position
            end
            table.clear(scroll)
            TabContainer.Visible,Pages.Visible,SnowContainer.Visible = true,true,true
            filter.Size = UDim2.fromOffset(124,24)
            if filter:IsFocused() then filter:ReleaseFocus() end
            filter.Text = ""
        end
        local function update()
            local raw = filter.Text
            if not results.Visible and raw=="" and not filter:IsFocused() then return end
            if not Main.Visible then return end
            Parts.stopInteraction()
            Drawer.close()
            showDialog(nil)
            ContextMenuFrame.Visible = false
            if not results.Visible then
                for _,tab in ipairs(Window.Tabs) do scroll[tab] = tab.Page.CanvasPosition end
            end
            TabContainer.Visible,Pages.Visible,SnowContainer.Visible = false,false,false
            results.Visible,exit.Visible = true,true
            filter.Size = UDim2.fromOffset(100,24)
            restore()
            local query = clean(raw)
            local terms = {}
            for term in query:gmatch("%S+") do table.insert(terms,term) end
            local compact = query:gsub(" ","")
            if query~="" then
                for _,entry in ipairs(entries) do
                    index(entry)
                    local exact = entry.name:gsub(" ","")==compact or clean(entry.page.Text)==query
                    local whole = exact or matches(entry.fields,terms) or entry.category:gsub(" ",""):find(compact,1,true)
                    local found = false
                    for _,row in ipairs(entry.rows) do
                        row.visible = row.node.Visible
                        row.show = row.visible and (whole or matches(entry.fields.." "..row.text,terms))
                        found = found or row.show
                    end
                    if found or whole then
                        entry.rank = exact and 1 or entry.name:find(query,1,true)==1 and 2 or whole and 3 or 4
                        table.insert(hits,entry)
                    end
                end
            end
            -- Preserve precise short queries such as TP and only relax an empty result.
            if #hits==0 and #terms==1 and #query>=5 and #query<=32 then
                for _,entry in ipairs(entries) do
                    local whole = near(entry.fields,query)
                    local found = false
                    for _,row in ipairs(entry.rows) do
                        row.show = row.visible and (whole or near(row.text,query))
                        found = found or row.show
                    end
                    if found then
                        entry.rank = whole and 5 or 6
                        table.insert(hits,entry)
                    end
                end
            end
            table.sort(hits,function(a,b)
                if a.rank==b.rank then return a.order<b.order end
                return a.rank<b.rank
            end)
            for _,entry in ipairs(hits) do
                entry.group.Parent = results
                entry.page.Visible = true
                for _,row in ipairs(entry.rows) do row.node.Visible = row.show end
                entry.fit()
            end
            Search.layout()
            results.CanvasPosition = Vector2.new(0,0)
            empty.Visible = #hits==0 and raw:find("%S")~=nil
        end
        function Search.owns(group) return group.Parent==results end
        Runtime:Connect(exit.MouseButton1Click,Search.close)
        Runtime:Connect(filter.Focused,function() if not results.Visible then update() end end)
        Runtime:Connect(filter.FocusLost,function() if not filter.Text:find("%S") then Search.close() end end)
        Runtime:Connect(filter:GetPropertyChangedSignal("Text"),update)
        Runtime:Connect(Main:GetPropertyChangedSignal("Visible"),function() if not Main.Visible then Search.close() end end)
    end

    -- O tamanho real de UIListLayout pode mudar depois da criação dos itens.
    local function watchList(list, layout)
        list.ScrollBarThickness = 4
        Style.paint(list,"ScrollBarImageColor3","Accent")
        local function resize()
            list.CanvasSize = UDim2.fromOffset(0,layout.AbsoluteContentSize.Y+10)
        end
        Runtime:Connect(layout:GetPropertyChangedSignal("AbsoluteContentSize"),resize)
        resize()
    end

    local function fitDropdown(button)
        button.TextTruncate = Enum.TextTruncate.AtEnd
        local inset = Instance.new("UIPadding")
        inset.PaddingRight = UDim.new(0,20)
        inset.Parent = button
    end

    local function multiSelect(IFrame,text,getOptionsFunc,onAdd,onRemove)
        IFrame.ClipsDescendants = true
        local title = label(IFrame,"Title",text,Style.Size.Detail,Themes.Text)
        Style.caption(title,text)
        title.Font = Style.Font.Body
        title.Font = Style.Font.Control
        title.Position = UDim2.fromOffset(8,0)
        title.Size = UDim2.new(1,-16,0,18)
        local field = Instance.new("TextButton")
        field.Size = UDim2.new(1,-12,0,24)
        field.Position = UDim2.fromOffset(6,18)
        field.BackgroundColor3 = Themes.Field
        field.Font = Style.Font.Body
        field.TextSize = Style.Size.Detail
        field.TextXAlignment = Enum.TextXAlignment.Left
        fitDropdown(field)
        field.Parent = IFrame
        local corner = Instance.new("UICorner")
        corner.CornerRadius = UDim.new(0,4)
        corner.Parent = field

        local menu = Instance.new("ScrollingFrame")
        menu.Position = UDim2.fromOffset(6,46)
        menu.BackgroundColor3 = Themes.Field
        menu.BorderSizePixel = 0
        menu.Visible = false
        menu.Parent = IFrame
        local layout = Instance.new("UIListLayout")
        layout.SortOrder = Enum.SortOrder.LayoutOrder
        layout.Padding = UDim.new(0,2)
        layout.Parent = menu
        local pad = Instance.new("UIPadding")
        pad.PaddingLeft = UDim.new(0,4)
        pad.PaddingTop = UDim.new(0,4)
        pad.Parent = menu
        watchList(menu,layout)
        local decorate = Parts.dropdown(field,menu,nil,true)
        local addedItems,rows = {},{}
        local hint = label(menu,"Empty","Sem opções disponíveis",Style.Size.Detail,Themes.TextDim)
        hint.Size = UDim2.new(1,-10,0,24)

        local function refresh()
            local n = #addedItems
            local summary = n==0 and "Selecionar..." or addedItems[n]
            if n>1 then summary = "("..n..") "..summary end
            field.Text = "   "..summary
            if not menu.Visible then
                IFrame.Size = UDim2.new(1,0,0,46)
                return
            end
            local order = {}
            local function include(name)
                if order[name] then return end
                order[name] = #order+1
                table.insert(order,name)
            end
            for _,name in ipairs(getOptionsFunc()) do include(name) end
            -- Saved entries remain removable even when their source has disappeared.
            for _,name in ipairs(addedItems) do include(name) end
            for name,row in pairs(rows) do
                if not order[name] then
                    rows[name] = nil
                    row:Destroy()
                end
            end
            for index,name in ipairs(order) do
                local row = rows[name]
                if not row then
                    row = Instance.new("TextButton")
                    row.Size = UDim2.new(1,-12,0,24)
                    row.Text = name
                    row.Font = Style.Font.Control
                    row.TextSize = Style.Size.Detail
                    row.TextTruncate = Enum.TextTruncate.AtEnd
                    row.TextXAlignment = Enum.TextXAlignment.Left
                    row.Parent = menu
                    decorate(row)
                    rows[name] = row
                    Runtime:Connect(row.MouseButton1Click,function()
                        local pos = table.find(addedItems,name)
                        if pos then
                            table.remove(addedItems,pos)
                            Runtime:Try("lista",onRemove,name)
                        elseif not table.find(getOptionsFunc(),name) then
                            Notify("A opção não está mais disponível.")
                        elseif #addedItems>=100 then
                            Notify("Limite de 100 itens selecionados.")
                            return
                        else
                            table.insert(addedItems,name)
                            Runtime:Try("lista",onAdd,name)
                            menu.CanvasPosition = Vector2.new(0,0)
                        end
                        refresh()
                    end)
                end
                local pos = table.find(addedItems,name)
                row.LayoutOrder = pos and -pos or index
                row.SelectionMark.Visible = pos~=nil
            end
            hint.Visible = #order==0
            local height = math.min(138,math.max(1,#order)*26+8)
            menu.Size = UDim2.new(1,-12,0,height)
            IFrame.Size = UDim2.new(1,0,0,50+height)
        end
        Runtime:Connect(field.MouseButton1Click,function()
            menu.Visible = not menu.Visible
            menu.CanvasPosition = Vector2.new(0,0)
            refresh()
        end)
        refresh()
        local control={
            Frame=IFrame,
            Get=function()
                local result={}
                for i,value in ipairs(addedItems) do result[i]=value end
                return result
            end,
            Validate=function(value)
                if type(value)~="table" or #value>100 then return false end
                local seen={}
                for key,item in pairs(value) do
                    if type(key)~="number" or key<1 or key>#value or key%1~=0 or type(item)~="string" or #item>100 or seen[item] then return false end
                    seen[item]=true
                end
                return true
            end,
            Set=function(values)
                for _,item in ipairs(addedItems) do Runtime:Try("lista",onRemove,item) end
                addedItems={}
                for _,item in ipairs(values) do
                    table.insert(addedItems,item)
                    Runtime:Try("lista",onAdd,item)
                end
                refresh()
            end
        }
        return control
    end

    -- Segments in an 18 px square, independent of remote assets and glyph support.
    -- Each segment stores x, y, width, height, optional radius and rotation.
    local icons = {
        Combate={{8,0,2,6},{8,12,2,6},{0,8,6,2},{12,8,6,2},{8,8,2,2}},
        User={{6,1,6,6,3},{2,9,14,7,4}},
        Local={{1,1,7,7,2},{10,1,7,7,2},{1,10,7,7,2},{10,10,7,7,2}},
        Configs={{1,2,16,2},{1,8,16,2},{1,14,16,2},{4,0,4,6},{10,6,4,6},{4,12,4,6}},
    }
    local function strokePath(parent,points,thickness)
        for i=3,#points,2 do
            local x,y = points[i-2],points[i-1]
            local dx,dy = points[i]-x,points[i+1]-y
            local part = panel(parent,"Segment",Themes.TextDim,1)
            part.AnchorPoint = Vector2.new(0.5,0.5)
            part.Position = UDim2.fromOffset(x+dx/2,y+dy/2)
            part.Size = UDim2.fromOffset(math.sqrt(dx*dx+dy*dy)+0.8,thickness)
            part.Rotation = math.deg(math.atan2(dy,dx))
        end
    end

    local function iconToggle(parent,name,width,initial,callback)
        local button = Instance.new("TextButton")
        button.Name,button.Text = name,""
        button.Size = UDim2.fromOffset(width,22)
        button.AutoButtonColor,button.BorderSizePixel = false,0
        button.Parent = parent
        Instance.new("UICorner",button).CornerRadius = UDim.new(0,5)
        local boat = name=="Outline"
        local ring
        if boat then
            strokePath(button,{2,9,7,16,21,16,26,9,14,12,2,9},1.5)
            strokePath(button,{9,10.5,15,4,19,10.5},1.5)
            strokePath(button,{15,4,14,12},1.3)
        else
            local circle = panel(button,"Ring",Themes.Background,7)
            circle.Position,circle.Size = UDim2.fromOffset(5,5),UDim2.fromOffset(12,12)
            circle.BackgroundTransparency = 1
            ring = Instance.new("UIStroke",circle)
            ring.Thickness = 2
            local dot = panel(button,"Center",Themes.TextDim,2)
            dot.Position,dot.Size = UDim2.fromOffset(9,9),UDim2.fromOffset(4,4)
            for _,p in ipairs({{2,11,5,11},{17,11,20,11},{11,2,11,5},{11,17,11,20}}) do
                strokePath(button,p,2)
            end
        end
        local active,hover = initial==true,false
        local function paint()
            local role = active and (boat and "Accent" or "Danger") or hover and "Text" or "TextDim"
            Style.paint(button,"BackgroundColor3",active and (boat and "Selected" or "DangerSurface") or "Hover")
            button.BackgroundTransparency = (active or hover) and 0 or 1
            for _,part in ipairs(button:GetChildren()) do
                if part:IsA("Frame") and part.Name~="Ring" then Style.paint(part,"BackgroundColor3",role) end
            end
            if ring then Style.paint(ring,"Color",role) end
        end
        local function set(value)
            local nextValue = value==true
            local ok,err = Runtime:Try("interface",callback,nextValue)
            if not ok then return false,err end
            active = nextValue
            paint()
            if boat and favoriteViews[name] then favoriteViews[name](active) end
        end
        Runtime:Connect(button.MouseEnter,function() hover=true paint() end)
        Runtime:Connect(button.MouseLeave,function() hover=false paint() end)
        Runtime:Connect(button.MouseButton1Click,function() set(not active) end)
        paint()
        return {Frame=button,Get=function() return active end,Set=set}
    end

    -- Uma única metade espelhada nos dois eixos. A cobertura parcial suaviza
    -- as bordas em 18 px sem juntar segmentos rotacionados no centro.
    local function visualEye(icon)
        for row=0,5 do
            local y = row+0.5
            local keys = {NumberSequenceKeypoint.new(0,1)}
            for column=0,17 do
                local x = math.abs(column-8.5)
                local edge = 5.8*(1-(x/9)^2)
                local radius = math.sqrt(x*x+y*y)
                local lid = math.clamp(0.5+edge-y,0,1)
                local iris = math.clamp(radius-3.5,0,1)
                local pupil = math.clamp(2.6-radius,0,1)
                local coverage = lid*math.max(iris,pupil)
                table.insert(keys,NumberSequenceKeypoint.new((column+0.5)/18,1-coverage))
            end
            table.insert(keys,NumberSequenceKeypoint.new(1,1))
            local mask = NumberSequence.new(keys)
            for _,top in ipairs({8-row,9+row}) do
                local band = panel(icon,"Lid",Themes.TextDim)
                band.Position,band.Size = UDim2.fromOffset(0,top),UDim2.fromOffset(18,1)
                Instance.new("UIGradient",band).Transparency = mask
            end
        end
    end

    local function drawIcon(parent,name)
        local icon = panel(parent,"Index",Themes.Element)
        icon.BackgroundTransparency = 1
        icon.Size = UDim2.fromOffset(18,18)
        icon.Position = UDim2.new(0,-31,0.5,-9)
        if name=="Visual" then
            visualEye(icon)
            return icon
        end
        for _,p in ipairs(icons[name] or icons.Local) do
            local part = panel(icon,"Segment",Themes.TextDim,p[5] or 1)
            part.Position = UDim2.fromOffset(p[1],p[2])
            part.Size = UDim2.fromOffset(p[3],p[4])
            part.Rotation = p[6] or 0
        end
        return icon
    end

    function Window:Tab(name)
        local TabBtn = Instance.new("TextButton")
        TabBtn.Name = name
        TabBtn.Text = name
        local slot = #Window.Tabs
        TabBtn.Position = UDim2.new(slot/5,0,0,0)
        TabBtn.Size = UDim2.new(0.2,-4,0,28)
        TabBtn.TextSize = Style.Size.Caption
        TabBtn.BorderSizePixel = 0
        TabBtn.BackgroundTransparency = 1
        TabBtn.TextColor3 = Themes.TextDim
        TabBtn.TextXAlignment = Enum.TextXAlignment.Left
        TabBtn.Font = Style.Font.Control
        Style.paint(TabBtn,"BackgroundColor3","Selected")
        TabBtn.Parent = TabContainer
        local pad = Instance.new("UIPadding")
        pad.PaddingLeft = UDim.new(0,28)
        pad.Parent = TabBtn
        local index = drawIcon(TabBtn,name)
        index.Position = UDim2.new(0,-24,0.5,-9)
        TabBtn.AutoButtonColor = false
        local function hover(active)
            if Window.Active and Window.Active.Btn == TabBtn then return end
            Style.paint(TabBtn,"BackgroundColor3",active and "Hover" or "Selected")
            TabBtn.BackgroundTransparency = active and 0 or 1
            TabBtn.TextColor3 = active and Themes.Text or Themes.TextDim
        end
        Runtime:Connect(TabBtn.MouseEnter,function() hover(true) end)
        Runtime:Connect(TabBtn.MouseLeave,function() hover(false) end)
        local line = panel(TabBtn,"Indicator",Themes.Accent,2)
        Style.paint(line,"BackgroundColor3","Accent")
        line.Visible = false
        line.Size = UDim2.new(1,18,0,1)
        line.Position = UDim2.new(0,-23,1,-2)
        local TabCorner = Instance.new("UICorner")
        TabCorner.CornerRadius = UDim.new(0,Style.Radius.Panel)
        TabCorner.Parent = TabBtn

        local TabPage = Instance.new("ScrollingFrame")
        TabPage.Size = UDim2.new(1, -10, 1, -10) -- Margin Right and Bottom fixed
        TabPage.Position = UDim2.new(0, 5, 0, 0) -- Margin Left
        TabPage.BackgroundTransparency = 1
        TabPage.BorderSizePixel = 0
        TabPage.ScrollBarThickness = 4
        Style.paint(TabPage,"ScrollBarImageColor3","Accent")
        TabPage.Visible = false
        TabPage.Name = name
        TabPage.Parent = Pages
        
        local TabObj = {Details={}, Btn=TabBtn, Page=TabPage, Index=index, Line=line, Groups={}, Columns={}}
        -- Keep each group on its assigned side as controls grow. Both sides scroll together.
        function TabObj.Layout()
            local gap = Style.Gap.Section
            local sides = {}
            for _,group in ipairs(TabObj.Groups) do
                if group.Visible and not Search.owns(group) then sides[TabObj.Columns[group]] = true end
            end
            local split = sides[1] and sides[2]
            local left,rightInset = 2,10
            local margins = left+rightInset
            local halfOffset = (margins+gap)/2
            local nextY = {2,2}
            for _,group in ipairs(TabObj.Groups) do
                if group.Visible and not Search.owns(group) then
                    local column = split and TabObj.Columns[group] or 1
                    local right = column==2
                    group.Position = UDim2.new(right and 0.5 or 0,right and left+gap-halfOffset or left,0,nextY[column])
                    group.Size = UDim2.new(split and 0.5 or 1,split and -halfOffset or -margins,0,group.Size.Y.Offset)
                    nextY[column] += group.Size.Y.Offset+gap
                end
            end
            local contentHeight = math.max(nextY[1],nextY[2])
            TabPage.CanvasSize = UDim2.fromOffset(0,contentHeight)
        end
        table.insert(Window.Tabs,TabObj)
        local function selectTab()
            Parts.stopInteraction()
            showDialog(nil)
            ContextMenuFrame.Visible = false
            Drawer.close()
            local previous = Window.Active
            Window.Active = TabObj
            for _,t in ipairs(Window.Tabs) do
                local selected = t == TabObj
                if not selected then settle(t.Page) end
                t.Page.Visible = selected
                t.Btn.BackgroundTransparency = 1
                t.Btn.TextColor3 = selected and Themes.Text or Themes.TextDim
                Style.paint(t.Btn,"BackgroundColor3","Selected")
                for _,part in ipairs(t.Index:GetChildren()) do
                    Style.paint(part,"BackgroundColor3",selected and "Accent" or "TextDim")
                end
                t.Line.Visible = selected
                if selected then
                    t.Line.Size = UDim2.fromOffset(0,1)
                    TweenService:Create(t.Line,Style.Motion,{Size=UDim2.new(1,18,0,1)}):Play()
                end
            end
            Search.close()
            TabObj.Layout()
            if ready and previous and previous~=TabObj then
                settle(TabPage)
                local dx = table.find(Window.Tabs,previous)<table.find(Window.Tabs,TabObj) and 12 or -12
                local rest = TabPage.Position
                enter(TabPage,TabPage,"Position",rest+UDim2.fromOffset(dx,0),rest,slide)
            end
        end
        TabObj.Select = selectTab
        Runtime:Connect(TabBtn.MouseButton1Click, selectTab)
        if #Window.Tabs == 1 then selectTab() end

        -- Group Logic
        function TabObj:Group(text,column,owner)
            local GroupFrame = Instance.new("Frame")
            GroupFrame.Size = UDim2.new(1, 0, 0, 0) -- Auto Size
            GroupFrame.BackgroundColor3 = Themes.GroupDB
            GroupFrame.BorderSizePixel = 0
            GroupFrame.ClipsDescendants = true -- Fix animation overflow
            GroupFrame.Name = text
            if owner then
                Drawer.attach(owner.frame,owner.title,GroupFrame,owner.figure)
                table.insert(TabObj.Details[owner.frame],GroupFrame)
            else
                GroupFrame.Parent = TabPage
                TabObj.Details[GroupFrame] = {}
                TabObj.Columns[GroupFrame] = column or 1
                table.insert(TabObj.Groups,GroupFrame)
                TabObj.Layout()
            end
            local GC = Instance.new("UICorner"); GC.CornerRadius = UDim.new(0,Style.Radius.Panel); GC.Parent = GroupFrame
            
            local GTitle = Instance.new("TextLabel")
            Style.caption(GTitle,text)
            GTitle.Size = UDim2.new(1, -32, 0, Style.Gap.Header)
            GTitle.Position = UDim2.fromOffset(10,0)
            GTitle.BackgroundTransparency = 1
            GTitle.Font = Style.Font.Title
            GTitle.TextSize = Style.Size.Body
            GTitle.TextColor3 = Themes.Text
            GTitle.TextXAlignment = Enum.TextXAlignment.Left
            GTitle.Parent = GroupFrame
            
            local Container = Instance.new("Frame")
            Container.Size = UDim2.new(1, -2*Style.Gap.Inset, 0, 0)
            Container.Position = UDim2.new(0, Style.Gap.Inset, 0, Style.Gap.Header)
            Container.BackgroundTransparency = 1
            Container.Parent = GroupFrame
            
            local GLayout = Instance.new("UIListLayout"); GLayout.Padding = UDim.new(0, Style.Gap.Row); GLayout.Parent = Container; GLayout.SortOrder = Enum.SortOrder.LayoutOrder
            
            local function fitGroup()
                local newHeight = GLayout.AbsoluteContentSize.Y
                if owner or Search.owns(GroupFrame) then
                    newHeight = 0
                    for _,row in ipairs(Container:GetChildren()) do
                        if row:IsA("Frame") and row.Visible then
                            newHeight += row.Size.Y.Offset+Style.Gap.Row
                        end
                    end
                end
                Container.Size = UDim2.new(1, -2*Style.Gap.Inset, 0, newHeight)
                local width = GroupFrame.Size.X
                GroupFrame.Size = UDim2.new(width.Scale,width.Offset,0,newHeight + Style.Gap.Header + Style.Gap.Inset)
                if Search.owns(GroupFrame) then Search.layout() elseif not owner then TabObj.Layout() end
            end
            if not owner then Runtime:Connect(GLayout:GetPropertyChangedSignal("AbsoluteContentSize"),fitGroup) end

            local entry = not owner and Search.register(TabObj,GroupFrame,GTitle,Container,fitGroup)
            local GroupObj = {ConfigPrefix=owner and owner.frame.Name or text}
            function GroupObj:OutlineButton(callback)
                local control = iconToggle(GroupFrame,"Outline",28,false,callback)
                AttachSocketInteractions(GTitle,"Outline")
                -- Mesmo centro horizontal do switch ESP, inclusive ao redimensionar.
                control.Frame.Position = UDim2.new(1,-39,0,0)
                GTitle.Size = UDim2.new(1,-52,0,Style.Gap.Header)
                entry.page.Position = UDim2.new(1,-138,0,0)
                env.RegisteredSockets.Outline = {type="Toggle",text="Outline",get=control.Get,set=control.Set}
                return control
            end
            function GroupObj:Lists(heading,figure)
                return TabObj:Group(heading,nil,{frame=GroupFrame,title=GTitle,figure=figure})
            end

            -- Helper for Element Backgrounds
            local function CreateElementFrame(modName)
                local EFrame = Instance.new("Frame")
                EFrame.Size = UDim2.new(1, 0, 0, 30)
                EFrame.BackgroundTransparency = 1
                EFrame.Parent = Container
                if entry then entry.last = EFrame end
                if owner then
                    Runtime:Connect(EFrame:GetPropertyChangedSignal("Size"),fitGroup)
                    fitGroup()
                end
                local EC = Instance.new("UICorner"); EC.CornerRadius = UDim.new(0,Style.Radius.Control); EC.Parent = EFrame
                if modName then
                    AttachSocketInteractions(EFrame, modName)
                end
                return EFrame
            end

            function GroupObj:FigurePreview()
                local row = CreateElementFrame()
                row.Name = "Silhouette"
                row.Size = UDim2.new(1,0,0,200)
                local summary = Instance.new("TextLabel")
                summary.Name = "Summary"
                summary.Size = UDim2.new(1,0,0,34)
                summary.Position = UDim2.fromOffset(0,166)
                summary.Font,summary.TextSize = Style.Font.Body,12
                summary.BackgroundTransparency = 1
                Style.paint(summary,"TextColor3","TextDim")
                summary.Parent = row
                local rects = {
                    ["Cabeça"]={-14,4,28,28},["Torso"]={-26,37,52,64},
                    ["Braço direito"]={-52,37,21,49},["Braço esquerdo"]={31,37,21,49},
                    ["Perna direita"]={-26,106,24,55},["Perna esquerda"]={2,106,24,55}
                }
                local regions = {}
                local function refresh()
                    local count = 0
                    for _,name in ipairs(AimbotCore:GetBodyPartNames()) do
                        local selected = AimbotCore:IsBodyPartSelected(name)
                        local item = regions[name]
                        if selected then count += 1 end
                        Style.paint(item.Button,"BackgroundColor3",selected and "Accent" or "Field")
                        item.Outline.Transparency = selected and 1 or 0
                    end
                    local status
                    if count==0 then
                        status = "Nenhuma parte marcada"
                    elseif getgenv().RandomParts then
                        status = string.format("%.2f%% por parte",100/count):gsub("%.00%%","%%"):gsub("%.",",")
                    else
                        status = count==1 and "1 parte marcada" or count.." partes marcadas"
                    end
                    summary.Text = status
                end
                for _,name in ipairs(AimbotCore:GetBodyPartNames()) do
                    local partName = name
                    local rect = rects[partName]
                    local part = Instance.new("TextButton")
                    part.Name,part.Text = partName,""
                    part.Size = UDim2.fromOffset(rect[3],rect[4])
                    part.Position = UDim2.new(0.5,rect[1],0,rect[2])
                    part.BorderSizePixel,part.AutoButtonColor = 0,false
                    Instance.new("UICorner",part).CornerRadius = UDim.new(0,4)
                    local outline = Instance.new("UIStroke",part)
                    outline.ApplyStrokeMode = Enum.ApplyStrokeMode.Border
                    Style.paint(outline,"Color","TextDim")
                    regions[partName] = {Button=part,Outline=outline}
                    Runtime:Connect(part.MouseEnter,function() outline.Transparency=0; outline.Thickness=2 end)
                    Runtime:Connect(part.MouseLeave,function() outline.Thickness=1; refresh() end)
                    Runtime:Connect(part.MouseButton1Click,function()
                        AimbotCore:SetBodyPartEnabled(partName,not AimbotCore:IsBodyPartSelected(partName))
                        refresh()
                    end)
                    part.Parent = row
                end
                refresh()
                return {
                    Frame=row,
                    Refresh=refresh,
                    Get=function() return AimbotCore:GetBodyParts() end,
                    Set=function(value)
                        if not AimbotCore:SetBodyParts(value) then return false end
                        refresh()
                        return true
                    end,
                    Validate=function(value) return AimbotCore:ValidateBodyParts(value) end
                }
            end

            -- Criador de Hubs Secundários (Sub-Windows/Modais Arrastáveis com Engrenagem)
            local function CreateSubWindow(titleText)
                local SubWindowFrame = Instance.new("Frame")
                SubWindowFrame.Name = "SubHub_" .. titleText:gsub("%s+", "")
                if entry then entry.dialogs[SubWindowFrame] = entry.last end
                table.insert(dialogs, SubWindowFrame)
                table.insert(TabObj.Details[GroupFrame], SubWindowFrame)
                layoutDialog(SubWindowFrame)
                SubWindowFrame.BackgroundColor3 = Themes.Background
                SubWindowFrame.BorderSizePixel = 0
                SubWindowFrame.Visible = false
                SubWindowFrame.Parent = ScreenGui

                local SubCorner = Instance.new("UICorner"); SubCorner.CornerRadius = UDim.new(0, 10); SubCorner.Parent = SubWindowFrame
                local SubStroke = Instance.new("UIStroke"); Style.paint(SubStroke,"Color","Border"); SubStroke.Transparency = 0.4; SubStroke.Thickness = 1; SubStroke.Parent = SubWindowFrame

                -- Header do Hub Secundário
                local Header = Instance.new("Frame")
                Header.Name = "Header"
                Header.Size = UDim2.new(1, 0, 0, 40)
                Header.BackgroundColor3 = Themes.Sidebar
                Header.BorderSizePixel = 0
                Header.ZIndex = 81
                Header.Parent = SubWindowFrame

                MakeDraggable(Header, SubWindowFrame)
                Runtime:Connect(SubWindowFrame:GetPropertyChangedSignal("Visible"),Parts.stopInteraction)
                local HeaderCorner = Instance.new("UICorner"); HeaderCorner.CornerRadius = UDim.new(0, 10); HeaderCorner.Parent = Header
                local HeaderFix = Instance.new("Frame"); HeaderFix.Size = UDim2.new(1, 0, 0, 10); HeaderFix.Position = UDim2.new(0, 0, 1, -10); HeaderFix.BackgroundColor3 = Themes.Sidebar; HeaderFix.BorderSizePixel = 0; HeaderFix.ZIndex = 81; HeaderFix.Parent = Header

                local GearIconHeader = Instance.new("ImageLabel")
                GearIconHeader.Size = UDim2.new(0, 18, 0, 18)
                GearIconHeader.Position = UDim2.new(0, 12, 0.5, -9)
                GearIconHeader.BackgroundTransparency = 1
                GearIconHeader.Image = "rbxassetid://6031280882"
                Style.paint(GearIconHeader,"ImageColor3","TextDim")
                GearIconHeader.ZIndex = 82
                GearIconHeader.Parent = Header

                local SubTitle = Instance.new("TextLabel")
                SubTitle.Text = titleText:gsub("^Configurações %- ", "")
                SubTitle.TextTruncate = Enum.TextTruncate.AtEnd
                SubTitle.Font = Style.Font.Title
                SubTitle.TextSize = Style.Size.Body
                SubTitle.TextColor3 = Themes.Text
                SubTitle.Size = UDim2.new(1, -75, 1, 0)
                SubTitle.Position = UDim2.new(0, 36, 0, 0)
                SubTitle.BackgroundTransparency = 1
                SubTitle.TextXAlignment = Enum.TextXAlignment.Left
                SubTitle.ZIndex = 82
                SubTitle.Parent = Header

                -- Botão X Vermelho de Fechar
                local CloseBtn = Instance.new("TextButton")
                CloseBtn.Text = "X"
                CloseBtn.Font = Style.Font.Title
                CloseBtn.TextSize = Style.Size.Detail
                CloseBtn.TextColor3 = Themes.TextDim
                CloseBtn.BackgroundColor3 = Themes.Field
                Parts.feedback(CloseBtn)
                CloseBtn.Size = UDim2.new(0, 24, 0, 24)
                CloseBtn.Position = UDim2.new(1, -32, 0.5, -12)
                CloseBtn.ZIndex = 83
                CloseBtn.Parent = Header
                local CBCorner = Instance.new("UICorner"); CBCorner.CornerRadius = UDim.new(0,Style.Radius.Control); CBCorner.Parent = CloseBtn

                Runtime:Connect(CloseBtn.MouseButton1Click, function()
                    SubWindowFrame.Visible = false
                end)

                -- Container de Rolagem dos elementos
                local SubContent = Instance.new("ScrollingFrame")
                SubContent.Size = UDim2.new(1, -16, 1, -50)
                SubContent.Position = UDim2.new(0, 8, 0, 44)
                SubContent.BackgroundTransparency = 1
                SubContent.BorderSizePixel = 0
                SubContent.ScrollBarThickness = 2
                Style.paint(SubContent,"ScrollBarImageColor3","Accent")
                SubContent.ZIndex = 81
                SubContent.Parent = SubWindowFrame

                local SubLayout = Instance.new("UIListLayout"); SubLayout.Padding = UDim.new(0, 6); SubLayout.SortOrder = Enum.SortOrder.LayoutOrder; SubLayout.Parent = SubContent
                local SubPad = Instance.new("UIPadding"); SubPad.PaddingTop = UDim.new(0, 4); SubPad.PaddingBottom = UDim.new(0, 8); SubPad.PaddingLeft = UDim.new(0, 4); SubPad.PaddingRight = UDim.new(0, 8); SubPad.Parent = SubContent

                Runtime:Connect(SubLayout:GetPropertyChangedSignal("AbsoluteContentSize"), function()
                    SubContent.CanvasSize = UDim2.new(0, 0, 0, SubLayout.AbsoluteContentSize.Y + 16)
                end)

                -- Construtor de Elementos do Sub-Hub
                local SubGroupObj = {}
                function SubGroupObj:SetTitle(title)
                    SubTitle.Text = title
                end
                function SubGroupObj:SetWidth(width)
                    dialogWidths[SubWindowFrame] = width
                    layoutDialog(SubWindowFrame)
                end
                local function CreateSubElementFrame()
                    local SEFrame = Instance.new("Frame")
                    SEFrame.Size = UDim2.new(1, 0, 0, 32)
                    SEFrame.BackgroundTransparency = 1
                    SEFrame.ZIndex = 82
                    SEFrame.Parent = SubContent
                    local SEC = Instance.new("UICorner"); SEC.CornerRadius = UDim.new(0,Style.Radius.Control); SEC.Parent = SEFrame
                    return SEFrame
                end

                function SubGroupObj:ShapeSelector(stext, defaultIsRound, scallback, headingUp, onHeading)
                    local SFrame = CreateSubElementFrame()
                    local SLab = Instance.new("TextLabel")
                    SLab.Text = stext
                    SLab.Size = UDim2.new(1, -110, 1, 0)
                    SLab.Position = UDim2.new(0, 10, 0, 0)
                    SLab.BackgroundTransparency = 1
                    SLab.Font = Style.Font.Control
                    SLab.TextColor3 = Themes.Text
                    SLab.TextSize = Style.Size.Body
                    SLab.TextXAlignment = Enum.TextXAlignment.Left
                    SLab.ZIndex = 83
                    SLab.Parent = SFrame

                    local ButtonsFrame = Instance.new("Frame")
                    ButtonsFrame.Size = UDim2.new(0, 54, 0, 24)
                    ButtonsFrame.Position = UDim2.new(1, -64, 0.5, -12)
                    ButtonsFrame.BackgroundTransparency = 1
                    ButtonsFrame.ZIndex = 83
                    ButtonsFrame.Parent = SFrame

                    -- Botão Círculo
                    local CircleBtn = Instance.new("TextButton")
                    CircleBtn.Size = UDim2.new(0, 22, 0, 22)
                    CircleBtn.Position = UDim2.new(0, 0, 0.5, -11)
                    CircleBtn.Text = ""
                    CircleBtn.ZIndex = 84
                    CircleBtn.Parent = ButtonsFrame
                    local CircleCorner = Instance.new("UICorner"); CircleCorner.CornerRadius = UDim.new(1, 0); CircleCorner.Parent = CircleBtn

                    local CircleInner = Instance.new("Frame")
                    CircleInner.Size = UDim2.new(0, 8, 0, 8)
                    CircleInner.Position = UDim2.new(0.5, -4, 0.5, -4)
                    CircleInner.ZIndex = 85
                    CircleInner.Parent = CircleBtn
                    local InnerCorner = Instance.new("UICorner"); InnerCorner.CornerRadius = UDim.new(1, 0); InnerCorner.Parent = CircleInner

                    -- Botão Quadrado
                    local SquareBtn = Instance.new("TextButton")
                    SquareBtn.Size = UDim2.new(0, 22, 0, 22)
                    SquareBtn.Position = UDim2.new(0, 28, 0.5, -11)
                    SquareBtn.Text = ""
                    SquareBtn.ZIndex = 84
                    SquareBtn.Parent = ButtonsFrame
                    local SquareCorner = Instance.new("UICorner"); SquareCorner.CornerRadius = UDim.new(0, 4); SquareCorner.Parent = SquareBtn

                    local SquareInner = Instance.new("Frame")
                    SquareInner.Size = UDim2.new(0, 8, 0, 8)
                    SquareInner.Position = UDim2.new(0.5, -4, 0.5, -4)
                    SquareInner.ZIndex = 85
                    SquareInner.Parent = SquareBtn
                    local SInnerCorner = Instance.new("UICorner"); SInnerCorner.CornerRadius = UDim.new(0, 2); SInnerCorner.Parent = SquareInner

                    local isRoundState = defaultIsRound

                    local function updateSelection(roundVal)
                        isRoundState = roundVal
                        local function paintChoice(button,inner,selected)
                            Style.paint(button,"BackgroundColor3",selected and "Selected" or "Field")
                            Style.paint(inner,"BackgroundColor3",selected and "Accent" or "Track")
                        end
                        paintChoice(CircleBtn,CircleInner,isRoundState)
                        paintChoice(SquareBtn,SquareInner,not isRoundState)
                        Runtime:Try("interface", scallback, isRoundState)
                    end

                    Runtime:Connect(CircleBtn.MouseButton1Click, function()
                        if not isRoundState then updateSelection(true) end
                    end)

                    Runtime:Connect(SquareBtn.MouseButton1Click, function()
                        if isRoundState then updateSelection(false) end
                    end)

                    updateSelection(defaultIsRound)

                    local SShapeObj = {
                        Frame = SFrame,
                        Get = function() return isRoundState end,
                        Set = function(val) updateSelection(val) end
                    }
                    local heading = iconToggle(SFrame,"HeadingUp",22,headingUp,onHeading)
                    heading.Frame.Position = UDim2.new(1,-98,0.5,-11)
                    heading.Frame.ZIndex = 84
                    return SShapeObj,heading
                end

                function SubGroupObj:Toggle(stext, sdefault, scallback)
                    local STFrame = CreateSubElementFrame()
                    local STLab = Instance.new("TextLabel")
                    STLab.Text = stext
                    STLab.Size = UDim2.new(1, -66, 1, 0)
                    STLab.Position = UDim2.new(0, 10, 0, 0)
                    STLab.BackgroundTransparency = 1
                    STLab.TextWrapped = true
                    STLab.Font = Style.Font.Control
                    STLab.TextColor3 = Themes.Text
                    STLab.TextSize = Style.Size.Body
                    STLab.TextXAlignment = Enum.TextXAlignment.Left
                    STLab.ZIndex = 83
                    STLab.Parent = STFrame

                    local STBtn = Instance.new("TextButton")
                    STBtn.Size = UDim2.new(0, 40, 0, 24)
                    STBtn.Position = UDim2.new(1, -50, 0.5, -12)
                    STBtn.Text = ""
                    STBtn.ZIndex = 83
                    STBtn.Parent = STFrame

                    local drawSwitch = Parts.switch(STBtn,sdefault)

                    local senabled = sdefault
                    local SToggleObj = {
                        Frame = STFrame,
                        Get = function() return senabled end,
                        Set = function(val)
                            local previousState=senabled
                            senabled = val
                            local ok,err=Runtime:Try("interface",scallback,senabled)
                            if not ok then
                                senabled=previousState
                                return false,err
                            end
                            drawSwitch(senabled)
                        end
                    }
                    Runtime:Connect(STBtn.MouseButton1Click, function() SToggleObj.Set(not senabled) end)
                    return SToggleObj
                end

                local picker
                local function createPicker()
                    local active,h,s,v
                    local function part(class,parent,name,x,y,w,height,z)
                        local node = Instance.new(class)
                        node.Name = name
                        node.BorderSizePixel = 0
                        node.Position = UDim2.fromOffset(x,y)
                        node.Size = UDim2.fromOffset(w,height)
                        node.ZIndex = z
                        node.Parent = parent
                        return node
                    end
                    local panel = part("Frame",SubWindowFrame,"ColorPicker",0,0,172,210,90)
                    panel.Visible = false
                    panel.Active = true
                    pop(panel,0.96,slide)
                    Style.paint(panel,"BackgroundColor3","Sidebar")
                    Instance.new("UICorner",panel).CornerRadius = UDim.new(0,6)
                    Style.paint(Instance.new("UIStroke",panel),"Color","Border")
                    local function place()
                        if not panel.Visible then return end
                        local x = SubWindowFrame.Position.X.Offset
                        local width = SubWindowFrame.Size.X.Offset
                        local space = viewport()-width
                        local side = x>=172 and -172 or width
                        if space<172 then
                            side = 0
                        elseif x<172 and space-x<172 then
                            contain(SubWindowFrame,space-172,SubWindowFrame.Position.Y.Offset)
                        end
                        panel.Position = UDim2.fromOffset(side,0)
                    end
                    Runtime:Connect(SubWindowFrame:GetPropertyChangedSignal("Position"),place)
                    Runtime:Connect(ScreenGui:GetPropertyChangedSignal("AbsoluteSize"),place)
                    local white,black = Color3.new(1,1,1),Color3.new(0,0,0)
                    local plane = part("Frame",panel,"Saturation",12,12,148,98,91)
                    local gradient = Instance.new("UIGradient",plane)
                    local shadow = part("Frame",plane,"Value",0,0,148,98,92)
                    shadow.BackgroundColor3 = black
                    local fade = Instance.new("UIGradient",shadow)
                    fade.Rotation = 90
                    fade.Transparency = NumberSequence.new(1,0)
                    local hue = part("Frame",panel,"Hue",12,120,148,7,91)
                    hue.BackgroundColor3 = white
                    local keys = {}
                    for i=0,6 do
                        table.insert(keys,ColorSequenceKeypoint.new(i/6,Color3.fromHSV(i/6,1,1)))
                    end
                    Instance.new("UIGradient",hue).Color = ColorSequence.new(keys)
                    local dot = part("Frame",plane,"Cursor",0,0,7,7,93)
                    dot.BackgroundTransparency = 1
                    Instance.new("UICorner",dot).CornerRadius = UDim.new(1,0)
                    local ring = Instance.new("UIStroke",dot)
                    local marker = part("Frame",hue,"Cursor",0,0,4,13,93)
                    marker.BackgroundColor3 = white
                    Instance.new("UIStroke",marker).Transparency = 0.4
                    local hex = part("TextBox",panel,"Hex",12,139,148,28,91)
                    hex.ClearTextOnFocus = false
                    hex.Font,hex.TextSize = Style.Font.Control,13
                    Style.paint(hex,"BackgroundColor3","Field")
                    Style.paint(hex,"TextColor3","Text")
                    Instance.new("UICorner",hex).CornerRadius = UDim.new(0,4)
                    local rgb = part("TextButton",panel,"RGB",12,175,148,24,91)
                    rgb.Text = "RGB"
                    rgb.Font,rgb.TextSize = Style.Font.Control,12
                    rgb.AutoButtonColor = false
                    Instance.new("UICorner",rgb).CornerRadius = UDim.new(0,4)
                    local hint = part("TextLabel",panel,"RGBHint",8,123,156,48,96)
                    hint.Text = "RGB alterna as cores. Desative para editar a cor fixa."
                    hint.TextWrapped = true
                    hint.Font,hint.TextSize = Style.Font.Control,11
                    Style.paint(hint,"TextColor3","Text")
                    Style.paint(hint,"BackgroundColor3","Field")
                    Instance.new("UICorner",hint).CornerRadius = UDim.new(0,4)
                    hint.Visible = false
                    Runtime:Connect(rgb.MouseEnter,function() hint.Visible=true end)
                    Runtime:Connect(rgb.MouseLeave,function() hint.Visible=false end)
                    Runtime:Connect(rgb.MouseButton1Click,function()
                        if active then active.RGB.Set(not active.RGB.Get()) end
                    end)
                    local function refresh()
                        gradient.Color = ColorSequence.new(white,Color3.fromHSV(h,1,1))
                        plane.BackgroundColor3 = white
                        dot.Position = UDim2.new(s,-3,1-v,-3)
                        ring.Color = v>0.7 and s<0.4 and black or white
                        marker.Position = UDim2.new(h,-2,0,-3)
                        hex.Text = "#"..active.Frame.BackgroundColor3:ToHex():upper()
                    end
                    local function sync(control)
                        if active~=control then return end
                        local cycling = control.RGB.Get()
                        hex.TextEditable = not cycling
                        hex.TextTransparency = cycling and 0.3 or 0
                        Style.paint(rgb,"BackgroundColor3",cycling and "Selected" or "Field")
                        Style.paint(rgb,"TextColor3",cycling and "Accent" or "Text")
                        local hueValue,sat,value = control.Frame.BackgroundColor3:ToHSV()
                        if sat>0 then h=hueValue end
                        s,v = sat,value
                        refresh()
                    end
                    local function close()
                        active=nil
                        hint.Visible=false
                        panel.Visible=false
                        Parts.stopInteraction()
                    end
                    Runtime:Connect(SubWindowFrame:GetPropertyChangedSignal("Visible"),close)
                    Runtime:Connect(hex.FocusLost,function()
                        if active and (active.RGB.Get() or not active.Set(hex.Text)) then refresh() end
                    end)
                    local function bind(rail,height,update)
                        local hit = part("TextButton",rail,"Hit",0,(rail.Size.Y.Offset-height)/2,148,height,94)
                        hit.Text = ""
                        hit.BackgroundTransparency = 1
                        Parts.drag(hit,function(x,y)
                            if not active or active.RGB.Get() then return end
                            update(x,y)
                            active.apply(Color3.fromHSV(h,s,v))
                            refresh()
                        end,rail)
                    end
                    bind(plane,98,function(x,y) s,v=x,1-y end)
                    bind(hue,19,function(x) h=x end)
                    local cycling = {}
                    local function animate()
                        local phase = (os.clock()/6)%1
                        local color = Color3.fromHSV(phase,1,1)
                        for control in pairs(cycling) do control.paint(color) end
                        if active and cycling[active] then
                            h,s,v=phase,1,1
                            refresh()
                        end
                    end
                    local function cycle(control,enabled)
                        cycling[control] = enabled or nil
                        Runtime:SetJob("PaletteRGB",next(cycling)~=nil,game:GetService("RunService").RenderStepped,1/30,animate)
                        if enabled then animate() else control.paint(Color3.fromHex(control.Get())) end
                        sync(control)
                    end
                    return {sync=sync,cycle=cycle,close=close,open=function(control)
                        if control.locked then return end
                        if active==control then close() return end
                        active,h=control,0
                        sync(control)
                        panel.Visible=true
                        place()
                    end}
                end

                function SubGroupObj:ColorLock(toggle,colors)
                    local hint=Instance.new("TextLabel")
                    hint.Name="TeamColorHint"
                    hint.Position=UDim2.fromOffset(6,2)
                    hint.Size=UDim2.new(1,-44,0,36)
                    hint.ZIndex=96
                    hint.BorderSizePixel=0
                    hint.Font,hint.TextSize=Style.Font.Control,12
                    hint.TextWrapped=true
                    hint.Visible=false
                    Style.paint(hint,"TextColor3","Text")
                    Style.paint(hint,"BackgroundColor3","Sidebar")
                    hint.Parent=Header
                    local function hide() hint.Visible=false end
                    local function show()
                        hint.Text=toggle.Get() and "Cores manuais e RGB bloqueados. Desative Cor do time para editar."
                            or "Usa as cores dos times e bloqueia a edição manual e o RGB."
                        hint.Visible=true
                    end
                    Runtime:Connect(toggle.Frame.MouseEnter,show)
                    Runtime:Connect(toggle.Frame.MouseLeave,hide)
                    Runtime:Connect(SubWindowFrame:GetPropertyChangedSignal("Visible"),hide)
                    for _,color in ipairs(colors) do
                        Runtime:Connect(color.Frame.MouseEnter,function() if toggle.Get() then show() end end)
                        Runtime:Connect(color.Frame.MouseLeave,hide)
                    end
                    return function(value)
                        for _,color in ipairs(colors) do color.lock(value) end
                        if hint.Visible then show() end
                    end
                end

                function SubGroupObj:Color(toggle,callback)
                    picker = picker or createPicker()
                    local row = toggle.Frame
                    local label = row:FindFirstChildOfClass("TextLabel")
                    label.Size = UDim2.new(1,-94,1,0)
                    local chip = Instance.new("TextButton")
                    chip.Name = "Color"
                    chip.Text = ""
                    chip.Size = UDim2.fromOffset(18,18)
                    chip.Position = UDim2.new(1,-76,0.5,-9)
                    chip.ZIndex = 84
                    chip.AutoButtonColor = false
                    chip.Parent = row
                    Instance.new("UICorner",chip).CornerRadius = UDim.new(0,4)
                    Style.paint(Instance.new("UIStroke",chip),"Color","Border")
                    local control = {Frame=chip}
                    local fixed,enabled = "FFFFFF",false
                    control.RGB = {Frame=chip,Get=function() return enabled end,Set=function(value)
                        enabled=value==true
                        picker.cycle(control,enabled and not control.locked)
                    end}
                    function control.lock(value)
                        control.locked=value
                        if value then picker.close() end
                        chip.BackgroundTransparency=value and 0.8 or 0
                        chip.Text=value and "×" or ""
                        chip.TextSize=16
                        chip.TextColor3=Themes.Text
                        picker.cycle(control,enabled and not value)
                    end
                    function control.Get() return fixed end
                    function control.Validate(value)
                        return type(value)=="string" and value:match("^%s*#?%x%x%x%x%x%x%s*$")~=nil
                    end
                    function control.apply(color)
                        fixed=color:ToHex():upper()
                        if not enabled then control.paint(color) end
                    end
                    function control.paint(color)
                        chip.BackgroundColor3=color
                        callback(color)
                    end
                    function control.Set(value)
                        if not control.Validate(value) then return false end
                        control.apply(Color3.fromHex(value:match("%x%x%x%x%x%x")))
                        picker.sync(control)
                        return true
                    end
                    control.Set("FFFFFF")
                    Runtime:Connect(chip.MouseButton1Click,function() picker.open(control) end)
                    return control
                end

                function SubGroupObj:Input(stext, sdefaultVal, sminVal, smaxVal, scallback, sunitText)
                    local SIFrame = CreateSubElementFrame()
                    SIFrame.Size = UDim2.new(1, 0, 0, 36)

                    local SILab = Instance.new("TextLabel")
                    SILab.Text = stext
                    SILab.Position = UDim2.new(0, 10, 0, 0)
                    SILab.Size = UDim2.new(1, -110, 1, 0)
                    SILab.BackgroundTransparency = 1
                    SILab.Font = Style.Font.Control
                    SILab.TextColor3 = Themes.Text
                    SILab.TextSize = Style.Size.Body
                    SILab.TextXAlignment = Enum.TextXAlignment.Left
                    SILab.ZIndex = 83
                    SILab.Parent = SIFrame

                    local STBox = Instance.new("TextBox")
                    STBox.Size = UDim2.new(0, 90, 0, 24)
                    STBox.Position = UDim2.new(1, -100, 0.5, -12)
                    STBox.BackgroundColor3 = Themes.Field
                    STBox.Text = tostring(sdefaultVal or 50) .. (sunitText and (" " .. sunitText) or "")
                    STBox.Font = Style.Font.Title
                    Style.paint(STBox,"TextColor3","Accent")
                    STBox.TextSize = Style.Size.Detail
                    STBox.ClearTextOnFocus = false
                    STBox.ZIndex = 86
                    STBox.Parent = SIFrame
                    local STBC = Instance.new("UICorner"); STBC.CornerRadius = UDim.new(0,Style.Radius.Control); STBC.Parent = STBox
                    Parts.input(STBox)

                    local scurrentValue = tonumber(sdefaultVal) or 50

                    local function applyValue()
                        local cleanStr = STBox.Text:gsub("[^%d%.]", "")
                        local num = tonumber(cleanStr)
                        if num then
                            if sminVal then num = math.max(sminVal, num) end
                            if smaxVal then num = math.min(smaxVal, num) end
                            scurrentValue = num
                        end
                        STBox.Text = tostring(scurrentValue) .. (sunitText and (" " .. sunitText) or "")
                        Runtime:Try("interface", scallback, scurrentValue)
                    end

                    Runtime:Connect(STBox.FocusLost, function(enterPressed)
                        applyValue()
                    end)

                    local SInputObj = {
                        Frame = SIFrame,
                        Get = function() return scurrentValue end,
                        Set = function(val)
                            local num = tonumber(val) or scurrentValue
                            if sminVal then num = math.max(sminVal, num) end
                            if smaxVal then num = math.min(smaxVal, num) end
                            scurrentValue = num
                            STBox.Text = tostring(scurrentValue) .. (sunitText and (" " .. sunitText) or "")
                            Runtime:Try("interface", scallback, scurrentValue)
                        end
                    }
                    return SInputObj
                end

                function SubGroupObj:KeyboardMouseDisplay(initialTarget, onSelect)
                    local DisplayFrame = CreateSubElementFrame()
                    DisplayFrame.Size = UDim2.new(1, 0, 0, 240)
                    DisplayFrame.ClipsDescendants = true
                    DisplayFrame.ZIndex = 83

                    local StatusLab = Instance.new("TextLabel")
                    StatusLab.Text = "Alvo de Auto Click: " .. (initialTarget == "MouseButton1" and "[ Mouse Esq (M1) ]" or (initialTarget == "MouseButton2" and "[ Mouse Dir (M2) ]" or (initialTarget == "MouseButton3" and "[ Mouse Meio (M3) ]" or ("[ Tecla '" .. tostring(initialTarget) .. "' ]"))))
                    StatusLab.Size = UDim2.new(1, -20, 0, 20)
                    StatusLab.Position = UDim2.new(0, 10, 0, 4)
                    StatusLab.BackgroundTransparency = 1
                    StatusLab.Font = Style.Font.Title
                    Style.paint(StatusLab,"TextColor3","Accent")
                    StatusLab.TextSize = Style.Size.Detail
                    StatusLab.TextXAlignment = Enum.TextXAlignment.Left
                    StatusLab.ZIndex = 84
                    StatusLab.Parent = DisplayFrame

                    local Container = Instance.new("Frame")
                    Container.Size = UDim2.new(1, -20, 0, 205)
                    Container.Position = UDim2.new(0, 10, 0, 28)
                    Container.BackgroundTransparency = 1
                    Container.ZIndex = 84
                    Container.Parent = DisplayFrame

                    -- MOUSE INTERATIVO (Inspirado no visual roxo enviado pelo usuário)
                    local MouseFrame = Instance.new("Frame")
                    MouseFrame.Size = UDim2.new(1,0,0,42)
                    MouseFrame.Position = UDim2.fromOffset(0,4)
                    MouseFrame.BackgroundTransparency = 1
                    MouseFrame.ZIndex = 84
                    MouseFrame.Parent = Container
                    local MFC = Instance.new("UICorner"); MFC.CornerRadius = UDim.new(0, 24); MFC.Parent = MouseFrame


                    -- Botão Mouse Esquerdo (M1)
                    local M1Btn = Instance.new("TextButton")
                    M1Btn.Size = UDim2.new(1/3,-4,1,0)
                    M1Btn.Position = UDim2.new(0/3,2,0,0)
                    Style.paint(M1Btn,"BackgroundColor3","Selected")
                    M1Btn.Text = "M1\n(Esq)"
                    M1Btn.Font = Style.Font.Control
                    M1Btn.TextColor3 = Themes.White
                    M1Btn.TextSize = Style.Size.Detail
                    M1Btn.ZIndex = 85
                    M1Btn.Parent = MouseFrame
                    local M1C = Instance.new("UICorner"); M1C.CornerRadius = UDim.new(0,Style.Radius.Control); M1C.Parent = M1Btn

                    -- Botão Mouse Direito (M2)
                    local M2Btn = Instance.new("TextButton")
                    M2Btn.Size = UDim2.new(1/3,-4,1,0)
                    M2Btn.Position = UDim2.new(2/3,2,0,0)
                    Style.paint(M2Btn,"BackgroundColor3","Selected")
                    M2Btn.Text = "M2\n(Dir)"
                    M2Btn.Font = Style.Font.Control
                    M2Btn.TextColor3 = Themes.White
                    M2Btn.TextSize = Style.Size.Detail
                    M2Btn.ZIndex = 85
                    M2Btn.Parent = MouseFrame
                    local M2C = Instance.new("UICorner"); M2C.CornerRadius = UDim.new(0,Style.Radius.Control); M2C.Parent = M2Btn

                    -- Scroll / M3 (Meio)
                    local M3Btn = Instance.new("TextButton")
                    M3Btn.Size = UDim2.new(1/3,-4,1,0)
                    M3Btn.Position = UDim2.new(1/3,2,0,0)
                    Style.paint(M3Btn,"BackgroundColor3","Selected")
                    M3Btn.Text = "M3"
                    M3Btn.Font = Style.Font.Control
                    M3Btn.TextColor3 = Themes.White
                    M3Btn.TextSize = Style.Size.Detail
                    M3Btn.ZIndex = 86
                    M3Btn.Parent = MouseFrame
                    local M3C = Instance.new("UICorner"); M3C.CornerRadius = UDim.new(0,Style.Radius.Control); M3C.Parent = M3Btn

                    -- TECLADO INTERATIVO (Inspirado nas imagens enviadas pelo usuário)
                    local KBFrame = Instance.new("Frame")
                    KBFrame.Size = UDim2.new(1,0,1,-56)
                    KBFrame.Position = UDim2.fromOffset(0,56)
                    KBFrame.BackgroundColor3 = Themes.Background
                    KBFrame.ZIndex = 84
                    KBFrame.Parent = Container
                    local KBC = Instance.new("UICorner"); KBC.CornerRadius = UDim.new(0,Style.Radius.Panel); KBC.Parent = KBFrame
                    local KBS = Instance.new("UIStroke"); KBS.Color = Themes.Border; KBS.Thickness = 1; KBS.Parent = KBFrame

                    local rows = {
                        {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"},
                        {"Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P"},
                        {"A", "S", "D", "F", "G", "H", "J", "K", "L"},
                        {"Z", "X", "C", "V", "B", "N", "M"},
                        {"Space"}
                    }

                    local keys = {MouseButton1=M1Btn,MouseButton2=M2Btn,MouseButton3=M3Btn}
                    local function paintKeys(selected)
                        for name,key in pairs(keys) do
                            Style.paint(key,"BackgroundColor3",name==selected and "Selected" or "Field")
                            Style.paint(key,"TextColor3",name==selected and "Accent" or "TextDim")
                        end
                    end
                    local currentTarget=initialTarget
                    local function updateSelection(tgtName, displayLabelText)
                        currentTarget=tgtName
                        paintKeys(tgtName)
                        StatusLab.Text = "Alvo de Auto Click: " .. displayLabelText
                        Runtime:Try("interface", onSelect, tgtName)
                    end

                    Runtime:Connect(M1Btn.MouseButton1Click, function() updateSelection("MouseButton1", "[ Mouse Esq (M1) ]") end)
                    Runtime:Connect(M2Btn.MouseButton1Click, function() updateSelection("MouseButton2", "[ Mouse Dir (M2) ]") end)
                    Runtime:Connect(M3Btn.MouseButton1Click, function() updateSelection("MouseButton3", "[ Mouse Meio (M3) ]") end)

                    local posY = 8
                    for _, rowKeys in ipairs(rows) do
                        local keyHeight = 23

                        local RowContainer = Instance.new("Frame")
                        RowContainer.Size = UDim2.new(1, -12, 0, keyHeight)
                        RowContainer.Position = UDim2.new(0, 6, 0, posY)
                        RowContainer.BackgroundTransparency = 1
                        RowContainer.ZIndex = 85
                        RowContainer.Parent = KBFrame

                        local UILL = Instance.new("UIListLayout")
                        UILL.FillDirection = Enum.FillDirection.Horizontal
                        UILL.HorizontalAlignment = Enum.HorizontalAlignment.Center
                        UILL.Padding = UDim.new(0, 3)
                        UILL.Parent = RowContainer

                        for _, kName in ipairs(rowKeys) do
                            local KBtn = Instance.new("TextButton")
                            KBtn.Size = UDim2.new(kName == "Space" and 0.6 or 0.1, -3, 0, keyHeight)
                            KBtn.BackgroundColor3 = Themes.Field
                            KBtn.Text = kName
                            KBtn.Font = Style.Font.Control
                            KBtn.TextColor3 = Themes.Text
                            KBtn.TextSize = Style.Size.Micro
                            KBtn.ZIndex = 86
                            KBtn.Parent = RowContainer
                            keys[kName] = KBtn
                            local KC = Instance.new("UICorner"); KC.CornerRadius = UDim.new(0, 4); KC.Parent = KBtn

                            Runtime:Connect(KBtn.MouseButton1Click, function()
                                updateSelection(kName, "[ Tecla '" .. kName .. "' ]")
                            end)
                        end

                        posY = posY + keyHeight + 4
                    end

                    paintKeys(initialTarget)
                    local control={
                        Frame=DisplayFrame,
                        Get=function() return currentTarget end,
                        Validate=function(value) return type(value)=="string" and Runtime:Key(value)~=nil end,
                        Set=function(value)
                            local key=Runtime:Key(value)
                            assert(key,"Alvo de clique inválido")
                            updateSelection(key.Name,"[ "..key.Name.." ]")
                        end
                    }
                    ConfigManager:Register("autoClickTarget",control)
                    return control
                end

                function SubGroupObj:Slider(...)
                    return Parts.slider(CreateSubElementFrame(),...)
                end

                function SubGroupObj:Dropdown(stext, soptions, sdefault, scallback)
                    local SDFrame = CreateSubElementFrame()
                    SDFrame.Size = UDim2.new(1, 0, 0, 32)
                    SDFrame.ClipsDescendants = true
                    SDFrame.ZIndex = 83

                    local SDLab = Instance.new("TextLabel")
                    SDLab.Text = stext
                    SDLab.Size = UDim2.new(0, 116, 0, 32)
                    SDLab.Position = UDim2.new(0, 8, 0, 0)
                    SDLab.BackgroundTransparency = 1
                    SDLab.Font = Style.Font.Control
                    SDLab.TextColor3 = Themes.Text
                    SDLab.TextSize = Style.Size.Detail
                    SDLab.TextWrapped = true
                    SDLab.TextXAlignment = Enum.TextXAlignment.Left
                    SDLab.ZIndex = 84
                    SDLab.Parent = SDFrame

                    local scurrentOption = sdefault or soptions[1] or "..."

                    local SDropBtn = Instance.new("TextButton")
                    SDropBtn.Size = UDim2.new(1, -132, 0, 24)
                    SDropBtn.Position = UDim2.fromOffset(126,4)
                    SDropBtn.BackgroundColor3 = Themes.Field
                    SDropBtn.Text = "   " .. tostring(scurrentOption)
                    SDropBtn.Font = Style.Font.Body
                    SDropBtn.TextSize = Style.Size.Detail
                    SDropBtn.TextColor3 = Themes.TextDim
                    SDropBtn.TextXAlignment = Enum.TextXAlignment.Left
                    SDropBtn.ZIndex = 84
                    fitDropdown(SDropBtn)
                    SDropBtn.Parent = SDFrame
                    local SDC = Instance.new("UICorner"); SDC.CornerRadius = UDim.new(0, 4); SDC.Parent = SDropBtn


                    local SListFrame = Instance.new("ScrollingFrame")
                    SListFrame.Size = UDim2.new(1, -20, 0, 100)
                    SListFrame.Position = UDim2.new(0, 10, 0, 32)
                    SListFrame.BackgroundColor3 = Themes.Field
                    SListFrame.BorderSizePixel = 0
                    SListFrame.ScrollBarThickness = 2
                    SListFrame.Visible = false
                    SListFrame.ZIndex = 86
                    SListFrame.Parent = SDFrame
                    local SLC = Instance.new("UICorner"); SLC.CornerRadius = UDim.new(0, 4); SLC.Parent = SListFrame
                    local SLPad = Instance.new("UIPadding"); SLPad.PaddingTop = UDim.new(0, 5); SLPad.PaddingLeft = UDim.new(0, 5); SLPad.Parent = SListFrame
                    local SLLayout = Instance.new("UIListLayout"); SLLayout.Padding = UDim.new(0, 2); SLLayout.SortOrder = Enum.SortOrder.LayoutOrder; SLLayout.Parent = SListFrame
                    watchList(SListFrame,SLLayout)
                    local decorate = Parts.dropdown(SDropBtn,SListFrame,function() return scurrentOption end)

                    local sIsOpen = false
                    local SubDropdownObj = {}

                    function SubDropdownObj:Refresh(snewOptions)
                        soptions = snewOptions
                        for _, child in pairs(SListFrame:GetChildren()) do
                            if child:IsA("TextButton") then child:Destroy() end
                        end
                        for _, opt in pairs(soptions) do
                            local OptBtn = Instance.new("TextButton")
                            OptBtn.Size = UDim2.new(1, -10, 0, 24)
                            OptBtn.BackgroundTransparency = 1
                            OptBtn.Text = tostring(opt)
                            OptBtn.TextColor3 = Themes.TextDim
                            OptBtn.Font = Style.Font.Body
                            OptBtn.TextSize = Style.Size.Detail
                            OptBtn.TextXAlignment = Enum.TextXAlignment.Left
                            OptBtn.ZIndex = 87
                            OptBtn.TextTruncate = Enum.TextTruncate.AtEnd
                            OptBtn.Parent = SListFrame
                            decorate(OptBtn)

                            Runtime:Connect(OptBtn.MouseButton1Click, function()
                                scurrentOption = opt
                                SDropBtn.Text = "   " .. tostring(opt)
                                Runtime:Try("interface", scallback, opt)
                                sIsOpen = false
                                SListFrame.Visible = false
                                SDFrame.Size = UDim2.new(1,0,0,32)
                            end)
                        end
                        SListFrame.CanvasSize = UDim2.new(0, 0, 0, SLLayout.AbsoluteContentSize.Y + 10)
                    end

                    Runtime:Connect(SDropBtn.MouseButton1Click, function()
                        sIsOpen = not sIsOpen
                        if sIsOpen then
                            SListFrame.Visible = true
                            SDFrame.Size = UDim2.new(1,0,0,136)
                        else
                            SListFrame.Visible = false
                            SDFrame.Size = UDim2.new(1,0,0,32)
                        end
                    end)

                    SubDropdownObj.Get = function() return scurrentOption end
                    SubDropdownObj.Set = function(val)
                        scurrentOption = val
                        SDropBtn.Text = "   " .. tostring(val)
                        Runtime:Try("interface", scallback, val)
                    end

                    SubDropdownObj:Refresh(soptions)
                    return SubDropdownObj
                end

                function SubGroupObj:InteractiveList(text, getOptionsFunc, onAdd, onRemove)
                    return multiSelect(CreateSubElementFrame(),text,getOptionsFunc,onAdd,onRemove).Frame
                end

                return SubWindowFrame, SubGroupObj
            end

            local function FormatKeyName(key)
                local name = type(key) == "string" and key or key.Name
                local short = {
                    Unbound="—", MouseButton1="M1", MouseButton2="M2", MouseButton3="M3",
                    LeftControl="L Ctrl", RightControl="R Ctrl", LeftShift="L Shift",
                    RightShift="R Shift", LeftAlt="L Alt", RightAlt="R Alt",
                }
                return short[name] or name
            end

            function GroupObj:Toggle(text, default, callback, subConfigCallback, extraBtnText, extraBtnCallback, extraBtn2Text, extraBtn2Callback)
                local TFrame = CreateElementFrame(text)
                local hasSub = type(subConfigCallback) == "function"
                local hasExtra = extraBtnText and type(extraBtnCallback) == "function"
                local hasExtra2 = extraBtn2Text and type(extraBtn2Callback) == "function"
                
                local rightOffset = 50
                if hasSub then rightOffset = 78 end

                local TLab = Instance.new("TextLabel")
                Style.caption(TLab,text)
                TLab.Position = UDim2.new(0, 10, 0, 0)
                TLab.BackgroundTransparency = 1
                TLab.Font = Style.Font.Control
                TLab.TextColor3 = Themes.Text
                TLab.TextSize = Style.Size.Caption
                TLab.TextWrapped = true
                TLab.TextXAlignment = Enum.TextXAlignment.Left
                TLab.Parent = TFrame
                
                local actions = hasExtra or hasExtra2

                if hasExtra then
                    local ExtraBtn = Instance.new("TextButton")
                    ExtraBtn.Size = UDim2.new(0, 72, 0, 24)
                    ExtraBtn.Position = UDim2.new(1, -78, 0, 28)
                    Style.paint(ExtraBtn,"BackgroundColor3","Field")
                    Style.caption(ExtraBtn,extraBtnText)
                    ExtraBtn.Font = Style.Font.Control
                    ExtraBtn.TextColor3 = Themes.White
                    ExtraBtn.TextSize = Style.Size.Caption
                    ExtraBtn.ZIndex = 86
                    ExtraBtn.Parent = TFrame
                    Parts.feedback(ExtraBtn,"action")
                    local EBC = Instance.new("UICorner"); EBC.CornerRadius = UDim.new(0,Style.Radius.Control); EBC.Parent = ExtraBtn

                    Runtime:Connect(ExtraBtn.MouseButton1Click, function()
                        Runtime:Try("interface", extraBtnCallback)
                    end)
                end

                if hasExtra2 then
                    local ExtraBtn2 = Instance.new("TextButton")
                    ExtraBtn2.Size = UDim2.new(0, 84, 0, 24)
                    ExtraBtn2.Position = UDim2.new(1, -168, 0, 28)
                    ExtraBtn2.BackgroundColor3 = Themes.Field
                    Style.caption(ExtraBtn2,extraBtn2Text)
                    ExtraBtn2.Font = Style.Font.Control
                    Style.paint(ExtraBtn2,"TextColor3","Text")
                    ExtraBtn2.TextSize = Style.Size.Caption
                    ExtraBtn2.ZIndex = 86
                    ExtraBtn2.Parent = TFrame
                    Parts.feedback(ExtraBtn2)
                    local EBC2 = Instance.new("UICorner"); EBC2.CornerRadius = UDim.new(0,Style.Radius.Control); EBC2.Parent = ExtraBtn2

                    Runtime:Connect(ExtraBtn2.MouseButton1Click, function()
                        Runtime:Try("interface", extraBtn2Callback, ExtraBtn2)
                    end)
                end

                TFrame.Size = UDim2.new(1,0,0,actions and 56 or 28)
                TLab.Size = UDim2.new(1,-(rightOffset + 16),0,28)

                local TBtn = Instance.new("TextButton")
                TBtn.Size = UDim2.new(0, 34, 0, 24)
                TBtn.Position = UDim2.new(1, -38, 0, 2)
                TBtn.Text = ""
                TBtn.ZIndex = 86
                TBtn.Parent = TFrame
                
                local drawSwitch = Parts.switch(TBtn,default)

                local enabled = default
                local GearBtn
                local subWindowFrame = nil

                if hasSub then
                    GearBtn = Instance.new("ImageButton")
                    GearBtn.Size = UDim2.new(0, 24, 0, 24)
                    GearBtn.Position = UDim2.new(1, -66, 0, 2)
                    GearBtn.BackgroundTransparency = 1
                    GearBtn.ZIndex = 86
                    GearBtn.Parent = TFrame
                    Parts.more(GearBtn)

                    -- Criar o Hub Secundário (Sub-Hub)
                    local subFrame, subGroupObj = CreateSubWindow("Configurações - " .. text)
                    subWindowFrame = subFrame

                    -- Executar callback para popular o Sub-Hub
                    assert(Runtime:Try("construção da interface",subConfigCallback,subGroupObj))

                    -- Evento de clique na Engrenagem (Sempre acessível!)
                    Runtime:Connect(GearBtn.MouseButton1Click, function()
                        showDialog(subWindowFrame)
                    end)
                end
                
                local ToggleObj = {
                    Frame = TFrame,
                    Get = function() return enabled end,
                    Set = function(val)
                        local previousState=enabled
                        enabled = val
                        local ok,err=Runtime:Try("interface", callback, enabled)
                        if not ok then
                            enabled=previousState
                            return false,err
                        end
                        if favoriteViews[text] then favoriteViews[text](enabled) end
                        drawSwitch(enabled)
                        
                    end
                }

                Runtime:Connect(TBtn.MouseButton1Click, function()
                    ToggleObj.Set(not enabled)
                end)

                getgenv().RegisteredSockets = getgenv().RegisteredSockets or {}
                getgenv().RegisteredSockets[text] = {
                    type = "Toggle",
                    text = text,
                    get = function() return ToggleObj.Get() end,
                    set = function(v) ToggleObj.Set(v) end,
                    extraBtnText = extraBtnText,
                    extraBtnCallback = extraBtnCallback,
                    extraBtn2Text = extraBtn2Text,
                    extraBtn2Callback = extraBtn2Callback
                }

                return ToggleObj
            end

            function GroupObj:ToggleKeybind(text, defaultState, defaultKey, toggleCallback, keybindCallback, subConfigCallback)
                local TFrame = CreateElementFrame(text)
                local hasSub = type(subConfigCallback) == "function"
                
                local rightOffset = hasSub and 118 or 94
                -- Keep right-click on the label separate from the binding field.
                TFrame.FavoriteTarget.Size = UDim2.new(1,-rightOffset,1,0)
                local TLab = Instance.new("TextLabel")
                Style.caption(TLab,text)
                TLab.Position = UDim2.new(0, 10, 0, 0)
                TLab.Size = UDim2.new(1, -(rightOffset + 16), 1, 0)
                TFrame.Size = UDim2.new(1,0,0,30)
                TLab.BackgroundTransparency = 1
                TLab.Font = Style.Font.Control
                TLab.TextColor3 = Themes.Text
                TLab.TextSize = Style.Size.Caption
                TLab.TextWrapped = true
                TLab.TextXAlignment = Enum.TextXAlignment.Left
                TLab.Parent = TFrame
                
                local KeyBtn = Instance.new("TextButton")
                KeyBtn.Size = UDim2.new(0, 48, 0, 24)
                KeyBtn.TextTruncate = Enum.TextTruncate.AtEnd
                KeyBtn.Position = UDim2.new(1, -rightOffset, 0.5, -12)
                Style.paint(KeyBtn,"BackgroundColor3","Field")
                local currentKey = defaultKey or Enum.KeyCode.E
                KeyBtn.Text = FormatKeyName(currentKey)
                KeyBtn.Font = Style.Font.Control
                Style.paint(KeyBtn,"TextColor3","Text")
                KeyBtn.TextSize = Style.Size.Caption
                KeyBtn.ZIndex = 86
                KeyBtn.Parent = TFrame
                Parts.feedback(KeyBtn,"key")
                local KBC = Instance.new("UICorner"); KBC.CornerRadius = UDim.new(0,Style.Radius.Control); KBC.Parent = KeyBtn

                Parts.bind(KeyBtn,function(key)
                    currentKey = key
                    KeyBtn.Text = FormatKeyName(key)
                    Runtime:Try("interface",keybindCallback,key)
                end)

                local TBtn = Instance.new("TextButton")
                TBtn.Size = UDim2.new(0, 34, 0, 24)
                TBtn.Position = UDim2.new(1, -38, 0.5, -12)
                TBtn.Text = ""
                TBtn.ZIndex = 86
                TBtn.Parent = TFrame
                
                local drawSwitch = Parts.switch(TBtn,defaultState)

                local enabled = defaultState
                local GearBtn = nil
                local subWindowFrame = nil

                if hasSub then
                    GearBtn = Instance.new("ImageButton")
                    GearBtn.Size = UDim2.new(0, 24, 0, 24)
                    GearBtn.Position = UDim2.new(1, -66, 0.5, -12)
                    GearBtn.BackgroundTransparency = 1
                    GearBtn.ZIndex = 86
                    GearBtn.Parent = TFrame
                    Parts.more(GearBtn)

                    local subFrame, subGroupObj = CreateSubWindow("Configurações - " .. text)
                    subWindowFrame = subFrame

                    Runtime:Connect(GearBtn.MouseButton1Click, function()
                        showDialog(subWindowFrame)
                    end)

                    assert(Runtime:Try("construção da interface",subConfigCallback,subGroupObj))
                end

                local ToggleObj = {
                    Frame = TFrame,
                    Get = function() return enabled end,
                    GetKey = function() return currentKey end,
                    Set = function(val)
                        local previousState=enabled
                        enabled = val
                        local ok,err=Runtime:Try("interface", toggleCallback, enabled)
                        if not ok then
                            enabled=previousState
                            return false,err
                        end
                        if favoriteViews[text] then favoriteViews[text](enabled) end
                        drawSwitch(enabled)
                    end,
                    SetKey = function(key)
                        currentKey = key
                        KeyBtn.Text = FormatKeyName(currentKey)
                        Runtime:Try("interface", keybindCallback, currentKey)
                    end
                }

                Runtime:Connect(TBtn.MouseButton1Click, function()
                    ToggleObj.Set(not enabled)
                end)

                getgenv().RegisteredSockets = getgenv().RegisteredSockets or {}
                getgenv().RegisteredSockets[text] = {
                    type = "Toggle",
                    text = text,
                    get = function() return ToggleObj.Get() end,
                    set = function(v) ToggleObj.Set(v) end
                }

                return ToggleObj
            end
            
            function GroupObj:Slider(...)
                return Parts.slider(CreateElementFrame(),...)
            end

            function GroupObj:Input(text, defaultVal, minVal, maxVal, callback, unitText)
                local IFrame = CreateElementFrame()
                IFrame.Size = UDim2.new(1, 0, 0, 36)

                local ILab = Instance.new("TextLabel")
                ILab.Text = text
                ILab.Position = UDim2.new(0, 10, 0, 0)
                ILab.Size = UDim2.new(1, -110, 1, 0)
                ILab.BackgroundTransparency = 1
                ILab.Font = Style.Font.Control
                ILab.TextColor3 = Themes.Text
                ILab.TextSize = Style.Size.Caption
                ILab.TextWrapped = true
                ILab.TextXAlignment = Enum.TextXAlignment.Left
                ILab.Parent = IFrame

                local TBox = Instance.new("TextBox")
                TBox.Size = UDim2.new(0, 90, 0, 24)
                TBox.Position = UDim2.new(1, -100, 0.5, -12)
                TBox.BackgroundColor3 = Themes.Field
                TBox.Text = tostring(defaultVal or 50) .. (unitText and (" " .. unitText) or "")
                TBox.Font = Style.Font.Control
                Style.paint(TBox,"TextColor3","Accent")
                TBox.TextSize = Style.Size.Detail
                TBox.ClearTextOnFocus = false
                TBox.ZIndex = 86
                TBox.Parent = IFrame
                local TBC = Instance.new("UICorner"); TBC.CornerRadius = UDim.new(0,Style.Radius.Control); TBC.Parent = TBox
                Parts.input(TBox)

                local currentValue = tonumber(defaultVal) or 50

                local function applyValue()
                    local cleanStr = TBox.Text:gsub("[^%d%.]", "")
                    local num = tonumber(cleanStr)
                    if num then
                        if minVal then num = math.max(minVal, num) end
                        if maxVal then num = math.min(maxVal, num) end
                        currentValue = num
                    end
                    TBox.Text = tostring(currentValue) .. (unitText and (" " .. unitText) or "")
                    Runtime:Try("interface", callback, currentValue)
                end

                Runtime:Connect(TBox.FocusLost, function(enterPressed)
                    applyValue()
                end)

                local InputObj = {
                    Frame = IFrame,
                    Get = function() return currentValue end,
                    Set = function(val)
                        local num = tonumber(val) or currentValue
                        if minVal then num = math.max(minVal, num) end
                        if maxVal then num = math.min(maxVal, num) end
                        currentValue = num
                        TBox.Text = tostring(currentValue) .. (unitText and (" " .. unitText) or "")
                        Runtime:Try("interface", callback, currentValue)
                    end
                }
                return InputObj
            end
            
            function GroupObj:ProfilePicker()
                local row = CreateElementFrame()
                row.Name,row.Size = "SavePanel",UDim2.new(1,0,0,30)
                local function element(kind,parent,name,title,x,y,w,h)
                    local item=Instance.new(kind)
                    item.Name,item.Text=name,title
                    item.Position,item.Size=UDim2.fromOffset(x,y),UDim2.new(w, -6,0,h)
                    item.BorderSizePixel,item.Font,item.TextSize=0,Style.Font.Control,Style.Size.Body
                    Style.paint(item,"BackgroundColor3","Field")
                    Style.paint(item,"TextColor3","Text")
                    if kind~="TextBox" then item.TextTruncate=Enum.TextTruncate.AtEnd end
                    Instance.new("UICorner",item).CornerRadius=UDim.new(0,Style.Radius.Control)
                    item.Parent=parent
                    return item
                end
                local open=element("TextButton",row,"Open","Saves",3,2,1,26)
                local editor=panel(row,"Editor",Themes.Sidebar,6)
                editor.Position,editor.Size,editor.Visible=UDim2.fromOffset(0,32),UDim2.new(1,0,0,208),false
                local name=element("TextBox",editor,"ProfileName","",3,4,1,26)
                name.PlaceholderText,name.ClearTextOnFocus="Nome do save",false
                local save=element("TextButton",editor,"Save","Salvar",3,34,0.5,26)
                local load=element("TextButton",editor,"Load","Carregar",3,34,0.5,26)
                load.Position=UDim2.new(0.5,3,0,34)
                local status=element("TextLabel",editor,"Status","",3,62,1,21)
                status.BackgroundTransparency=1
                local list=Instance.new("ScrollingFrame")
                list.Name,list.BackgroundTransparency,list.BorderSizePixel="Profiles",1,0
                list.Position,list.Size=UDim2.fromOffset(0,85),UDim2.new(1,0,0,90)
                list.ScrollBarThickness,list.Parent=4,editor
                Style.paint(list,"ScrollBarImageColor3","Accent")
                local remove=element("TextButton",editor,"Delete","Excluir",3,178,1,26)
                Style.paint(remove,"TextColor3","Danger")
                Style.paint(remove,"BackgroundColor3","DangerSurface")
                local confirm,deleting,timeout
                local function reset()
                    if deleting then status.Text="" end
                    Runtime:Cancel(timeout)
                    confirm,deleting,timeout=nil,nil,nil
                    remove.Text="Excluir"
                    save.Text="Salvar"
                end
                local names,buttons={},{}
                list.CanvasPosition=Vector2.new(0,0)
                local function render()
                    local top=math.max(0,math.floor(list.CanvasPosition.Y/29))
                    for slot=1,5 do
                        local value=names[top+slot]
                        local button=buttons[slot]
                        if value and not button then
                            button=element("TextButton",list,"Profile",value,2,0,1,26)
                            buttons[slot]=button
                            Runtime:Connect(button.MouseButton1Click,function()
                                if not button.Visible then return end
                                name.Text=button.Text
                                reset()
                                status.Text="Selecionado"
                            end)
                        end
                        if button then
                            button.Visible=value~=nil
                            if value then
                                button.Position=UDim2.fromOffset(2,(top+slot-1)*29)
                                button.Text=value
                            else
                                button.Text=""
                            end
                        end
                    end
                end
                Runtime:Connect(list:GetPropertyChangedSignal("CanvasPosition"),render)
                local function updateList(offset)
                    local height=#names*29
                    list.CanvasSize=UDim2.fromOffset(0,height)
                    list.CanvasPosition=Vector2.new(0,math.clamp(offset,0,math.max(0,height-list.Size.Y.Offset)))
                    render()
                end
                local function refresh()
                    local reason
                    names,reason=ConfigManager:Profiles()
                    updateList(0)
                    status.Text=reason or (#names==0 and "Nenhum save" or "Escolha um save")
                end
                Runtime:Connect(name:GetPropertyChangedSignal("Text"),reset)
                Runtime:Connect(open.MouseButton1Click,function()
                    reset()
                    editor.Visible=not editor.Visible
                    row.Size=UDim2.new(1,0,0,editor.Visible and 242 or 30)
                    if editor.Visible then refresh() end
                end)
                local function run(writing)
                    local ok,message,duplicate=ConfigManager:Profile(name.Text,writing,confirm==name.Text)
                    reset()
                    if duplicate then confirm=name.Text; save.Text="Substituir" end
                    if ok and writing then refresh() end
                    status.Text=tostring(message)
                    Style.paint(status,"TextColor3",ok and "Accent" or "TextDim")
                end
                Runtime:Connect(remove.MouseButton1Click,function()
                    local ok,message,pending,absent=ConfigManager:DeleteProfile(name.Text,deleting)
                    reset()
                    if pending then
                        deleting=pending
                        remove.Text="Confirmar exclusão"
                        timeout=Runtime:Delay(6,reset)
                    elseif absent then
                        local index=table.find(names,absent)
                        if index then table.remove(names,index) else refresh() end
                        name.Text=""
                        updateList(list.CanvasPosition.Y)
                    end
                    status.Text=message
                    Style.paint(status,"TextColor3",ok and "Accent" or "Danger")
                end)
                Runtime:Connect(save.MouseButton1Click,function() run(true) end)
                Runtime:Connect(load.MouseButton1Click,function() run(false) end)
            end

            function GroupObj:Credits()
                local row = CreateElementFrame()
                row.Name,row.Size = "DiscordCredits",UDim2.new(1,0,0,62)
                local avatar = Instance.new("ImageLabel")
                avatar.Name,avatar.Size,avatar.Position = "Avatar",UDim2.fromOffset(42,42),UDim2.fromOffset(5,10)
                avatar.BorderSizePixel,avatar.Image = 0,""
                Style.paint(avatar,"BackgroundColor3","Field")
                Instance.new("UICorner",avatar).CornerRadius = UDim.new(1,0)
                avatar.Parent = row
                local function line(name,value,y,size,color)
                    local item = label(row,name,value,size,Themes[color])
                    item.Position,item.Size = UDim2.fromOffset(56,y),UDim2.new(1,-60,0,18)
                    Style.paint(item,"TextColor3",color)
                    return item
                end
                line("Title","Créditos · Discord",3,11,"Accent")
                local display = line("Display","Libra",21,14,"Text")
                local handle = line("Handle","@libra_32",40,12,"TextDim")
                local initial = label(avatar,"Initial","L",18,Themes.Accent)
                initial.Size,initial.TextXAlignment = UDim2.fromScale(1,1),Enum.TextXAlignment.Center
                Runtime:Connect(avatar:GetPropertyChangedSignal("IsLoaded"),function()
                    initial.Visible = not avatar.IsLoaded or avatar.Image==""
                end)
                return avatar,display,handle,initial
            end

            function GroupObj:Button(text, callback)
                local BFrame = CreateElementFrame()
                local Btn = Instance.new("TextButton")
                Style.caption(Btn,text)
                Btn.Size = UDim2.new(1, -4, 1, -4)
                Btn.Position = UDim2.fromOffset(2,2)
                Btn.BackgroundColor3 = Themes.Field
                local corner = Instance.new("UICorner")
                corner.CornerRadius = UDim.new(0,Style.Radius.Control)
                corner.Parent = Btn
                Btn.Font = Style.Font.Control
                Btn.TextColor3 = Themes.Text
                Btn.TextSize = Style.Size.Body
                Btn.Parent = BFrame
                Parts.feedback(Btn,"action")
                Runtime:Connect(Btn.MouseButton1Click, callback)
                return BFrame
            end

            function GroupObj:ActionButton(text, btnText, callback, canFavorite, subConfigCallback)
                local AFrame = CreateElementFrame()
                local hasSub = type(subConfigCallback) == "function"
                
                local rightOffset = 85
                if hasSub then rightOffset = 110 end

                local TLab = Instance.new("TextLabel")
                Style.caption(TLab,text)
                TLab.Position = UDim2.new(0, 10, 0, 0)
                TLab.Size = UDim2.new(1, -(rightOffset + 10), 1, 0)
                TLab.BackgroundTransparency = 1
                TLab.Font = Style.Font.Control
                TLab.TextColor3 = Themes.Text
                TLab.TextSize = Style.Size.Caption
                TLab.TextWrapped = true
                TLab.TextXAlignment = Enum.TextXAlignment.Left
                TLab.Parent = AFrame
                
                local ActionBtn = Instance.new("TextButton")
                ActionBtn.Size = UDim2.fromOffset(75,24)
                ActionBtn.Position = UDim2.new(1, -(hasSub and 110 or 85), 0.5, -12)
                Style.paint(ActionBtn,"BackgroundColor3","Field")
                Style.caption(ActionBtn,btnText or "Abrir")
                ActionBtn.Font = Style.Font.Control
                ActionBtn.TextColor3 = Themes.White
                ActionBtn.TextSize = Style.Size.Detail
                ActionBtn.ZIndex = 86
                ActionBtn.Parent = AFrame
                Parts.feedback(ActionBtn,"action")
                local ABC = Instance.new("UICorner"); ABC.CornerRadius = UDim.new(0,Style.Radius.Control); ABC.Parent = ActionBtn

                Runtime:Connect(ActionBtn.MouseButton1Click, function()
                    Runtime:Try("interface", callback)
                end)

                if hasSub then
                    local GearBtn = Instance.new("ImageButton")
                    GearBtn.Size = UDim2.new(0, 24, 0, 24)
                    GearBtn.Position = UDim2.new(1, -32, 0.5, -12)
                    GearBtn.BackgroundTransparency = 1
                    GearBtn.ZIndex = 86
                    GearBtn.Parent = AFrame
                    Parts.more(GearBtn)

                    local subFrame, subGroupObj = CreateSubWindow("Configurações - " .. text)
                    Runtime:Connect(GearBtn.MouseButton1Click, function()
                        showDialog(subFrame)
                    end)

                    assert(Runtime:Try("construção da interface",subConfigCallback,subGroupObj))
                end
                
                return AFrame
            end

            function GroupObj:Bind(text, defaultKey, callback)
                local BFrame = CreateElementFrame()
                
                local TLab = Instance.new("TextLabel")
                Style.caption(TLab,text)
                TLab.Size = UDim2.new(1, -100, 1, 0)
                TLab.Position = UDim2.new(0, 10, 0, 0)
                TLab.BackgroundTransparency = 1
                TLab.Font = Style.Font.Control
                TLab.TextColor3 = Themes.Text
                TLab.TextSize = Style.Size.Caption
                TLab.TextWrapped = true
                TLab.TextXAlignment = Enum.TextXAlignment.Left
                TLab.Parent = BFrame

                local BindBtn = Instance.new("TextButton")
                local currentKey = defaultKey or Enum.KeyCode.E
                BindBtn.Text = FormatKeyName(currentKey)
                BindBtn.Size = UDim2.new(0, 80, 0, 26)
                BindBtn.Position = UDim2.new(1, -90, 0.5, -13)
                Style.paint(BindBtn,"BackgroundColor3","Field")
                BindBtn.TextTruncate = Enum.TextTruncate.AtEnd
                BindBtn.Font = Style.Font.Control
                Style.paint(BindBtn,"TextColor3","Text")
                BindBtn.TextSize = Style.Size.Detail
                BindBtn.Parent = BFrame
                Parts.feedback(BindBtn,"key")
                local BBC = Instance.new("UICorner"); BBC.CornerRadius = UDim.new(0, 4); BBC.Parent = BindBtn
                
                ConfigManager.ShowCursorKey = function(key)
                    currentKey = key
                    BindBtn.Text = FormatKeyName(key)
                end
                Parts.bind(BindBtn,function(key)
                    currentKey = key
                    BindBtn.Text = FormatKeyName(key)
                    Runtime:Try("interface",callback,key)
                end)
                return BFrame
            end
            
            function GroupObj:Dropdown(text, options, default, callback)
                local DFrame = CreateElementFrame()
                DFrame.Size = UDim2.new(1, 0, 0, 46) -- Default height closed
                DFrame.ClipsDescendants = true
                DFrame.ZIndex = 5 -- Higher ZIndex for dropdown

                local DLab = Instance.new("TextLabel")
                Style.caption(DLab,text)
                DLab.Size = UDim2.new(1, -16, 0, 18)
                DLab.Position = UDim2.new(0, 8, 0, 0)
                DLab.BackgroundTransparency = 1
                DLab.Font = Style.Font.Control
                DLab.TextColor3 = Themes.Text
                DLab.TextSize = Style.Size.Detail
                DLab.TextWrapped = true
                DLab.TextXAlignment = Enum.TextXAlignment.Left
                DLab.Parent = DFrame
                
                local currentOption = default or options[1] or "..."
                
                local DropBtn = Instance.new("TextButton")
                DropBtn.Size = UDim2.new(1, -12, 0, 24)
                DropBtn.Position = UDim2.fromOffset(6,18)
                DropBtn.BackgroundColor3 = Themes.Field
                DropBtn.Text = "   " .. tostring(currentOption)
                DropBtn.Font = Style.Font.Body
                DropBtn.TextSize = Style.Size.Detail
                DropBtn.TextColor3 = Themes.TextDim
                DropBtn.TextXAlignment = Enum.TextXAlignment.Left
                fitDropdown(DropBtn)
                DropBtn.Parent = DFrame
                local DC = Instance.new("UICorner"); DC.CornerRadius = UDim.new(0, 4); DC.Parent = DropBtn
                

                -- Container for list
                local ListFrame = Instance.new("ScrollingFrame")
                ListFrame.Size = UDim2.new(1, -20, 0, 100)
                ListFrame.Position = UDim2.new(0, 10, 0, 46) -- Under the button
                ListFrame.BackgroundColor3 = Themes.Field
                ListFrame.BorderSizePixel = 0
                ListFrame.ScrollBarThickness = 2
                ListFrame.Visible = false
                ListFrame.ZIndex = 10
                ListFrame.Parent = DFrame
                local LC = Instance.new("UICorner"); LC.CornerRadius = UDim.new(0, 4); LC.Parent = ListFrame
                local LPad = Instance.new("UIPadding"); LPad.PaddingTop = UDim.new(0,5); LPad.PaddingLeft = UDim.new(0,5); LPad.Parent = ListFrame
                local LLayout = Instance.new("UIListLayout"); LLayout.Padding = UDim.new(0, 2); LLayout.SortOrder = Enum.SortOrder.LayoutOrder; LLayout.Parent = ListFrame
                watchList(ListFrame,LLayout)
                local decorate = Parts.dropdown(DropBtn,ListFrame,function() return currentOption end)

                local isOpen = false
                
                local function showValue(value)
                    currentOption=value
                    DropBtn.Text="   "..value
                end
                local DropdownObj = {
                    Show=showValue,
                    Frame=DFrame,
                    Get=function() return currentOption end,
                    Validate=function(value) return type(value)=="string" and table.find(options,value)~=nil end,
                    Set=function(value)
                        assert(type(value)=="string" and table.find(options,value),"Opção indisponível: "..tostring(value))
                        local ok,err=Runtime:Try("seleção",callback,value)
                        if not ok then return false,err end
                        showValue(value)
                    end
                }

                -- Function to refresh the list elements
                function DropdownObj:Refresh(newOptions)
                    options = newOptions
                    if not table.find(options,currentOption) and #options > 0 then
                        local fallback = table.find(options,default) and default or options[1]
                        DropdownObj.Set(fallback)
                    end
                    -- Clear existing
                    for _, child in pairs(ListFrame:GetChildren()) do
                        if child:IsA("TextButton") then child:Destroy() end
                    end
                    
                    -- Rebuild
                    for i, opt in pairs(options) do
                        local OptBtn = Instance.new("TextButton")
                        OptBtn.Size = UDim2.new(1, -10, 0, 24)
                        OptBtn.BackgroundTransparency = 1
                        OptBtn.Text = tostring(opt)
                        OptBtn.TextColor3 = Themes.TextDim
                        OptBtn.Font = Style.Font.Body
                        OptBtn.TextSize = Style.Size.Detail
                        OptBtn.TextXAlignment = Enum.TextXAlignment.Left
                        OptBtn.ZIndex = 11
                        OptBtn.TextTruncate = Enum.TextTruncate.AtEnd
                        OptBtn.Parent = ListFrame
                        decorate(OptBtn)
                        
                        Runtime:Connect(OptBtn.MouseButton1Click, function()
                            if DropdownObj.Set(opt)==false then return end
                            -- Close
                            isOpen = false
                            ListFrame.Visible = false
                            DFrame.Size = UDim2.new(1,0,0,46)
                            
                        end)
                    end
                    ListFrame.CanvasSize = UDim2.new(0, 0, 0, LLayout.AbsoluteContentSize.Y + 10)
                end

                Runtime:Connect(DropBtn.MouseButton1Click, function()
                    isOpen = not isOpen
                    if isOpen then
                        ListFrame.Visible = true
                        DFrame.Size = UDim2.new(1,0,0,150)
                    else
                        ListFrame.Visible = false
                        DFrame.Size = UDim2.new(1,0,0,46)
                    end
                end)
                
                -- Init
                DropdownObj:Refresh(options)
                
                -- Keep selection valid if not in new options?
                -- For 'Todos' logic, we assume it's always there.
                
                return DropdownObj
            end

            function GroupObj:InteractiveList(text, getOptionsFunc, onAdd, onRemove)
                local control = multiSelect(CreateElementFrame(),text,getOptionsFunc,onAdd,onRemove)
                ConfigManager:Register("lista:"..GroupObj.ConfigPrefix..":"..text,control)
                return control
            end

            return GroupObj
        end

        return TabObj
    end
    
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
    function desk.mountPlayers(bar,tool)
        local frame = panel(ScreenGui,"PlayerPanel",Themes.Background,12)
        frame.Visible = false
        local compactScale = 0.88
        local header = label(frame,"Header","Jogadores",Style.Size.Control,Themes.Text)
        header.Position = UDim2.fromOffset(14,0)
        header.Size = UDim2.fromOffset(206,40)
        header.Active = true
        MakeDraggable(header,frame)
        local scale = frame:FindFirstChildOfClass("UIScale")
        local preview = createAvatarPreview(frame)
        local selected,watching,camera,original,subject
        function desk.layoutPlayers()
            settle(frame)
            local w,h = viewport()
            local width = selected and 626 or 432
            frame.Size = UDim2.fromOffset(width,284)
            local fit = math.min(compactScale,(w-12)/width,(h-desk.top-6)/284)
            scale.Scale = math.max(0.01,fit)
            if desk.moved[frame] then
                contain(frame,frame.Position.X.Offset,frame.Position.Y.Offset)
            else
                contain(frame,math.floor(bar.Position.X.Offset+(bar.Size.X.Offset-432*scale.Scale)/2),desk.top)
            end
        end
        local function button(parent,name,text,x,y,width)
            local b = Instance.new("TextButton")
            b.Name,b.Text = name,text
            b.Font,b.TextSize = Style.Font.Control,Style.Size.Control
            b.Position,b.Size = UDim2.fromOffset(x,y),UDim2.fromOffset(width,32)
            b.BorderSizePixel = 0
            b.BackgroundColor3,b.TextColor3 = Themes.Element,Themes.Text
            b.TextTruncate = Enum.TextTruncate.AtEnd
            b.Parent = parent
            Instance.new("UICorner",b).CornerRadius = UDim.new(0,7)
            return b
        end
        local close = button(frame,"Close","×",394,4,32)
        local search = Instance.new("TextBox")
        search.Name,search.PlaceholderText,search.Text = "Search","Buscar jogador",""
        search.Position,search.Size = UDim2.fromOffset(233,7),UDim2.fromOffset(153,26)
        search.BackgroundColor3,search.BorderSizePixel = Themes.Element,0
        search.TextColor3,search.PlaceholderColor3 = Themes.Text,Themes.TextDim
        search.Font,search.TextSize,search.ClearTextOnFocus = Style.Font.Body,Style.Size.Control,false
        search.Parent = frame
        Instance.new("UICorner",search).CornerRadius = UDim.new(0,7)
        local list = Instance.new("ScrollingFrame")
        list.Name = "Roster"
        list.Position,list.Size = UDim2.fromOffset(10,42),UDim2.fromOffset(412,140)
        list.BackgroundTransparency,list.BorderSizePixel,list.ScrollBarThickness = 1,0,4
        list.CanvasPosition = Vector2.new(0,0)
        list.ScrollingDirection = Enum.ScrollingDirection.Y
        Style.paint(list,"ScrollBarImageColor3","Accent")
        list.Parent = frame
        local card = panel(frame,"Details",Themes.Sidebar,9)
        card.Position,card.Size = UDim2.fromOffset(10,192),UDim2.fromOffset(412,82)
        local function text(name,value,x,y,w,h,size,color)
            local item = label(card,name,value,size,color)
            item.Position,item.Size = UDim2.fromOffset(x,y),UDim2.fromOffset(w,h)
            return item
        end
        local title = text("Display","Selecione alguém",80,9,180,19,15,Themes.Text)
        local account = text("Account","",80,28,180,17,Style.Size.Control,Themes.TextDim)
        account.Font = Style.Font.Body
        local status = text("Status","",80,50,64,20,Style.Size.Detail,Themes.Text)
        status.TextXAlignment,status.BackgroundTransparency = Enum.TextXAlignment.Center,0
        Instance.new("UICorner",status).CornerRadius = UDim.new(0,6)
        local function portrait(parent,x,y,size)
            local image = Instance.new("ImageLabel")
            image.Name,image.Image = "Portrait",""
            image.Position,image.Size = UDim2.fromOffset(x,y),UDim2.fromOffset(size,size)
            image.BackgroundColor3,image.BorderSizePixel = Themes.Field,0
            image.Parent = parent
            Instance.new("UICorner",image).CornerRadius = UDim.new(0,8)
            return image
        end
        local photo = portrait(card,10,10,62)
        local mint,forest = Color3.fromHex("#6EE1BC"),Color3.fromHex("#1B3734")
        local function glyph(parent,kind,color)
            local icon = panel(parent,"Icon",color)
            icon.BackgroundTransparency = 1
            icon.Size,icon.Position = UDim2.fromOffset(20,20),UDim2.new(0.5,-10,0.5,-10)
            local function path(points)
                for i=3,#points,2 do
                    local x,y = points[i-2],points[i-1]
                    local dx,dy = points[i]-x,points[i+1]-y
                    local line = panel(icon,"Line",color,1)
                    line.AnchorPoint = Vector2.new(0.5,0.5)
                    line.Position = UDim2.fromOffset(x+dx/2,y+dy/2)
                    line.Size = UDim2.fromOffset(math.sqrt(dx*dx+dy*dy)+1,2)
                    line.Rotation = math.deg(math.atan2(dy,dx))
                end
            end
            if kind=="Watch" then
                path({1,10,5,6,10,4,15,6,19,10,15,14,10,16,5,14,1,10})
                local pupil = panel(icon,"Pupil",color,4)
                pupil.Position,pupil.Size = UDim2.fromOffset(7,7),UDim2.fromOffset(6,6)
            elseif kind=="Ally" then
                path({10,1,18,4,17,12,14,16,10,19,6,16,3,12,2,4,10,1})
                path({6,9,9,12,14,7})
            else
                path({18,18,3,3,6,4})
                path({3,3,4,6})
                path({12,17,17,12})
                path({2,18,17,3,14,4})
                path({17,3,16,6})
                path({3,12,8,17})
            end
            return icon
        end
        local hint = label(frame,"Hint","",Style.Size.Detail,Themes.Text)
        hint.BackgroundColor3,hint.BackgroundTransparency = Themes.Field,0
        hint.TextXAlignment,hint.Visible,hint.ZIndex = Enum.TextXAlignment.Center,false,5
        hint.Size = UDim2.fromOffset(140,24)
        Instance.new("UICorner",hint).CornerRadius = UDim.new(0,6)
        local function help(node,caption,x,y)
            node.MouseEnter:Connect(function()
                local center = x or node.Position.X.Offset+41
                local top = y or node.Position.Y.Offset-list.CanvasPosition.Y+42
                hint.Position = UDim2.fromOffset(math.clamp(center-70,8,284),top>72 and top-27 or top+65)
                hint.Text,hint.Visible = caption(),true
            end)
            node.MouseLeave:Connect(function()
                hint.Visible = false
            end)
        end
        Runtime:Connect(list:GetPropertyChangedSignal("CanvasPosition"),function() hint.Visible=false end)
        local function action(kind,x,color)
            local b = button(card,kind,"",x,21,40)
            b.Size = UDim2.fromOffset(40,40)
            b.AutoButtonColor = false
            glyph(b,kind,color)
            return b
        end
        local watch = action("Watch",268,Themes.Accent)
        local ally = action("Ally",315,mint)
        local enemy = action("Enemy",362,Themes.Danger)
        local waiting = text("Waiting","Aguardando",268,1,134,18,Style.Size.Detail,Themes.TextDim)
        waiting.TextXAlignment = Enum.TextXAlignment.Center
        local teamName = text("Team","",162,50,100,20,Style.Size.Control,Themes.Text)
        local dot = panel(card,"TeamDot",Themes.TextDim,4)
        dot.Position,dot.Size = UDim2.fromOffset(150,56),UDim2.fromOffset(8,8)
        help(teamName,function() return teamName.Text end,221,232)
        local teamEvents = {}
        local function bindTeam()
            for _,connection in ipairs(teamEvents) do Runtime:Disconnect(connection) end
            table.clear(teamEvents)
            local owner = frame.Visible and selected or nil
            local team = owner and not owner.Neutral and owner.Team or nil
            teamName.Visible,dot.Visible = owner~=nil,team~=nil
            teamName.Text = team and team.Name or "Sem time"
            if not owner then return end
            local function listen(node,field)
                table.insert(teamEvents,Runtime:Connect(node:GetPropertyChangedSignal(field),bindTeam))
            end
            listen(owner,"Team")
            listen(owner,"Neutral")
            if team then
                dot.BackgroundColor3 = team.TeamColor and team.TeamColor.Color or Themes.TextDim
                listen(team,"TeamColor")
                listen(team,"Name")
            end
        end
        local function paint(b,on,ink,surface)
            b.BackgroundColor3 = on and ink or surface
            for _,piece in ipairs(b.Icon:GetChildren()) do
                piece.BackgroundColor3 = on and Themes.Background or ink
            end
        end
        -- Personal notes only. Never override the game team or TeamManager.
        local rows,marks = {},Runtime.Marks
        help(watch,function() return watching and "Parar de espectar" or "Espectar" end,298,182)
        help(ally,function() return marks[selected]=="Aliado" and "Voltar a neutro" or "Marcar aliado" end,345,182)
        help(enemy,function() return marks[selected]=="Inimigo" and "Voltar a neutro" or "Marcar inimigo" end,392,182)
        local function humanoid(p)
            return p and p.Character and p.Character:FindFirstChildOfClass("Humanoid")
        end
        local function restore()
            if camera and subject and camera.CameraSubject==subject then
                camera.CameraSubject = original and original.Parent and original or humanoid(player)
            end
            Runtime.SpectatedPlayer = nil
            camera,original,subject = nil,nil,nil
        end
        local function stop()
            Runtime:SetJob("RosterCamera",false)
            watching = false
            restore()
            AimbotCore:SetSpectating(false)
        end
        Runtime:AddCleanup(stop)
        local function follow()
            if camera~=workspace.CurrentCamera then
                restore()
                camera = workspace.CurrentCamera
                original = camera and camera.CameraSubject
            end
            local hum = humanoid(selected)
            if camera and hum and hum.Health>0 then
                if camera.CameraSubject~=hum then camera.CameraSubject = hum end
                subject = hum
                Runtime.SpectatedPlayer = selected
                waiting.Visible = false
            else
                Runtime.SpectatedPlayer = nil
                waiting.Visible = true
            end
        end
        local function badgeFor(row,mark)
            local badge = row:FindFirstChild("Badge")
            if not mark then
                if badge then badge:Destroy() end
                return
            end
            if badge and badge:FindFirstChild(mark) then return end
            if badge then badge:Destroy() end
            badge = panel(row,"Badge",Themes.Background,6)
            badge.Position,badge.Size = UDim2.fromOffset(39,39),UDim2.fromOffset(21,21)
            local friendly = mark=="Aliado"
            local symbol = glyph(badge,friendly and "Ally" or "Enemy",friendly and mint or Themes.Danger)
            symbol.Name = mark
            symbol.AnchorPoint,symbol.Position = Vector2.new(0.5,0.5),UDim2.fromScale(0.5,0.5)
            Instance.new("UIScale",symbol).Scale = 0.72
        end
        local function refresh()
            hint.Visible = false
            local enabled = selected~=nil and selected~=player
            watch.Visible,ally.Visible,enemy.Visible = enabled,enabled,enabled
            local mark = marks[selected]
            title.Text = selected and selected.DisplayName or "Selecione um jogador"
            title.Position = selected and UDim2.fromOffset(80,9) or UDim2.fromOffset(16,31)
            account.Text = selected and "@"..selected.Name or ""
            photo.Visible,status.Visible = selected~=nil,selected~=nil
            photo.Image = selected and rows[selected].Portrait.Image or ""
            status.Text = enabled and (mark or "Neutro") or selected and "Você" or ""
            status.TextColor3 = mark=="Aliado" and mint or mark=="Inimigo" and Themes.Danger or Themes.TextDim
            status.BackgroundColor3 = mark=="Aliado" and forest or mark=="Inimigo" and Themes.DangerSurface or Themes.Field
            if not watching then waiting.Visible=false end
            paint(watch,watching,Themes.Accent,Themes.Selected)
            paint(ally,mark=="Aliado",mint,forest)
            paint(enemy,mark=="Inimigo",Themes.Danger,Themes.DangerSurface)
            for p,row in pairs(rows) do
                row.Ring.Enabled = p==selected
                badgeFor(row,marks[p])
            end
            preview(frame.Visible and selected or nil)
        end
        local function arrange()
            local order = {}
            local query = search.Text:lower():gsub("^@","")
            for p,row in pairs(rows) do
                row.Visible = p.Name:lower():find(query,1,true)~=nil or p.DisplayName:lower():find(query,1,true)~=nil
                if row.Visible then table.insert(order,p) end
            end
            table.sort(order,function(a,b) return a.Name:lower()<b.Name:lower() end)
            for i,p in ipairs(order) do
                rows[p].Position = UDim2.fromOffset(3+68*((i-1)%6),3+72*math.floor((i-1)/6))
            end
            list.CanvasSize = UDim2.fromOffset(0,math.max(0,math.ceil(#order/6)*72-4))
            header.Text = "Jogadores  ·  "..#order
            refresh()
        end
        Runtime:Connect(search:GetPropertyChangedSignal("Text"),function()
            list.CanvasPosition = Vector2.new(0,0)
            arrange()
        end)
        local function add(p)
            if rows[p] then return end
            local row = button(list,"User"..p.UserId,"",0,0,62)
            row.Size = UDim2.fromOffset(62,62)
            row.AutoButtonColor = false
            local image = portrait(row,0,0,62)
            image.Image = "rbxthumb://type=AvatarHeadShot&id="..p.UserId.."&w=150&h=150"
            local ring = Instance.new("UIStroke")
            ring.Name,ring.Thickness,ring.Enabled = "Ring",2,false
            ring.ApplyStrokeMode = Enum.ApplyStrokeMode.Border
            Style.paint(ring,"Color","Accent")
            ring.Parent = row
            local fallback = label(row,"Fallback",p.Name:sub(1,2):upper(),16,Themes.TextDim)
            fallback.Size,fallback.TextXAlignment = UDim2.fromScale(1,1),Enum.TextXAlignment.Center
            fallback.Visible = not image.IsLoaded
            image:GetPropertyChangedSignal("IsLoaded"):Connect(function()
                fallback.Visible = not image.IsLoaded
            end)
            rows[p] = row
            help(row,function() return "@"..p.Name end)
            row.MouseButton1Click:Connect(function()
                if not rows[p] then return end
                if selected~=p then stop() end
                local expand = not selected
                selected = p
                bindTeam()
                if expand then desk.layoutPlayers() end
                refresh()
            end)
        end
        bindTeam()
        for _,p in ipairs(Players:GetPlayers()) do add(p) end
        arrange()
        Runtime:Connect(Players.PlayerAdded,function(p) add(p) arrange() end)
        Runtime:Connect(Players.PlayerRemoving,function(p)
            if selected==p then
                stop()
                selected = nil
                bindTeam()
                desk.layoutPlayers()
            end
            if rows[p] then rows[p]:Destroy() end
            rows[p] = nil
            Runtime:SetMark(p,nil)
            arrange()
        end)
        Runtime:Connect(watch.MouseButton1Click,function()
            if watching then
                stop()
            elseif selected and selected~=player then
                watching = true
                AimbotCore:SetSpectating(true)
                follow()
                Runtime:SetJob("RosterCamera",true,RunService.Heartbeat,0.2,follow)
            end
            refresh()
        end)
        for _,b in ipairs({ally,enemy}) do
            local role = b==ally and "Aliado" or "Inimigo"
            Runtime:Connect(b.MouseButton1Click,function()
                if not selected or selected==player then return end
                Runtime:SetMark(selected,marks[selected]~=role and role or nil)
                refresh()
            end)
        end
        local update = tool("Players","Jogadores",97,function()
            if not frame.Visible then desk.layoutPlayers() end
            frame.Visible = not frame.Visible
        end,function() return frame.Visible end)
        Runtime:Connect(close.MouseButton1Click,function() frame.Visible=false end)
        Runtime:Connect(frame:GetPropertyChangedSignal("Visible"),function()
            if not frame.Visible then stop() end
            bindTeam()
            refresh()
            update()
        end)
    end
    Main.ClipsDescendants = true
    local function menu(open)
        if not ready then return end
        Main.Visible = open
        ContextMenuFrame.Visible = false
        showDialog(nil)
    end

    function Runtime.ToggleMenu()
        if not ready then return end
        menu(not Main.Visible)
    end
    Runtime:Connect(minimize.MouseButton1Click,function() menu(false) end)
    -- Read rendered frame intervals, independently of the simulation and HUD profile.
    local meter = panel(ScreenGui,"PerformanceMeter",Color3.fromRGB(20,24,40),13)
    meter.Size = UDim2.fromOffset(178,26)
    meter.BackgroundTransparency = 0.06
    meter.ZIndex = 100
    meter.Visible = false
    local showMeter = true
    do
        local green = Color3.fromRGB(94,232,159)
        local yellow = Color3.fromRGB(255,220,93)
        local orange = Color3.fromRGB(255,163,77)
        local red = Color3.fromRGB(255,101,111)
        local idle = Color3.fromRGB(184,193,212)
        local function field(name,text,x,width)
            local item = label(meter,name,text,Style.Size.Detail,idle)
            item.Position = UDim2.fromOffset(x,0)
            item.Size = UDim2.fromOffset(width,26)
            item.TextXAlignment = Enum.TextXAlignment.Center
            return item
        end
        local fps = field("FPS","FPS —",6,68)
        field("Dot","•",74,10)
        local ping = field("Ping","PING —",84,90)
        local elapsed,frames = 0,0
        function desk.setMeter(enabled)
            showMeter = enabled
            meter.Visible = enabled and desk.bar.Visible
            if not enabled then
                elapsed,frames = 0,0
                fps.Text,ping.Text = "FPS —","PING —"
                fps.TextColor3,ping.TextColor3 = idle,idle
            end
        end
        local function latency() return Players.LocalPlayer:GetNetworkPing() end
        Runtime:Connect(RunService.RenderStepped,function(dt)
            if not meter.Visible or not (dt>0 and dt<math.huge) then return end
            elapsed += dt
            frames += 1
            if elapsed<0.25 then return end
            local rate = math.round(frames/elapsed)
            elapsed,frames = 0,0
            fps.Text = "FPS "..rate
            fps.TextColor3 = rate>=60 and green or rate>=30 and orange or red
            local ok,seconds = pcall(latency)
            if ok and type(seconds)=="number" and seconds>=0 and seconds<math.huge then
                local ms = math.round(seconds*1000)
                ping.Text = "PING "..(ms>9999 and "9999+" or tostring(ms)).." ms"
                ping.TextColor3 = ms<50 and green or ms<100 and yellow or ms<150 and orange or red
            else
                ping.Text,ping.TextColor3 = "PING —",idle
            end
        end)
    end

    -- The cursor must clear the opposite edge before changing lanes.
    local gap = 8
    local lane = {preferred=-1,distance=0}
    local meterScale = Instance.new("UIScale")
    meterScale.Parent = meter
    meter.Active = true
    local function placeMeter(x)
        local lo,hi = lane.left,lane.right-lane.width
        if lane.side==-1 then hi=lane.start-gap-lane.width else lo=lane.finish+gap end
        meter.Position = UDim2.fromOffset(math.clamp(x,lo,hi),lane.y)
    end
    local function releaseMeter() lane.grab=nil end
    Runtime:Connect(meter:GetPropertyChangedSignal("Visible"),releaseMeter)
    Runtime:Connect(meter.InputBegan,function(input)
        if meter.Visible and input.UserInputType==Enum.UserInputType.MouseButton1 then
            lane.grab = input.Position.X-meter.Position.X.Offset
        end
    end)
    Runtime:Connect(UIS.InputChanged,function(input)
        if not lane.grab or input.UserInputType~=Enum.UserInputType.MouseMovement then return end
        local cursor = input.Position.X
        if cursor>=lane.finish and lane.canRight then
            lane.side = 1
        elseif cursor<=lane.start and lane.canLeft then
            lane.side = -1
        end
        placeMeter(cursor-lane.grab)
        lane.preferred = lane.side
        lane.distance = lane.side==-1 and lane.start-gap-lane.width-meter.Position.X.Offset
            or meter.Position.X.Offset-lane.finish-gap
    end)
    Runtime:Connect(UIS.InputEnded,function(input)
        if input.UserInputType==Enum.UserInputType.MouseButton1 then releaseMeter() end
    end)
    Runtime:Connect(UIS.WindowFocusReleased,releaseMeter)

    local function resizeWindow()
        releaseMeter()
        desk.stop()
        stopFavorites()
        -- Desktop coordinates start at the screen edge. Keep clear of native buttons.
        local width = viewport()
        local area = guiService.TopbarInset
        local left,right,y = 6,width-6,10
        local barWidth = desk.bar.Size.X.Offset
        if area and area.Height>0 then
            left,right = area.Min.X+6, math.min(width,area.Max.X)-6
            if right-left<barWidth or area.Height<desk.bar.Size.Y.Offset then
                left,right,y = 6,width-6,area.Max.Y+4
            else
                y = area.Min.Y+math.min(10,math.floor((area.Height-desk.bar.Size.Y.Offset)/2))
            end
        end
        local mw = meter.Size.X.Offset
        local function barX()
            return math.floor(math.clamp((width-barWidth)/2,left,right-barWidth))
        end
        local bx = barX()
        -- Move the pair together when the native strip leaves neither side free.
        if showMeter and math.max(bx-left,right-bx-barWidth)<mw+gap and area and area.Height>0 then
            left,right,y = 6,width-6,area.Max.Y+4
            bx = barX()
        end
        if not showMeter then
            desk.bar.Position = UDim2.fromOffset(bx,y)
        else
            lane.width = math.min(mw,right-left-barWidth-gap)
            meterScale.Scale = lane.width/mw
            if math.max(bx-left,right-bx-barWidth)<lane.width+gap then
                bx = lane.preferred==-1 and left+lane.width+gap or right-barWidth-lane.width-gap
            end
            desk.bar.Position = UDim2.fromOffset(bx,y)
            lane.left,lane.right = left,right
            lane.start,lane.finish = bx,bx+barWidth
            lane.y = y+(desk.bar.Size.Y.Offset-meter.Size.Y.Offset*meterScale.Scale)/2
            lane.canLeft = bx-left>=lane.width+gap
            lane.canRight = right-lane.finish>=lane.width+gap
            lane.side = lane.preferred
            if not lane.canLeft then lane.side=1 elseif not lane.canRight then lane.side=-1 end
            placeMeter(lane.side==-1 and bx-gap-lane.width-lane.distance or lane.finish+gap+lane.distance)
        end
        desk.top = math.max(48,y+desk.bar.Size.Y.Offset+6,area and area.Max.Y or 0)
        desk.layoutPlayers()
        reflow()
        center(FavHUDFrame,preferredSize.X.Offset,preferredSize.Y.Offset)
        ContextMenuFrame.Visible = false
    end

    local windows = {Menu=Main,Favorites=FavHUDFrame}
    function ConfigManager.ReadDesktop()
        local state={Map=MinimapCore:GetPosition(),Width=preferredSize.X.Offset,Height=preferredSize.Y.Offset,
            Side=lane.preferred,Distance=lane.distance,Profiling=Runtime.Profiling}
        for key,frame in pairs(windows) do
            state[key]=desk.moved[frame] and {x=frame.Position.X.Offset,y=frame.Position.Y.Offset} or false
        end
        EnsureFavoritedOrder()
        state.Order=table.clone(getgenv().FavoritedOrder)
        return state
    end
    function ConfigManager.CheckDesktop(state)
        assert(type(state)=="table" and validData(state),"Layout inválido")
        for _,key in ipairs({"Map","Menu","Players","Favorites"}) do
            local p=state[key]
            assert(p==false or type(p)=="table" and type(p.x)=="number" and type(p.y)=="number","Posição inválida")
        end
        assert(state.Width>=1 and state.Height>=1 and state.Distance>=0 and (state.Side==1 or state.Side==-1),"Dimensões inválidas")
        assert(type(state.Profiling)=="boolean" and type(state.Order)=="table","Preferências inválidas")
        local seen={}
        for i,name in pairs(state.Order) do
            assert(type(i)=="number" and i%1==0 and i>=1 and i<=#state.Order and type(name)=="string" and not seen[name],"Favorito inválido")
            seen[name]=true
        end
    end
    function ConfigManager.ApplyDesktop(state)
        lane.preferred,lane.distance=state.Side,state.Distance
        preferredSize=UDim2.fromOffset(state.Width,state.Height)
        for key,frame in pairs(windows) do
            local p=state[key]
            desk.moved[frame]=p and true or nil
            if p then frame.Position=UDim2.fromOffset(p.x,p.y) end
        end
        resizeWindow()
        MinimapCore:SetPosition(state.Map)
        ConfigManager.Profiling.Set(state.Profiling)
        if not sameData(state.Order,getgenv().FavoritedOrder) then
            local mods={}
            for _,name in ipairs(state.Order) do mods[name]=true end
            getgenv().FavoritedMods,getgenv().FavoritedOrder=mods,table.clone(state.Order)
            if FavHUDFrame.Visible then RefreshFavHUD() end
            SaveFavoritesToFile()
        end
    end
    function Window:ShowMeter(enabled)
        desk.setMeter(enabled)
        resizeWindow()
    end

    -- Persistent desktop launcher, independent of the selected page.
    do
        local bar = panel(ScreenGui,"TopBar",Themes.Sidebar,12)
        desk.bar = bar
        Runtime:Connect(bar:GetPropertyChangedSignal("Visible"),function()
            releaseMeter()
            meter.Visible = showMeter and bar.Visible
        end)
        bar.Visible = false
        pop(bar,0.93)
        bar.Active = true
        bar.ZIndex = 100
        bar.Size = UDim2.fromOffset(130,30)
        local outline = Instance.new("UIStroke")
        outline.Color = Themes.Border
        outline.Parent = bar
        local tip = label(bar,"Tooltip","",Style.Size.Caption,Themes.Text)
        tip.BackgroundColor3 = Themes.Sidebar
        tip.BackgroundTransparency = 0
        tip.TextXAlignment = Enum.TextXAlignment.Center
        tip.Size = UDim2.fromOffset(88,24)
        tip.BorderSizePixel = 0
        tip.Visible = false
        pop(tip,0.94,Style.Motion)
        local rounding = Instance.new("UICorner")
        rounding.CornerRadius = UDim.new(0,6)
        rounding.Parent = tip
        local owner
        Runtime:Connect(bar:GetPropertyChangedSignal("Visible"),function() tip.Visible=false end)

        icons.Menu = {{1,2,16,2},{1,8,16,2},{1,14,11,2}}
        icons.Favorites = {{3,1,12,3},{3,3,3,13},{12,3,3,13},{3,12,8,3,1,-35},{7,12,8,3,1,35}}
        icons.Players = {{5,0,8,8,4},{1,10,16,8,5}}
        icons.Search = {{1,1,13,13,7},{10,13,8,3,1,45}}
        local function tool(id,title,x,action,active)
            local button = Instance.new("TextButton")
            button.Name = id
            button.Text = ""
            button.Font = Style.Font.Control
            button.Size = UDim2.fromOffset(28,26)
            button.Position = UDim2.fromOffset(x,2)
            button.BorderSizePixel = 0
            button.AutoButtonColor = false
            button.Parent = bar
            local corner = Instance.new("UICorner")
            corner.CornerRadius = UDim.new(0,8)
            corner.Parent = button
            local icon = drawIcon(button,id)
            icon.Position = UDim2.fromOffset(5,4)
            local lens,shoulders
            if id == "Search" then
                lens = panel(icon,"Lens",Themes.Sidebar,5)
                lens.Position = UDim2.fromOffset(3,3)
                lens.Size = UDim2.fromOffset(9,9)
                lens.ZIndex = 2
            elseif id == "Players" then
                lens = panel(icon,"Face",Themes.Sidebar,3)
                lens.Position = UDim2.fromOffset(7,2)
                lens.Size = UDim2.fromOffset(4,4)
                shoulders = panel(icon,"Shoulders",Themes.Sidebar,3)
                shoulders.Position = UDim2.fromOffset(3,12)
                shoulders.Size = UDim2.fromOffset(12,4)
                lens.ZIndex,shoulders.ZIndex = 2,2
            end
            local hover = false
            local function refresh()
                local on = active and active()
                Style.paint(button,"BackgroundColor3",on and "Selected" or "Hover")
                TweenService:Create(button,Style.Motion,{BackgroundTransparency=(on or hover) and 0 or 1}):Play()
                button.TextColor3 = (on or hover) and Themes.Text or Themes.TextDim
                for _,part in ipairs(icon:GetChildren()) do
                    if part == lens or part == shoulders then
                        Style.paint(part,"BackgroundColor3",on and "Selected" or hover and "Hover" or "Sidebar")
                    else
                        Style.paint(part,"BackgroundColor3",(on or hover) and "Accent" or "TextDim")
                    end
                end
            end
            Runtime:Connect(button.MouseEnter,function()
                owner,hover = button,true
                tip.Text = title
                tip.Position = UDim2.fromOffset(math.clamp(x-30,0,bar.Size.X.Offset-tip.Size.X.Offset),34)
                tip.Visible = true
                refresh()
            end)
            Runtime:Connect(button.MouseLeave,function()
                if owner==button then tip.Visible=false end
                hover = false
                refresh()
            end)
            Runtime:Connect(button.MouseButton1Click,function()
                if not ready then return end
                tip.Visible = false
                ContextMenuFrame.Visible = false
                action()
                refresh()
            end)
            refresh()
            return refresh
        end
        local updateMenu = tool("Menu","Menu",4,function() menu(not Main.Visible) end,function() return Main.Visible end)
        local updateFav = tool("Favorites","Favoritos",35,function() Window:ToggleFavHUD() end,function() return FavHUDFrame.Visible end)
        local updateSearch = tool("Search","Buscar",66,function()
            menu(true)
            filter:CaptureFocus()
        end,function() return filter:IsFocused() end)
        desk.mountPlayers(bar,tool)
        windows.Players=ScreenGui.PlayerPanel
        Runtime:Connect(Main:GetPropertyChangedSignal("Visible"),updateMenu)
        Runtime:Connect(FavHUDFrame:GetPropertyChangedSignal("Visible"),updateFav)
        Runtime:Connect(filter.Focused,updateSearch)
        Runtime:Connect(filter.FocusLost,updateSearch)
    end
    Runtime:Connect(guiService:GetPropertyChangedSignal("TopbarInset"),resizeWindow)
    Runtime:Connect(ScreenGui:GetPropertyChangedSignal("AbsoluteSize"), resizeWindow)
    resizeWindow()

    return Window, ScreenGui
end
-- ==========================================
-- UI SETUP & LOGIC WIRING
-- ==========================================
local Win, SG = VoidLib:CreateWindow()

-- >>> TAB: COMBATE
do
    local Combat = Win:Tab("Combate")


    local AimbotGroup = Combat:Group("Aimbot Principal")

    local aimLists = AimbotGroup:Lists("Aim")
    local aimbotToggle,assistToggle
    aimbotToggle = AimbotGroup:ToggleKeybind("Ativar Aimbot",false,AimbotCore:GetTriggerKey(),function(v)
        if v and assistToggle.Get() then assistToggle.Set(false) end
        AimbotCore:SetEnabled(v)
    end,function(key)
        AimbotCore:SetTriggerKey(key)
    end)
    ConfigManager:Register("aimbotEnabled",aimbotToggle)

    assistToggle = AimbotGroup:ToggleKeybind("Aim Assist",false,AimbotCore:GetTriggerKey(true),function(v)
        if v and aimbotToggle.Get() then aimbotToggle.Set(false) end
        AimbotCore:SetEnabled(v,true)
    end,function(key)
        AimbotCore:SetTriggerKey(key,true)
    end)
    ConfigManager:Register("aimAssistEnabled",assistToggle)

    local preview = AimbotGroup:Lists("Partes do corpo",true)
    local bodyParts = preview:FigurePreview()
    ConfigManager:Register("aimbotBodyParts",bodyParts)
    ConfigManager:Register("aimbotRandomParts",preview:Toggle("Random Parts",getgenv().RandomParts or false,function(v)
        getgenv().RandomParts = v
        bodyParts.Refresh()
    end))
    ConfigManager:Register("aimSmoothness",AimbotGroup:Slider("Suavização",1,20,AimbotCore:GetSmoothness(),function(v)
        AimbotCore:SetSmoothness(v)
    end))
    ConfigManager:Register("aimbotFOV",AimbotGroup:Slider("FOV",20,500,AimbotCore:GetFOV(),function(v)
        AimbotCore:SetFOV(v)
    end))

    local function GetExPlayersListMain()
        local list = {"Amigos"}
        for _, p in pairs(game:GetService("Players"):GetPlayers()) do
            if p ~= game:GetService("Players").LocalPlayer then
                table.insert(list, p.Name)
            end
        end
        return list
    end

    local function GetExTeamsListMain()
        local list = {}
        pcall(function()
            for _, t in pairs(game:GetService("Teams"):GetTeams()) do
                table.insert(list, t.Name)
            end
        end)
        return list
    end

    aimLists:InteractiveList("Exceção Jogadores", GetExPlayersListMain, function(itemName)
        AimbotCore:IgnorePlayer(itemName)
    end, function(itemName)
        AimbotCore:UnignorePlayer(itemName)
    end)

    aimLists:InteractiveList("Exceção Times", GetExTeamsListMain, function(itemName)
        AimbotCore:IgnoreTeam(itemName)
    end, function(itemName)
        AimbotCore:UnignoreTeam(itemName)
    end)

    local HitboxGroup = Combat:Group("Hitbox",2)
    local hitboxToggle = HitboxGroup:Toggle("Expandir Hitbox", HitboxExpand:IsEnabled(), function(v)
        HitboxExpand:SetEnabled(v)
    end, function(sub)
        local hitboxSizeSlider = sub:Slider("Tamanho", 1, 30, HitboxExpand:GetSize(), function(v)
            HitboxExpand:SetSize(v)
        end)
        ConfigManager:Register("hitboxSize", hitboxSizeSlider)
    end)
    ConfigManager:Register("hitboxEnabled", hitboxToggle)

    local function GetBodyPartsList()
        return {
            "Cabeça",
            "Tronco",
            "Braço Esquerdo",
            "Braço Direito",
            "Perna Esquerda",
            "Perna Direita"
        }
    end

    HitboxGroup:Lists("Hitbox"):InteractiveList("Partes do Corpo", GetBodyPartsList, function(partName)
        HitboxExpand:AddPart(partName)
    end, function(partName)
        HitboxExpand:RemovePart(partName)
    end)

    -- >>> CATEGORIA: AUTO SHOT
    local AutoShotGroup = Combat:Group("AutoShot",2)
    local autoShotToggle = AutoShotGroup:Toggle("Ativar AutoShot", AutoShotCore:IsEnabled(), function(v)
        AutoShotCore:SetEnabled(v)
    end, function(sub)
        local intervalInput = sub:Input("Intervalo de Clique", AutoShotCore:GetIntervalMS(), 1, 10000, function(v)
            AutoShotCore:SetIntervalMS(v)
        end, "ms")
        ConfigManager:Register("autoShotInterval", intervalInput)

        local teamCheckToggle = sub:Toggle("Ignorar Aliados", AutoShotCore:IsTeamCheck(), function(v)
            AutoShotCore:SetTeamCheck(v)
        end)
        ConfigManager:Register("autoShotTeamCheck", teamCheckToggle)
    end)
    ConfigManager:Register("autoShotEnabled", autoShotToggle)

    local shotLists = AutoShotGroup:Lists("AutoShot")
    shotLists:InteractiveList("Exceção Jogadores", GetExPlayersListMain, function(itemName)
        AutoShotCore:IgnorePlayer(itemName)
    end, function(itemName)
        AutoShotCore:UnignorePlayer(itemName)
    end)

    shotLists:InteractiveList("Exceção Times", GetExTeamsListMain, function(itemName)
        AutoShotCore:IgnoreTeam(itemName)
    end, function(itemName)
        AutoShotCore:UnignoreTeam(itemName)
    end)

end -- End Combat Block

-- >>> TAB: USER
do
    local User = Win:Tab("User")

    local flightGroup = User:Group("Voo",2)
    local flightKey = Enum.KeyCode.J
    local flightToggle = flightGroup:ToggleKeybind("Fly",false,flightKey,Flight.enable,function(key)
        flightKey = key
    end,function(options)
        local level = options:Slider("Velocidade / Shift",0,100,50,Flight.setLevel,function(value)
            local speed = Flight.speedAt(value)
            return speed.."/"..(speed*2)
        end,Flight.levelAt)
        ConfigManager:Register("flightLevel",level)
    end)
    ConfigManager:Register("flightEnabled",flightToggle)
    Runtime:Connect(UserInputService.InputBegan,function(input,processed)
        if not processed and Runtime:Matches(input,flightKey) and Flight.canReceiveInput() then
            flightToggle.Set(not flightToggle.Get())
        end
    end)

    local noclipKey = Enum.KeyCode.N
    local noclipToggle = flightGroup:ToggleKeybind("Noclip",false,noclipKey,AvatarCollision.setNoclip,function(key)
        noclipKey = key
    end)
    ConfigManager:Register("noclipEnabled",noclipToggle)
    Runtime:Connect(UserInputService.InputBegan,function(input,processed)
        if not processed and Runtime:Matches(input,noclipKey) and Flight.canReceiveInput() then
            noclipToggle.Set(not noclipToggle.Get())
        end
    end)

    local flingGroup = User:Group("Fling",2)
    ConfigManager:Register("antiFlingEnabled",flingGroup:Toggle("Anti-Fling",false,enableAntiFling))
    ConfigManager:Register("flingEnabled",flingGroup:Toggle("Fling",false,enableFling))

    -- >>> SUB-TAB: TP
    local TP = User:Group("TP")

    pcall(function()
        -- >>> CLICK TP PL (Teleporte ao clicar no contorno do jogador na tela)
        local ClickTPPLActive = false
        local ClickTPPLOverlay = nil
        local ClickTPPLConnections = {}
        local ClickTPPLButtonRef = nil

        local function DisableClickTPPL()
            ClickTPPLActive = false
            if ClickTPPLOverlay and ClickTPPLOverlay.Parent then
                ClickTPPLOverlay:Destroy()
                ClickTPPLOverlay = nil
            end
            for _, conn in pairs(ClickTPPLConnections) do
                pcall(function() Runtime:Disconnect(conn) end)
            end
            ClickTPPLConnections = {}
            
            -- Limpar destaques de contorno (Highlight) e nomes
            for _, p in pairs(game:GetService("Players"):GetPlayers()) do
                if p.Character then
                    local hl = p.Character:FindFirstChild("ClickTPPLHighlight")
                    if hl then hl:Destroy() end
                    local nb = p.Character:FindFirstChild("ClickTPPLName")
                    if nb then nb:Destroy() end
                end
            end
            
            if ClickTPPLButtonRef then
                Style.paint(ClickTPPLButtonRef,"BackgroundColor3","Field")
                Style.paint(ClickTPPLButtonRef,"TextColor3","Text")
            end
        end

        Runtime:AddCleanup(DisableClickTPPL)

        local function EnableClickTPPL(btnRef)
            ClickTPPLButtonRef = btnRef
            ClickTPPLActive = true
            
            if btnRef then
                Style.paint(btnRef,"BackgroundColor3","Selected")
                Style.paint(btnRef,"TextColor3","Accent")
            end

            -- 1. Fundo escuro na tela
            local CoreGui = game:GetService("CoreGui")
            local overlayGui = Runtime:Own(Instance.new("ScreenGui"))
            overlayGui.Name = "ClickTPPLScreenOverlay"
            overlayGui.DisplayOrder = 1 -- ZIndex baixo para ficar atrás do ESP e da UI
            overlayGui.ResetOnSpawn = false
            
            local darkFrame = Instance.new("Frame")
            darkFrame.Size = UDim2.new(1, 0, 1, 0)
            darkFrame.BackgroundColor3 = Color3.fromRGB(0, 0, 0)
            darkFrame.BackgroundTransparency = 0.45 -- Tela escura ativada!
            darkFrame.ZIndex = 1
            darkFrame.Parent = overlayGui
            
            overlayGui.Parent = CoreGui
            ClickTPPLOverlay = overlayGui

            -- 2. Ativar contorno (Highlight) brilhante visível através de paredes (AlwaysOnTop)
            local function ApplyPlayerESP(p)
                if p == game:GetService("Players").LocalPlayer then return end
                if not p.Character then return end

                local teamColor = TeamManager.GetPlayerColor(p)

                if not p.Character:FindFirstChild("ClickTPPLHighlight") then
                    local hl = Instance.new("Highlight")
                    hl.Name = "ClickTPPLHighlight"
                    hl.Adornee = p.Character
                    hl.FillColor = teamColor
                    hl.FillTransparency = 0.3 -- Mais forte e brilhante!
                    hl.OutlineColor = teamColor
                    hl.OutlineTransparency = 0
                    hl.DepthMode = Enum.HighlightDepthMode.AlwaysOnTop -- Funciona ATRAVÉS DAS PAREDES!
                    hl.Parent = p.Character
                end

                -- Se o ESP de nomes nativo já estiver ligado, NÃO exibe o nome do Click TP PL para não duplicar!
                local isMainESPNamesOn = (getgenv().ESPEnabled or (ESPCore and ESPCore:IsEnabled())) and getgenv().ESPNames

                if not isMainESPNamesOn then
                    if not p.Character:FindFirstChild("ClickTPPLName") then
                        local head = p.Character:FindFirstChild("Head") or p.Character.PrimaryPart
                        if head then
                            local bGui = Instance.new("BillboardGui")
                            bGui.Name = "ClickTPPLName"
                            bGui.Adornee = head
                            bGui.Size = UDim2.new(0, 180, 0, 30)
                            bGui.StudsOffset = Vector3.new(0, 2.8, 0)
                            bGui.AlwaysOnTop = true -- Visível através das paredes!
                            
                            local text = Instance.new("TextLabel")
                            text.Size = UDim2.new(1, 0, 1, 0)
                            text.BackgroundTransparency = 1
                            text.Font = Style.Font.Title
                            text.TextSize = Style.Size.Control
                            text.TextColor3 = teamColor
                            text.TextStrokeTransparency = 0
                            text.TextStrokeColor3 = Color3.fromRGB(0, 0, 0)
                            text.Text = (p.DisplayName or p.Name)
                            text.Parent = bGui
                            bGui.Parent = p.Character
                        end
                    end
                else
                    -- Se o ESP principal de nomes estiver ligado, remove qualquer nome do Click TP PL para não ter nomes duplicados
                    local existingName = p.Character:FindFirstChild("ClickTPPLName")
                    if existingName then existingName:Destroy() end
                end
            end

            local function watch(p)
                if p==player then return end
                Runtime:Try("destaque TP",ApplyPlayerESP,p)
                table.insert(ClickTPPLConnections,Runtime:Connect(p.CharacterAdded,function()
                    Runtime:Delay(0.2,function() if ClickTPPLActive then Runtime:Try("destaque TP",ApplyPlayerESP,p) end end)
                end))
            end
            for _,p in ipairs(Runtime:GetPlayers()) do watch(p) end
            table.insert(ClickTPPLConnections,Runtime:Connect(Players.PlayerAdded,watch))

            -- 3. Ao clicar em um jogador (mesmo ATRÁS DE PAREDES), dá TP e respeita a Posição configurada (Em Cima, Atrás, Dentro)!
            local UIS = game:GetService("UserInputService")
            local LocalPlayer = game:GetService("Players").LocalPlayer

            local connClick = Runtime:Connect(UIS.InputBegan, function(input, gpe)
                if not ClickTPPLActive then return end
                if input.UserInputType == Enum.UserInputType.MouseButton1 then
                    local mousePos = UIS:GetMouseLocation()
                    local camera = workspace.CurrentCamera
                    if not camera then return end

                    -- Raycast da câmera ou busca em 2D na tela pelo jogador sob o cursor
                    local targetPlayer = nil
                    local closestScreenDist = 50 -- Raio de tolerância em pixels no clique da tela

                    for _, p in pairs(game:GetService("Players"):GetPlayers()) do
                        if p ~= LocalPlayer and p.Character then
                            local hrp = p.Character:FindFirstChild("HumanoidRootPart")
                            local head = p.Character:FindFirstChild("Head")
                            local hum=p.Character:FindFirstChildOfClass("Humanoid")
                            if hrp and head and hum and hum.Health>0 then
                                local screenPos, onScreen = camera:WorldToViewportPoint(hrp.Position)
                                if onScreen then
                                    local dist2D = (Vector2.new(screenPos.X, screenPos.Y) - Vector2.new(mousePos.X, mousePos.Y)).Magnitude
                                    if dist2D < closestScreenDist then
                                        closestScreenDist = dist2D
                                        targetPlayer = p
                                    end
                                end
                            end
                        end
                    end

                    if targetPlayer and targetPlayer.Character and targetPlayer.Character:FindFirstChild("HumanoidRootPart") then
                        local myChar = LocalPlayer.Character
                        if myChar and myChar:FindFirstChild("HumanoidRootPart") then
                            local targetHRP = targetPlayer.Character.HumanoidRootPart
                            
                            -- Respeitar a configuração de posição do TP ("Em Cima", "Atrás", "Dentro")
                            local posMode = (KillAuraCore and KillAuraCore.GetPositionMode and KillAuraCore:GetPositionMode()) or "Em Cima"
                            local targetCFrame = targetHRP.CFrame

                            if posMode == "Atrás" then
                                targetCFrame = targetHRP.CFrame * CFrame.new(0, 0, 4)
                            elseif posMode == "Dentro" then
                                targetCFrame = targetHRP.CFrame
                            else -- "Em Cima" (Padrão)
                                targetCFrame = targetHRP.CFrame * CFrame.new(0, 4.5, 0)
                            end

                            myChar:SetPrimaryPartCFrame(targetCFrame)
                            
                            game:GetService("StarterGui"):SetCore("SendNotification", {
                                Title = "ShiKopo",
                                Text = "Teleportado para: " .. (targetPlayer.DisplayName or targetPlayer.Name) .. " (" .. posMode .. ")",
                                Duration = 2.5
                            })

                            -- Auto desativa o sistema e restaura a tela!
                            DisableClickTPPL()
                        end
                    end
                end
            end)
            table.insert(ClickTPPLConnections, connClick)
        end

        local function ToggleClickTPPL(btnRef)
            if ClickTPPLActive then
                DisableClickTPPL()
            else
                EnableClickTPPL(btnRef)
            end
        end

        -- Os seletores de destino pertencem à extensão de TP.
        local killAuraToggle = TP:Toggle("Tp player", (KillAuraCore and KillAuraCore.IsEnabled and KillAuraCore:IsEnabled()) or false, function(v)
            if KillAuraCore then KillAuraCore:SetEnabled(v) end
        end, nil, "Click TP", function()
            if KillAuraCore and KillAuraCore.TeleportOnce then
                local res = KillAuraCore:TeleportOnce()
                if res then
                    game:GetService("StarterGui"):SetCore("SendNotification", {Title="ShiKopo", Text="Teleportado para: " .. (res.DisplayName or res.Name), Duration=2})
                else
                    game:GetService("StarterGui"):SetCore("SendNotification", {Title="ShiKopo", Text="Nenhum alvo encontrado para TP!", Duration=2})
                end
            end
        end, "Click TP PL", ToggleClickTPPL)
        ConfigManager:Register("killAuraEnabled", killAuraToggle)
    
        local function GetPlayersList(leaving)
            local list = {"Todos", "Amigos"}
            for _, p in pairs(game:GetService("Players"):GetPlayers()) do
                if p ~= leaving and p ~= game:GetService("Players").LocalPlayer then
                    table.insert(list, p.Name)
                end
            end
            return list
        end
    
        local destination = TP:Lists("Destino")
        local TargetDrop = destination:Dropdown("Alvo", GetPlayersList(), "Todos", function(val)
            if KillAuraCore then KillAuraCore:SetTargetMode(val) end
        end)
    
        Runtime:Connect(game:GetService("Players").PlayerAdded, function() pcall(function() TargetDrop:Refresh(GetPlayersList()) end) end)
        Runtime:Connect(game:GetService("Players").PlayerRemoving, function(leaving) TargetDrop:Refresh(GetPlayersList(leaving)) end)
    
        local function GetTeamsList()
            local list = {"Nada"}
            pcall(function()
                for _, t in pairs(game:GetService("Teams"):GetTeams()) do
                    table.insert(list, t.Name)
                end
            end)
            return list
        end
    
        ConfigManager:Register("tpTarget",TargetDrop)
        local TeamDrop = destination:Dropdown("TP Time", GetTeamsList(), "Nada", function(val)
            if KillAuraCore then KillAuraCore:SetTeamTarget(val) end
        end)
    
        ConfigManager:Register("tpTeam",TeamDrop)
        local posDrop = destination:Dropdown("Posição do TP", {"Em Cima", "Atrás", "Dentro"}, (KillAuraCore and KillAuraCore:GetPositionMode()) or "Em Cima", function(val)
            if KillAuraCore then KillAuraCore:SetPositionMode(val) end
        end)
        ConfigManager:Register("tpPositionMode", posDrop)
        Runtime:Connect(game:GetService("Teams").ChildAdded, function() pcall(function() TeamDrop:Refresh(GetTeamsList()) end) end)
        Runtime:Connect(game:GetService("Teams").ChildRemoved, function() pcall(function() TeamDrop:Refresh(GetTeamsList()) end) end)

        -- >>> TP CLICK MOD (Teleporte ao Segurar Tecla + Clique M1)
        local tpClickEnabled = false
        local tpClickKey = Enum.KeyCode.E

        local tpClickToggle = TP:ToggleKeybind("TP Click", false, Enum.KeyCode.E, function(v)
            tpClickEnabled = v
        end, function(k)
            tpClickKey = k
        end)
        ConfigManager:Register("tpClickEnabled", tpClickToggle)

        local UIS = game:GetService("UserInputService")
        local Players = game:GetService("Players")

        Runtime:Connect(UIS.InputBegan, function(input, gameProcessed)
            if gameProcessed then return end
            if not tpClickEnabled then return end

            if input.UserInputType == Enum.UserInputType.MouseButton1 then
                if Runtime:KeyDown(tpClickKey) then
                    local player = Players.LocalPlayer
                    if player and player.Character then
                        local mouse = player:GetMouse()
                        if mouse and mouse.Hit then
                            local hrp = player.Character:FindFirstChild("HumanoidRootPart")
                            if hrp then
                                local targetPos = mouse.Hit.Position + Vector3.new(0, 3.5, 0)
                                player.Character:SetPrimaryPartCFrame(CFrame.new(targetPos))
                            end
                        end
                    end
                end
            end
        end)
    end)
end -- End User Block

-- >>> TAB: VISUAL
do
    local Visual = Win:Tab("Visual")

    local ESPGroup = Visual:Group("ESP Jogadores")
    local outline = ESPGroup:OutlineButton(function(enabled)
        Win:PreviewAvatar(enabled)
    end)
    ConfigManager:Register("avatarPreviewEnabled",outline)

    local espToggle = ESPGroup:Toggle("Ativar ESP (Box)", ESPCore:IsEnabled(), function(v)
        ESPCore:SetEnabled(v)
    end, function(sub)
        sub:SetTitle("ESP")
        sub:SetWidth(320)
        local env = getgenv()
        local colors,lockColors = {},nil
        local teamColors = sub:Toggle("Cor do time",env.ESPTeamColors==true,function(value)
            env.ESPTeamColors=value
            lockColors(value)
        end)
        ConfigManager:Register("espTeamColors",teamColors)
        local function coloredToggle(label,key,field)
            local toggle = sub:Toggle(label,env[field]==true,function(v) env[field]=v end)
            ConfigManager:Register(key,toggle)
            local colorKey = field.."Color"
            local color = sub:Color(toggle,function(value) env[colorKey]=value end)
            table.insert(colors,color)
            ConfigManager:Register(key.."Color",color)
            ConfigManager:Register(key.."RGB",color.RGB)
        end
        coloredToggle("Box","espBox","ESPBox")
        coloredToggle("Mostrar Nomes","espNames","ESPNames")

        local espHealthToggle = sub:Toggle("Barra de Vida", (getgenv().ESPHealth or false), function(v)
            getgenv().ESPHealth = v
        end)
        ConfigManager:Register("espHealth", espHealthToggle)

        coloredToggle("Linhas (Tracers)","espTracers","ESPTracers")

        lockColors=sub:ColorLock(teamColors,colors)
        lockColors(teamColors.Get())

        local espInventoryToggle = sub:Toggle("Mostrar Inventário (Barra)", (getgenv().ESPInventory or false), function(v)
            getgenv().ESPInventory = v
        end)
        ConfigManager:Register("espInventory", espInventoryToggle)
    end)
    ConfigManager:Register("espEnabled", espToggle)

    -- ============================================
    -- GRUPO: MINIMAPA (RADAR)
    -- ============================================
    local MinimapGroup = Visual:Group("Minimapa (Radar)",2)
    local minimapToggle = MinimapGroup:Toggle("Ativar Minimapa", MinimapCore:IsEnabled(), function(v)
        MinimapCore:SetEnabled(v)
    end, function(sub)
        local shapeSel,heading = sub:ShapeSelector("Formato", MinimapCore:IsRound(), function(isRound)
            MinimapCore:SetRound(isRound)
        end, MinimapCore:IsHeadingUp(), function(value)
            MinimapCore:SetHeadingUp(value)
        end)
        ConfigManager:Register("minimapHeadingUp",heading)
        ConfigManager:Register("minimapRound", shapeSel)

        local lockToggle = sub:Toggle("Travar (Não Arrastar)", MinimapCore:IsLocked(), function(v)
            MinimapCore:SetLocked(v)
        end)
        ConfigManager:Register("minimapLocked", lockToggle)

        local terrainToggle = sub:Toggle("Mostrar Mapa (Terreno)", MinimapCore:IsTerrain(), function(v)
            MinimapCore:SetTerrain(v)
        end)
        ConfigManager:Register("minimapTerrain", terrainToggle)

        local sizeSlider = sub:Slider("Tamanho do HUD", MinimapCore.MinSize, MinimapCore.MaxSize, MinimapCore:GetSize(), function(v)
            MinimapCore:SetSize(v)
        end)
        ConfigManager:Register("minimapSize", sizeSlider)

        local zoomSlider = sub:Slider("Distância (Zoom)", MinimapCore.MinZoom, MinimapCore.MaxZoom, MinimapCore:GetZoom(), function(v)
            MinimapCore:SetZoom(v)
        end)
        ConfigManager:Register("minimapZoom", zoomSlider)

        local renderSlider = sub:Slider("Render", 100, 2000, MinimapCore:GetRender(), function(v)
            MinimapCore:SetRender(v)
        end)
        ConfigManager:Register("minimapRender", renderSlider)
    end)
    ConfigManager:Register("minimapEnabled", minimapToggle)
    
end -- End Visual Block

-- >>> TAB: LOCAL PLAYER
do
    local Local = Win:Tab("Local")
    local CharGroup = Local:Group("Personagem")
    local respawnToggle = CharGroup:Toggle("Respawn Onde Morreu", RespawnCore:IsEnabled(), function(v)
        RespawnCore:SetEnabled(v)
    end)
    ConfigManager:Register("respawnEnabled", respawnToggle)

    local UtilityGroup = Local:Group("Utilidades")
    UtilityGroup:Bind("Tecla Soltar Cursor", (getgenv().UnlockMouseKey or Enum.KeyCode.RightControl), function(key)
        getgenv().UnlockMouseKey = key
    end)
    UtilityGroup:Button("Resetar Cursor (Emergência)", function()
        MouseUnlocker:SetUnlocked(true)
        task.wait(0.1)
        MouseUnlocker:SetUnlocked(false)
    end)

    local AntiAFKGroup = Local:Group("Anti-AFK",2)

    -- Mini-HUD Creation
    local AFKHud = Instance.new("Frame")
    AFKHud.Name = "AFKHud"
    AFKHud.Size = UDim2.new(0, 220, 0, 100)
    AFKHud.Position = UDim2.new(0.5, -110, 0.05, 0) -- Top Center-ish
    AFKHud.BackgroundColor3 = Themes.Background
    AFKHud.BorderSizePixel = 0
    AFKHud.Visible = false
    AFKHud.Parent = SG
    AFKHud.Active = true
    Win.Draggable(AFKHud)

    local AFKCorner = Instance.new("UICorner"); AFKCorner.CornerRadius = UDim.new(0,Style.Radius.Panel); AFKCorner.Parent = AFKHud
    local AFKStroke = Instance.new("UIStroke"); Style.paint(AFKStroke,"Color","Accent"); AFKStroke.Thickness = 1; AFKStroke.Parent = AFKHud

    -- Title
    local TitleLab = Instance.new("TextLabel")
    TitleLab.Text = "Anti Afk"
    TitleLab.Size = UDim2.new(1, 0, 0, 30)
    TitleLab.Position = UDim2.new(0, 0, 0, 5)
    TitleLab.BackgroundTransparency = 1
    TitleLab.Font = Style.Font.Title
    TitleLab.TextSize = 18
    Style.paint(TitleLab,"TextColor3","Accent")
    TitleLab.Parent = AFKHud

    -- Divider
    local Div = Instance.new("Frame")
    Div.Size = UDim2.new(1, -20, 0, 1)
    Div.Position = UDim2.new(0, 10, 0, 35)
    Div.BackgroundColor3 = Themes.Border
    Div.BorderSizePixel = 0
    Div.Parent = AFKHud

    -- Status
    local StatusLab = Instance.new("TextLabel")
    StatusLab.Text = "Status: ativo"
    StatusLab.Size = UDim2.new(1, 0, 0, 25)
    StatusLab.Position = UDim2.new(0, 0, 0, 40)
    StatusLab.BackgroundTransparency = 1
    StatusLab.Font = Style.Font.Title
    StatusLab.TextSize = 16
    StatusLab.TextColor3 = Themes.Text
    StatusLab.Parent = AFKHud

    -- Time
    local TimeLab = Instance.new("TextLabel")
    TimeLab.Text = "Tempo: 00:00:00"
    TimeLab.Size = UDim2.new(1, 0, 0, 25)
    TimeLab.Position = UDim2.new(0, 0, 0, 65)
    TimeLab.BackgroundTransparency = 1
    TimeLab.Font = Style.Font.Body
    TimeLab.TextSize = 16
    TimeLab.TextColor3 = Themes.Text
    TimeLab.Parent = AFKHud

    -- Logic
    local antiAfkEnabled = false
    local startTime = os.time() 

    Runtime:Connect(game:GetService("Players").LocalPlayer.Idled, function()
        if antiAfkEnabled then
            local vu = game:GetService("VirtualUser")
            vu:CaptureController()
            vu:ClickButton2(Vector2.new())
        end
    end)

    local function UpdateTimer()
        if not AFKHud.Visible then return end
        local diff = os.time() - startTime
        local h = math.floor(diff / 3600)
        local m = math.floor((diff % 3600) / 60)
        local s = diff % 60
        TimeLab.Text = string.format("Tempo: %02d:%02d:%02d", h, m, s)
    end

    local antiAfkToggle = AntiAFKGroup:Toggle("Ativar Anti-AFK", false, function(v)
        antiAfkEnabled = v
        AFKHud.Visible = v
        if v then startTime=os.time(); UpdateTimer() end
        Runtime:SetJob("AntiAFKTimer",v,RunService.Heartbeat,1,UpdateTimer)
    end)
    ConfigManager:Register("antiAfkEnabled", antiAfkToggle)

    -- >>> CATEGORIA: AUTO CLICK
    local AutoClickGroup = Local:Group("Auto Click",2)
    local autoClickToggle = AutoClickGroup:ToggleKeybind("Selecionar/Ativar Auto Click", AutoClickerCore:IsMainEnabled(), AutoClickerCore:GetTriggerKey(), function(v)
        AutoClickerCore:SetMainEnabled(v)
    end, function(k)
        AutoClickerCore:SetTriggerKey(k)
    end, function(sub)
        local intervalInput = sub:Input("Intervalo de Clique", AutoClickerCore:GetIntervalMS(), 1, 10000, function(v)
            AutoClickerCore:SetIntervalMS(v)
        end, "ms")
        ConfigManager:Register("autoClickInterval", intervalInput)

        sub:KeyboardMouseDisplay(AutoClickerCore:GetClickTarget(), function(selectedTarget)
            AutoClickerCore:SetClickTarget(selectedTarget)
        end)
    end)
    ConfigManager:Register("autoClickEnabled", autoClickToggle)
end -- End Local Block



-- >>> TAB: CONFIGURAÇÕES
do
    local Settings = Win:Tab("Configs")

    local appearance = Settings:Group("Aparência")
    local theme = appearance:Dropdown("Tema", Style.Names, Style.Names[1], Style.apply)
    ConfigManager:Register("uiTheme", theme)

    local teleport = game:GetService("TeleportService")
    local arrived,data = pcall(function() return teleport:GetLocalPlayerTeleportData() end)
    local autoReexecuteReload = arrived and type(data)=="table" and data.ShiKopoPlace==game.PlaceId
        and type(data.ShiKopoRequest)=="string"
    local pending,preparing
    local function failed(message)
        pending=nil
        Notify("Falha ao iniciar a reconexão. "..tostring(message))
    end
    if teleport.TeleportInitFailed then
        Runtime:Connect(teleport.TeleportInitFailed,function(who,_,message,place)
            if pending and who==player and place==game.PlaceId then failed(message) end
        end)
    end

    -- A fila recebe só o caminho local e a identificação desta viagem.
    local reopen = [==[
local request,path,place,version=%q,%q,%s,%q
local players=game:GetService("Players")
local deadline=os.clock()+45
while not game:IsLoaded() or not players.LocalPlayer do
    if os.clock()>=deadline then warn("ShiKopo: tempo de carregamento esgotado.") return end
    task.wait(0.1)
end
if game.PlaceId~=place then return end
local data=game:GetService("TeleportService"):GetLocalPlayerTeleportData()
if type(data)~="table" or data.ShiKopoRequest~=request or data.ShiKopoPlace~=place then return end
local env=getgenv and getgenv() or _G
if not players.LocalPlayer:WaitForChild("PlayerGui",15) then warn("ShiKopo: PlayerGui indisponível.") return end
local ok,err=pcall(function()
    local source=readfile(path)
    assert(#source<=2097152 and source:find(version,1,true),"cópia local alterada")
    local start,reason=loadstring(source)
    assert(start,reason)
    if env.ShiKopoRuntime and env.ShiKopoRuntime.Alive then return end
    local runtime=start()
    assert(runtime and runtime.Alive,"falha na inicialização")
end)
if not ok then warn("ShiKopo: "..tostring(err)) end
]==]
    local function schedule(request)
        if studioTest then return true end
        local queue=queue_on_teleport or queueonteleport or (syn and syn.queue_on_teleport)
            or (fluxus and fluxus.queue_on_teleport)
        if type(queue)~="function" then return false,"Fila de teleporte indisponível." end
        if type(readfile)~="function" or type(loadstring)~="function" then return false,"Leitura ou execução local indisponível." end
        local marker='Version = "'..Runtime.Version..'"'
        local reason="Falta ShiKopo/ShiKopo.lua."
        for _,path in ipairs({"ShiKopo/ShiKopo.lua","ShiKopo.lua"}) do
            local ok,source=pcall(readfile,path)
            if ok and type(source)=="string" then
                if #source<=2097152 and source:find(marker,1,true) and source:find("-- ShiKopo.lua",1,true)==1 then
                    local valid,compiled=pcall(loadstring,source)
                    if valid and type(compiled)=="function" then
                        local result=queue(string.format(reopen,request,path,string.format("%.0f",game.PlaceId),marker))
                        return result~=false,"A fila recusou a reabertura."
                    end
                end
                reason="Atualize ShiKopo.lua para "..Runtime.Version.."."
            end
        end
        return false,reason
    end
    local ServerGroup = Settings:Group("Servidores",2)
    ServerGroup:ActionButton("Reload no Server", "Reload", function()
        if pending or preparing then return end
        ConfigManager:Flush()
        preparing=true
        local message = "Reconectando..."
        local travel
        if autoReexecuteReload then
            local ok,scheduled,reason=pcall(function()
                local request=HttpService:GenerateGUID(false)
                local accepted,why=schedule(request)
                if accepted then travel={ShiKopoRequest=request,ShiKopoPlace=game.PlaceId} end
                return accepted,why
            end)
            if not ok or not scheduled then
                message="Reconectando sem reexecução. "..(ok and reason or "Falha ao preparar o Hub.")
            else
                message="Reconectando com o ShiKopo..."
            end
        end
        preparing=false
        if not Runtime.Alive then return end
        if travel then pending=travel end
        Notify(message)
        local connected,err=pcall(function()
            if #Players:GetPlayers()<=1 or game.JobId=="" then
                teleport:Teleport(game.PlaceId,player,travel)
            else
                teleport:TeleportToPlaceInstance(game.PlaceId,game.JobId,player,nil,travel)
            end
        end)
        if not connected then
            failed(err)
        elseif travel then
            Runtime:Delay(30,function() if pending==travel then pending=nil end end)
        end
    end, false)
    local autoToggle = ServerGroup:Toggle("Autoexecutar script",autoReexecuteReload,function(v)
        autoReexecuteReload = v
    end)
    ConfigManager:Register("autoReexecuteReload",autoToggle)
    local row = autoToggle.Frame
    local caption = row:FindFirstChildOfClass("TextLabel")
    caption.Position = UDim2.fromOffset(26,0)
    caption.Size = UDim2.new(1,-82,1,0)
    local stem = Instance.new("Frame")
    stem.Name = "Branch"
    stem.Position = UDim2.fromOffset(11,0)
    stem.Size = UDim2.fromOffset(1,15)
    stem.BorderSizePixel = 0
    Style.paint(stem,"BackgroundColor3","TextDim")
    stem.Parent = row
    local arm = Instance.new("Frame")
    arm.Position = UDim2.fromOffset(0,14)
    arm.Size = UDim2.fromOffset(10,1)
    arm.BorderSizePixel = 0
    Style.paint(arm,"BackgroundColor3","TextDim")
    arm.Parent = stem

    -- >>> CATEGORIA: CÂMERA & SHIFT LOCK
    local CameraGroup = Settings:Group("Câmera & Shift Lock")
    local freeShiftLockToggle
    freeShiftLockToggle = CameraGroup:ToggleKeybind("Shift Lock Livre (Corpo Desbloqueado)", FreeShiftLockCore:IsEnabled(), FreeShiftLockCore:GetTriggerKey(), function(v)
        FreeShiftLockCore:SetEnabled(v)
    end, function(k)
        FreeShiftLockCore:SetTriggerKey(k)
    end, function(sub)
        local shoulderOffsetSlider = sub:Slider("Deslocamento de Ombro", 0, 40, math.floor((getgenv().FreeShiftLockOffset or 1.75) * 10), function(v)
            getgenv().FreeShiftLockOffset = v / 10
        end, function(v)
            return string.format("%.1f", v / 10)
        end, function(value) return math.round(math.clamp(value,0,4)*10) end)
        ConfigManager:Register("freeShiftLockOffset", shoulderOffsetSlider)

        local crosshairToggle = sub:Toggle("Mira Central (Crosshair)", FreeShiftLockCore:GetShowCrosshair(), function(v)
            FreeShiftLockCore:SetShowCrosshair(v)
        end)
        ConfigManager:Register("freeShiftLockCrosshair", crosshairToggle)
    end)
    ConfigManager:Register("freeShiftLockEnabled", freeShiftLockToggle)
    
    getgenv().ToggleFreeShiftLockUI = function()
        if freeShiftLockToggle and freeShiftLockToggle.Set and freeShiftLockToggle.Get then
            freeShiftLockToggle.Set(not freeShiftLockToggle.Get())
        else
            FreeShiftLockCore:SetEnabled(not FreeShiftLockCore:IsEnabled())
        end
    end

    local PerfGroup=Settings:Group("Desempenho",2)
    local profile=PerfGroup:Dropdown("Perfil de desempenho",{"Econômico","Equilibrado","Alta atualização"},Runtime.Profile,function(value) Runtime:SetProfile(value) end)
    ConfigManager:Register("performanceProfile",profile)
    local simple = PerfGroup:Toggle("Interface simples de desempenho",true,function(enabled)
        Win:ShowMeter(enabled)
    end)
    ConfigManager:Register("performanceMeter",simple)

    -- The cap is a setting, never a sample for the performance meter.
    do
        local unlock = PerfGroup:Toggle("Desbloquear FPS",false,function() end)
        local draw = unlock.Set
        local original,applied,read,write,requested
        local function limit()
            local ok,n = pcall(read)
            if ok and type(n)=="number" and n>=0 and n<math.huge then return n end
        end
        -- An earlier session may leave the client uncapped, even with a fresh toggle.
        local function baseline()
            read,write = env.getfpscap or getfpscap,env.setfpscap or setfpscap
            if type(read)~="function" or type(write)~="function" then return nil end
            local current = limit()
            if current and current>0 and current<=240 then return current end
            local ok,result = pcall(write,240)
            if not ok or result==false then return nil end
            local verified = limit()
            if verified and verified>0 and verified<=240 then return verified end
            -- Some clients never expose the cap. Keep a positive restoration target.
            if verified==nil then return 240 end
        end
        if not baseline() and type(write)=="function" and type(read)=="function" then
            warn("[ShiKopo FPS] Não foi possível confirmar o limite inicial de 240 FPS.")
        end
        local function restore()
            Runtime:SetJob("FPSCheck",false)
            if original==nil then return true end
            local current = limit()
            if current==nil or current==applied or current==requested then
                local ok,result = pcall(write,original)
                local verified = limit()
                if verified==nil and ok and result~=false then
                    warn("[ShiKopo FPS] Restauração solicitada para "..original.." FPS sem leitura de confirmação.")
                elseif verified~=original then
                    Notify("Não foi possível confirmar a restauração do limite de FPS.")
                    return false
                end
            end
            original,applied,requested = nil,nil,nil
            return true
        end
        Runtime:AddCleanup(restore)
        Runtime:Connect(Players.PlayerRemoving,function(leaving)
            if leaving==player then restore() end
        end)
        unlock.Set = function(enabled)
            if not enabled then
                if not restore() then return false end
                return draw(false)
            end
            if unlock.Get() then return end
            if original~=nil and not restore() then return false end
            local before = baseline()
            if not before then
                Notify(type(write)~="function" and "O ambiente não permite ajustar FPS." or
                    type(read)~="function" and "O ambiente não permite consultar FPS." or
                    "O ambiente não confirmou o limite inicial. Verifique as configurações do Roblox.")
                return false
            end
            original = before
            local function elevated(value)
                return value==0 or (value and value>math.max(240,before))
            end
            local function request(value)
                requested = value
                local ok,result = pcall(write,value)
                applied = limit()
                print(string.format("[ShiKopo FPS] Limite anterior %s FPS | Pedido %s",
                    tostring(before),value==0 and "sem limite" or tostring(value).." FPS"))
                if not ok or result==false then
                    warn("[ShiKopo FPS] Pedido recusado: "..tostring(result))
                end
                return ok and result~=false
            end
            local accepted = request(0)
            draw(true)
            Notify("Testando limite de FPS. Aguarde a medição.")
            local frames,started = 0,os.clock()
            local waiting = not elevated(applied)
            Runtime:SetJob("FPSCheck",true,RunService.RenderStepped,0,function()
                -- Count render callbacks against elapsed time, independently of render dt.
                local seconds = os.clock()-started
                if waiting then
                    -- Some clients report the previous setting until the next frames.
                    if seconds+1e-6<0.5 then return end
                    applied = limit()
                    if not elevated(applied) and applied and before<480 then
                        accepted = request(480)
                    end
                    started,waiting = os.clock(),false
                    return
                end
                frames += 1
                if seconds+1e-6<3 then return end
                Runtime:SetJob("FPSCheck",false)
                local rate = math.round(frames/seconds*10)/10
                local current = limit()
                local measured = accepted and before<=240 and rate>240 and (current==nil or current==before)
                local keep = elevated(current) or measured
                local average = string.format("%.1f",rate):gsub("%.",",")
                local message
                if not keep then
                    local restored = restore()
                    draw(false)
                    if not restored then return end
                    if rate<=240 then
                        message = "A média de "..average.." FPS não superou 240 FPS. Opção desativada."
                    else
                        message = "Média de "..average.." FPS. Alteração do limite não confirmada."
                    end
                else
                    applied = current
                    if rate>240 then
                        message = "240 FPS superados. Média de "..average.." FPS em 3 s."
                    else
                        local setting = current==0 and "O ambiente informa FPS sem limite" or "Limite de "..current.." FPS"
                        message = setting..". Média de "..average.." FPS em 3 s."
                    end
                end
                print(string.format("[ShiKopo FPS] %s | %d quadros em %.3f s%s",message,frames,seconds,
                    current and (" | Limite consultado: "..(current==0 and "sem limite" or current.." FPS")) or ""))
                Notify(message)
            end)
        end
        ConfigManager:Register("fpsUnlock",unlock)
    end
    local decorations=PerfGroup:Toggle("Efeitos decorativos",false,function(value) Runtime.SetDecorations(value) end)
    ConfigManager:Register("decorationsEnabled",decorations)
    ConfigManager.Profiling=PerfGroup:Toggle("Medir custo das funções",false,function(value) Runtime.Profiling=value end)
    PerfGroup:Button("Mostrar diagnóstico",function()
        local info=Runtime:GetDiagnostics()
        print("[ShiKopo] "..HttpService:JSONEncode(info))
        Notify("Diagnóstico exibido no console do executor.")
    end)
    PerfGroup:Button("Descarregar HUB",function() Runtime:Destroy() end)
    local ManagerGroup = Settings:Group("Gerenciamento")

    local function Notify(msg)
        game:GetService("StarterGui"):SetCore("SendNotification", {Title="ShiKopo", Text=msg, Duration=3})
    end

    local automatic
    automatic=ManagerGroup:Toggle("Salvar automaticamente",false,function(on)
        if not ConfigManager:SetAutomatic(on) then
            Runtime:Delay(0,function() automatic.Set(not on) end)
        end
    end)
    ConfigManager.Automatic=automatic
    ManagerGroup:ProfilePicker()
    ManagerGroup:Button("Salvar Configurações", function()
        if writefile then
            local success = ConfigManager:Save()
            if success then
                Notify("Configurações salvas em ShiKopo/Config.json!")
            else
                Notify("Erro ao salvar: "..tostring(ConfigManager.LastError))
            end
        else
            Notify("Executor não suporta writefile")
        end
    end)

    ManagerGroup:Button("Carregar Configurações", function()
        if isfile then
            local success = ConfigManager:Load()
            if success then
                Notify(ConfigManager.LastRecovery and "Configurações recuperadas do backup." or "Configurações carregadas com sucesso!")
            else
                Notify("Erro ao carregar: "..tostring(ConfigManager.LastError))
            end
        else
            Notify("Executor não suporta isfile")
        end
    end)

    local InfoGroup = Settings:Group("Informações",2)
    local avatar,display,handle,initial = InfoGroup:Credits()
    local discordId = "1399195457326026792"
    local currentHash,refreshTimer,busy
    local nextCheck = 0
    local function fetch(url)
        local send = request or http_request or (syn and syn.request)
        if type(send)=="function" then
            local result = send({Url=url,Method="GET"})
            assert(result.StatusCode==200)
            return result.Body
        end
        return game:HttpGet(url,true)
    end
    local function showPhoto(hash)
        local register = getcustomasset or getsynasset
        if not register or not writefile or hash==currentHash then return end
        local path = FOLDER_NAME.."/Discord-"..discordId.."-"..hash..".png"
        local function valid(bytes)
            return type(bytes)=="string" and #bytes>=45 and #bytes<=262144
                and bytes:sub(1,8)=="\137PNG\r\n\26\n" and bytes:sub(13,16)=="IHDR"
                and bytes:sub(-8,-5)=="IEND"
        end
        if not (isfile and readfile and isfile(path) and valid(readfile(path))) then
            -- Avatar padrão do Discord para este ID, (id >> 22) % 6 = 5.
            local url = hash=="default" and "https://cdn.discordapp.com/embed/avatars/5.png"
                or "https://cdn.discordapp.com/avatars/"..discordId.."/"..hash..".png?size=128"
            local png = fetch(url)
            if not Runtime.Alive or not valid(png) then return end
            EnsureFolder()
            writefile(path,png)
        end
        local asset = register(path)
        if Runtime.Alive and type(asset)=="string" and asset~="" then
            avatar.Image,currentHash = asset,hash
        end
    end
    local function updateProfile()
        local body = fetch("https://japi.rest/discord/v1/user/"..discordId)
        assert(type(body)=="string" and #body<65536)
        local profile = HttpService:JSONDecode(body).data
        assert(profile.id==discordId and type(profile.username)=="string"
            and #profile.username<=32 and profile.username:match("^[%w_.]+$"))
        local name = profile.global_name or profile.username
        assert(type(name)=="string" and #name>0 and #name<=128 and not name:find("%c"))
        local hash = profile.avatar or "default"
        assert(type(hash)=="string")
        local hex = hash:gsub("^a_","")
        assert(hash=="default" or (#hex==32 and hex:match("^%x+$")))
        if not Runtime.Alive then return end
        display.Text,handle.Text = name,"@"..profile.username
        initial.Text = name:sub(1,utf8.offset(name,2)-1)
        pcall(showPhoto,hash)
    end
    local function refresh()
        Runtime:Cancel(refreshTimer)
        refreshTimer = nil
        if not Settings.Page.Visible or not Runtime.Gui.Main.Visible or busy then return end
        if os.clock()<nextCheck then
            refreshTimer = Runtime:Delay(nextCheck-os.clock(),refresh)
            return
        end
        busy = true
        Runtime:Spawn(function()
            local ok = pcall(updateProfile)
            if not Runtime.Alive then return end
            if not ok and not currentHash then pcall(showPhoto,"90ab2740b75c72764035e56454319c20") end
            busy,nextCheck = false,os.clock()+(ok and 300 or 60)
            if Runtime.Alive then refresh() end
        end)
    end
    Runtime:Connect(Settings.Page:GetPropertyChangedSignal("Visible"),refresh)
    Runtime:Connect(Runtime.Gui.Main:GetPropertyChangedSignal("Visible"),refresh)
    InfoGroup:Button("Ver versão", function() Notify("ShiKopo — versão " .. Runtime.Version) end)
end -- End Settings Block

Runtime.Modules={Flight=Flight,MouseUnlocker=MouseUnlocker,RespawnCore=RespawnCore,TeamManager=TeamManager,AimbotCore=AimbotCore,
    KillAuraCore=KillAuraCore,HitboxExpand=HitboxExpand,AutoShotCore=AutoShotCore,AutoClickerCore=AutoClickerCore,
    ESPCore=ESPCore,MinimapCore=MinimapCore,FreeShiftLockCore=FreeShiftLockCore,FlingCore=FlingCore}
Runtime.ConfigManager=ConfigManager
ConfigManager:StartAutomatic()
Win.Reveal()
Runtime.Initializing=false
env.ShiKopoLoaded=true
end -- Bootstrap

local ok,err=xpcall(Bootstrap,function(value) return debug.traceback(tostring(value),2) end)
if not ok then
    Runtime:Report("inicialização",err)
    Runtime:Destroy()
    warn("ShiKopo não iniciou: "..tostring(err))
    return nil
end
return Runtime
