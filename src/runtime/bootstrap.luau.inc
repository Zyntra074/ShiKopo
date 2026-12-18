local function Bootstrap()


-- ==========================================
-- GLOBAL CONFIG INITIALIZATION
-- ==========================================
if not getgenv().AimbotInput then getgenv().AimbotInput = "RightClick" end
if not getgenv().AimbotFOV then getgenv().AimbotFOV = 100 end
if not getgenv().AimbotEasing then getgenv().AimbotEasing = 1 end
if getgenv().TeamCheck == nil then getgenv().TeamCheck = false end
if getgenv().LegitMode == nil then getgenv().LegitMode = false end -- New Legit Mode
if getgenv().KillAuraEnabled == nil then getgenv().KillAuraEnabled = false end -- Kill Aura
if getgenv().ESPHealth == nil then getgenv().ESPHealth = false end
if getgenv().ESPEnabled == nil then getgenv().ESPEnabled = false end
if getgenv().ESPNames == nil then getgenv().ESPNames = false end
if getgenv().ESPTracers == nil then getgenv().ESPTracers = false end
if getgenv().HighAlertEnabled == nil then getgenv().HighAlertEnabled = false end
if getgenv().HighAlertTeamCheck == nil then getgenv().HighAlertTeamCheck = true end
if not getgenv().HighAlertThickness then getgenv().HighAlertThickness = 18 end
if getgenv().HighAlertArrowEnabled == nil then getgenv().HighAlertArrowEnabled = false end
if not getgenv().HighAlertArrowRadius then getgenv().HighAlertArrowRadius = 90 end
if not getgenv().HighAlertArrowSize then getgenv().HighAlertArrowSize = 22 end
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

