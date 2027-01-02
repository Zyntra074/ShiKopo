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
