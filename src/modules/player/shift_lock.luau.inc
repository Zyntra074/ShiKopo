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

