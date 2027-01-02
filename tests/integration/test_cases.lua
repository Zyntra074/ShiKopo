-- Testes de integração executados no interpretador Luau real.
local cases={}
local function test(name,fn) table.insert(cases,{name,fn}) end
local function count(t) local n=0; for _ in pairs(t) do n=n+1 end; return n end
local function sameVector(a,b) return a.X==b.X and a.Y==b.Y and a.Z==b.Z end
local function enemy(name,pos)
    return MockRoblox.createMockPlayer(name or "Enemy",1000,nil,"Bright red",pos or Vector3.new(0,3,-30))
end
local function set(r,key,value)
    assert(r.ConfigManager.Controls[key],"Controle ausente: "..key)
    local ok,result=pcall(r.ConfigManager.Controls[key].Set,value)
    assert(ok and result~=false,"Falha ao aplicar "..key..": "..tostring(result))
end
test("Inicializa cinco abas e todos os contratos",function()
    local r=setup()
    assert(r and r.Alive and not r.Initializing)
    assert(count(r.Modules)==13)
    assert(count(r.ConfigManager.Controls)==62,count(r.ConfigManager.Controls))
    assert(#r.Errors==0)
    for _,key in ipairs({"uiTheme","aimbotEnabled","espEnabled","respawnEnabled","freeShiftLockEnabled","antiFlingEnabled","flingEnabled","performanceProfile","tpTarget","tpTeam","autoClickTarget"}) do assert(r.ConfigManager.Controls[key],key) end
end)
test("Galeria compacta mantém o Outline anexado e cabe em janelas estreitas",function()
    local r=setup()
    local gui=r.Gui
    gui.AbsoluteSize=Vector2.new(1280,720)
    MockRoblox.advance(2)
    enemy("Visitante")
    local panel=gui.PlayerPanel
    local scale=panel:FindFirstChildOfClass("UIScale")
    gui.TopBar.Players.MouseButton1Click:Fire()
    MockRoblox.advance(0.3)
    assert(math.round(panel.Size.X.Offset*scale.Scale)==380)
    assert(math.round(panel.Size.Y.Offset*scale.Scale)==250)
    panel.Roster.User1000.MouseButton1Click:Fire()
    MockRoblox.advance(0.3)
    local preview=panel.AvatarPreview
    assert(preview.Visible and math.round(panel.Size.X.Offset*scale.Scale)==551)
    assert(preview.Position.X.Offset+preview.Size.X.Offset+10==panel.Size.X.Offset)
    assert(preview.Position.Y.Offset+preview.Size.Y.Offset+10==panel.Size.Y.Offset)
    assert(panel.Details.Account.TextSize*scale.Scale>=11)
    gui.AbsoluteSize=Vector2.new(400,260)
    MockRoblox.advance(0.3)
    assert(panel.Position.X.Offset+panel.Size.X.Offset*scale.Scale<=400)
    assert(panel.Position.Y.Offset+panel.Size.Y.Offset*scale.Scale<=260)
    assert(#r.Errors==0)
end)
test("Galeria e Outline recompõem a pose neutra sem alterar animação, câmera ou acessórios de origem",function()
    local r=setup()
    local gui=r.Gui
    gui.AbsoluteSize=Vector2.new(1280,720)
    MockRoblox.advance(2)
    local localUser=Players.LocalPlayer
    local other=enemy("Andando")
    local function moving(user,modern)
        local rig=user.Character
        local root=rig.HumanoidRootPart
        local limb=Instance.new("Part",rig)
        limb.Name="Limb"
        limb.Size=Vector3.new(1,2,1)
        limb.CFrame=CFrame.new(9,3,7)*CFrame.Angles(1,0,0)
        local joint=Instance.new(modern and "AnimationConstraint" or "Motor6D",root)
        joint.Name="Step"
        joint.Transform=CFrame.Angles(0.7,0,0)
        if modern then
            joint.Attachment0=Instance.new("Attachment",root)
            joint.Attachment1=Instance.new("Attachment",limb)
            joint.Attachment0.CFrame=CFrame.new(1,1,0)
            joint.Attachment1.CFrame=CFrame.new(0,2,0)
        else
            joint.Part0,joint.Part1=root,limb
            joint.C0,joint.C1=CFrame.new(1,1,0),CFrame.new(0,2,0)
        end
        local item=Instance.new("Accessory",rig)
        local part=Instance.new("Part",item)
        part.Name,part.Size,part.CFrame="Handle",Vector3.new(1,1,1),CFrame.new(1,7,9)
        local weld=Instance.new("Weld",part)
        weld.Part0,weld.Part1=part,limb
        weld.C0,weld.C1=CFrame.new(),CFrame.new(0,0,1)
        Instance.new("Animator",rig.Humanoid)
        return limb.CFrame,joint.Transform
    end
    local a,b=moving(localUser,false)
    local c,d=moving(other,true)
    local panel=gui.PlayerPanel
    local original=workspace.CurrentCamera.CameraSubject
    gui.AbsoluteSize=Vector2.new(570,720)
    set(r,"avatarPreviewEnabled",true)
    gui.TopBar.Players.MouseButton1Click:Fire()
    assert(panel.Visible and panel.Size.X.Offset==432 and not panel.AvatarPreview.Visible)
    panel.Roster.User1000.MouseButton1Click:Fire()
    assert(panel.AvatarPreview.Visible and panel.Size.X.Offset==626 and panel.AvatarPreview.Position.X.Offset==432)
    assert(panel.Position.X.Offset+626*panel:FindFirstChildOfClass("UIScale").Scale<=570)
    gui.AbsoluteSize=Vector2.new(1280,720)
    assert(panel.Details.Portrait.Image==panel.Roster.User1000.Portrait.Image)
    local function check(view,user,cf,transform)
        local clone=assert(view.Scene:FindFirstChildOfClass("Model"),view.Parent.Status.Text)
        assert(#view.Scene:GetChildren()==1 and clone~=user.Character)
        assert((clone.Limb.CFrame.Position-Vector3.new(1,-1,0)).Magnitude<0.001)
        assert((clone.Accessory.Handle.CFrame.Position-Vector3.new(1,-1,1)).Magnitude<0.001)
        assert((clone.Limb.CFrame.LookVector-Vector3.new(0,0,-1)).Magnitude<0.001)
        assert(not clone.Humanoid:FindFirstChildOfClass("Animator"))
        assert(user.Character.Limb.CFrame==cf and user.Character.HumanoidRootPart.Step.Transform==transform)
        assert(user.Character.Humanoid:FindFirstChildOfClass("Animator"))
        return clone
    end
    local mine=gui.AvatarPreview.Outline.Avatar
    local theirs=panel.AvatarPreview.Outline.Avatar
    local remote=check(theirs,other,c,d)
    local own=check(mine,localUser,a,b)
    local eye=theirs.CurrentCamera.CFrame.Position
    assert(theirs.CurrentCamera~=mine.CurrentCamera)
    MockRoblox.advance(1)
    assert((eye-theirs.CurrentCamera.CFrame.Position).Magnitude>1)
    assert(workspace.CurrentCamera.CameraSubject==original)
    assert(check(theirs,other,c,d)==remote and check(mine,localUser,a,b)==own)
    other.CharacterAppearanceLoaded:Fire(other.Character)
    panel.Roster["User"..localUser.UserId].MouseButton1Click:Fire()
    MockRoblox.advance(0.3)
    assert(not remote.Parent and panel.AvatarPreview.Player.Text==localUser.DisplayName)
    check(theirs,localUser,a,b)
    panel.Roster.User1000.MouseButton1Click:Fire()
    other.CharacterRemoving:Fire(other.Character)
    assert(#theirs.Scene:GetChildren()==0)
    other.Character=MockRoblox.createMockCharacter("Respawn")
    other.CharacterAdded:Fire(other.Character)
    assert(theirs.Scene:FindFirstChild("Respawn"))
    panel.Close.MouseButton1Click:Fire()
    assert(#theirs.Scene:GetChildren()==0 and own.Parent==mine.Scene)
    MockRoblox.advance(0.3)
    local countBefore=r:GetDiagnostics().Connections
    for i=1,5 do
        gui.TopBar.Players.MouseButton1Click:Fire()
        assert(#theirs.Scene:GetChildren()==1)
        panel.Close.MouseButton1Click:Fire()
        MockRoblox.advance(0.3)
        assert(#theirs.Scene:GetChildren()==0 and r:GetDiagnostics().Connections<=countBefore)
    end
    assert(r.FailureSerial==0)
end)
local function setupOutline(getBounds)
    return setup({BeforeBoot=function()
        local new=Instance.new
        Instance.new=function(kind,...)
            local obj=new(kind,...)
            if kind=="Model" then
                function obj:PivotTo(cf) self.pivot=cf end
                function obj:GetBoundingBox()
                    assert(self.PrimaryPart and self.pivot)
                    return CFrame.new(0,0,0),getBounds and getBounds() or Vector3.new(4,6,2)
                end
            end
            return obj
        end
    end})
end
test("Outline acompanha Menu e Minimizar sem perder preferência ou acumular modelos",function()
    local r=setupOutline()
    local gui=r.Gui
    gui.AbsoluteSize=Vector2.new(1280,720)
    local main,card=gui.Main,gui.AvatarPreview
    local scene=card.Outline.Avatar.Scene
    local option=r.ConfigManager.Controls.avatarPreviewEnabled
    set(r,"avatarPreviewEnabled",true)
    assert(not main.Visible and not card.Visible,"Outline durante carregamento")
    MockRoblox.advance(2)
    assert(main.Visible and card.Visible and #scene:GetChildren()==1)
    local connections=r:GetDiagnostics().Connections
    for i=1,6 do
        local button=i%2==1 and main.Minimize or gui.TopBar.Menu
        button.MouseButton1Click:Fire()
        assert(not main.Visible and not card.Visible and option.Get(),"Outline após fechar")
        gui.AbsoluteSize=Vector2.new(1280+i,720)
        MockRoblox.advance(0.3)
        assert(not card.Visible and #scene:GetChildren()==0)
        gui.TopBar.Menu.MouseButton1Click:Fire()
        MockRoblox.advance(0.3)
        assert(main.Visible and card.Visible and #scene:GetChildren()==1)
        assert(r:GetDiagnostics().Connections<=connections)
    end
    r.ToggleMenu()
    set(r,"avatarPreviewEnabled",false)
    r.ToggleMenu()
    MockRoblox.advance(0.3)
    assert(main.Visible and not card.Visible and #scene:GetChildren()==0 and r.FailureSerial==0)
end)
test("Outline local enquadra acessórios, atravessa o Hub e acompanha o respawn",function()
    local bounds=Vector3.new(4,6,2)
    local r=setupOutline(function() return bounds end)
    local gui=r.Gui
    gui.AbsoluteSize=Vector2.new(1280,720)
    MockRoblox.advance(2)
    local main,card=gui.Main,gui.AvatarPreview
    main.AbsolutePosition=Vector2.new(450,70)
    main.AbsoluteSize=Vector2.new(380,620)
    local user=game:GetService("Players").LocalPlayer
    local source=user.Character
    source.Archivable=false
    local tool=Instance.new("Tool",source)
    local view=card.Outline.Avatar
    assert(not card.Visible and not r.ConfigManager.Controls.avatarPreviewEnabled.Get())
    set(r,"avatarPreviewEnabled",true)
    local rig=assert(view.Scene:FindFirstChildOfClass("Model"),card.Outline.Status.Text)
    assert(card.Visible and not card.Outline.Status.Visible and rig~=source)
    assert(tool.Parent==source and not rig:FindFirstChildOfClass("Tool") and not source.Archivable)
    assert(rig.Head.Anchored and rig.Head.LocalTransparencyModifier==0 and not r.ConfigManager.Controls.espEnabled.Get())
    local overlay=card.Outline.PreviewESP
    assert(not overlay.Visible)
    set(r,"espNames",true)
    set(r,"espHealth",true)
    set(r,"espTracers",true)
    set(r,"espInventory",true)
    tool.Name="Espada"
    source.Humanoid.Health=37
    set(r,"espEnabled",true)
    MockRoblox.advance(0.1)
    assert(overlay.Visible and overlay.NameTag.Visible and overlay.NameTag.Text==user.Name)
    assert(overlay.NameTag.TextSize==12 and overlay.HealthBar.Visible)
    assert(overlay.HealthBar.Remaining.Size.Y.Scale==0.37 and overlay.Tracer.Visible)
    assert(overlay.Inventory.Visible and overlay.Inventory.Slot1.Text=="Esp")
    assert(overlay.Box.Size.X.Offset>0 and overlay.Box.Size.Y.Offset>0)
    assert(overlay.NameTag.Position.Y.Offset+overlay.NameTag.Size.Y.Offset<=overlay.Box.Position.Y.Offset)
    local bag=Instance.new("Backpack",user)
    bag.Name="Backpack"
    for i=1,10 do Instance.new("Tool",bag).Name="Arco"..i end
    MockRoblox.advance(0.6)
    assert(#overlay.Inventory:GetChildren()==9 and overlay.Inventory.Slot9.Text=="Arc")
    assert(overlay.Inventory.Slot9.Position.X.Offset+overlay.Inventory.Slot9.Size.X.Offset<=160)
    assert(overlay.Inventory.Position.Y.Offset>=overlay.Box.Position.Y.Offset+overlay.Box.Size.Y.Offset)
    bag:Destroy()
    assert(not overlay.Box.Visible)
    set(r,"espBox",true)
    set(r,"espBoxColor","F08040")
    set(r,"espNamesColor","ABCDEF")
    set(r,"espTracersColor","123456")
    MockRoblox.advance(0.1)
    assert(overlay.Box.Visible and overlay.Box:FindFirstChildOfClass("UIStroke").Color:ToHex()=="F08040")
    assert(overlay.NameTag.TextColor3:ToHex()=="ABCDEF" and overlay.Tracer.BackgroundColor3:ToHex()=="123456")
    local previewTeam=Instance.new("Team",game:GetService("Teams"))
    previewTeam.TeamColor=BrickColor.new("Bright blue")
    user.Neutral=false
    user.Team=previewTeam
    set(r,"espTeamColors",true)
    MockRoblox.advance(0.1)
    assert(overlay.Box:FindFirstChildOfClass("UIStroke").Color==previewTeam.TeamColor.Color)
    assert(overlay.NameTag.TextColor3==previewTeam.TeamColor.Color and overlay.Tracer.BackgroundColor3==previewTeam.TeamColor.Color)
    set(r,"espTeamColors",false)
    local function checkBox()
        local box=overlay.Box
        assert(math.abs(box.Size.X.Offset-box.Size.Y.Offset*0.6)<=0.50001,"Outline aspect ratio")
        assert(math.abs(box.Position.X.Offset+box.Size.X.Offset/2-80)<=0.5,"Outline center")
    end
    checkBox()
    source.Humanoid.Health=80
    set(r,"espNames",true)
    MockRoblox.advance(1)
    assert(overlay.NameTag.TextSize==12 and overlay.HealthBar.Remaining.Size.Y.Scale==0.8)
    assert(not overlay.Inventory.Slot9.Visible)
    checkBox()
    MockRoblox.advance(3.2,60) -- 5 s at 18 degrees/s, side view
    checkBox()
    set(r,"espNames",false)
    set(r,"espHealth",false)
    set(r,"espTracers",false)
    set(r,"espInventory",false)
    MockRoblox.advance(0.1)
    assert(overlay.Visible and not overlay.NameTag.Visible and not overlay.HealthBar.Visible)
    assert(not overlay.Tracer.Visible and not overlay.Inventory.Visible)
    set(r,"espEnabled",false)
    MockRoblox.advance(0.1)
    assert(not overlay.Visible and card.Visible and rig.Parent==view.Scene)
    local depth=view.CurrentCamera.CFrame.Position.Magnitude
    assert(depth>(1+3*1.08/math.tan(math.rad(13)))*1.13)
    assert(card.Position.X.Offset==258)
    local function mouse(kind,x,y) return {UserInputType=Enum.UserInputType[kind],Position=Vector3.new(x,y,0)} end
    card.InputBegan:Fire(mouse("MouseButton1",300,90))
    local function move(x,y)
        UserInputService.InputChanged:Fire(mouse("MouseMovement",x,y))
        return card.Position.X.Offset
    end
    assert(move(829,240)==258)
    assert(move(831,240)==838)
    assert(move(452,240)==838)
    assert(move(449,240)==258)
    UserInputService.WindowFocusReleased:Fire()
    assert(move(1050,220)==258)
    local function eye() return view.CurrentCamera.CFrame.Position end
    local function spinTest(hz)
        set(r,"avatarPreviewEnabled",false)
        set(r,"avatarPreviewEnabled",true)
        MockRoblox.advance(1,hz)
        assert(math.abs(eye().X+depth*math.sin(math.rad(18)))<0.001 and math.abs(eye().Y)<0.001)
        local x,y=card.Position.X.Offset,card.Position.Y.Offset
        card.InputBegan:Fire(mouse("MouseButton1",x+90,y+130))
        move(x+170,y+75)
        local held=eye()
        assert(held.X>0 and held.Y>0 and math.abs(held.Magnitude-depth)<0.001)
        assert(card.Position.X.Offset==x and card.Position.Y.Offset==y)
        MockRoblox.advance(2,hz)
        move(x+160,y+75)
        held=eye()
        UserInputService.InputEnded:Fire(mouse("MouseButton1",x+160,y+75))
        MockRoblox.advance(4,hz)
        assert((eye()-held).Magnitude<0.001)
        MockRoblox.advance(0.25,hz)
        assert(eye().Y>0 and eye().Y<held.Y)
        MockRoblox.advance(0.25,hz)
        assert(math.abs(eye().Y)<0.001)
        local resumed=eye()
        MockRoblox.advance(1,hz)
        assert((eye()-resumed).Magnitude>1 and math.abs(eye().Y)<0.001)
    end
    spinTest(60)
    spinTest(120)
    rig=view.Scene:FindFirstChildOfClass("Model")
    main.AbsolutePosition=Vector2.new(0,340)
    main.AbsoluteSize=Vector2.new(1280,80)
    MockRoblox.advance(0.1)
    local px,py=card.Position.X.Offset,card.Position.Y.Offset
    assert(py+264<=340)
    card.InputBegan:Fire(mouse("MouseButton1",px+90,py+15))
    move(px+90,419)
    assert(card.Position.Y.Offset+264<=340)
    move(px+90,425)
    assert(card.Position.Y.Offset>=428)
    move(px+90,339)
    assert(card.Position.Y.Offset+264<=340)
    UserInputService.InputEnded:Fire(mouse("MouseButton1",px+90,339))
    main.AbsolutePosition=Vector2.new(150,0)
    main.AbsoluteSize=Vector2.new(1130,720)
    MockRoblox.advance(0.1)
    assert(card.Visible and card:FindFirstChildOfClass("UIScale").Scale==0.7)
    local other=Instance.new("Frame",gui)
    other.AbsolutePosition=Vector2.new(0,0)
    other.AbsoluteSize=Vector2.new(1280,720)
    MockRoblox.advance(0.1)
    assert(not card.Visible)
    other.Visible=false
    MockRoblox.advance(0.1)
    assert(card.Visible)
    bounds=Vector3.new(10,6,2)
    Instance.new("Accessory",source)
    MockRoblox.advance(0.3)
    assert(not rig.Parent and #view.Scene:GetChildren()==1 and view.CurrentCamera.CFrame.Position.Magnitude>depth)
    set(r,"espEnabled",true)
    set(r,"espHealth",true)
    MockRoblox.advance(0.1)
    user.CharacterRemoving:Fire(source)
    assert(not overlay.Visible and #view.Scene:GetChildren()==0)
    user.Character=MockRoblox.createMockCharacter("NewAvatar",Vector3.new(0,3,0))
    user.CharacterAdded:Fire(user.Character)
    assert(view.Scene:FindFirstChild("NewAvatar"))
    MockRoblox.advance(0.1)
    assert(overlay.Visible and overlay.HealthBar.Remaining.Size.Y.Scale==1)
    set(r,"avatarPreviewEnabled",false)
    assert(not card.Visible and #view.Scene:GetChildren()==0 and not card.Outline.Avatar.Scene:FindFirstChildOfClass("Model"))
end)

test("Inicialização normaliza limites herdados e o primeiro clique funciona",function()
    for _,initial in ipairs({-2147483648,0,480,144,240,"nil"}) do
        local cap,writes=initial,{}
        local r=setup({BeforeBoot=function()
            local env=getgenv()
            env.getfpscap=function()
                if cap~="nil" and cap~=0 then return cap end
                if cap==0 and initial==0 then return 0 end
            end
            env.setfpscap=function(value)
                table.insert(writes,value)
                cap=value
            end
        end})
        local toggle=r.ConfigManager.Controls.fpsUnlock
        local expected=initial==144 and 144 or 240
        assert(cap==expected and not toggle.Get(),"Limite herdado: "..tostring(initial))
        assert(#writes==(initial==expected and 0 or 1))
        assert(not r.Jobs.FPSCheck)
        toggle.Frame.Switch.MouseButton1Click:Fire()
        assert(toggle.Get() and cap==0)
        MockRoblox.advance(3.6,300)
        assert(toggle.Get() and cap==0)
        game:GetService("Players").PlayerRemoving:Fire(game:GetService("Players").LocalPlayer)
        assert(cap==expected)
        r:Destroy()
    end
end)

test("Leitura sempre ausente permite ligar e desligar com restauração positiva",function()
    local cap=0
    local r=setup({BeforeBoot=function()
        getgenv().getfpscap=function() return nil end
        getgenv().setfpscap=function(value) cap=value end
    end})
    assert(cap==240)
    set(r,"fpsUnlock",true)
    assert(cap==0)
    set(r,"fpsUnlock",false)
    assert(cap==240 and not r.ConfigManager.Controls.fpsUnlock.Get())
end)

test("Contador padrão, limite real, confirmação e restauração de FPS",function()
    local cap,writes=144,0
    local r=setup()
    local c=r.ConfigManager.Controls
    MockRoblox.advance(2)
    assert(c.performanceMeter.Get() and r.Gui.PerformanceMeter.Visible and not c.fpsUnlock.Get())
    assert(c.fpsUnlock.Set(true)==false and not c.fpsUnlock.Get())
    local env=getgenv()
    env.getfpscap=function() return cap end
    env.setfpscap=function() end
    set(r,"fpsUnlock",true)
    MockRoblox.advance(4)
    assert(not c.fpsUnlock.Get() and cap==144)
    env.setfpscap=function(v) cap=v==144 and v or 240 end
    set(r,"fpsUnlock",true)
    MockRoblox.advance(4)
    assert(not c.fpsUnlock.Get() and cap==144 and not r.Jobs.FPSCheck)
    env.setfpscap=function(v) writes+=1; cap=v end
    set(r,"performanceMeter",false)
    assert(not r.Gui.PerformanceMeter.Visible)
    set(r,"fpsUnlock",true)
    assert(cap==0 and writes==1 and r.Jobs.FPSCheck)
    MockRoblox.advance(3.1,60)
    local notices=game:GetService("StarterGui")._notifications
    assert(not r.Jobs.FPSCheck and notices[#notices].Text:find("60,0 FPS",1,true) and not notices[#notices].Text:find("confirmado",1,true))
    assert(r.ConfigManager:Save())
    set(r,"fpsUnlock",false)
    assert(cap==144)
    set(r,"performanceMeter",true)
    assert(r.Gui.PerformanceMeter.Visible)
    assert(r.ConfigManager:Load())
    assert(cap==0 and c.fpsUnlock.Get() and not r.Gui.PerformanceMeter.Visible)
    MockRoblox.advance(3.1,300)
    assert(notices[#notices].Text:find("240 FPS superados",1,true))
    cap=120
    set(r,"fpsUnlock",false)
    assert(cap==120)
    set(r,"fpsUnlock",true)
    r:Destroy()
    assert(cap==120)
end)

test("FPS com leitura tardia, rejeição de zero, limite positivo e cancelamento",function()
    local r=setup()
    local c=r.ConfigManager.Controls.fpsUnlock
    local env=getgenv()
    local cap,requests=240,{}
    env.getfpscap=function() return cap end
    env.setfpscap=function(v)
        table.insert(requests,v)
        if v==0 then return false end
        cap=v
    end
    set(r,"fpsUnlock",true)
    MockRoblox.advance(0.2)
    assert(#requests==1 and requests[1]==0)
    cap=0
    MockRoblox.advance(4,300)
    assert(c.Get() and #requests==1)
    set(r,"fpsUnlock",false)
    assert(cap==240)
    set(r,"fpsUnlock",true)
    MockRoblox.advance(4,300)
    assert(c.Get() and cap==480 and not r.Jobs.FPSCheck)
    set(r,"fpsUnlock",false)
    assert(cap==240)
    set(r,"fpsUnlock",true)
    set(r,"fpsUnlock",false)
    MockRoblox.advance(4)
    assert(cap==240 and not c.Get() and not r.Jobs.FPSCheck)
    env.setfpscap=function() end
    set(r,"fpsUnlock",true)
    MockRoblox.advance(4,240)
    assert(not c.Get() and not r.Jobs.FPSCheck)
    set(r,"fpsUnlock",true)
    MockRoblox.advance(4,300)
    assert(c.Get() and not r.Jobs.FPSCheck)
    set(r,"fpsUnlock",false)
end)

test("Limite nil após zero usa tempo transcorrido e preserva a restauração",function()
    local r=setup()
    local env=getgenv()
    local cap,writes=240,{}
    env.getfpscap=function() if cap~=0 then return cap end end
    env.setfpscap=function(value)
        cap=value
        table.insert(writes,value)
    end
    local toggle=r.ConfigManager.Controls.fpsUnlock
    set(r,"fpsUnlock",true)
    MockRoblox.advance(3.6,780)
    local messages=game:GetService("StarterGui")._notifications
    assert(messages[#messages].Text=="240 FPS superados. Média de 780,0 FPS em 3 s.",messages[#messages].Text)
    assert(toggle.Get() and cap==0 and #writes==1 and not r.Jobs.FPSCheck,"Leitura nil reverteu o pedido")
    set(r,"fpsUnlock",false)
    assert(cap==240 and #writes==2)
    local run=game:GetService("RunService")
    local step=run.Step
    -- One callback per actual frame, with falsely short render deltas.
    function run:Step(dt) step(self,1/780) end
    for _,rate in ipairs({60,240}) do
        set(r,"fpsUnlock",true)
        MockRoblox.advance(3.6,rate)
        assert(messages[#messages].Text:find("não superou 240 FPS",1,true))
        assert(not toggle.Get() and cap==240 and not r.Jobs.FPSCheck,"Delta de render inflou a média")
    end
    run.Step=step
    set(r,"fpsUnlock",true)
    MockRoblox.advance(3.6,300)
    assert(toggle.Get() and cap==0)
    r:Destroy()
    assert(cap==240)
end)

test("Ocioso não executa jobs, raycasts, varreduras ou desenhos",function()
    local r=setup()
    MockRoblox.advance(3)
    assert(count(r.Jobs)==0)
    assert(MockRoblox.Counters.Raycasts==0 and MockRoblox.Counters.SpatialQueries==0)
    assert(#Drawing._activeObjects==0)
    assert(r:GetDiagnostics().Tasks==0)
    assert(MockRoblox.Counters.NetworkCalls==0)
end)
test("Inicializa sem Drawing e salva configurações",function()
    local r=setup({NoDrawing=true})
    assert(r and r.Alive and #r.Errors==0)
    assert(not r.Modules.ESPCore:IsEnabled())
    assert(r.ConfigManager:Save())
end)
test("Controle indisponível reverte o switch",function()
    local r=setup({NoDrawing=true})
    local control=r.ConfigManager.Controls.espEnabled
    local ok=control.Set(true)
    assert(ok==false and control.Get()==false and not r.Modules.ESPCore:IsEnabled())
end)
test("Aim compartilha os três controles e mantém teclas independentes",function()
    local r=setup()
    local c,a=r.ConfigManager.Controls,r.Modules.AimbotCore
    assert(not c.aimbotLegit and not c.aimbotCursorAim and not c.aimbotTeamCheck and not c.aimbotAimAssist)
    c.aimbotFOV.Set(177)
    assert(not c.aimAssistFOV and not c.aimAssistSmoothness and not c.aimbotEasing)
    c.aimSmoothness.Set(7)
    c.aimbotRandomParts.Set(true)
    c.aimAssistEnabled.SetKey(Enum.KeyCode.F)
    c.aimbotEnabled.Set(true)
    c.aimAssistEnabled.Set(true)
    assert(not c.aimbotEnabled.Get() and a:IsEnabled(true) and not a:IsEnabled())
    assert(r.ConfigManager:Save())
    c.aimbotEnabled.Set(true)
    assert(not c.aimAssistEnabled.Get() and a:IsEnabled())
    c.aimbotFOV.Set(90)
    c.aimSmoothness.Set(4)
    c.aimbotRandomParts.Set(false)
    c.aimAssistEnabled.SetKey(Enum.KeyCode.E)
    assert(r.ConfigManager:Load(),r.ConfigManager.LastError)
    assert(a:IsEnabled(true) and not a:IsEnabled() and a:GetFOV()==177 and a:GetSmoothness()==7 and getgenv().RandomParts)
    assert(a:GetTriggerKey(true).Name=="F" and a:GetTriggerKey().Name=="MouseButton2")
    c.aimAssistEnabled.Set(false)
    assert(not r.Jobs.Aimbot and r.FailureSerial==0)
end)
test("Aim migra o raio e a suavização do modo ativo",function()
    local r=setup()
    local a=r.Modules.AimbotCore
    for _,active in ipairs({true,false}) do
        writefile("ShiKopo/Config.json",'{"aimAssistEnabled":'..tostring(active)..',"aimbotEnabled":'..tostring(not active)..',"aimbotEasing":5,"aimAssistSmoothness":12,"aimbotFOV":177,"aimAssistFOV":82}')
        assert(r.ConfigManager:Load(),r.ConfigManager.LastError)
        assert(a:GetFOV()==(active and 82 or 177) and a:GetSmoothness()==(active and 12 or 3))
        r.ConfigManager.Controls[active and "aimbotEnabled" or "aimAssistEnabled"].Set(true)
        assert(a:GetFOV()==(active and 82 or 177) and a:GetSmoothness()==(active and 12 or 3))
    end
end)
test("Aim Assist importa perfil antigo e suaviza a câmera",function()
    local r=setup()
    local a=r.Modules.AimbotCore
    writefile("ShiKopo/Config.json",'{"SchemaVersion":2,"Controls":{"aimbotEnabled":true,"aimbotAimAssist":true,"aimbotSmoothness":15,"aimbotFOV":177,"aimbotLegit":true,"aimbotCursorAim":true},"Keys":{"aimbotEnabled":"MouseButton2"}}')
    assert(r.ConfigManager:Load(),r.ConfigManager.LastError)
    assert(a:IsEnabled(true) and not a:IsEnabled() and a:GetFOV()==177)
    assert(r.ConfigManager.Controls.aimSmoothness.Get()==15)
    local p=enemy()
    local cam=workspace.CurrentCamera
    local before=cam.CFrame
    MockRoblox.input("MouseButton2",true)
    MockRoblox.advance(1/60)
    local expected=before:Lerp(CFrame.lookAt(before.Position,p.Character.Head.Position),1/15)
    assert((cam.CFrame.LookVector-expected.LookVector).Magnitude<1e-6 and not sameVector(before.LookVector,cam.CFrame.LookVector))
end)
test("Aimbot não escreve globais de alvo",function()
    local r=setup()
    _G.currentTarget,_G.lastLockedTarget="sentinela","sentinela"
    r.Modules.AimbotCore:SetEnabled(true)
    r.Modules.AimbotCore:SetEnabled(false)
    assert(currentTarget=="sentinela" and lastLockedTarget=="sentinela")
end)
test("Aimbot só recebe quadros enquanto habilitado",function()
    local r=setup()
    r.Modules.AimbotCore:SetEnabled(true)
    MockRoblox.advance(1)
    assert(r.Stats.Aimbot.Calls>=59 and r.Stats.Aimbot.Calls<=61)
    r.Modules.AimbotCore:SetEnabled(false)
    local calls=r.Stats.Aimbot.Calls
    MockRoblox.advance(1)
    assert(r.Stats.Aimbot.Calls==calls and not r.Jobs.Aimbot)
end)
test("Filtro de FOV descarta antes do raycast",function()
    local r=setup()
    enemy("Outside",Vector3.new(70,3,-30))
    r.Modules.AimbotCore:SetFOV(20)
    r.Modules.AimbotCore:SetEnabled(true)
    MockRoblox.input("MouseButton2",true)
    MockRoblox.advance(1)
    assert(MockRoblox.Counters.Raycasts==0)
end)
test("Aquisição visível orienta a câmera sem erros no runtime",function()
    local r=setup()
    local target=enemy()
    local cam=workspace.CurrentCamera
    local start=cam.CFrame
    local direction=(target.Character.Head.Position-start.Position).Unit
    r.ConfigManager.Controls.aimSmoothness.Set(3)
    r.Modules.AimbotCore:SetEnabled(true)
    MockRoblox.input("MouseButton2",true)
    MockRoblox.advance(1/60)
    assert(cam.CFrame.LookVector:Dot(direction)>start.LookVector:Dot(direction))
    MockRoblox.advance(17/60)
    assert(r.FailureSerial==0,r.Errors[1])
    assert(sameVector(cam.CFrame.Position,start.Position) and cam.CFrame.LookVector:Dot(direction)>0.99999)
    assert(MockRoblox.Counters.Raycasts>0 and MockRoblox.Counters.Raycasts<20)
end)
test("CFrame.Lerp interpola posição e rotação inclusive meia volta",function()
    setup()
    local start=CFrame.new()
    local goal=CFrame.new(2,4,6)*CFrame.Angles(0,math.pi,0)
    local mid=start:Lerp(goal,0.5)
    assert(sameVector(mid.Position,Vector3.new(1,2,3)))
    assert(math.abs(mid.LookVector.X)>0.99999 and math.abs(mid.LookVector.Z)<1e-6)
    assert(math.abs(mid.LookVector:Dot(mid.UpVector))<1e-6)
    assert(sameVector(start:Lerp(start,0.5).LookVector,start.LookVector))
    assert(start:Lerp(goal,0)==start and start:Lerp(goal,1)==goal)
end)
local scenarios={
    {"perda de foco",function() UserInputService.WindowFocusReleased:Fire() end},
    {"soltar botão",function() MockRoblox.input("MouseButton2",false) end},
    {"desativar",function(a) a:SetEnabled(false) end},
    {"morte",function(_,p) p.Character.Humanoid.Health=0 end},
    {"respawn com modelo anterior",function(_,p)
        p.Character=MockRoblox.createMockCharacter("New",Vector3.new(-2,8.5,-30))
    end,true},
    {"respawn após destruir modelo",function(_,p)
        p.Character:Destroy()
        p.Character=MockRoblox.createMockCharacter("New",Vector3.new(-2,8.5,-30))
    end,true},
    {"saída do FOV",function(_,p) p.Character.Head.Position=Vector3.new(30,10,-30) end},
    {"troca após morte",function(_,p)
        MockRoblox.createMockPlayer("Two",1002,nil,"Bright red",Vector3.new(-2,8.5,-30))
        p.Character.Humanoid.Health=0
    end,true},
    {"filtro",function(a) a:IgnorePlayer("One") end},
    {"troca de tecla",function(a) a:SetTriggerKey(Enum.KeyCode.F) end},
    {"entrada consumida",nil,false,true},
    {"sem câmera",function() workspace.CurrentCamera=nil end},
    {"encerramento",function(_,_,r) r:Destroy() end},
}
for _,scenario in ipairs(scenarios) do
    test("Aimbot na câmera — "..scenario[1],function()
        local r=setup()
        local a=r.Modules.AimbotCore
        local p=MockRoblox.createMockPlayer("One",1001,nil,"Bright red",Vector3.new(2,8.5,-30))
        local steps={}
        local cam=workspace.CurrentCamera
        local start=cam.CFrame
        local function step()
            cam.CFrame=start
            MockRoblox.advance(1/60)
            if cam.CFrame~=start then table.insert(steps,cam.CFrame.LookVector.X) end
        end
        a:SetFOV(100)
        a:SetEnabled(true)
        MockRoblox.input("MouseButton2",true,scenario[4])
        step()
        if scenario[4] then assert(#steps==0) else assert(#steps==1 and steps[1]>0) end
        table.clear(steps)
        if scenario[2] then scenario[2](a,p,r) end
        for _=1,30 do step() end
        assert(r.FailureSerial==0,r.Errors[1])
        if scenario[3] then
            assert(#steps>0)
            for _,dx in ipairs(steps) do assert(dx<0,"Comando para personagem anterior") end
        else
            assert(#steps==0,"Comando após interrupção")
        end
    end)
end
test("Espectar suspende os dois modos de mira até um novo comando após sair",function()
    for _,assist in ipairs({false,true}) do
        local r=setup()
        MockRoblox.advance(2)
        local a=r.Modules.AimbotCore
        local p=enemy("Observado",Vector3.new(2,8.5,-30))
        r:SetMark(p,"Inimigo")
        local cam=workspace.CurrentCamera
        local initial=cam.CFrame
        local panel=r.Gui.PlayerPanel
        r.Gui.TopBar.Players.MouseButton1Click:Fire()
        panel.Roster.User1000.MouseButton1Click:Fire()
        a:SetEnabled(true,assist)
        MockRoblox.input("MouseButton2",true)
        MockRoblox.advance(0.1)
        assert(cam.CFrame~=initial,"Pré-condição de mira ativa")
        local circle=Drawing._activeObjects[1]
        panel.Details.Watch.MouseButton1Click:Fire()
        cam.CFrame=initial
        MockRoblox.advance(0.2)
        assert(cam.CFrame==initial and not r.Jobs.Aimbot and not circle.Visible,"Mira durante espectação")
        assert(a:IsEnabled(assist) and r.Marks[p]=="Inimigo")
        local previous=p.Character
        p.Character=nil
        MockRoblox.advance(0.3)
        assert(panel.Details.Waiting.Visible and not r.Jobs.Aimbot)
        a:SetEnabled(false,assist)
        a:SetEnabled(true,assist)
        a:SetFOV(120)
        MockRoblox.input("MouseButton2",false)
        MockRoblox.input("MouseButton2",true)
        p.Character=previous
        MockRoblox.advance(0.4)
        assert(cam.CFrame==initial and not circle.Visible and not r.Jobs.Aimbot)
        if assist then panel.Close.MouseButton1Click:Fire() else panel.Details.Watch.MouseButton1Click:Fire() end
        MockRoblox.advance(0.2)
        assert(cam.CFrame==initial and r.Jobs.Aimbot and circle.Visible)
        MockRoblox.input("MouseButton2",false)
        MockRoblox.input("MouseButton2",true)
        MockRoblox.advance(0.1)
        assert(cam.CFrame~=initial and #r.Errors==0)
    end
end)
test("Ficha acompanha equipe, troca de seleção e jogador sem time",function()
    local r=setup()
    MockRoblox.advance(2)
    local p=MockRoblox.createMockPlayer("Equipe",1001,"Guardas","Bright red")
    local q=enemy("Livre")
    local panel=r.Gui.PlayerPanel
    local card=panel.Details
    r.Gui.TopBar.Players.MouseButton1Click:Fire()
    panel.Roster.User1001.MouseButton1Click:Fire()
    assert(card.Team.Text=="Guardas" and card.TeamDot.Visible)
    panel.Details.Enemy.MouseButton1Click:Fire()
    -- Name é uma chave direta no simulador e não passa por __newindex.
    p.Team.Name="Polícia"
    p.Team:GetPropertyChangedSignal("Name"):Fire()
    assert(card.Team.Text=="Polícia" and card.Status.Text=="Inimigo")
    p.Neutral=true
    assert(card.Team.Text=="Sem time" and not card.TeamDot.Visible)
    p.Neutral=false
    local old=p.Team
    p.Team=Instance.new("Team")
    p.Team.Name="Azul"
    p.Team.TeamColor=BrickColor.new("Bright blue")
    assert(card.Team.Text=="Azul" and card.TeamDot.BackgroundColor3==p.Team.TeamColor.Color)
    panel.Roster.User1000.MouseButton1Click:Fire()
    old.Name="Antigo"
    assert(card.Team.Text=="Sem time" and card.Status.Text=="Neutro")
    Players.PlayerRemoving:Fire(q)
    assert(not card.Team.Visible and not card.TeamDot.Visible and #r.Errors==0)
end)
test("Partes do corpo: Aimbot mira a região marcada mais próxima",function()
    local r=setup()
    local a=r.Modules.AimbotCore
    local p=MockRoblox.createMockPlayer("Corpo",1001,nil,"Bright red",Vector3.new(0,3,-30))
    local char=p.Character
    local function add(name,x)
        local part=Instance.new("Part",char)
        part.Name,part.Size,part.Position=name,Vector3.new(1,1,1),Vector3.new(x,10,-30)
        return part
    end
    local head=char.Head
    head.Position=Vector3.new(0,10,-30)
    local torso=add("Torso",1)
    add("Right Arm",-3)
    add("Left Arm",4)
    add("Right Leg",-5)
    local leftLeg=add("Left Leg",6)
    local cam=workspace.CurrentCamera
    local start=cam.CFrame
    local function direction(part) return (part.Position-start.Position).Unit end
    local function frame()
        cam.CFrame=start
        MockRoblox.advance(1/60)
        return cam.CFrame.LookVector
    end
    a:SetSmoothness(1)
    a:SetFOV(500)
    a:SetEnabled(true)
    MockRoblox.input("MouseButton2",true)
    local look=frame()
    assert(look:Dot(direction(head))>0.99999,"Cabeça deveria ser a mais próxima")
    assert(a:SetBodyPartEnabled("Cabeça",false))
    look=frame()
    assert(look:Dot(direction(torso))>0.99999,"Torso deveria substituir a Cabeça")
    assert(a:SetBodyParts({"Perna esquerda"}))
    look=frame()
    assert(look:Dot(direction(leftLeg))>0.99999,"Perna esquerda deveria ser o único alvo")
    assert(#a:GetBodyParts()==1 and a:GetBodyParts()[1]=="Perna esquerda" and not a:IsBodyPartSelected("Cabeça"))
    assert(a:SetBodyParts({}))
    cam.CFrame=start
    MockRoblox.advance(1/60)
    assert(cam.CFrame==start,"Sem regiões marcadas o Aimbot não deve mover a câmera")
    assert(r.FailureSerial==0,r.Errors[1])
end)
test("Partes do corpo: R15 usa subpartes da região e ignora regiões sem partes",function()
    local r=setup()
    local a=r.Modules.AimbotCore
    local p=MockRoblox.createMockPlayer("R15",1001,nil,"Bright red",Vector3.new(0,3,-30))
    local char=p.Character
    char.Head.Position=Vector3.new(0,10,-30)
    local function add(name,x)
        local part=Instance.new("Part",char)
        part.Name,part.Size,part.Position=name,Vector3.new(1,1,1),Vector3.new(x,10,-30)
        return part
    end
    add("UpperTorso",2)
    local lower=add("LowerTorso",0)
    add("LeftUpperArm",5)
    local hand=add("LeftHand",3)
    local cam=workspace.CurrentCamera
    local start=cam.CFrame
    local function direction(part) return (part.Position-start.Position).Unit end
    local function frame()
        cam.CFrame=start
        MockRoblox.advance(1/60)
        return cam.CFrame.LookVector
    end
    a:SetSmoothness(1)
    a:SetFOV(500)
    a:SetEnabled(true)
    MockRoblox.input("MouseButton2",true)
    assert(a:SetBodyParts({"Torso"}))
    local look=frame()
    assert(look:Dot(direction(lower))>0.99999,"Torso R15 deve usar a subparte mais próxima")
    assert(a:SetBodyParts({"Braço esquerdo"}))
    look=frame()
    assert(look:Dot(direction(hand))>0.99999,"Braço esquerdo R15 deve usar a subparte mais próxima")
    assert(a:SetBodyParts({"Perna direita"}))
    cam.CFrame=start
    MockRoblox.advance(1/60)
    assert(cam.CFrame==start,"Região sem partes não deve mover a câmera")
    assert(r.FailureSerial==0,r.Errors[1])
end)
test("Partes do corpo: Random Parts divide as regiões marcadas igualmente",function()
    local r=setup()
    local a=r.Modules.AimbotCore
    local p=MockRoblox.createMockPlayer("Aleatorio",1001,nil,"Bright red",Vector3.new(0,3,-30))
    local char=p.Character
    local function add(name,x)
        local part=Instance.new("Part",char)
        part.Name,part.Size,part.Position=name,Vector3.new(1,1,1),Vector3.new(x,10,-30)
        return part
    end
    local head=char.Head
    head.Position=Vector3.new(-3,10,-30)
    add("Torso",-2)
    add("UpperTorso",-1)
    local lower=add("LowerTorso",0)
    local rightLeg=add("Right Leg",2)
    add("RightUpperLeg",3)
    add("RightLowerLeg",4)
    add("RightFoot",5)
    add("Left Leg",-1)
    add("Left Arm",-1)
    local cam=workspace.CurrentCamera
    local start=cam.CFrame
    local targets={[head]="Cabeça",[lower]="Torso",[rightLeg]="Perna direita"}
    local function regionOf(look)
        for part,name in pairs(targets) do
            if look:Dot((part.Position-start.Position).Unit)>0.99999 then return name end
        end
    end
    a:SetSmoothness(1)
    a:SetFOV(500)
    assert(a:SetBodyParts({"Cabeça","Torso","Perna direita"}))
    r.ConfigManager.Controls.aimbotRandomParts.Set(true)
    a:SetEnabled(true)
    math.randomseed(20270101)
    MockRoblox.input("MouseButton2",true)
    local counts={["Cabeça"]=0,["Torso"]=0,["Perna direita"]=0}
    local total=60*180
    for _=1,total do
        cam.CFrame=start
        MockRoblox.advance(1/60)
        local region=regionOf(cam.CFrame.LookVector)
        assert(region,"Parte não marcada ou inesperada foi escolhida")
        counts[region]+=1
    end
    for name,count in pairs(counts) do
        local ratio=count/total
        assert(ratio>0.28 and ratio<0.39,string.format("%s: %.2f%%",name,ratio*100))
    end
    -- Desligar Random Parts durante o uso troca a parte sorteada pela parte marcada mais próxima da mira.
    r.ConfigManager.Controls.aimbotRandomParts.Set(false)
    cam.CFrame=start
    MockRoblox.advance(1/60)
    local look=cam.CFrame.LookVector
    assert(look:Dot((lower.Position-start.Position).Unit)>0.99999)
    -- Religar durante o uso volta a sortear entre as regiões marcadas.
    local switched=false
    for _=1,120 do
        cam.CFrame=start
        r.ConfigManager.Controls.aimbotRandomParts.Set(true)
        MockRoblox.advance(1/60)
        if regionOf(cam.CFrame.LookVector)~="Torso" then switched=true; break end
        r.ConfigManager.Controls.aimbotRandomParts.Set(false)
        MockRoblox.advance(1/60)
    end
    assert(switched,"Random Parts religado deveria voltar a sortear")
    assert(r.FailureSerial==0,r.Errors[1])
end)
test("Partes do corpo persistem e configuração antiga preserva a seleção",function()
    local r=setup()
    local a=r.Modules.AimbotCore
    local control=r.ConfigManager.Controls.aimbotBodyParts
    assert(control and #a:GetBodyPartNames()==6 and #a:GetBodyParts()==6)
    assert(control.Validate({}) and control.Validate({"Cabeça","Torso"}))
    assert(not control.Validate({"Cabeça","Cabeça"}) and not control.Validate({"Braço"}) and not control.Validate("Cabeça"))
    assert(not a:SetBodyParts({"Desconhecida"}) and #a:GetBodyParts()==6)
    assert(not a:SetBodyParts({[2]="Cabeça"}) and not a:SetBodyParts({"Cabeça","Cabeça"}) and #a:GetBodyParts()==6)
    assert(control.Set({"Cabeça","Perna esquerda"}))
    local selected=control.Get()
    assert(#selected==2 and selected[1]=="Cabeça" and selected[2]=="Perna esquerda")
    assert(r.ConfigManager:Save(),r.ConfigManager.LastError)
    assert(control.Set({"Torso"}))
    assert(r.ConfigManager:Load(),r.ConfigManager.LastError)
    selected=a:GetBodyParts()
    assert(#selected==2 and selected[1]=="Cabeça" and selected[2]=="Perna esquerda")
    assert(control.Set({}))
    assert(r.ConfigManager:Save(),r.ConfigManager.LastError)
    assert(control.Set({"Torso"}))
    assert(r.ConfigManager:Load(),r.ConfigManager.LastError)
    assert(#a:GetBodyParts()==0,"Seleção vazia deveria persistir")
    assert(control.Set({"Cabeça","Perna esquerda"}))
    assert(r.ConfigManager:Save(),r.ConfigManager.LastError)
    writefile("ShiKopo/Config.json",'{"aimbotFOV":120}')
    assert(r.ConfigManager:Load(),r.ConfigManager.LastError)
    selected=a:GetBodyParts()
    assert(#selected==2 and selected[1]=="Cabeça" and selected[2]=="Perna esquerda" and a:GetFOV()==120)
    assert(r.FailureSerial==0,r.Errors[1])
end)
test("Lista: aliado excluído e inimigo substitui neutro dentro do raio",function()
    local r=setup()
    local a=r.Modules.AimbotCore
    local left=MockRoblox.createMockPlayer("Left",1001,nil,"Bright red",Vector3.new(-2,8.5,-30))
    local right=MockRoblox.createMockPlayer("Right",1002,nil,"Bright red",Vector3.new(4,8.5,-30))
    local last
    local cam=workspace.CurrentCamera
    local start=cam.CFrame
    local function expect(direction)
        last=nil
        cam.CFrame=start
        MockRoblox.advance(0.25)
        if cam.CFrame~=start then last=cam.CFrame.LookVector.X end
        assert(r.FailureSerial==0,r.Errors[1])
        assert(direction==0 and not last or last and last*direction>0,tostring(direction).." vs "..tostring(last))
    end
    a:SetFOV(100)
    a:SetEnabled(true)
    r:SetMark(right,"Aliado")
    MockRoblox.input("MouseButton2",true)
    expect(-1)
    r:SetMark(right,"Inimigo")
    expect(1)
    r:SetMark(right,"Aliado")
    expect(-1)
    r:SetMark(left,"Aliado")
    expect(0)
    r:SetMark(left,nil)
    r:SetMark(right,"Inimigo")
    expect(1)
    a:SetFilters({Players={Right=true}})
    expect(-1)
end)
test("Lista: ponto no torso respeita paredes, ESP e remoção",function()
    local r=setup()
    local p=MockRoblox.createMockPlayer("Visitante",1001,nil,"Bright red",Vector3.new(2,8.5,-30))
    local torso=Instance.new("Part",p.Character)
    torso.Name,torso.Position="Torso",p.Character.HumanoidRootPart.Position
    r:SetMark(p,"Aliado")
    MockRoblox.advance(0.2)
    assert(r.FailureSerial==0,r.Errors[1])
    local gui=game:GetService("Players").LocalPlayer.PlayerGui.ShiKopoMark1001
    assert(gui.Enabled and gui.Adornee==torso and gui.Dot.BackgroundColor3.B>gui.Dot.BackgroundColor3.R)
    r:SetMark(p,"Inimigo")
    assert(gui.Dot.BackgroundColor3.R>gui.Dot.BackgroundColor3.B)
    MockRoblox.RaycastHit={Instance=Instance.new("Part",workspace)}
    MockRoblox.advance(0.2)
    assert(not gui.Enabled)
    r.Modules.ESPCore:SetEnabled(true)
    MockRoblox.advance(0.2)
    assert(gui.Enabled)
    torso.Position=Vector3.new(0,3,80)
    MockRoblox.advance(0.2)
    assert(not gui.Enabled)
    r.Modules.ESPCore:SetEnabled(false)
    MockRoblox.RaycastHit=nil
    p.Character=MockRoblox.createMockCharacter("Visitante",Vector3.new(0,3,-30),p.TeamColor)
    local upper=Instance.new("Part",p.Character)
    upper.Name,upper.Position="UpperTorso",p.Character.HumanoidRootPart.Position
    MockRoblox.advance(0.2)
    assert(gui.Enabled and gui.Adornee==upper)
    game:GetService("Players").PlayerRemoving:Fire(p)
    assert(not gui.Parent and not r.Jobs.PlayerMarkers and not r.Enemies[p] and not r.Marks[p])
    assert(r.FailureSerial==0,r.Errors[1])
end)
test("Filtro de amigos usa cache e guarda false",function()
    local r=setup()
    local e=enemy()
    for _=1,100 do assert(r:IsFriend(e)==false) end
    assert(MockRoblox.Counters.FriendQueries==1)
    MockRoblox.advance(61)
    r:IsFriend(e)
    assert(MockRoblox.Counters.FriendQueries==2)
end)
test("Tp player restaura colisões originais true e false",function()
    local r=setup()
    local char=Players.LocalPlayer.Character
    char.Head.CanCollide=false
    char.HumanoidRootPart.CanCollide=true
    r.Modules.KillAuraCore:SetEnabled(true)
    MockRoblox.advance(0.1)
    assert(not char.HumanoidRootPart.CanCollide)
    r.Modules.KillAuraCore:SetEnabled(false)
    assert(char.HumanoidRootPart.CanCollide and not char.Head.CanCollide)
    assert(not r.Jobs.TpPlayer and not r.Jobs.TpPlayerColisao)
end)
test("Hitbox restaura tamanho e para processamento",function()
    local r=setup()
    local e=enemy()
    local size=e.Character.Head.Size
    r.Modules.HitboxExpand:SetEnabled(true)
    MockRoblox.advance(0.3)
    assert(e.Character.Head.Size.X==10)
    r.Modules.HitboxExpand:SetEnabled(false)
    assert(sameVector(e.Character.Head.Size,size))
    assert(not r.Jobs.Hitbox)
end)
test("Hitbox limita frequência a 10 Hz no perfil padrão",function()
    local r=setup()
    r.Modules.HitboxExpand:SetEnabled(true)
    MockRoblox.advance(2)
    assert(r.Stats.Hitbox.Calls>=19 and r.Stats.Hitbox.Calls<=21)
end)
test("ESP aloca apenas cinco desenhos sem inventário",function()
    local r=setup()
    enemy()
    r.Modules.ESPCore:SetEnabled(true)
    MockRoblox.advance(0.2)
    assert(#Drawing._activeObjects==5,"desenhos="..#Drawing._activeObjects)
    for _,d in ipairs(Drawing._activeObjects) do assert(not d.Visible) end
    set(r,"espBox",true)
    MockRoblox.advance(0.2)
    local box=Drawing._activeObjects[1]
    assert(box.Visible and box.Color:ToHex()=="FFFFFF")
    set(r,"espBoxColor","#123456")
    set(r,"espNamesColor","ABCDEF")
    set(r,"espTracersColor","546e7a")
    set(r,"espNames",true)
    set(r,"espTracers",true)
    MockRoblox.advance(0.2)
    local tag,line=Drawing._activeObjects[2],Drawing._activeObjects[5]
    assert(box.Color:ToHex()=="123456" and tag.Visible and tag.Size==12)
    assert(tag.Color:ToHex()=="ABCDEF" and line.Visible and line.Color:ToHex()=="546E7A")
    set(r,"espBox",false)
    MockRoblox.advance(0.2)
    assert(not box.Visible and tag.Visible and line.Visible)
    r.Modules.ESPCore:SetEnabled(false)
    assert(not r.Jobs.ESP)
end)
test("ESP segue TeamColor, troca de time, mudança de cor e neutralidade",function()
    local r=setup()
    local p=MockRoblox.createMockPlayer("Azul",1001,"Policia","Bright blue",Vector3.new(0,3,-30))
    p.Neutral=false
    assert(not r.ConfigManager.Controls.espTeamColors.Get())
    for _,key in ipairs({"espBox","espNames","espTracers","espTeamColors","espEnabled"}) do set(r,key,true) end
    local function check(offset,color)
        MockRoblox.advance(0.1)
        for _,index in ipairs({1,2,5}) do
            local drawing=Drawing._activeObjects[index+offset]
            assert(drawing.Visible and drawing.Color:ToHex()==color:ToHex(),index)
        end
    end
    check(0,p.Team.TeamColor.Color)
    local q=MockRoblox.createMockPlayer("Vermelho",1002,"Criminosos","Bright red",Vector3.new(2,3,-30))
    q.Neutral=false
    check(5,q.Team.TeamColor.Color)
    check(0,p.Team.TeamColor.Color)
    p.Team=q.Team
    check(0,q.Team.TeamColor.Color)
    q.Team.TeamColor=BrickColor.new(Color3.fromRGB(255,128,0))
    check(0,q.Team.TeamColor.Color)
    check(5,q.Team.TeamColor.Color)
    p.Neutral=true
    check(0,Color3.new(1,1,1))
    q.Team.Parent=nil
    check(5,Color3.new(1,1,1))
    assert(r.FailureSerial==0)
end)
test("Cor do time preserva cores fixas e RGB ao salvar e carregar",function()
    local r=setup()
    local c=r.ConfigManager.Controls
    set(r,"espBoxColor","112233")
    set(r,"espNamesRGB",true)
    assert(r.Jobs.PaletteRGB)
    set(r,"espTeamColors",true)
    assert(not r.Jobs.PaletteRGB and c.espNamesRGB.Get())
    assert(r.ConfigManager:Save())
    set(r,"espTeamColors",false)
    set(r,"espBoxColor","ABCDEF")
    set(r,"espNamesRGB",false)
    assert(r.ConfigManager:Load())
    assert(c.espTeamColors.Get() and not r.Jobs.PaletteRGB and c.espNamesRGB.Get())
    set(r,"espTeamColors",false)
    assert(r.Jobs.PaletteRGB and getgenv().ESPBoxColor:ToHex()=="112233")
end)
test("ESP cria inventário somente sob demanda",function()
    local r=setup()
    enemy()
    r.Modules.ESPCore:SetEnabled(true)
    MockRoblox.advance(0.1)
    assert(#Drawing._activeObjects==5)
    getgenv().ESPInventory=true
    MockRoblox.advance(0.1)
    assert(#Drawing._activeObjects==23)
end)
test("ESP ignora inventário distante",function()
    local r=setup()
    enemy("Far",Vector3.new(0,3,-1000))
    getgenv().ESPInventory=true
    r.Modules.ESPCore:SetEnabled(true)
    MockRoblox.advance(0.2)
    assert(#Drawing._activeObjects==5)
end)
test("ESP tolera personagem sem Humanoid",function()
    local r=setup()
    local e=enemy()
    e.Character.Humanoid:Destroy()
    getgenv().ESPHealth=true
    r.Modules.ESPCore:SetEnabled(true)
    MockRoblox.advance(0.2)
    assert(#r.Errors==0)
end)
test("Créditos atualizam nome e foto, mantêm o último perfil válido e pausam fora da aba",function()
    local r=setup()
    MockRoblox.advance(3)
    local main=r.Gui.Main
    local card=assert(main:FindFirstChild("DiscordCredits",true))
    local id="1399195457326026792"
    local data={username="teste",global_name="Autor",avatar=string.rep("a",32),id=id}
    local calls,photos,offline=0,0,false
    local png="\137PNG\r\n\26\n"..string.rep("x",4).."IHDR"..string.rep("x",28).."IENDxxxx"
    local oldRequest,oldAsset=request,getcustomasset
    request=function(options)
        if options.Url=="https://japi.rest/discord/v1/user/"..id then
            calls+=1
            if offline then return {StatusCode=503} end
            return {StatusCode=200,Body=game:GetService("HttpService"):JSONEncode({data=data})}
        end
        assert(options.Url=="https://cdn.discordapp.com/avatars/"..id.."/"..data.avatar..".png?size=128")
        photos+=1
        return {StatusCode=200,Body=png}
    end
    getcustomasset=function(path) assert(readfile(path)==png); return "asset://"..path end
    main.Visible=true
    main.Tabs.Configs.MouseButton1Click:Fire()
    MockRoblox.advance(0.5)
    assert(card.Display.Text=="Autor" and card.Handle.Text=="@teste" and photos==1,card.Display.Text)
    local first=card.Avatar.Image
    assert(first:find(data.avatar,1,true))
    data.username,data.global_name,data.avatar="novo",nil,string.rep("b",32)
    MockRoblox.advance(301,1)
    assert(card.Display.Text=="novo" and card.Handle.Text=="@novo" and card.Avatar.Image~=first and photos==2)
    local last=card.Avatar.Image
    data.id,data.username="outro","incorreto"
    MockRoblox.advance(301,1)
    offline=true
    MockRoblox.advance(61,1)
    assert(card.Display.Text=="novo" and card.Avatar.Image==last and calls==4)
    main.Tabs.Visual.MouseButton1Click:Fire()
    MockRoblox.advance(310,1)
    request,getcustomasset=oldRequest,oldAsset
    assert(calls==4 and #r.Errors==0)
end)
test("Configuração antiga ignora o alerta removido sem perder os demais ajustes",function()
    local r=setup()
    local http=game:GetService("HttpService")
    writefile("ShiKopo/Config.json",http:JSONEncode({SchemaVersion=2,Keys={},Controls={highAlertEnabled=true,highAlertArrow=true,minimapZoom=171}}))
    assert(r.ConfigManager:Load() and r.Modules.MinimapCore:GetZoom()==171)
    assert(not r.Modules.HighAlertCore and not r.Jobs.HighAlert and not r.ConfigManager.Controls.highAlertEnabled)
    assert(r.ConfigManager:Save() and not readfile("ShiKopo/Config.json"):find("highAlert",1,true))
end)
local function mapPart(x,y,z,w,h,t,rotation,parent)
    local p=Instance.new("Part",parent or workspace)
    p.Size,p.Position=Vector3.new(w,h,t),Vector3.new(x,y,z)
    p.CFrame=CFrame.new(p.Position)*(rotation or CFrame.new())
    p.Anchored=true
    table.insert(MockRoblox.SpatialParts,p)
    return p
end
local function startMap(r)
    local m=r.Modules.MinimapCore
    m:SetSize(200)
    m:SetZoom(100)
    m:SetTerrain(true)
    m:SetEnabled(true)
    MockRoblox.advance(0.2)
    assert(#r.Errors==0 and #MockRoblox.AsyncErrors==0)
    return m,r.Gui.ShiKopoMinimap.Map
end
local function visibleTiles(view,kind)
    local n=0
    for _,item in ipairs(view.Terrain:GetChildren()) do
        if item.Visible and (not kind or kind==item.Name) then n+=1 end
    end
    return n
end
test("Espectar centraliza terreno e desnível no alvo e separa o giro local da câmera",function()
    local r=setup()
    MockRoblox.advance(2)
    local target=enemy("Foco",Vector3.new(40,33,0))
    MockRoblox.createMockPlayer("Vizinho",1001,nil,nil,Vector3.new(60,33,0))
    mapPart(50,32,0,6,6,2)
    local m,v=startMap(r)
    local panel=r.Gui.PlayerPanel
    local me=Players.LocalPlayer.Character
    local root=me.HumanoidRootPart
    local camera=workspace.CurrentCamera
    camera.CameraSubject=me.Humanoid
    set(r,"minimapHeadingUp",true)
    r.Gui.TopBar.Players.MouseButton1Click:Fire()
    panel.Roster.User1000.MouseButton1Click:Fire()
    panel.Details.Watch.MouseButton1Click:Fire()
    MockRoblox.advance(0.3)
    local arrow=v.Heading
    assert(v.Player1000.Position.X.Offset==0 and v.Player1000.Position.Y.Offset==0)
    assert(v.Player1001.Position.X.Offset==20 and not v.Player1001.Elevation.Visible)
    assert(MockRoblox.LastQuery.box.Position.X==40 and v.Terrain.Wall.Visible)
    assert(arrow.Position.X.Offset==-40 and arrow.Position.Y.Offset==0)
    for _,round in ipairs({false,true}) do
        m:SetRound(round)
        for _,fixed in ipairs({false,true}) do
            set(r,"minimapHeadingUp",fixed)
            root.CFrame=CFrame.lookAt(root.Position,root.Position+Vector3.new(1,0,0))
            for yaw=-180,180,30 do
                local a=math.rad(yaw)
                camera.CFrame=CFrame.Angles(0,a,0)
                MockRoblox.advance(0.1)
                assert(math.abs(arrow.Rotation-90)<0.01 and arrow.Visible)
                assert(arrow.Position.X.Offset==-40 and arrow.Position.Y.Offset==0,"Câmera deslocou a seta em "..yaw)
                assert(v.Player1001.Position.X.Offset==20 and v.Player1001.Position.Y.Offset==0)
                assert(v.Terrain.Rotation==0 and v.Terrain.Wall.Visible)
                assert(v.Player1000.Position.X.Offset==0 and v.Player1000.Position.Y.Offset==0)
            end
            root.CFrame=CFrame.lookAt(root.Position,root.Position+Vector3.new(-1,0,0))
            MockRoblox.advance(0.1)
            assert(math.abs(arrow.Rotation+90)<0.01)
        end
    end
    camera.CFrame=CFrame.new()
    root.Position=Vector3.new(12,3,0)
    MockRoblox.advance(0.1)
    assert(arrow.Position.X.Offset==-28)
    target.Character.HumanoidRootPart.Position=Vector3.new(40,33,15)
    camera.CFrame=CFrame.Angles(-math.pi/2,1.2,0)
    MockRoblox.advance(0.2)
    assert(arrow.Position.X.Offset==-28 and arrow.Position.Y.Offset==-15)
    assert(v.Player1000.Position.Y.Offset==0 and v.Player1001.Position.Y.Offset==-15)
    camera.CFrame=CFrame.new()
    root.Position=Vector3.new(-200,3,0)
    MockRoblox.advance(0.1)
    assert(not arrow.Visible and v.Visible)
    me.Humanoid.Health=0
    MockRoblox.advance(0.1)
    assert(not arrow.Visible and v.Visible)
    me.Humanoid.Health=100
    target.Character=nil
    MockRoblox.advance(0.3)
    assert(arrow.Visible and arrow.Position.X.Offset==0)
    target.Character=MockRoblox.createMockCharacter("Novo",Vector3.new(-170,3,0),target.TeamColor)
    MockRoblox.advance(0.5)
    assert(v.Player1000.Position.X.Offset==0 and arrow.Position.X.Offset==-30)
    panel.Close.MouseButton1Click:Fire()
    MockRoblox.advance(0.3)
    assert(m:IsHeadingUp() and arrow.Rotation==0 and arrow.Position.X.Offset==0)
    assert(camera.CameraSubject==me.Humanoid and v.Player1000.Position.X.Offset==30 and #r.Errors==0)
    camera.CFrame=CFrame.Angles(0,math.pi/2,0)
    MockRoblox.advance(0.2)
    assert(math.abs(v.Player1000.Position.Y.Offset-30)<0.01 and arrow.Rotation==0)
end)
test("Minimapa projeta ponteiro, câmera e elevação lateral nos seis limites",function()
    local r=setup()
    local p=enemy("Altitude",Vector3.new(10,3,-20))
    local m,v=startMap(r)
    local dot=v.Player1000
    assert(dot.Visible and dot.Size.X.Offset==5 and dot.Size.Y.Offset==5 and dot.Position.X.Offset==10 and dot.Position.Y.Offset==-20)
    assert(v.Heading.Pointer.Size.X.Offset==11 and v.Heading.Pointer.Size.Y.Offset==13)
    assert(v.Heading.Shadow.Size.X.Offset==11 and v.Heading.Shadow.Size.Y.Offset==13)
    assert(v.Heading.Pointer and not v:FindFirstChild("DirLine") and not dot:FindFirstChild("Elevation"))
    for _,a in ipairs({{5.99,0},{6,1},{13.99,1},{14,2},{27.99,2},{28,3},{100,3},{0,0}}) do
        for _,sign in ipairs({-1,1}) do
            p.Character.HumanoidRootPart.Position=Vector3.new(10,3+sign*a[1],-20)
            MockRoblox.advance(0.1)
            local stack=dot:FindFirstChild("Elevation")
            if a[2]==0 then
                assert(not stack or not stack.Visible)
            else
                assert(stack.Visible and stack.Position.X.Offset==9 and stack.Position.Y.Offset==0)
                assert(stack.Rotation==(sign<0 and 180 or 0))
                local count=0
                for _,arrow in ipairs(stack:GetChildren()) do if arrow.Visible then count+=1 end end
                assert(count==a[2] and dot.Size.X.Offset==5 and dot.Size.Y.Offset==5)
            end
        end
    end
    local root=Players.LocalPlayer.Character.HumanoidRootPart
    root.CFrame=CFrame.lookAt(root.Position,root.Position+Vector3.new(1,0,0))
    MockRoblox.advance(0.1)
    assert(math.abs(v.Heading.Rotation-90)<0.01)
    workspace.CurrentCamera.CFrame=root.CFrame
    MockRoblox.advance(0.1)
    assert(math.abs(v.Heading.Rotation)<0.01 and math.abs(dot.Position.X.Offset+20)<0.01)
    assert(math.abs(dot.Position.Y.Offset+10)<0.01 and math.abs(v.Terrain.Rotation+90)<0.01)
end)
test("Mira fixa a seta e orienta o cenário pela câmera sem seguir o corpo",function()
    local r=setup()
    local p=enemy("Leste",Vector3.new(25,3,0))
    mapPart(20,3,5,10,6,1)
    local m,v=startMap(r)
    local root=Players.LocalPlayer.Character.HumanoidRootPart
    local function turn(x,z)
        root.CFrame=CFrame.lookAt(root.Position,root.Position+Vector3.new(x,0,z))
        MockRoblox.advance(0.1)
    end
    turn(1,0)
    local dot=v.Player1000
    assert(not m:IsHeadingUp() and math.abs(v.Heading.Rotation-90)<0.01)
    assert(dot.Position.X.Offset==25 and v.Terrain.Rotation==0)
    set(r,"minimapHeadingUp",true)
    assert(m:IsHeadingUp() and v.Heading.Rotation==0 and v.Heading.Position.X.Scale==0.5 and v.Heading.Position.Y.Scale==0.5)
    local camera=workspace.CurrentCamera
    local function check(direction)
        local angle=math.rad(direction)
        assert(v.Heading.Rotation==0)
        assert(math.abs(dot.Position.X.Offset-25*math.cos(angle))<0.01)
        assert(math.abs(dot.Position.Y.Offset-25*math.sin(angle))<0.01)
        assert(math.abs(math.sin(math.rad(v.Terrain.Rotation)-angle))<0.001)
        assert(math.cos(math.rad(v.Terrain.Rotation)-angle)>0.999)
    end
    check(0)
    turn(-1,0)
    check(0)
    for _,round in ipairs({true,false}) do
        m:SetRound(round)
        for yaw=-180,180,30 do
            camera.CFrame=CFrame.Angles(0,math.rad(yaw),0)*CFrame.Angles(-0.45,0,0)
            turn(0,1)
            check(yaw)
            turn(-1,0)
            check(yaw)
        end
    end
    camera.CFrame=CFrame.Angles(0,math.pi/2,0)*CFrame.Angles(-math.pi/2,0,0)
    MockRoblox.advance(0.1)
    check(90)
    workspace.CurrentCamera.CFrame=CFrame.new()
    set(r,"minimapHeadingUp",false)
    assert(math.abs(v.Heading.Rotation+90)<0.01 and dot.Position.X.Offset==25)
    set(r,"minimapHeadingUp",true)
    set(r,"avatarPreviewEnabled",true)
    assert(r.ConfigManager:Save())
    set(r,"minimapHeadingUp",false)
    set(r,"avatarPreviewEnabled",false)
    assert(r.ConfigManager:Load())
    assert(m:IsHeadingUp() and r.ConfigManager.Controls.avatarPreviewEnabled.Get())
    assert(#r.Errors==0)
end)
test("Minimapa recorta jogadores antes de criar marcadores e limpa respawn, morte e saída",function()
    local r=setup()
    local p=enemy("Fora",Vector3.new(85,35,85))
    local m,v=startMap(r)
    assert(not v:FindFirstChild("Player1000"))
    m:SetRound(false)
    MockRoblox.advance(0.1)
    assert(v.Player1000.Visible and v.Player1000.Elevation.Position.X.Offset==9)
    p.Character.HumanoidRootPart.Position=Vector3.new(99,35,0)
    m:SetRound(true)
    MockRoblox.advance(0.1)
    assert(v.Player1000.Elevation.Position.X.Offset==-9)
    p.Character.HumanoidRootPart.Position=Vector3.new(0,35,96)
    MockRoblox.advance(0.1)
    assert(v.Player1000.Position.Y.Offset==96 and v.Player1000.Elevation.Position.Y.Offset<0)
    for i=0,71 do
        local a=math.rad(i*5)
        p.Character.HumanoidRootPart.Position=Vector3.new(99*math.cos(a),35,99*math.sin(a))
        MockRoblox.advance(0.05)
        local dot=v.Player1000
        local x=dot.Position.X.Offset+dot.Elevation.Position.X.Offset
        local y=dot.Position.Y.Offset+dot.Elevation.Position.Y.Offset
        assert((math.abs(x)+3.5)^2+(math.abs(y)+8)^2<=10000)
    end
    p.Character.Humanoid.Health=0
    MockRoblox.advance(0.1)
    assert(not v.Player1000.Visible)
    p.Character=MockRoblox.createMockCharacter("Novo",Vector3.new(2,3,3))
    MockRoblox.advance(0.1)
    assert(v.Player1000.Visible and not v.Player1000.Elevation.Visible)
    Players.PlayerRemoving:Fire(p)
    p:Destroy()
    assert(not v:FindFirstChild("Player1000"))
    local root=Players.LocalPlayer.Character
    Players.LocalPlayer.Character=nil
    MockRoblox.advance(0.1)
    assert(not v.Visible)
    Players.LocalPlayer.Character=root
    MockRoblox.advance(0.1)
    assert(v.Visible)
end)
test("Minimapa distingue pisos, teto, parede alta, rampa, objetos móveis e transparência local",function()
    local r=setup()
    mapPart(0,-0.5,0,100,1,100)
    mapPart(0,-8.5,0,60,1,60)
    mapPart(0,1.5,0,12,1,14)
    mapPart(0,4,0,50,1,50)
    mapPart(0,16,0,2,32,18)
    mapPart(10,0,5,5,1,12,CFrame.Angles(0.4,0,0))
    mapPart(1,3,0,5,6,1).Transparency=1
    mapPart(2,3,0,5,6,1).LocalTransparencyModifier=1
    mapPart(3,3,0,5,6,1,nil,Instance.new("Folder",Instance.new("Accessory",workspace)))
    local door=mapPart(10,2,12,5,4,1)
    door.Anchored=false
    local m,v=startMap(r)
    assert(visibleTiles(v)==6,visibleTiles(v))
    assert(visibleTiles(v,"Floor")==1 and visibleTiles(v,"Lower")==1 and visibleTiles(v,"Raised")==1)
    assert(visibleTiles(v,"Wall")==2 and visibleTiles(v,"Ramp")==1)
    door.CFrame=CFrame.new(400,2,0)
    MockRoblox.advance(0.1)
    assert(visibleTiles(v,"Wall")==1)
    door.CFrame=CFrame.new(5,2,2)
    door.Size=Vector3.new(6,4,1)
    MockRoblox.advance(0.1)
    assert(visibleTiles(v,"Wall")==2)
    door.Transparency=1
    MockRoblox.advance(0.1)
    assert(visibleTiles(v,"Wall")==1)
    door:Destroy()
    Players.LocalPlayer.Character.HumanoidRootPart.Position=Vector3.new(0,7.5,0)
    MockRoblox.advance(0.2)
    assert(visibleTiles(v,"Floor")==1 and visibleTiles(v,"Lower")==2)
end)
test("Minimapa aceita parede cujo centro está fora, recorta a diagonal e respeita os cantos",function()
    local r=setup()
    mapPart(170,3,0,162,6,2)
    mapPart(82,3,82,4,6,1)
    mapPart(80,3,80,40,6,1,CFrame.Angles(0,math.pi/4,0))
    mapPart(130,3,0,2,6,12)
    local m,v=startMap(r)
    assert(visibleTiles(v)==1,visibleTiles(v))
    assert(MockRoblox.LastQuery.size.X<240 and MockRoblox.LastQuery.size.Y==24)
    m:SetRound(false)
    MockRoblox.advance(0.15)
    assert(visibleTiles(v)==3,visibleTiles(v))
    m:SetZoom(50)
    MockRoblox.advance(0.1)
    assert(visibleTiles(v)==0)
    m:SetZoom(200)
    m:SetRender(100)
    MockRoblox.advance(0.1)
    assert(visibleTiles(v)==1)
    m:SetRender(500)
    MockRoblox.advance(0.1)
    assert(visibleTiles(v)==4)
end)
test("Minimapa atualiza peças novas, remove fantasmas e não reescreve paredes ao girar",function()
    local r=setup()
    local m,v=startMap(r)
    local p=mapPart(10,3,0,8,6,2)
    MockRoblox.advance(1.1)
    local tile=v.Terrain.Wall
    local writes=0
    tile.Changed:Connect(function() writes+=1 end)
    for i=1,15 do
        workspace.CurrentCamera.CFrame=CFrame.Angles(0,i/10,0)
        MockRoblox.advance(0.05)
    end
    assert(writes==0 and tile.Visible)
    p:Destroy()
    MockRoblox.advance(0.1)
    assert(visibleTiles(v)==0)
    mapPart(600,3,2,6,6,2)
    Players.LocalPlayer.Character.HumanoidRootPart.Position=Vector3.new(600,3,0)
    MockRoblox.advance(0.15)
    assert(visibleTiles(v)==1)
    m:SetTerrain(false)
    assert(#v.Terrain:GetChildren()==0)
end)
test("Minimapa mantém orçamento em cenário saturado e prioriza a área próxima",function()
    local r=setup()
    r:SetProfile("Econômico")
    for i=1,630 do mapPart(70,3,i%40,4,6,1) end
    mapPart(1,1,1,2,2,2)
    local m,v=startMap(r)
    MockRoblox.advance(1)
    assert(visibleTiles(v,"Object")==1 and visibleTiles(v)==150,visibleTiles(v))
    assert(#v.Terrain:GetChildren()<=150)
    assert(MockRoblox.Counters.DescendantScans==0)
    m:SetEnabled(false)
    assert(#v.Terrain:GetChildren()==0 and not r.Jobs.Minimap)
end)
test("Minimapa descarta consulta antiga ao trocar zoom, perfil e personagem",function()
    local r=setup()
    for i=1,560 do mapPart(90,3,i%10,3,6,2) end
    local m=r.Modules.MinimapCore
    m:SetTerrain(true)
    m:SetEnabled(true)
    m:SetZoom(50)
    r:SetProfile("Econômico")
    MockRoblox.advance(0.5)
    local v=r.Gui.ShiKopoMinimap.Map
    assert(visibleTiles(v)==0)
    m:SetZoom(150)
    local previous=0
    for i=1,8 do
        MockRoblox.advance(0.1)
        local current=#v.Terrain:GetChildren()
        assert(current-previous<=48,"criação de estruturas sem limite")
        previous=current
    end
    assert(visibleTiles(v)==150)
    Players.LocalPlayer.Character=MockRoblox.createMockCharacter("Outro",Vector3.new(-700,3,0))
    MockRoblox.advance(0.15)
    assert(visibleTiles(v)==0)
    assert(#MockRoblox.AsyncErrors==0 and #r.Errors==0)
end)
test("Minimapa reduz o pool, acompanha a janela e libera o arraste ao perder foco",function()
    local r=setup()
    r.Gui.AbsoluteSize=Vector2.new(800,600)
    local m=r.Modules.MinimapCore
    r:SetProfile("Alta atualização")
    for i=1,750 do mapPart(i%50,3,i%60,2,6,2) end
    m:SetTerrain(true)
    m:SetEnabled(true)
    MockRoblox.advance(1)
    local hud=r.Gui.ShiKopoMinimap
    local v=hud.Map
    assert(#v.Terrain:GetChildren()==600)
    r:SetProfile("Econômico")
    MockRoblox.advance(1)
    assert(#v.Terrain:GetChildren()==150)
    local function mouse(kind,x,y) return {UserInputType=Enum.UserInputType[kind],Position=Vector3.new(x,y,0)} end
    hud.InputBegan:Fire(mouse("MouseButton1",75,75))
    UserInputService.InputChanged:Fire(mouse("MouseMovement",1000,1000))
    assert(hud.Position.X.Offset==650 and hud.Position.Y.Offset==450)
    UserInputService.WindowFocusReleased:Fire()
    UserInputService.InputChanged:Fire(mouse("MouseMovement",0,0))
    assert(hud.Position.X.Offset==650)
    m:SetSize(300)
    assert(hud.Position.X.Offset==500 and hud.Position.Y.Offset==300)
    m:SetLocked(true)
    hud.InputBegan:Fire(mouse("MouseButton1",100,100))
    UserInputService.InputChanged:Fire(mouse("MouseMovement",50,50))
    assert(hud.Position.X.Offset==500 and #r.Errors==0)
end)
local function interactiveRadar()
    local r=setup()
    local state={mouse=Vector2.new(300,250),bound=0}
    r.Gui.AbsoluteSize=Vector2.new(1000,800)
    local cas=game:GetService("ContextActionService")
    local bind,unbind=cas.BindActionAtPriority,cas.UnbindAction
    function cas:BindActionAtPriority(name,fn,touch,priority,kind)
        if name~="ShiKopoMinimapZoom" then return bind(self,name,fn,touch,priority,kind) end
        assert(kind==Enum.UserInputType.MouseWheel and not touch)
        state.bound+=1
        state.action=fn
    end
    function cas:UnbindAction(name)
        if name~="ShiKopoMinimapZoom" then return unbind(self,name) end
        state.bound-=1
        state.action=nil
    end
    function UserInputService:GetMouseLocation() return state.mouse end
    function CoreGui:GetGuiObjectsAtPosition() return state.hits or {} end
    set(r,"minimapSize",200)
    set(r,"minimapZoom",250)
    set(r,"minimapEnabled",true)
    local hud=r.Gui.ShiKopoMinimap
    function state.reset()
        set(r,"minimapSize",200)
        hud.AbsolutePosition=Vector2.new(200,150)
        hud.Position=UDim2.fromOffset(200,150)
    end
    state.reset()
    function state.scroll(x,y,delta,processed)
        state.mouse=Vector2.new(x,y)
        local input={Position=Vector3.new(0,0,delta),UserInputType=Enum.UserInputType.MouseWheel}
        UserInputService.InputChanged:Fire(input,processed)
        return input
    end
    function state.wheel(x,y,delta)
        local input=state.scroll(x,y,delta,true)
        return state.action("ShiKopoMinimapZoom",Enum.UserInputState.Change,input)
    end
    function state.begin(x,y)
        hud.InputBegan:Fire({UserInputType=Enum.UserInputType.MouseButton1,Position=Vector3.new(x,y,0)})
    end
    function state.move(x,y)
        UserInputService.InputChanged:Fire({UserInputType=Enum.UserInputType.MouseMovement,Position=Vector3.new(x,y,0)})
    end
    function state.finish()
        UserInputService.InputEnded:Fire({UserInputType=Enum.UserInputType.MouseButton1})
    end
    return r,state,hud,r.ConfigManager.Controls,r.Modules.MinimapCore
end
test("Roda sobre o HUD altera a projeção por InputChanged sem depender da ação da câmera",function()
    local r,s,hud,c,m=interactiveRadar()
    enemy("Zoom",Vector3.new(75,3,0))
    mapPart(45,3,0,6,6,2)
    set(r,"minimapTerrain",true)
    MockRoblox.advance(0.3)
    local dot=assert(hud.Map.Player1000)
    local wall=assert(hud.Map.Terrain.Wall)
    local x,w=dot.Position.X.Offset,wall.Size.X.Offset
    assert(x==30 and w>0)
    s.scroll(300,250,1,true)
    assert(m:GetZoom()==240 and c.minimapZoom.Frame.Value.Text=="240",m:GetZoom())
    for i=1,9 do s.scroll(300,250,1,true) end
    MockRoblox.advance(0.3)
    assert(m:GetZoom()==150 and dot.Position.X.Offset==50 and wall.Size.X.Offset>w)
    s.scroll(300,250,-10,false)
    MockRoblox.advance(0.3)
    assert(m:GetZoom()==250 and dot.Position.X.Offset==x and wall.Size.X.Offset==w)
    s.scroll(199,250,1,true)
    s.begin(300,250)
    s.scroll(300,250,1,true)
    s.finish()
    UserInputService._focusedTextBox=r.Gui.PlayerPanel.Search
    s.scroll(300,250,1,false)
    UserInputService._focusedTextBox=nil
    set(r,"minimapEnabled",false)
    s.scroll(300,250,-1,false)
    assert(m:GetZoom()==250 and #r.Errors==0)
end)
test("Minimapa aplica scroll só na área visível, respeita limites e devolve o evento ao sair",function()
    local r,s,hud,c,m=interactiveRadar()
    local pass,sink=Enum.ContextActionResult.Pass,Enum.ContextActionResult.Sink
    assert(s.bound==1 and s.wheel(199,250,1)==pass and s.wheel(201,151,-1)==pass)
    assert(m:GetZoom()==250)
    s.hits={r.Gui.Main,hud}
    assert(s.wheel(300,250,1)==pass and c.minimapZoom.Get()==250)
    s.hits={hud.Map.Heading,hud}
    assert(s.wheel(300,250,-1)==sink and m:GetZoom()==260 and c.minimapZoom.Get()==260)
    assert(c.minimapZoom.Frame.Value.Text=="260" and getgenv().MinimapZoom==260)
    assert(s.wheel(300,250,2)==sink and m:GetZoom()==240)
    set(r,"minimapRound",false)
    assert(s.wheel(201,151,1)==sink and m:GetZoom()==230)
    assert(s.wheel(300,250,90)==sink and m:GetZoom()==50)
    assert(s.wheel(300,250,-100)==sink and m:GetZoom()==500)
    set(r,"minimapZoom",177)
    set(r,"minimapLocked",true)
    assert(s.wheel(300,250,1)==sink and m:GetZoom()==167)
    set(r,"minimapEnabled",false)
    assert(not s.action and s.bound==0)
    set(r,"minimapEnabled",true)
    set(r,"minimapEnabled",true)
    assert(s.bound==1)
    r:Destroy()
    assert(s.bound==0 and #r.Errors==0)
end)
test("Minimapa redimensiona pelas quatro bordas, pelos cantos e pelo contorno circular",function()
    local r,s,hud,c,m=interactiveRadar()
    set(r,"minimapRound",false)
    for _,a in ipairs({{201,250,-40,0,160,130},{399,250,40,0,200,130},
        {300,151,0,-40,180,110},{300,349,0,40,180,150},
        {399,349,40,40,200,150},{201,151,-40,-40,160,110}}) do
        s.reset()
        s.begin(a[1],a[2])
        s.move(a[1]+a[3],a[2]+a[4])
        s.finish()
        assert(hud.Position.X.Offset==a[5] and hud.Position.Y.Offset==a[6])
        assert(m:GetSize()==240 and c.minimapSize.Get()==240 and c.minimapSize.Frame.Value.Text=="240")
        assert(hud.Size.X.Offset==240 and hud.Map.Terrain.Size.Y.Offset==240)
    end
    s.reset()
    set(r,"minimapRound",true)
    s.begin(201,151)
    s.move(150,100)
    assert(m:GetSize()==200 and hud.Position.X.Offset==200)
    s.begin(370,320)
    s.move(390,340)
    assert(m:GetSize()==228)
    s.move(550,500)
    assert(m:GetSize()==300)
    s.move(200,150)
    assert(m:GetSize()==100)
    UserInputService.WindowFocusReleased:Fire()
    s.move(400,400)
    assert(m:GetSize()==100)
    s.reset()
    s.begin(399,250)
    set(r,"minimapLocked",true)
    s.move(435,250)
    assert(m:GetSize()==200 and #r.Errors==0)
end)
test("Minimapa conserva tamanho e zoom após salvar e evita apagar estruturas ao rolar",function()
    local r,s,hud,c,m=interactiveRadar()
    mapPart(15,3,12,15,6,2)
    set(r,"minimapTerrain",true)
    MockRoblox.advance(0.3)
    local tile=assert(hud.Map.Terrain.Wall)
    s.begin(399,250)
    s.move(444,250)
    s.finish()
    assert(getgenv().MinimapSize==245 and m:GetSize()==245)
    for i=1,6 do s.wheel(300,250,1) end
    assert(tile.Visible and m:GetZoom()==190)
    MockRoblox.advance(0.15)
    assert(tile.Visible and tile.Parent==hud.Map.Terrain)
    assert(r.ConfigManager:Save())
    set(r,"minimapSize",110)
    set(r,"minimapZoom",60)
    assert(r.ConfigManager:Load())
    assert(c.minimapSize.Get()==245 and hud.Size.X.Offset==245)
    assert(c.minimapZoom.Get()==190 and m:GetZoom()==190 and #r.Errors==0)
end)
test("Minimapa prioriza marca pessoal, mantém setas brancas e restaura a cor do time",function()
    local r=setup()
    local p=enemy("Marcado",Vector3.new(10,43,0))
    p.Team=Instance.new("Team")
    p.TeamColor=BrickColor.new("Bright yellow")
    local m,v=startMap(r)
    local dot=v.Player1000
    local function check(mark,hex,rotation)
        r:SetMark(p,mark)
        MockRoblox.advance(0.1)
        assert(dot.Visible and dot.BackgroundColor3:ToHex()==hex,dot.BackgroundColor3:ToHex())
        assert(dot.Elevation.Visible and dot.Elevation.Rotation==rotation)
        for i=1,3 do
            local arrow=dot.Elevation["Arrow"..i]
            assert(arrow.Visible)
            for _,line in ipairs(arrow:GetChildren()) do assert(line.BackgroundColor3:ToHex()=="FDFDFF") end
        end
    end
    check("Aliado","2887FF",0)
    p.Character.HumanoidRootPart.Position=Vector3.new(10,-40,0)
    check("Inimigo","FF2D2D",180)
    p.Character.HumanoidRootPart.Position=Vector3.new(500,-40,0)
    MockRoblox.advance(0.1)
    assert(not dot.Visible)
    p.Character.HumanoidRootPart.Position=Vector3.new(10,-40,0)
    check("Aliado","2887FF",180)
    check(nil,p.TeamColor.Color:ToHex(),180)
    assert(#r.Errors==0)
end)
test("Mapa vazio não varre a cada quadro",function()
    local r=setup()
    r.Modules.MinimapCore:SetTerrain(true)
    r.Modules.MinimapCore:SetEnabled(true)
    MockRoblox.advance(3)
    assert(MockRoblox.Counters.SpatialQueries<=4)
    assert(MockRoblox.Counters.DescendantScans==0)
end)
test("Minimapa limita estruturas e libera pool ao desligar terreno",function()
    local r=setup()
    for i=1,1000 do
        local p=Instance.new("Part",workspace)
        p.Name,p.Anchored,p.Size,p.Position,p.CFrame="Wall",true,Vector3.new(5,5,5),Vector3.new(i%20,3,0),CFrame.new(i%20,3,0)
        table.insert(MockRoblox.SpatialParts,p)
    end
    r.Modules.MinimapCore:SetTerrain(true)
    r.Modules.MinimapCore:SetEnabled(true)
    MockRoblox.advance(1)
    local frame=CoreGui.ShiKopoGui.ShiKopoMinimap
    local content=frame:GetChildren()[1]
    assert(#content.Terrain:GetChildren()==r.MaxMapParts,"pool sem limite")
    r.Modules.MinimapCore:SetTerrain(false)
    MockRoblox.advance(0.2)
    assert(#content.Terrain:GetChildren()==0,"terreno não foi liberado")
end)
test("Minimapa tolera câmera temporariamente ausente",function()
    local r=setup()
    local camera=workspace.CurrentCamera
    workspace.CurrentCamera=nil
    r.Modules.MinimapCore:SetEnabled(true)
    MockRoblox.advance(0.2)
    workspace.CurrentCamera=camera
    assert(#r.Errors==0)
end)
test("Perfil econômico reduz frequência de ESP",function()
    local r=setup()
    set(r,"performanceProfile","Econômico")
    r.Modules.ESPCore:SetEnabled(true)
    MockRoblox.advance(2)
    assert(r.Stats.ESP.Calls>=39 and r.Stats.ESP.Calls<=41)
    assert(r.MaxMapParts==150)
end)
test("Respawn cancelado não usa destino apagado",function()
    local r=setup()
    local core=r.Modules.RespawnCore
    core:SetEnabled(true)
    Players.LocalPlayer.Character.Humanoid.Health=0
    assert(core:GetLastPosition())
    Players.LocalPlayer.Character=MockRoblox.createMockCharacter("New",Vector3.new(100,3,0))
    Players.LocalPlayer.CharacterAdded:Fire(Players.LocalPlayer.Character)
    core:SetEnabled(false)
    MockRoblox.advance(2)
    assert(Players.LocalPlayer.Character.HumanoidRootPart.CFrame.X==100)
end)
test("Anti-Fling local preserva quedas, assentos e troca de personagem",function()
    local r=setup()
    local lp=game:GetService("Players").LocalPlayer
    local root=lp.Character.HumanoidRootPart
    local function step(x,y,spin)
        root.AssemblyLinearVelocity=Vector3.new(x,y,0)
        root.AssemblyAngularVelocity=Vector3.new(0,spin,0)
        RunService.Heartbeat:Fire(1/60)
        return root.AssemblyLinearVelocity
    end
    assert(not r.Jobs.AntiFling and not r.ConfigManager.Controls.antiFlingEnabled.Get())
    set(r,"antiFlingEnabled",true)
    step(16,0,0)
    assert(step(190,30,40).X==16 and root.AssemblyAngularVelocity.Magnitude==0)
    assert(step(16,-160,0).Y==-160)
    assert(step(16,0,0).Y==0)
    assert(step(450,0,0).X==16)
    local drive=Instance.new("LinearVelocity",root)
    drive.Name="FlightVelocity"
    assert(step(520,0,45).X==520)
    drive:Destroy()
    step(16,0,0)
    for i=1,60 do assert(step(0,-i*4,0).Y==-i*4) end
    step(0,0,0)
    lp.Character.Humanoid.Sit=true
    assert(step(500,0,70).X==500)
    lp.Character.Humanoid.Sit=false
    step(8,0,0)
    lp.Character=MockRoblox.createMockCharacter("Novo")
    root=lp.Character.HumanoidRootPart
    assert(step(12,0,0).X==12 and step(460,0,60).X==12)
    set(r,"antiFlingEnabled",false)
    assert(not r.Jobs.AntiFling and step(460,0,60).X==460)
end)
test("Noclip respeita entrada, acessórios, morte, respawn e encerramento",function()
    local r=setup()
    local lp=Players.LocalPlayer
    local me=lp.Character
    local root,head=me.HumanoidRootPart,me.Head
    local control=r.ConfigManager.Controls.noclipEnabled
    head.CanCollide=false
    assert(not control.Get() and control.GetKey()==Enum.KeyCode.N and not r.Jobs.Noclip)
    MockRoblox.input("N",true,true)
    assert(not control.Get())
    MockRoblox.input("N",false)
    MockRoblox.input("N",true)
    assert(control.Get() and r.Jobs.Noclip and not root.CanCollide)
    local handle=Instance.new("Part",Instance.new("Accessory",me))
    root.CanCollide=true
    RunService.Stepped:Fire(0,1/60)
    assert(not root.CanCollide and not handle.CanCollide)
    handle.Parent=workspace
    RunService.Stepped:Fire(0,1/60)
    assert(handle.CanCollide)
    me.Humanoid.Health=0
    RunService.Stepped:Fire(0,1/60)
    assert(root.CanCollide and not head.CanCollide)
    me.Humanoid.Health=100
    RunService.Stepped:Fire(0,1/60)
    assert(not root.CanCollide)
    lp.CharacterRemoving:Fire(me)
    assert(root.CanCollide and not head.CanCollide)
    lp.Character=MockRoblox.createMockCharacter("Novo",Vector3.new(0,3,0))
    lp.CharacterAdded:Fire(lp.Character)
    RunService.Stepped:Fire(0,1/60)
    local replacement=lp.Character.HumanoidRootPart
    assert(not replacement.CanCollide)
    r:Destroy()
    assert(replacement.CanCollide and not r.Jobs.Noclip)
end)
test("Noclip e TP preservam colisões nas duas ordens de desligamento",function()
    local r=setup()
    local me=Players.LocalPlayer.Character
    local handle=Instance.new("Part",Instance.new("Accessory",me))
    local root=me.HumanoidRootPart
    me.Head.CanCollide=false
    for _,first in ipairs({"noclipEnabled","killAuraEnabled"}) do
        local second=first=="noclipEnabled" and "killAuraEnabled" or "noclipEnabled"
        set(r,first,true)
        set(r,second,true)
        assert(not root.CanCollide and not handle.CanCollide)
        set(r,first,false)
        assert(not root.CanCollide and handle.CanCollide==(first=="noclipEnabled"))
        set(r,second,false)
        assert(root.CanCollide and handle.CanCollide and not me.Head.CanCollide)
        assert(not r.Jobs.Noclip and not r.Jobs.TpPlayerColisao)
    end
end)
local function flingNear(a,b) return math.abs(a-b)<0.001 end
local function flingVec(v,x,y,z)
    return flingNear(v.X,x) and flingNear(v.Y,y) and flingNear(v.Z,z)
end
test("Fling aplica o pulso de velocidade do walkfling sem alterar o avatar",function()
    local r=setup()
    local me=Players.LocalPlayer.Character
    local root,head=me.HumanoidRootPart,me.Head
    root.CustomPhysicalProperties=PhysicalProperties.new(3,0.2,0.1)
    head.CanCollide=false
    head.Massless=true
    head.CustomPhysicalProperties=PhysicalProperties.new(2,0.4,0.6)
    root.AssemblyLinearVelocity=Vector3.new(10,20,30)
    head.AssemblyLinearVelocity=Vector3.new(1,2,3)
    local accessory=Instance.new("Accessory",me)
    local handle=Instance.new("Part",accessory)
    handle.AssemblyLinearVelocity=Vector3.new(4,5,6)
    local other=Instance.new("BodyAngularVelocity")
    other.Name="OtherSpin"
    other.Parent=root
    local loose=Instance.new("Part",workspace)
    loose.Position=Vector3.new(30,3,0)
    loose.AssemblyLinearVelocity=Vector3.new(7,8,9)
    loose.CustomPhysicalProperties=PhysicalProperties.new(5,0.5,0.5)
    local rootChildren=#root:GetChildren()
    assert(not r.ConfigManager.Controls.flingEnabled.Get() and not r.Modules.FlingCore:IsEnabled())
    assert(not r.Jobs.Fling and not r.Jobs.FlingRestore and not r.Jobs.FlingFlip)
    assert(#root.Touched._listeners==0 and #head.Touched._listeners==0)
    set(r,"flingEnabled",true)
    assert(r.Modules.FlingCore:IsEnabled() and r.Jobs.Fling and r.Jobs.FlingRestore and r.Jobs.FlingFlip)
    assert(#root.Touched._listeners==0 and #head.Touched._listeners==0)
    assert(root:FindFirstChild("ShiKopoFlingSpin")==nil and other.Parent==root and #root:GetChildren()==rootChildren)
    assert(flingVec(root.AssemblyLinearVelocity,10,20,30) and flingVec(head.AssemblyLinearVelocity,1,2,3))
    assert(flingVec(handle.AssemblyLinearVelocity,4,5,6) and flingVec(loose.AssemblyLinearVelocity,7,8,9))
    assert(root.CanCollide and not root.Massless and root.CustomPhysicalProperties~=nil and root.CustomPhysicalProperties.Density==3)
    assert(not head.CanCollide and head.Massless and head.CustomPhysicalProperties.Density==2)
    assert(handle.CanCollide and not handle.Massless and handle.CustomPhysicalProperties==nil)
    assert(loose.CanCollide and not loose.Massless and loose.CustomPhysicalProperties.Density==5)
    RunService.Heartbeat:Fire(1/60)
    assert(flingVec(root.AssemblyLinearVelocity,500000,1050000,1500000))
    assert(flingVec(head.AssemblyLinearVelocity,1,2,3) and flingVec(handle.AssemblyLinearVelocity,4,5,6) and flingVec(loose.AssemblyLinearVelocity,7,8,9))
    RunService.Heartbeat:Fire(1/60)
    assert(flingVec(root.AssemblyLinearVelocity,500000,1050000,1500000),"pulsos repetidos nao podem acumular")
    RunService.RenderStepped:Fire(1/60)
    assert(flingVec(root.AssemblyLinearVelocity,10,20,30))
    RunService.Stepped:Fire(0,1/60)
    assert(flingVec(root.AssemblyLinearVelocity,10,20.1,30))
    RunService.Heartbeat:Fire(1/60)
    assert(flingVec(root.AssemblyLinearVelocity,500000,1050000,1500000))
    RunService.RenderStepped:Fire(1/60)
    assert(flingVec(root.AssemblyLinearVelocity,10,20,30))
    RunService.Stepped:Fire(0,1/60)
    assert(flingVec(root.AssemblyLinearVelocity,10,19.9,30))
    RunService.Heartbeat:Fire(1/60)
    assert(flingVec(root.AssemblyLinearVelocity,500000,1050000,1500000))
    set(r,"flingEnabled",false)
    assert(not r.Modules.FlingCore:IsEnabled() and not r.Jobs.Fling and not r.Jobs.FlingRestore and not r.Jobs.FlingFlip)
    assert(flingVec(root.AssemblyLinearVelocity,10,20,30))
    assert(root.CanCollide and not root.Massless and root.CustomPhysicalProperties.Density==3)
    assert(not head.CanCollide and head.Massless and head.CustomPhysicalProperties.Density==2)
    assert(handle.CanCollide and not handle.Massless and handle.CustomPhysicalProperties==nil)
    assert(flingVec(head.AssemblyLinearVelocity,1,2,3) and flingVec(handle.AssemblyLinearVelocity,4,5,6))
    assert(loose.CanCollide and not loose.Massless and loose.CustomPhysicalProperties.Density==5 and flingVec(loose.AssemblyLinearVelocity,7,8,9))
    assert(other.Parent==root and root:FindFirstChild("ShiKopoFlingSpin")==nil)
    MockRoblox.advance(0.2)
    assert(flingVec(root.AssemblyLinearVelocity,10,20,30) and #root:GetChildren()==rootChildren)
    assert(#r.Errors==0 and #MockRoblox.AsyncErrors==0)
end)
test("Fling não altera partes novas ou soltas e pausa com o HumanoidRootPart ancorado",function()
    local r=setup()
    local me=Players.LocalPlayer.Character
    local root=me.HumanoidRootPart
    root.AssemblyLinearVelocity=Vector3.new(10,20,30)
    set(r,"flingEnabled",true)
    RunService.Heartbeat:Fire(1/60)
    assert(flingVec(root.AssemblyLinearVelocity,500000,1050000,1500000))
    local extra=Instance.new("Part",me)
    extra.AssemblyLinearVelocity=Vector3.new(1,2,3)
    local accessory=Instance.new("Accessory",me)
    local handle=Instance.new("Part",accessory)
    handle.AssemblyLinearVelocity=Vector3.new(4,5,6)
    handle.CustomPhysicalProperties=PhysicalProperties.new(4,0.4,0.4)
    local moved=Instance.new("Part",me)
    moved.AssemblyLinearVelocity=Vector3.new(7,8,9)
    MockRoblox.advance(1/60)
    assert(flingVec(extra.AssemblyLinearVelocity,1,2,3) and flingVec(handle.AssemblyLinearVelocity,4,5,6) and flingVec(moved.AssemblyLinearVelocity,7,8,9))
    assert(extra.CanCollide and not extra.Massless and extra.CustomPhysicalProperties==nil)
    assert(handle.CanCollide and not handle.Massless and handle.CustomPhysicalProperties.Density==4)
    assert(moved.CanCollide and not moved.Massless and moved.CustomPhysicalProperties==nil)
    assert(#extra.Touched._listeners==0 and #handle.Touched._listeners==0 and #moved.Touched._listeners==0)
    assert(handle:FindFirstChild("ShiKopoFlingSpin")==nil and extra:FindFirstChild("ShiKopoFlingSpin")==nil)
    moved.Parent=workspace
    handle:Destroy()
    MockRoblox.advance(1/60)
    assert(moved.Parent==workspace and flingVec(moved.AssemblyLinearVelocity,7,8,9))
    assert(extra.CanCollide and not extra.Massless and extra.CustomPhysicalProperties==nil)
    root.Anchored=true
    MockRoblox.advance(1/60)
    assert(flingVec(root.AssemblyLinearVelocity,10,20,30),"root ancorado nao deve receber pulso")
    MockRoblox.advance(0.2)
    assert(flingVec(root.AssemblyLinearVelocity,10,20,30))
    root.Anchored=false
    MockRoblox.advance(1/60)
    assert(flingVec(root.AssemblyLinearVelocity,500000,1050000,1500000),"pulso deve voltar ao desancorar")
    set(r,"flingEnabled",false)
    assert(flingVec(root.AssemblyLinearVelocity,10,20,30))
    assert(extra.CanCollide and not extra.Massless and extra.CustomPhysicalProperties==nil and flingVec(extra.AssemblyLinearVelocity,1,2,3))
    assert(moved.Parent==workspace and flingVec(moved.AssemblyLinearVelocity,7,8,9))
    MockRoblox.advance(0.2)
    assert(flingVec(root.AssemblyLinearVelocity,10,20,30))
    assert(#r.Errors==0 and #MockRoblox.AsyncErrors==0)
end)
test("Fling aguarda personagem vivo, pausa na morte e restaura ao trocar de personagem",function()
    local r=setup()
    local lp=Players.LocalPlayer
    local detached=lp.Character
    detached.HumanoidRootPart.AssemblyLinearVelocity=Vector3.new(1,2,3)
    lp.Character=nil
    set(r,"flingEnabled",true)
    assert(r.Modules.FlingCore:IsEnabled() and r.Jobs.Fling and r.Jobs.FlingRestore and r.Jobs.FlingFlip)
    MockRoblox.advance(0.2)
    assert(flingVec(detached.HumanoidRootPart.AssemblyLinearVelocity,1,2,3))
    assert(detached.HumanoidRootPart.CanCollide and not detached.HumanoidRootPart.Massless and detached.HumanoidRootPart.CustomPhysicalProperties==nil)
    local me=MockRoblox.createMockCharacter("FlingSpawn",Vector3.new(0,3,0))
    local root=me.HumanoidRootPart
    root.AssemblyLinearVelocity=Vector3.new(6,7,8)
    me.Head.AssemblyLinearVelocity=Vector3.new(0.5,0.5,0.5)
    lp.Character=me
    lp.CharacterAdded:Fire(me)
    MockRoblox.advance(1/60)
    assert(flingVec(root.AssemblyLinearVelocity,300000,400000,400000))
    assert(root.CanCollide and not root.Massless and root.CustomPhysicalProperties==nil)
    assert(flingVec(me.Head.AssemblyLinearVelocity,0.5,0.5,0.5))
    MockRoblox.advance(1/60)
    assert(flingVec(root.AssemblyLinearVelocity,300000,400000,400000))
    me.Humanoid.Health=0
    MockRoblox.advance(1/60)
    assert(flingVec(root.AssemblyLinearVelocity,6,7,8))
    assert(r.Modules.FlingCore:IsEnabled() and r.Jobs.Fling and r.Jobs.FlingRestore and r.Jobs.FlingFlip)
    MockRoblox.advance(0.3)
    assert(flingVec(root.AssemblyLinearVelocity,6,7,8))
    me.Humanoid.Health=100
    MockRoblox.advance(1/60)
    assert(flingVec(root.AssemblyLinearVelocity,300000,400000,400000))
    local replacement=MockRoblox.createMockCharacter("FlingReplacement",Vector3.new(10,3,0))
    local newRoot=replacement.HumanoidRootPart
    newRoot.AssemblyLinearVelocity=Vector3.new(9,10,11)
    lp.CharacterRemoving:Fire(me)
    assert(flingVec(root.AssemblyLinearVelocity,6,7,8))
    lp.Character=nil
    MockRoblox.advance(1/60)
    assert(flingVec(root.AssemblyLinearVelocity,6,7,8))
    lp.Character=replacement
    lp.CharacterAdded:Fire(replacement)
    MockRoblox.advance(1/60)
    assert(flingVec(newRoot.AssemblyLinearVelocity,450000,550000,550000))
    assert(flingVec(root.AssemblyLinearVelocity,6,7,8))
    MockRoblox.advance(1/60)
    assert(flingVec(newRoot.AssemblyLinearVelocity,450000,550000,550000))
    set(r,"flingEnabled",false)
    assert(not r.Jobs.Fling and not r.Jobs.FlingRestore and not r.Jobs.FlingFlip)
    assert(flingVec(newRoot.AssemblyLinearVelocity,9,10,11) and flingVec(root.AssemblyLinearVelocity,6,7,8))
    assert(newRoot.CanCollide and not newRoot.Massless and newRoot.CustomPhysicalProperties==nil)
    MockRoblox.advance(0.2)
    assert(flingVec(newRoot.AssemblyLinearVelocity,9,10,11))
    assert(#r.Errors==0 and #MockRoblox.AsyncErrors==0)
end)
test("Fling usa Torso sem HumanoidRootPart e o Destroy do runtime restaura a velocidade",function()
    local r=setup()
    local lp=Players.LocalPlayer
    local alt=MockRoblox.createMockCharacter("FlingR6",Vector3.new(0,3,0))
    alt.HumanoidRootPart:Destroy()
    local torso=Instance.new("Part",alt)
    torso.Name="Torso"
    torso.CanCollide=true
    torso.AssemblyLinearVelocity=Vector3.new(2,3,4)
    local head=alt.Head
    head.AssemblyLinearVelocity=Vector3.new(1,1,1)
    lp.Character=alt
    lp.CharacterAdded:Fire(alt)
    local loose=Instance.new("Part",workspace)
    loose.Position=Vector3.new(25,3,0)
    loose.AssemblyLinearVelocity=Vector3.new(7,8,9)
    loose.CustomPhysicalProperties=PhysicalProperties.new(5,0.5,0.5)
    local torsoChildren=#torso:GetChildren()
    set(r,"flingEnabled",true)
    MockRoblox.advance(1/60)
    assert(flingVec(torso.AssemblyLinearVelocity,100000,200000,200000))
    assert(flingVec(head.AssemblyLinearVelocity,1,1,1) and flingVec(loose.AssemblyLinearVelocity,7,8,9))
    assert(torso.CanCollide and not torso.Massless and torso.CustomPhysicalProperties==nil and #torso:GetChildren()==torsoChildren)
    assert(loose.CanCollide and not loose.Massless and loose.CustomPhysicalProperties.Density==5)
    assert(#torso.Touched._listeners==0 and #head.Touched._listeners==0)
    MockRoblox.advance(1/60)
    assert(flingVec(torso.AssemblyLinearVelocity,100000,200000,200000))
    r:Destroy()
    assert(not r.Alive and count(r.Jobs)==0)
    assert(flingVec(torso.AssemblyLinearVelocity,2,3,4))
    assert(torso.CanCollide and not torso.Massless and torso.CustomPhysicalProperties==nil and #torso:GetChildren()==torsoChildren)
    assert(flingVec(head.AssemblyLinearVelocity,1,1,1))
    assert(loose.CanCollide and not loose.Massless and loose.CustomPhysicalProperties.Density==5 and flingVec(loose.AssemblyLinearVelocity,7,8,9))
    MockRoblox.advance(0.2)
    assert(flingVec(torso.AssemblyLinearVelocity,2,3,4) and #torso:GetChildren()==torsoChildren)
    assert(#r.Errors==0 and #MockRoblox.AsyncErrors==0)
end)
test("Fling persiste ao salvar e carregar e rejeita valor inválido",function()
    local r=setup()
    local root=Players.LocalPlayer.Character.HumanoidRootPart
    root.AssemblyLinearVelocity=Vector3.new(5,6,7)
    assert(not r.Modules.FlingCore:IsEnabled() and not r.Jobs.Fling and not r.Jobs.FlingRestore and not r.Jobs.FlingFlip)
    assert(flingVec(root.AssemblyLinearVelocity,5,6,7) and root.CanCollide and not root.Massless and root.CustomPhysicalProperties==nil)
    set(r,"flingEnabled",true)
    assert(r.Modules.FlingCore:IsEnabled() and r.Jobs.Fling and r.Jobs.FlingRestore and r.Jobs.FlingFlip)
    assert(root.CanCollide and not root.Massless and root.CustomPhysicalProperties==nil)
    assert(r.ConfigManager:Save(),r.ConfigManager.LastError)
    MockRoblox.advance(1/60)
    assert(flingVec(root.AssemblyLinearVelocity,250000,350000,350000))
    set(r,"flingEnabled",false)
    assert(not r.Modules.FlingCore:IsEnabled() and not r.Jobs.Fling and flingVec(root.AssemblyLinearVelocity,5,6,7))
    assert(r.ConfigManager:Load(),r.ConfigManager.LastError)
    assert(r.ConfigManager.Controls.flingEnabled.Get() and r.Modules.FlingCore:IsEnabled() and r.Jobs.Fling)
    assert(root.CanCollide and not root.Massless and root.CustomPhysicalProperties==nil and flingVec(root.AssemblyLinearVelocity,5,6,7))
    MockRoblox.advance(1/60)
    assert(flingVec(root.AssemblyLinearVelocity,250000,350000,350000))
    writefile("ShiKopo/Config.json",'{"flingEnabled":"sim"}')
    assert(not r.ConfigManager:Load())
    assert(r.Modules.FlingCore:IsEnabled() and r.Jobs.Fling and r.Jobs.FlingRestore and r.Jobs.FlingFlip)
    assert(root.CanCollide and not root.Massless and root.CustomPhysicalProperties==nil)
    MockRoblox.advance(1/60)
    assert(flingVec(root.AssemblyLinearVelocity,250000,350000,350000))
    set(r,"flingEnabled",false)
    assert(not r.Jobs.Fling and flingVec(root.AssemblyLinearVelocity,5,6,7))
    assert(root.CanCollide and not root.Massless and root.CustomPhysicalProperties==nil)
    assert(#MockRoblox.AsyncErrors==0)
end)
test("Voo por câmera, mergulho, ré, giro parado, J, foco, Shift, diagonais e velocidade salva",function()
    local r=setup()
    local uis=UserInputService
    local held={W=true}
    function uis:IsKeyDown(k) return held[k.Name] or false end
    local root=Players.LocalPlayer.Character.HumanoidRootPart
    local hum=Players.LocalPlayer.Character.Humanoid
    workspace.CurrentCamera.CFrame=CFrame.lookAt(Vector3.zero,Vector3.new(1,1,0))
    local function tick()
        for _=1,60 do RunService.Stepped:Fire(0,1/60) end
        assert(#r.Errors==0)
        return root.FlightVelocity.VectorVelocity
    end
    uis._focusedTextBox=true
    MockRoblox.input("J",true)
    uis._focusedTextBox=nil
    MockRoblox.input("J",true,true)
    assert(not r.Jobs.Flight)
    MockRoblox.input("J",true)
    local climb=tick()
    assert(r.Jobs.Flight and hum.PlatformStand and math.abs(climb.Magnitude-65)<0.01)
    assert(climb.Y>45 and math.abs(climb.X-climb.Y)<0.001)
    assert(root.FlightFacing.CFrame.LookVector:Dot(climb.Unit)>0.999)
    held.LeftShift=true
    assert(math.abs(tick().Magnitude-130)<0.01)
    held.D=true
    assert(math.abs(tick().Magnitude-130)<0.01)
    workspace.CurrentCamera.CFrame=CFrame.Angles(math.pi/2,0,0)
    held={W=true,RightShift=true}
    set(r,"flightLevel",75)
    assert(math.abs(tick().Y-260)<0.01)
    assert(r.ConfigManager:Save())
    set(r,"flightLevel",50)
    assert(r.ConfigManager:Load() and math.abs(tick().Y-260)<0.01)
    uis.WindowFocusReleased:Fire()
    assert(tick().Magnitude==0)
    uis.WindowFocused:Fire()
    held={W=true}
    assert(tick().Y>129.99)
    workspace.CurrentCamera.CFrame=CFrame.Angles(-math.pi/2,0,0)
    RunService.Stepped:Fire(0,1/60)
    assert(root.FlightVelocity.VectorVelocity.Y < -129.99)
    held={S=true}
    assert(tick().Y>129.99 and root.FlightFacing.CFrame.LookVector.Y < -0.999)
    held={A=true}
    assert(tick().X < -129.99)
    held={}
    workspace.CurrentCamera.CFrame=CFrame.Angles(0,0.7,0)
    RunService.Stepped:Fire(0,1/60)
    assert(root.FlightVelocity.VectorVelocity.Magnitude==0)
    assert(root.FlightFacing.CFrame.LookVector:Dot(workspace.CurrentCamera.CFrame.LookVector)>0.999)
    held={Space=true}
    assert(tick().Magnitude==0)
    held={LeftControl=true}
    assert(tick().Magnitude==0)
    held={W=true}
    assert(math.abs(tick().Y)<0.001)
    MockRoblox.input("J",true)
    assert(not r.Jobs.Flight and not hum.PlatformStand and not root:FindFirstChild("FlightVelocity"))
end)
test("Voo mantém resposta em 30 e 120 Hz e libera o personagem anterior",function()
    local r=setup()
    local lp=Players.LocalPlayer
    workspace.CurrentCamera.CFrame=CFrame.Angles(math.pi/2,0,0)
    function UserInputService:IsKeyDown(k) return k==Enum.KeyCode.W end
    local function sample(fps)
        set(r,"flightEnabled",true)
        for _=1,fps/10 do RunService.Stepped:Fire(0,1/fps) end
        return lp.Character.HumanoidRootPart.FlightVelocity.VectorVelocity.Y
    end
    local slow=sample(30)
    set(r,"flightEnabled",false)
    assert(slow>0 and math.abs(sample(120)-slow)<0.001)
    local seatSpeed=Vector3.new(20,0,0)
    lp.Character.HumanoidRootPart.AssemblyLinearVelocity=seatSpeed
    lp.Character.Humanoid.Sit=true
    RunService.Stepped:Fire(0,1/60)
    assert(not lp.Character.Humanoid.PlatformStand and sameVector(lp.Character.HumanoidRootPart.AssemblyLinearVelocity,seatSpeed))
    lp.Character.Humanoid.Sit=false
    assert(sample(30)>0)
    local old=lp.Character
    old.Humanoid.Health=0
    RunService.Stepped:Fire(0,1/60)
    assert(not old.Humanoid.PlatformStand and not old.HumanoidRootPart:FindFirstChild("FlightAnchor"))
    lp.Character=MockRoblox.createMockCharacter("Novo")
    assert(sample(30)>0)
    r:Destroy()
    assert(not lp.Character.Humanoid.PlatformStand and not lp.Character.HumanoidRootPart:FindFirstChild("FlightFacing"))
end)
test("Shift Lock restaura AutoRotate e offset anteriores",function()
    local r=setup()
    local hum=Players.LocalPlayer.Character.Humanoid
    hum.AutoRotate=false
    local offset=Vector3.new(3,2,1); hum.CameraOffset=offset
    r.Modules.FreeShiftLockCore:SetEnabled(true)
    MockRoblox.advance(0.1)
    assert(hum.AutoRotate)
    r.Modules.FreeShiftLockCore:SetEnabled(false)
    assert(not hum.AutoRotate and sameVector(hum.CameraOffset,offset))
end)
test("Atalho de mouse funciona no Auto Click",function()
    local r=setup()
    local core=r.Modules.AutoClickerCore
    core:SetTriggerKey(Enum.UserInputType.MouseButton3)
    core:SetMainEnabled(true)
    MockRoblox.input("MouseButton3",true)
    MockRoblox.advance(0.2)
    assert(MockRoblox.Counters.MouseEvents>0)
    core:SetMainEnabled(false)
    local before=MockRoblox.Counters.MouseEvents
    MockRoblox.advance(0.2)
    assert(MockRoblox.Counters.MouseEvents<=before+1)
end)
test("Auto Click de teclado não alterna seu próprio gatilho",function()
    local r=setup()
    local core=r.Modules.AutoClickerCore
    core:SetClickTarget("E")
    core:SetMainEnabled(true)
    MockRoblox.input("E",true)
    MockRoblox.advance(0.5)
    assert(r.Jobs.AutoClick and #MockRoblox.InputEvents>=4)
end)
test("AutoShot libera mouse ao desativar",function()
    local r=setup()
    local e=enemy()
    Players.LocalPlayer:GetMouse().Target=e.Character.Head
    r.Modules.AutoShotCore:SetEnabled(true)
    MockRoblox.advance(0.2)
    r.Modules.AutoShotCore:SetEnabled(false)
    MockRoblox.advance(0.2)
    local events=MockRoblox.InputEvents
    assert(#events>0 and events[#events].Down==false)
end)
test("Configuração roundtrip inclui atalhos, cor e alvo",function()
    local r=setup()
    set(r,"espNames",true)
    set(r,"espBoxColor","546e7a")
    set(r,"espBoxRGB",true)
    set(r,"autoClickTarget","Q")
    r.ConfigManager.Controls.aimbotEnabled.SetKey(Enum.KeyCode.F)
    assert(r.ConfigManager:Save(),r.ConfigManager.LastError)
    set(r,"espNames",false)
    set(r,"espBoxRGB",false)
    set(r,"espBoxColor","000000")
    set(r,"autoClickTarget","MouseButton1")
    r.ConfigManager.Controls.aimbotEnabled.SetKey(Enum.KeyCode.E)
    assert(r.ConfigManager:Load(),r.ConfigManager.LastError)
    local names=r.ConfigManager.Controls.espNames.Get()
    assert(names==true and r.ConfigManager.Controls.espBoxColor.Get()=="546E7A")
    assert(r.ConfigManager.Controls.espBoxRGB.Get() and r.Jobs.PaletteRGB)
    set(r,"espNamesRGB",true)
    set(r,"espBoxRGB",false)
    assert(r.Jobs.PaletteRGB and getgenv().ESPBoxColor:ToHex()=="546E7A")
    set(r,"espNamesRGB",false)
    assert(not r.Jobs.PaletteRGB)
    assert(r.Modules.AutoClickerCore:GetClickTarget()=="Q")
    assert(r.Modules.AimbotCore:GetTriggerKey().Name=="F")
end)
test("Atalhos removidos sobrevivem à gravação e não reativam os valores padrão",function()
    local r=setup()
    local config=r.ConfigManager
    local bindings={}
    for name,control in pairs(config.Controls) do
        if control.GetKey then
            bindings[name]=control.GetKey()
            control.SetKey(r.Unbound)
        end
    end
    assert(count(bindings)==7)
    getgenv().UnlockMouseKey=r.Unbound
    assert(config:Save(),config.LastError)
    for name,key in pairs(bindings) do config.Controls[name].SetKey(key) end
    getgenv().UnlockMouseKey=Enum.KeyCode.P
    assert(config:Load(),config.LastError)
    for name in pairs(bindings) do assert(config.Controls[name].GetKey()==r.Unbound,name) end
    assert(r.Modules.AimbotCore:GetTriggerKey()==r.Unbound)
    assert(r.Modules.FreeShiftLockCore:GetTriggerKey()==r.Unbound)
    assert(r.Modules.AutoClickerCore:GetTriggerKey()==r.Unbound)
    assert(getgenv().UnlockMouseKey==r.Unbound and not r:KeyDown(r.Unbound))
    MockRoblox.input("J",true)
    assert(not config.Controls.flightEnabled.Get())
    config.Controls.flightEnabled.SetKey(Enum.KeyCode.J)
    MockRoblox.input("J",true)
    assert(config.Controls.flightEnabled.Get())
end)
test("Saves excluem jogadores e times e preservam a opção Amigos e a sessão de destino",function()
    local r=setup()
    local c=r.ConfigManager
    local key="lista:Aimbot Principal:Exceção Jogadores"
    local team="lista:Aimbot Principal:Exceção Times"
    set(r,key,{"Amigos","Nobody"})
    set(r,team,{"Azul"})
    assert(c:Save())
    local raw=readfile("ShiKopo/Config.json")
    for _,text in ipairs({"Nobody","Azul","tpTeam","tpTarget","Exceção Times"}) do assert(not raw:find(text,1,true),text) end
    set(r,key,{"Atual"})
    set(r,team,{"Vermelho"})
    assert(c:Load(),c.LastError)
    local list=c.Controls[key].Get()
    assert(#list==2 and table.find(list,"Amigos") and table.find(list,"Atual"))
    assert(c.Controls[team].Get()[1]=="Vermelho")
    writefile("ShiKopo/Config.json",'{"tpTarget":"Ausente","tpTeam":"Antigo","minimapSize":278}')
    assert(c:Load() and c.Controls.minimapSize.Get()==278)
end)
test("Perfis independentes preservam posição, favoritos, teclas e backup",function()
    local r,s,hud,controls,m=interactiveRadar()
    local c=r.ConfigManager
    controls.flightEnabled.SetKey(Enum.KeyCode.P)
    s.begin(300,250)
    s.move(320,290)
    s.finish()
    getgenv().FavoritedMods={Fly=true}
    getgenv().FavoritedOrder={"Fly"}
    assert(c:Profile("  Exploração  ",true))
    local path="ShiKopo/Perfil-Exploração.json"
    local first=readfile(path)
    set(r,"minimapZoom",90)
    controls.flightEnabled.SetKey(Enum.KeyCode.J)
    m:SetPosition({x=450,y=98})
    getgenv().FavoritedMods={}
    getgenv().FavoritedOrder={}
    assert(c:Profile("Outro",true))
    local ok,_,duplicate=c:Profile("Exploração",true)
    assert(not ok and duplicate and first==readfile(path))
    assert(c:Profile("Exploração",false))
    assert(m:GetZoom()==250 and hud.Position.X.Offset==220 and hud.Position.Y.Offset==190)
    assert(controls.flightEnabled.GetKey()==Enum.KeyCode.P and getgenv().FavoritedMods.Fly)
    assert(c:Profile("Outro",false))
    assert(m:GetZoom()==90 and hud.Position.X.Offset==450 and #getgenv().FavoritedOrder==0)
    assert(c:Profile("Exploração",true,true) and readfile(path..".bak")==first)
    writefile(path,"{")
    assert(c:Profile("Exploração",false) and c.LastRecovery and m:GetZoom()==250)
    for _,bad in ipairs({"","  ","../teste","a/b","a:b","a*","abc.",string.rep("a",41)}) do
        assert(not c:Profile(bad,true))
    end
    assert(#c:Profiles()==2)
    assert(#r.Errors==0)
end)
test("Excluir exige confirmação específica e preserva os demais arquivos",function()
    local c=setup().ConfigManager
    assert(c:Profile("A",true) and c:Profile("B",true) and c:Save())
    c.Automatic.Set(true)
    local file="ShiKopo/Perfil-A.json"
    local other=readfile("ShiKopo/Perfil-B.json")
    local auto=readfile("ShiKopo/Automatic.json")
    local quick=readfile("ShiKopo/Config.json")
    writefile(file..".bak",other)
    writefile(file..".tmp","parcial")
    local ok,_,confirm=c:DeleteProfile("A")
    assert(not ok and confirm=="A" and isfile(file))
    assert(not c:DeleteProfile("B",confirm) and not c:DeleteProfile("../A","../A"))
    local original=delfile
    delfile=nil
    assert(not c:DeleteProfile("A",confirm))
    delfile=function() return false end
    assert(not c:DeleteProfile("A",confirm) and isfile(file))
    delfile=original
    assert(c:DeleteProfile("A",confirm))
    assert(not isfile(file) and not isfile(file..".tmp") and not isfile(file..".bak"))
    assert(not c:Profile("A",false) and not c:DeleteProfile("A",confirm))
    assert(readfile("ShiKopo/Perfil-B.json")==other and #c:Profiles()==1)
    assert(readfile("ShiKopo/Automatic.json")==auto and readfile("ShiKopo/Config.json")==quick)
end)
test("Lista de mil perfis reutiliza cinco linhas e aceita carregar por nome sem listfiles",function()
    local r=setup()
    MockRoblox.advance(2)
    local c=r.ConfigManager
    set(r,"minimapZoom",117)
    assert(c:Profile("P0001",true))
    local raw=readfile("ShiKopo/Perfil-P0001.json")
    for i=2,1000 do writefile(string.format("ShiKopo/Perfil-P%04d.json",i),raw) end
    assert(#c:Profiles()==1000)
    local panel=r.Gui.Main:FindFirstChild("SavePanel",true)
    panel.Open.MouseButton1Click:Fire()
    local list=panel.Editor.Profiles
    assert(#list:GetChildren()==5)
    list.CanvasPosition=Vector2.new(0,29000-90)
    local found=false
    for _,button in ipairs(list:GetChildren()) do
        if button.Text=="P1000" then button.MouseButton1Click:Fire(); found=true end
    end
    assert(found and panel.Editor.ProfileName.Text=="P1000" and #list:GetChildren()==5)
    local previous=listfiles
    listfiles=nil
    set(r,"minimapZoom",218)
    assert(#c:Profiles()==0 and c:Profile("P1000",false) and c.Controls.minimapZoom.Get()==117)
    panel.Editor.Delete.MouseButton1Click:Fire()
    panel.Editor.Delete.MouseButton1Click:Fire()
    listfiles=previous
    assert(list.CanvasSize.Y.Offset==999*29 and list.CanvasPosition.Y==999*29-90)
    local last=false
    for _,button in ipairs(list:GetChildren()) do
        assert(button.Text~="P1000")
        if button.Visible and button.Text=="P0999" then last=true end
    end
    assert(last and #c:Profiles()==999)
end)
test("Gravação interrompida conserva o backup e sessão automática retoma após falha",function()
    local r=setup()
    local c=r.ConfigManager
    c.Automatic.Set(true)
    local path="ShiKopo/Automatic.json"
    local before=readfile(path)
    local old=writefile
    writefile=function(file,body)
        if file==path then old(file,"{") else old(file,body) end
    end
    set(r,"minimapSize",223)
    MockRoblox.advance(2.2)
    assert(c.AutoError and readfile(path..".bak")==before)
    writefile=old
    MockRoblox.advance(2.2)
    assert(not c.AutoError and c:Decode(path).Values.minimapSize==223)
    c.Automatic.Set(false)
    local oldLayout=c.ReadDesktop()
    oldLayout.Map={x="ruim",y=0}
    local invalid=game:GetService("HttpService"):JSONEncode({SchemaVersion=2,Controls={minimapSize=111},Desktop=oldLayout})
    writefile("ShiKopo/Perfil-Invalido.json",invalid)
    assert(not c:Profile("Invalido",false) and c.Controls.minimapSize.Get()==223)
end)
test("Sessão automática restaura na próxima execução, evita escrita ociosa e respeita desligamento",function()
    local r,s,hud,controls,m=interactiveRadar()
    local c=r.ConfigManager
    local path="ShiKopo/Automatic.json"
    assert(not c.Automatic.Get() and not isfile(path))
    c.Automatic.Set(true)
    assert(c.Automatic.Get() and isfile(path))
    local writes=0
    local original=writefile
    writefile=function(file,body) writes+=1; original(file,body) end
    MockRoblox.advance(4.2)
    assert(writes==0,writes)
    set(r,"minimapZoom",135)
    set(r,"minimapSize",180)
    controls.flightEnabled.SetKey(Enum.KeyCode.P)
    m:SetPosition({x=100,y=120})
    MockRoblox.advance(2.2)
    assert(writes>0)
    set(r,"minimapZoom",111)
    r:Destroy()
    writefile=original
    local saved=readfile(path)
    local function restart(flag,body)
        return setup({BeforeBoot=function()
            writefile("ShiKopo/Automatic.txt",flag)
            writefile(path,body)
        end})
    end
    r=restart("1",saved)
    c=r.ConfigManager
    MockRoblox.advance(3)
    assert(c.Automatic.Get() and c.Controls.minimapZoom.Get()==111,c.LastError)
    assert(c.Controls.minimapEnabled.Get() and c.Controls.minimapSize.Get()==180)
    assert(c.Controls.flightEnabled.GetKey()==Enum.KeyCode.P)
    assert(r.Modules.MinimapCore:GetPosition().x==100)
    c.Automatic.Set(false)
    set(r,"minimapZoom",320)
    MockRoblox.advance(3)
    assert(readfile("ShiKopo/Automatic.txt")=="0" and readfile(path)==saved)
    r=restart("0",saved)
    assert(not r.ConfigManager.Automatic.Get() and r.Modules.MinimapCore:GetZoom()~=111)
    r=restart("1","{corrupt")
    MockRoblox.advance(5)
    assert(not r.ConfigManager.Automatic.Get() and readfile(path)=="{corrupt")
end)
test("Configuração legada com booleano ESP continua legível",function()
    local r=setup()
    writefile("ShiKopo/Config.json",'{"espNames":true,"aimbotFOV":150,"unlockKey":"P"}')
    assert(r.ConfigManager:Load(),r.ConfigManager.LastError)
    assert(getgenv().ESPNames==true and r.Modules.AimbotCore:GetFOV()==150)
    writefile("ShiKopo/Config.json",'{"espNames":{"Enabled":false,"Value":22}}')
    assert(r.ConfigManager:Load() and not getgenv().ESPNames)
end)
test("Documento incompleto não altera ajustes nem anuncia sucesso",function()
    local c=setup().ConfigManager
    local before=c.Controls.uiTheme.Get()
    for _,raw in ipairs({'{"SchemaVersion":2}','{"SchemaVersion":2,"Controls":false,"Keys":false}',
        '{"SchemaVersion":2,"Controls":{"uiTheme":"Jade"},"Keys":false}','{"SchemaVersion":2,"Controls":{}}'}) do
        writefile("ShiKopo/Config.json",raw)
        assert(not c:Load() and c.LastError and not c.LastRecovery)
        assert(c.Controls.uiTheme.Get()==before)
    end
    writefile("ShiKopo/Config.json",'{"SchemaVersion":2,"Controls":{"uiTheme":"Jade"}}')
    assert(c:Load() and c.Controls.uiTheme.Get()=="Jade")
end)
test("Atalhos malformados retornam erro sem lançar exceção",function()
    local c=setup().ConfigManager
    local before=getgenv().UnlockMouseKey
    for _,raw in ipairs({'{"SchemaVersion":2,"Controls":{},"UnlockKey":123}',
        '{"SchemaVersion":2,"Controls":{},"Keys":{"flightEnabled":false}}','{"unlockKey":{"Name":"P"}}'}) do
        writefile("ShiKopo/Config.json",raw)
        local ok,loaded=pcall(function() return c:Load() end)
        assert(ok and loaded==false and c.LastError and not c.LastRecovery)
        assert(getgenv().UnlockMouseKey==before)
    end
end)
test("Backup válido sobrevive a principal com tema inválido",function()
    local c=setup().ConfigManager
    local path="ShiKopo/Config.json"
    local good='{"SchemaVersion":2,"Controls":{"uiTheme":"Jade"}}'
    writefile(path..".bak",good)
    writefile(path,'{"SchemaVersion":2,"Controls":{"uiTheme":123}}')
    assert(c:Load() and c.LastRecovery and c.Controls.uiTheme.Get()=="Jade")
    c.Controls.uiTheme.Set("Iris")
    assert(c:Save() and readfile(path..".bak")==good)
    writefile(path,"{bad")
    assert(c:Load() and c.LastRecovery and c.Controls.uiTheme.Get()=="Jade")
end)
test("Versão futura não é sobrescrita nem substituída pelo backup",function()
    local c=setup().ConfigManager
    local path="ShiKopo/Config.json"
    local future='{"SchemaVersion":999,"Controls":{}}'
    writefile(path,future)
    writefile(path..".bak",'{"uiTheme":"Jade"}')
    assert(not c:Load() and not c.LastRecovery)
    assert(not c:Save() and readfile(path)==future)
end)
test("Favoritos inválidos permitem abrir a lista sem sobrescrever o arquivo",function()
    local path="ShiKopo/Favorites.json"
    for _,raw in ipairs({'{"Order":[],"Mods":123}','{"Order":["abc"],"Mods":true}',
        '{"Order":[1],"Mods":{}}','{"Order":[],"Mods":{"abc":1}}'}) do
        local r=setup({BeforeBoot=function() writefile(path,raw) end})
        assert(r.Alive and next(getgenv().FavoritedMods)==nil and #getgenv().FavoritedOrder==0)
        getgenv().ToggleFavHUD()
        assert(readfile(path)==raw)
    end
end)
test("Favoritos preservam ordem, eliminam duplicatas e leem mapa legado",function()
    local function load(raw)
        setup({BeforeBoot=function() writefile("ShiKopo/Favorites.json",raw) end})
        return table.concat(getgenv().FavoritedOrder,",")
    end
    assert(load('{"Order":["B","B","X"],"Mods":{"A":true,"B":true,"X":false}}')=="B,A")
    assert(load('{"B":true,"A":true}')=="A,B")
end)
test("JSON malformado recupera backup anterior",function()
    local r=setup()
    set(r,"aimbotFOV",150); assert(r.ConfigManager:Save())
    set(r,"aimbotFOV",200); assert(r.ConfigManager:Save())
    writefile("ShiKopo/Config.json","{bad")
    assert(r.ConfigManager:Load(),r.ConfigManager.LastError)
    assert(r.ConfigManager.LastRecovery and r.Modules.AimbotCore:GetFOV()==150)
end)
test("Tipo inválido é rejeitado antes de alterar estado",function()
    local r=setup()
    local before=r.Modules.AimbotCore:GetFOV()
    writefile("ShiKopo/Config.json",'{"aimbotFOV":"bad","respawnEnabled":true}')
    assert(not r.ConfigManager:Load())
    assert(r.Modules.AimbotCore:GetFOV()==before and not r.Modules.RespawnCore:IsEnabled())
end)
test("Falha de leitura impede Save e não sobrescreve arquivo",function()
    local r=setup()
    assert(r.ConfigManager:Save())
    local before=readfile("ShiKopo/Config.json")
    r.ConfigManager:Register("broken",{Get=function() error("falha prevista") end,Set=function() end})
    assert(not r.ConfigManager:Save())
    assert(readfile("ShiKopo/Config.json")==before)
end)
test("Falha de aplicação retorna false e reverte mudanças",function()
    local r=setup()
    local old=r.Modules.AimbotCore:GetFOV()
    r.ConfigManager:Register("zBroken",{Get=function() return 0 end,Set=function(value) if value==1 then error("falha prevista") end end})
    writefile("ShiKopo/Config.json",'{"aimbotFOV":160,"zBroken":1}')
    assert(not r.ConfigManager:Load())
    assert(r.Modules.AimbotCore:GetFOV()==old)
end)
test("Decoração é opcional, limitada e para ao desativar",function()
    local r=setup()
    assert(not r.Jobs.Decoracao)
    set(r,"decorationsEnabled",true)
    MockRoblox.advance(2)
    assert(r.Jobs.Decoracao and r.Stats.Decoracao.Calls<=9)
    set(r,"decorationsEnabled",false)
    assert(not r.Jobs.Decoracao)
end)
test("Cinquenta alternâncias não acumulam jobs",function()
    local r=setup()
    for _=1,50 do
        for _,key in ipairs({"aimbotEnabled","espEnabled","minimapEnabled","hitboxEnabled","killAuraEnabled","freeShiftLockEnabled","antiAfkEnabled","autoShotEnabled","autoClickEnabled","flingEnabled"}) do
            set(r,key,true); set(r,key,false)
        end
    end
    MockRoblox.advance(1)
    assert(count(r.Jobs)==0 and #r.Errors==0)
    assert(#Players.LocalPlayer.Character.HumanoidRootPart.Touched._listeners==0)
end)
local function reconnect(r)
    local group=r.ConfigManager.Controls.autoReexecuteReload.Frame.Parent
    for _,button in ipairs(group:GetDescendants()) do
        if button:IsA("TextButton") and button.Text=="Reconectar" then
            button.MouseButton1Click:Fire()
            assert(r.FailureSerial==0,r.Errors[1])
            return
        end
    end
    error("Botão de reconexão ausente")
end
test("Reconectar reabre o pacote local duas vezes e mantém a opção",function()
    local r=setup()
    local queue={}
    local function install()
        _G.queue_on_teleport=function(code) table.insert(queue,code) end
        writefile("ShiKopo.lua",bundledSource)
    end
    install()
    r.ConfigManager.Controls.autoReexecuteReload.Set(true)
    for i=1,2 do
        if i==2 then enemy() end
        reconnect(r)
        reconnect(r)
        local data=MockRoblox.departure
        local notices=StarterGui._notifications
        assert(data and #queue==i and #MockRoblox.Teleports==1,notices[#notices].Text)
        assert((type(MockRoblox.Teleports[1])=="table")==(i==2))
        assert(#queue[i]<4096)
        r:Destroy()
        _G.MockRoblox=createMock()
        extendMock()
        install()
        local run=assert(loadstring(queue[i]))
        MockRoblox.arrival={ShiKopoRequest="outra",ShiKopoPlace=game.PlaceId}
        run()
        assert(not getgenv().ShiKopoRuntime)
        MockRoblox.arrival=data
        run()
        r=assert(getgenv().ShiKopoRuntime,"Hub ausente na chegada")
        MockRoblox.advance(2)
        assert(r.Alive and r.Gui.Main.Visible and r.ConfigManager.Controls.autoReexecuteReload.Get())
        run()
        assert(getgenv().ShiKopoRuntime==r and r.FailureSerial==0)
    end
    r.ConfigManager.Controls.autoReexecuteReload.Set(false)
    reconnect(r)
    assert(#queue==2 and not MockRoblox.departure)
    _G.queue_on_teleport=nil
end)
test("Reconectar informa cópia inválida ou fila recusada e libera nova tentativa",function()
    local r=setup()
    local calls=0
    _G.queue_on_teleport=function() calls+=1; return false end
    r.ConfigManager.Controls.autoReexecuteReload.Set(true)
    writefile("ShiKopo/ShiKopo.lua","-- arquivo antigo")
    reconnect(r)
    assert(not MockRoblox.departure and calls==0)
    writefile("ShiKopo/ShiKopo.lua",bundledSource)
    reconnect(r)
    assert(not MockRoblox.departure and calls==1)
    _G.queue_on_teleport=function() calls+=1 end
    reconnect(r)
    local old=assert(MockRoblox.departure)
    game:GetService("TeleportService").TeleportInitFailed:Fire(Players.LocalPlayer,nil,"recusado",game.PlaceId)
    reconnect(r)
    assert(MockRoblox.departure.ShiKopoRequest~=old.ShiKopoRequest and calls==3)
    _G.queue_on_teleport=nil
end)
test("Reexecução substitui a instância anterior",function()
    local first=setup()
    first.Modules.AimbotCore:SetEnabled(true)
    local second=boot()
    assert(second and second.Alive and not first.Alive)
    assert(first:GetDiagnostics().Connections==0 and count(first.Jobs)==0)
    assert(#Drawing._activeObjects==0)
end)
test("Remover GUI encerra recursos e permite nova inicialização",function()
    local r=setup()
    r.Modules.ESPCore:SetEnabled(true); enemy(); MockRoblox.advance(0.1)
    r.Gui:Destroy()
    assert(not r.Alive and not getgenv().ShiKopoLoaded)
    assert(r:GetDiagnostics().Connections==0 and count(r.Resources)==0)
    assert(#Drawing._activeObjects==0)
    assert(boot())
end)
test("Falha de bootstrap limpa flag e permite recuperação",function()
    local original=game
    local r=setup({FailService="ContextActionService"})
    assert(r==nil and not getgenv().ShiKopoLoaded and getgenv().ShiKopoRuntime==nil)
    game.GetService=MockRoblox.RestoreGetService
    assert(boot())
end)
test("Encerramento com cliques e minimapa ativos não deixa estado",function()
    local r=setup()
    enemy()
    set(r,"killAuraEnabled",true)
    set(r,"freeShiftLockEnabled",true)
    set(r,"minimapEnabled",true)
    set(r,"autoClickEnabled",true)
    MockRoblox.input("E",true)
    MockRoblox.advance(0.1)
    r:Destroy()
    MockRoblox.advance(1)
    local info=r:GetDiagnostics()
    assert(info.Connections==0 and info.Tasks==0 and info.Resources==0 and count(info.Jobs)==0)
    assert(#Drawing._activeObjects==0)
    assert(Players.LocalPlayer.Character.HumanoidRootPart.CanCollide)
end)
test("Foco e gameProcessed impedem atalhos acidentais",function()
    local r=setup()
    r.Modules.AutoClickerCore:SetMainEnabled(true)
    MockRoblox.input("E",true,true)
    assert(not r.Jobs.AutoClick)
    MockRoblox.input("E",true,false)
    assert(r.Jobs.AutoClick)
    UserInputService.WindowFocusReleased:Fire()
    assert(not r.Jobs.AutoClick)
end)
test("Diagnóstico contabiliza trabalho sem obrigar medição de custo",function()
    local r=setup()
    r.Profiling=true
    r.Modules.ESPCore:SetEnabled(true)
    MockRoblox.advance(1)
    local stats=r:GetDiagnostics().Jobs.ESP
    assert(stats.Calls>=29 and stats.Calls<=31 and stats.TotalMs>=0)
end)

test("Limite de atualização é estável a 144 quadros por segundo",function()
    local r=setup()
    r.Modules.ESPCore:SetEnabled(true)
    MockRoblox.advance(2,144)
    assert(r.Stats.ESP.Calls>=59 and r.Stats.ESP.Calls<=61)
end)
test("Minimapa desligado não consulta estruturas ao ajustar terreno",function()
    local r=setup()
    r.Modules.MinimapCore:SetTerrain(true)
    MockRoblox.advance(2)
    assert(MockRoblox.Counters.SpatialQueries==0)
end)
test("Desligar durante consulta do mapa cancela publicação",function()
    local r=setup()
    for i=1,500 do
        local p=Instance.new("Part",workspace)
        p.Name,p.Anchored,p.Size,p.Position,p.CFrame="Wall",true,Vector3.new(5,5,5),Vector3.new(0,3,0),CFrame.new(0,3,0)
        table.insert(MockRoblox.SpatialParts,p)
    end
    r.Modules.MinimapCore:SetTerrain(true)
    r.Modules.MinimapCore:SetEnabled(true)
    r.Modules.MinimapCore:SetEnabled(false)
    MockRoblox.advance(1)
    assert(not r.Jobs.Minimap and #r.Errors==0)
end)
test("Dígitos do teclado virtual correspondem aos KeyCodes reais",function()
    local r=setup()
    assert(r:Key("1").Name=="One" and r:Key("0").Name=="Zero")
    r.Modules.AutoClickerCore:SetClickTarget("1")
    assert(r.Modules.AutoClickerCore:GetClickTarget()=="One")
end)
test("Reativação rápida do clique cancela pulso anterior",function()
    local r=setup()
    local core=r.Modules.AutoClickerCore
    core:SetMainEnabled(true); MockRoblox.input("E",true); MockRoblox.advance(1/60)
    core:SetMainEnabled(false)
    core:SetMainEnabled(true); MockRoblox.input("E",true); MockRoblox.advance(0.2)
    core:SetMainEnabled(false)
    local before=#MockRoblox.InputEvents
    MockRoblox.advance(1)
    local events=MockRoblox.InputEvents
    assert(#events>0 and #events==before and events[#events].Down==false and r:GetDiagnostics().Tasks==0)
end)
test("Morte durante reposicionamento preserva o novo destino",function()
    local r=setup()
    local core=r.Modules.RespawnCore
    core:SetEnabled(true)
    Players.LocalPlayer.Character.Humanoid.Health=0
    local char=MockRoblox.createMockCharacter("New",Vector3.new(100,3,0))
    Players.LocalPlayer.Character=char; Players.LocalPlayer.CharacterAdded:Fire(char)
    MockRoblox.advance(0.25)
    char.Humanoid.Health=0
    MockRoblox.advance(0.2)
    assert(core:GetLastPosition()~=nil)
end)
test("Versão de configuração desconhecida não é aplicada",function()
    local r=setup()
    writefile("ShiKopo/Config.json",'{"SchemaVersion":999,"Controls":{}}')
    assert(not r.ConfigManager:Load())
end)
test("Binds de mouse podem ser consultados em TP Click",function()
    local r=setup()
    MockRoblox.input("MouseButton3",true)
    assert(r:KeyDown(Enum.UserInputType.MouseButton3))
    MockRoblox.input("MouseButton3",false)
    assert(not r:KeyDown(Enum.UserInputType.MouseButton3))
end)

test("Efeito decorativo prolongado não acumula conexões concluídas",function()
    local r=setup()
    MockRoblox.advance(1)
    local baseline=r:GetDiagnostics().Connections
    r.Gui.Main.Visible=true
    set(r,"decorationsEnabled",true)
    MockRoblox.advance(45)
    assert(r:GetDiagnostics().Connections<=baseline+31)
    set(r,"decorationsEnabled",false)
    MockRoblox.advance(10)
    assert(r:GetDiagnostics().Connections==baseline)
end)
test("Reconstruir favoritos não acumula listeners de entrada",function()
    local r=setup()
    getgenv().FavoritedMods["Ativar Aimbot"]=true
    getgenv().FavoritedOrder={"Ativar Aimbot"}
    getgenv().ToggleFavHUD()
    local baseline=#UserInputService.InputEnded._listeners
    for _=1,50 do getgenv().ToggleFavHUD(); getgenv().ToggleFavHUD() end
    assert(#UserInputService.InputEnded._listeners==baseline)
end)


test("Encerrar durante o carregamento cancela a abertura",function()
    local r=setup()
    local main=r.Gui.Main
    MockRoblox.advance(0.25)
    assert(r.Gui.Loading and not main.Visible)
    r:Destroy()
    MockRoblox.advance(1.5)
    assert(not main.Visible and not next(r.Tasks) and #MockRoblox.AsyncErrors==0)
    assert(#game:GetService("StarterGui")._notifications==0)
end)

test("ShiKopo aparece no menu, carregamento e notificações",function()
    local r=setup()
    assert(r.Version=="2.28.3" and r.Gui.Name=="ShiKopoGui")
    assert(getgenv().ShiKopoRuntime==r and getgenv().ShiKopoLoaded)
    local title=false
    for _,obj in ipairs(r.Gui:GetDescendants()) do
        assert(obj.Text~="ENTENDI")
        if obj==r.Gui.Main.Header.Title and obj.Text=="ShiKopo" then title=true end
        assert(not tostring(obj.Name):lower():find("dreez",1,true))
        assert(not tostring(obj.Text or ""):lower():find("dreez",1,true))
    end
    assert(r.Gui.Loading.Brand.Ink and title)
    MockRoblox.advance(1.4,30)
    assert(r.Gui.Main.Visible and not r.Gui:FindFirstChild("Loading"))
    assert(not r.Gui:FindFirstChild("MusicPlayer") and not r.Jobs.MusicExit)
    local notices=game:GetService("StarterGui")._notifications
    assert(#notices>0 and notices[1].Text:find(r.Version,1,true))
    for _,notice in ipairs(notices) do assert(notice.Title=="ShiKopo") end
end)

local function introAudio(volume,loaded)
    local settings={MasterVolume=volume}
    local saved=_G.UserSettings
    local audio={plays=0}
    _G.UserSettings=function()
        if volume==nil then error("Acesso restrito") end
        return {GetService=function() return settings end}
    end
    local r=setup({BeforeBoot=function()
        local service=Instance.new("Folder")
        local getService=game.GetService
        function game:GetService(name)
            if name=="SoundService" then return service end
            return getService(self,name)
        end
        local new=Instance.new
        Instance.new=function(kind,...)
            local obj=new(kind,...)
            if kind=="Sound" then
                audio.sound=obj
                obj.IsLoaded=loaded
                function obj:Play()
                    audio.plays+=1
                    audio.start=self.TimePosition
                    self.IsPlaying=true
                end
                function obj:Stop() self.IsPlaying=false end
            end
            return obj
        end
    end})
    _G.UserSettings=saved
    return r,audio,settings
end
test("Volume zero não agenda vinheta ao tirar o mudo",function()
    local r,audio,settings=introAudio(0,true)
    assert(settings.MasterVolume==0 and not audio.sound and not r.Jobs.MusicWaitVolume)
    settings.MasterVolume=0.4
    MockRoblox.advance(16)
    assert(r.Gui.Main.Visible and not r.Jobs.MusicExit and not r.Jobs.MusicFade)
    assert(settings.MasterVolume==0.4 and audio.plays==0 and r.FailureSerial==0)
    for _,notice in ipairs(game:GetService("StarterGui")._notifications) do
        assert(not notice.Text:find("Aumente o volume"))
    end
end)
test("Vinheta termina em seis segundos mesmo com relógio da faixa parado",function()
    local r,audio,settings=introAudio(0.5,true)
    assert(audio.plays==1 and audio.start==13)
    settings.MasterVolume=0
    MockRoblox.advance(6.1)
    settings.MasterVolume=1
    MockRoblox.advance(1)
    assert(audio.plays==1 and not audio.sound.Parent and not audio.sound.IsPlaying)
    assert(not r.Jobs.MusicExit and not r.Jobs.MusicFade and r.FailureSerial==0)
end)
test("Vinheta ignora carregamento concluído depois da abertura",function()
    local r,audio=introAudio(0.5,false)
    MockRoblox.advance(1.6)
    audio.sound.IsLoaded=true
    MockRoblox.advance(2)
    assert(r.Gui.Main.Visible and not audio.sound.Parent and audio.plays==0)
    assert(not r.Jobs.MusicExit and not r.Jobs.MusicFade and r.FailureSerial==0)
end)
test("Carregamento curto acompanha a abertura com MasterVolume restrito",function()
    local r,audio=introAudio(nil,false)
    MockRoblox.advance(0.5)
    audio.sound.IsLoaded=true
    MockRoblox.advance(0.1)
    assert(audio.plays==1 and audio.start>=13.5 and audio.start<13.55)
    MockRoblox.advance(6)
    assert(not audio.sound.Parent and audio.plays==1 and r.FailureSerial==0)
end)

test("Importa configuração e favoritos antigos preservando os originais",function()
    local config='{"aimbotFOV":175,"unlockKey":"P"}'
    local favorites='{"Mods":{"Ativar Aimbot":true},"Order":["Ativar Aimbot"]}'
    local r=setup({BeforeBoot=function()
        writefile("DreeZyHub/Config.json",config)
        writefile("DreeZyHub/Favorites.json",favorites)
    end})
    assert(readfile("ShiKopo/Config.json")==config and readfile("DreeZyHub/Config.json")==config)
    assert(readfile("ShiKopo/Favorites.json")==favorites and readfile("DreeZyHub/Favorites.json")==favorites)
    assert(getgenv().FavoritedMods["Ativar Aimbot"] and getgenv().FavoritedOrder[1]=="Ativar Aimbot")
    assert(r.ConfigManager:Load() and r.Modules.AimbotCore:GetFOV()==175)
    assert(r.ConfigManager:Save() and readfile("DreeZyHub/Config.json")==config)
end)

test("Arquivos ShiKopo existentes têm prioridade sobre os antigos",function()
    local current='{"aimbotFOV":190}'
    local favorites='{"Mods":{},"Order":[]}'
    local r=setup({BeforeBoot=function()
        writefile("ShiKopo/Config.json",current)
        writefile("ShiKopo/Favorites.json",favorites)
        writefile("DreeZyHub/Config.json",'{"aimbotFOV":100}')
        writefile("DreeZyHub/Favorites.json",'{"Ativar Aimbot":true}')
    end})
    assert(readfile("ShiKopo/Config.json")==current and readfile("ShiKopo/Favorites.json")==favorites)
    assert(not getgenv().FavoritedMods["Ativar Aimbot"])
    assert(r.ConfigManager:Load() and r.Modules.AimbotCore:GetFOV()==190)
end)

test("Backup antigo é importado e recupera configuração ilegível",function()
    local backup='{"aimbotFOV":185}'
    local r=setup({BeforeBoot=function()
        writefile("DreeZyHub/Config.json","{bad")
        writefile("DreeZyHub/Config.json.bak",backup)
    end})
    assert(r.ConfigManager:Load() and r.ConfigManager.LastRecovery)
    assert(r.Modules.AimbotCore:GetFOV()==185 and readfile("DreeZyHub/Config.json.bak")==backup)
end)

test("Instância anterior é encerrada antes de iniciar ShiKopo",function()
    local destroyed=0
    local r=setup({BeforeBoot=function()
        getgenv().DreeZyRuntime={Alive=true,Destroy=function(self)
            destroyed=destroyed+1; self.Alive=false
        end}
        getgenv().DreeZyHubLoaded=true
    end})
    assert(r and r.Alive and destroyed==1)
    assert(getgenv().DreeZyRuntime==nil and getgenv().DreeZyHubLoaded==nil)
end)

test("Versão antiga sem limpeza exige reconexão",function()
    local r=setup({BeforeBoot=function() getgenv().DreeZyHubLoaded=true end})
    assert(r==nil and getgenv().ShiKopoRuntime==nil)
    assert(not CoreGui:FindFirstChild("ShiKopoGui"))
end)

test("Falha de escrita na importação preserva o arquivo antigo",function()
    local savedWrite, config=writefile, '{"aimbotFOV":170}'
    local r=setup({BeforeBoot=function()
        savedWrite=writefile
        writefile("DreeZyHub/Config.json",config)
        _G.writefile=function(path,value)
            if path=="ShiKopo/Config.json" then error("escrita indisponível") end
            return savedWrite(path,value)
        end
    end})
    _G.writefile=savedWrite
    assert(r and r.Alive and #r.Errors==1)
    assert(readfile("DreeZyHub/Config.json")==config and not isfile("ShiKopo/Config.json"))
end)

local passed,failed=0,0
for _,entry in ipairs(cases) do
    local name,fn=entry[1],entry[2]
    local ok,err=pcall(fn)
    if ok and MockRoblox and #MockRoblox.AsyncErrors>0 then ok,err=false,table.concat(MockRoblox.AsyncErrors,"; ") end
    if ok and MockRoblox and #(MockRoblox.Errors or {})>0 then ok,err=false,table.concat(MockRoblox.Errors,"; ") end
    if ok then passed=passed+1; print("[PASS] "..name)
    else failed=failed+1; print("[FAIL] "..name..": "..tostring(err)) end
    local runtime=getgenv().ShiKopoRuntime
    if runtime then runtime:Destroy() end
end
print(string.format("Integration: %d passed, %d failed.",passed,failed))
assert(failed==0,"Falhas de integração: "..failed)

