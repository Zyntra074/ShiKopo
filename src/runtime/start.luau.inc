Win.Reflow()
Notify("ShiKopo " .. Runtime.Version .. " Carregado!")
Notify("Use [Right Shift] para abrir/fechar o Menu!")

Runtime.Modules={MouseUnlocker=MouseUnlocker,RespawnCore=RespawnCore,TeamManager=TeamManager,AimbotCore=AimbotCore,
    KillAuraCore=KillAuraCore,HitboxExpand=HitboxExpand,AutoShotCore=AutoShotCore,AutoClickerCore=AutoClickerCore,
    ESPCore=ESPCore,HighAlertCore=HighAlertCore,MinimapCore=MinimapCore,FreeShiftLockCore=FreeShiftLockCore}
Runtime.ConfigManager=ConfigManager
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
