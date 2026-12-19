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
    end, false, function(sub)
        local autoToggle = sub:Toggle("Auto-Executar Script ao Reconectar", false, function(v)
            autoReexecuteReload = v
        end)
        ConfigManager:Register("autoReexecuteReload", autoToggle)
    end)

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
        local original,applied,read,write
        local function limit()
            local ok,n = pcall(read)
            if ok and type(n)=="number" and n>=0 and n<math.huge then return n end
        end
        local function restore()
            Runtime:SetJob("FPSCheck",false)
            if original==nil then return true end
            local current = limit()
            if applied==nil or current==nil or current==applied then
                pcall(write,original)
                if limit()~=original then
                    Notify("Não foi possível confirmar a restauração do limite de FPS.")
                    return false
                end
            end
            original,applied = nil,nil
            return true
        end
        Runtime:AddCleanup(restore)
        unlock.Set = function(enabled)
            if not enabled then
                if not restore() then return false end
                return draw(false)
            end
            if unlock.Get() then return end
            if original~=nil and not restore() then return false end
            read,write = env.getfpscap or getfpscap,env.setfpscap or setfpscap
            local before = type(read)=="function" and limit()
            if not before or type(write)~="function" then
                Notify("Controle de FPS indisponível neste ambiente.")
                return false
            end
            if before==0 then
                Notify("O ambiente já informa FPS sem limite.")
                return false
            end
            local ok,result = pcall(write,0)
            local after = limit()
            if not ok or result==false or not after or (after~=0 and after<=math.max(240,before)) then
                if after~=before then
                    original,applied = before,after
                    restore()
                end
                Notify("Desbloqueio não confirmado. Confira o limite de FPS.")
                return false
            end
            original,applied = before,after
            draw(true)
            Notify(after==0 and "Ambiente informa FPS sem limite. Medindo..." or
                "Novo limite informado: "..after.." FPS. Medindo...")
            local frames,seconds = 0,0
            Runtime:SetJob("FPSCheck",true,RunService.RenderStepped,0,function(dt)
                if not (dt>0 and dt<math.huge) then return end
                frames += 1
                seconds += dt
                if seconds<3 then return end
                Runtime:SetJob("FPSCheck",false)
                local rate = frames/seconds
                Notify(string.format("Média medida: %.1f FPS. %s",rate,
                    rate>240 and "Acima de 240." or "Acima de 240 não confirmado."))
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

