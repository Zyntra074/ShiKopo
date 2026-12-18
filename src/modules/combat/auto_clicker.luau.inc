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


