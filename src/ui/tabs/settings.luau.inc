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

