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

