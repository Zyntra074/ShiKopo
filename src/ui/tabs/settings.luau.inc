-- >>> TAB: CONFIGURAÇÕES
do
    local Settings = Win:Tab("Configs")

    local appearance = Settings:Group("Aparência")
    local theme = appearance:Dropdown("Tema", Style.Names, Style.Names[1], Style.apply)
    ConfigManager:Register("uiTheme", theme)

    local AccessGroup = Settings:Group("Acessibilidade")
    AccessGroup:ActionButton("Acesso Rápido (Favoritos)", "Abrir", function()
        if Win and Win.ToggleFavHUD then
            Win:ToggleFavHUD()
        elseif getgenv().ToggleFavHUD then
            getgenv().ToggleFavHUD()
        end
    end, false)

    AccessGroup:ActionButton("Música", "Player", function()
        Win:ToggleMusic()
    end, false)

    local autoReexecuteReload = false

    local ServerGroup = Settings:Group("Servidores",2)
    ServerGroup:ActionButton("Reload no Server", "Reload", function()
        local TeleportService = game:GetService("TeleportService")
        local Players = game:GetService("Players")
        local LocalPlayer = Players.LocalPlayer

        if autoReexecuteReload then
            local queueTeleport=queue_on_teleport or (syn and syn.queue_on_teleport) or queueonteleport or (fluxus and fluxus.queue_on_teleport)
            if not queueTeleport or not isfile or not readfile or not isfile("ShiKopo/ShiKopo.lua") then
                Notify("Reexecução precisa de uma cópia local em ShiKopo/ShiKopo.lua e suporte do executor.")
                return
            end
            local ok,err=pcall(function()
                local source=readfile("ShiKopo/ShiKopo.lua")
                assert(#source<=2*1024*1024,"Cópia local excede o limite")
                queueTeleport("repeat task.wait() until game:IsLoaded(); local chunk,err=loadstring("..string.format("%q",source).."); assert(chunk,err); chunk()")
            end)
            if not ok then Notify("Não foi possível agendar a reexecução: "..tostring(err)); return end
        end

        game:GetService("StarterGui"):SetCore("SendNotification", {
            Title = "ShiKopo",
            Text = autoReexecuteReload and "Reconectando e reexecutando o script..." or "Reconectando ao mesmo servidor...",
            Duration = 3
        })

        pcall(function()
            if #Runtime:GetPlayers() <= 1 then
                TeleportService:Teleport(game.PlaceId, LocalPlayer)
            else
                TeleportService:TeleportToPlaceInstance(game.PlaceId, game.JobId, LocalPlayer)
            end
        end)
    end, false)
    local autoToggle = ServerGroup:Toggle("Autoexecutar script",false,function(v)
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
        end)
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
    PerfGroup:Toggle("Medir custo das funções",false,function(value) Runtime.Profiling=value end)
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
    InfoGroup:Button("Ver versão", function() Notify("ShiKopo — versão " .. Runtime.Version) end)
end -- End Settings Block

