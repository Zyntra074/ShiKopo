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
local flingPanel = studioTest or (script and script.Name == "ShiKopoFlingClient")
local guiRoot = flingPanel and playerGui or game:GetService("CoreGui")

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
    Version = "2.15.1", Alive = true, Initializing = true,
    Connections = {}, Resources = {}, Tasks = {}, Cleanups = {}, Jobs = {},
    Errors = {}, FailureSerial = 0, Stats = {}, Modules = {}, FriendCache = {},
    PlayerCache = nil, Profile = "Equilibrado", Profiling = false,
    Intervals = { ESP = 1/30, HighAlert = 1/20, Minimap = 1/20, Hitbox = 0.1 },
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
        ["Econômico"] = { ESP=1/20, HighAlert=1/10, Minimap=1/10, Hitbox=0.15, Map=150 },
        ["Equilibrado"] = { ESP=1/30, HighAlert=1/20, Minimap=1/20, Hitbox=0.1, Map=300 },
        ["Alta atualização"] = { ESP=1/60, HighAlert=1/30, Minimap=1/30, Hitbox=0.05, Map=600 },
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

