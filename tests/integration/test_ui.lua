-- Sinais da árvore real de GuiObjects. O simulador não realiza hit testing nem renderiza texto.
local function runUI(setup)
    local r=assert(setup({BeforeBoot=function()
        -- Mesmo em notebooks com tela sensível ao toque, usar o layout de desktop.
        request=function() return {StatusCode=503} end
        UserInputService.TouchEnabled=true
        local cap=240
        getgenv().getfpscap=function() return cap end
        getgenv().setfpscap=function(value) cap=value end
        -- O mock legado usa strings onde o Roblox entrega a própria enumeração.
        for _,family in ipairs({Enum.KeyCode,Enum.UserInputType}) do
            for _,entry in pairs(family) do entry.EnumType=family end
        end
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
                MockRoblox.music=obj
                obj.IsLoaded=true
                function obj:Play()
                    if not MockRoblox.started then assert(not game:GetService("CoreGui"):FindFirstChild("ShiKopoGui")) end
                    MockRoblox.started=true
                    assert(self.TimePosition==13)
                    assert(self.Volume==0.1 and self.SoundId=="rbxassetid://126967842691483")
                    self.IsPlaying,self.IsLoaded=true,true
                end
                function obj:Stop()
                    assert(self.Volume==0)
                    self.stopped=true
                    self.IsPlaying=false
                    self.TimePosition=0
                end
                function obj:Pause() self.IsPlaying=false end
                function obj:Resume() self.IsPlaying=true end
            end
            return obj
        end
        local team=Instance.new("Team")
        team.Name="Azul"
        team.Parent=game:GetService("Teams")
    end}))
    local gui=r.Gui
    gui.AbsoluteSize=Vector2.new(1280,720)
    local main=gui.Main
    assert(not gui:FindFirstChild("MobileToggle",true))
    local function mouse(kind,x,y)
        return {UserInputType=Enum.UserInputType[kind],Position=Vector3.new(x,y or 0,0)}
    end
    local controls=r.ConfigManager.Controls
    local clicked,visited,sliders={},{},{}
    local function check()
        for _,errors in ipairs({r.Errors,MockRoblox.AsyncErrors,MockRoblox.Errors or {}}) do
            assert(#errors==0,table.concat(errors,", "))
        end
        assert(MockRoblox.Counters.NetworkCalls==0)
    end
    local function tickUI(t)
        MockRoblox.advance(t or 0.4)
        check()
    end
    local function visible(obj)
        while obj and obj~=gui do
            if obj:IsA("GuiObject") and not obj.Visible then return false end
            obj=obj.Parent
        end
        return obj==gui
    end
    local function matching(root,predicate)
        local out={}
        for _,o in ipairs(root:GetDescendants()) do
            if predicate(o) then table.insert(out,o) end
        end
        return out
    end
    local function label(o)
        return o.Text:match("^%s*(.-)%s*$")
    end
    local function wired(obj)
        return #obj.MouseButton1Click._listeners>0
    end
    local function find(root,text)
        for _,obj in ipairs(root:GetDescendants()) do
            if wired(obj) and visible(obj) and label(obj)==text then return obj end
        end
        error("Sem botão visível em "..root.Name.." para "..text)
    end
    local function click(obj,right)
        local signal=right and obj.MouseButton2Click or obj.MouseButton1Click
        assert(visible(obj) and #signal._listeners>0,"Inacessível: "..obj.Name.." "..label(obj))
        clicked[obj]=true
        -- Um callback (reset de cursor) suspende a execução com task.wait.
        task.spawn(function() signal:Fire() end)
        check()
    end
    local function press(key)
        MockRoblox.input(key,true)
        MockRoblox.input(key,false)
        check()
    end
    local function trigger(root,text)
        click(find(root,text))
    end
    local expected=matching(gui,function(o)
        return wired(o) or #o.MouseButton2Click._listeners>0
    end)
    for _,o in ipairs(gui:GetDescendants()) do
        if o:IsA("TextButton") or o:IsA("ImageButton") then
            assert(wired(o) or #o.MouseButton2Click._listeners>0 or #o.InputBegan._listeners>0,
                "Botão sem evento: "..o.Name.." "..label(o))
        end
    end
    press("RightShift")
    local bar=gui.TopBar
    assert(not main.Visible and not bar.Visible and not gui.PerformanceMeter.Visible)
    local card=assert(gui:FindFirstChild("Loading"))
    assert(not gui:FindFirstChild("WelcomeOverlay") and card.Brand.Ink and main.Header.Brand.Ink)
    local progress=card.Track.Progress
    local last=0
    local stages={"Combate","User","Visual","Local","Configs"}
    local seen=0
    local rising=MockRoblox.music.Volume
    assert(rising==0.1 and MockRoblox.music.IsPlaying)
    for frame=1,90 do
        assert(not main.Visible)
        if progress.Size.X.Scale~=last and progress.Size.X.Scale<1 then
            seen+=1
            assert(card.Stage.Text=="Organizando "..stages[seen],card.Stage.Text)
            assert(progress.Size.X.Scale>last)
            last=progress.Size.X.Scale
        end
        tickUI(1/60)
        local level=MockRoblox.music.Volume
        assert(level>rising and level<=0.30)
        if frame==45 then assert(math.abs(level-0.20)<0.00001) end
        rising=level
    end
    assert(rising==0.30 and seen==5)
    assert(card.Percent.Text=="100%" and progress.Size.X.Scale==1)
    for _=1,60 do
        if main.Visible then break end
        tickUI(1/60)
    end
    assert(not gui:FindFirstChild("Loading") and bar.Visible)
    local audio=assert(MockRoblox.music)
    assert(audio.IsPlaying and not audio.Looped and audio.Volume==0.30 and r.Jobs.MusicFade)
    local previous=audio.Volume
    for frame=1,90 do
        tickUI(1/60)
        assert(audio.Volume<previous and audio.Volume>0)
        previous=audio.Volume
    end
    audio.TimePosition=16.5
    tickUI(1/60)
    local exitVolume=audio.Volume
    assert(not r.Jobs.MusicFade and exitVolume>0)
    audio.TimePosition=17.75
    tickUI(1/60)
    assert(math.abs(audio.Volume-exitVolume/2)<0.00001)
    audio.TimePosition=19
    tickUI(1/60)
    assert(audio.stopped and not audio.IsPlaying and not audio.Parent and audio.Volume==0)
    assert(not r.Jobs.MusicExit and not r.Jobs.MusicFade)
    print("[PASS] Abertura de 13 a 19 s com redução final e descarte")
    print("[PASS] Abertura automática, cinco etapas, progresso crescente e logo no cabeçalho")
    assert(main.Visible and not gui:FindFirstChild("WelcomeOverlay"))
    assert(not main:FindFirstChild("GroupCount"))
    local pages={}
    local function visibleGroups()
        local n=0
        for _,page in ipairs(pages) do
            for _,group in ipairs(page:GetChildren()) do
                if group:IsA("Frame") and visible(group) then n+=1 end
            end
        end
        return n
    end
    local tabs={"Combate","User","Visual","Local","Configs"}
    local groups={3,3,2,4,6}
    local function checkSelection(active)
        for _,name in ipairs(tabs) do
            local button=main.Tabs[name]
            assert(button.Indicator.Visible==(name==active),name)
            assert(button.BackgroundTransparency==1,name)
        end
    end
    checkSelection("Combate")
    for i,name in ipairs(tabs) do
        trigger(main,name)
        checkSelection(name)
        local page=matching(main,function(o)
            return o:IsA("ScrollingFrame") and o:FindFirstChildOfClass("Frame") and visible(o)
        end)
        assert(#page==1,"Esperava uma página ativa em "..name)
        pages[i]=page[1]
        local count=0
        for _,child in ipairs(pages[i]:GetChildren()) do
            if child:IsA("Frame") and child.Visible then count+=1 end
        end
        assert(count==groups[i],"Categorias em "..name..": "..count)
        for j=1,i-1 do assert(not visible(pages[j]),"A página anterior continua visível") end
    end
    local function checkJoin(shell,side)
        local left=side==-1
        for _,frame in ipairs({main,main.Header}) do
            local corner=frame:FindFirstChildOfClass("UICorner")
            assert(corner.TopLeftRadius.Offset==(left and 0 or 10))
            assert(corner.TopRightRadius.Offset==(side==1 and 0 or 10))
        end
        if not shell then return end
        local corner=shell:FindFirstChildOfClass("UICorner")
        assert(corner.TopLeftRadius.Offset==(left and 10 or 0))
        assert(corner.TopRightRadius.Offset==(left and 0 or 10))
        assert(corner.BottomLeftRadius==corner.TopLeftRadius and corner.BottomRightRadius==corner.TopRightRadius)
        assert(shell.Content.BackgroundTransparency==1 and shell.Content.Position.Y.Offset==6)
    end
    print("[PASS] Cinco abas e 19 categorias")
    do
        trigger(main,"Combate")
        local a,b,c=pages[1]["Aimbot Principal"].Eye,pages[1].Hitbox.Eye,pages[1].AutoShot.Eye
        local drawer=gui.Drawer
        click(a)
        local height=drawer.Size.Y.Offset
        assert(visible(drawer["Lists_Aimbot Principal"]))
        local field=controls["lista:Aimbot Principal:Exceção Jogadores"].Frame:FindFirstChildOfClass("TextButton")
        click(field)
        assert(drawer.Size.Y.Offset>height)
        click(field)
        assert(drawer.Size.Y.Offset==height)
        click(b)
        assert(visible(drawer["Lists_Aimbot Principal"]) and not visible(drawer.Lists_Hitbox))
        tickUI(0.2)
        assert(visible(drawer.Lists_Hitbox) and drawer.Size.Y.Offset<height)
        checkJoin(drawer.Lists_Hitbox,-1)
        click(a)
        click(c)
        tickUI()
        assert(visible(drawer.Lists_AutoShot) and not visible(drawer.Lists_Hitbox))
        click(b)
        trigger(main,"Configs")
        tickUI()
        checkJoin(nil,nil)
        assert(not visible(drawer) and not pages[5]:FindFirstChild("Eye",true))
        print("[PASS] Altura, troca de extensão, clique rápido e troca de aba durante a animação")
    end
    do
        local theme=controls.uiTheme
        local nav=main.Tabs
        local ring=main.Filter.FocusRing
        assert(theme.Get()=="Iris" and not theme.Validate("invalid") and not ring.Enabled)
        main.Filter:CaptureFocus()
        assert(ring.Enabled and visible(main.Results) and not visible(nav))
        main.Filter:ReleaseFocus()
        local initial=nav.Configs.Indicator.BackgroundColor3
        local inactive=nav.Local.Index.Segment.BackgroundColor3
        nav.Local.MouseEnter:Fire()
        assert(nav.Local.BackgroundTransparency==0)
        theme.Set("Jade")
        local accent=nav.Configs.Indicator.BackgroundColor3
        assert(initial~=accent and accent==nav.Configs.Index.Segment.BackgroundColor3)
        assert(accent==ring.Color and not pages[5]["Aparência"]:FindFirstChild("Marker"))
        local action=find(pages[5],"Reconectar")
        local neutral=action.BackgroundColor3
        assert(not action:FindFirstChildOfClass("UIStroke") and not pages[5]["Aparência"]:FindFirstChildOfClass("UIStroke"))
        action.MouseEnter:Fire()
        assert(action.BackgroundColor3~=neutral and action.BackgroundTransparency==0)
        action.MouseButton1Down:Fire()
        assert(action.BackgroundTransparency>0)
        action.MouseLeave:Fire()
        assert(action.BackgroundColor3==neutral and action.BackgroundTransparency==0.28)
        assert(inactive==nav.Local.Index.Segment.BackgroundColor3 and not main.Filter:IsFocused())
        nav.Local.MouseLeave:Fire()
        assert(nav.Local.BackgroundTransparency==1 and visible(pages[5]))
        main.Filter:ReleaseFocus()
        assert(not ring.Enabled)
        theme.Set("Rosa")
        assert(main.Filter.FocusRing.Color~=accent and action.BackgroundColor3==neutral)
        assert(r.ConfigManager:Save())
        theme.Set("Jade")
        assert(r.ConfigManager:Load() and theme.Get()=="Rosa")
        theme.Set("Iris")
        assert(r.ConfigManager:Save())
        print("[PASS] Três temas, ícones, hover, foco e recuperação do tema salvo")
    end
    local function checkMarkers(menu,drop,expected)
        local marked=0
        assert(label(drop)==expected,"Campo incorreto: "..label(drop))
        for _,entry in ipairs(matching(menu,wired)) do
            assert(type(entry.Selected)=="boolean")
            local mark=assert(entry:FindFirstChild("SelectionMark"))
            assert(mark.Visible==(label(entry)==expected),"Destaque incorreto: "..label(entry).." / "..expected)
            if mark.Visible then
                assert(entry.BackgroundTransparency==0)
                marked+=1
            end
        end
        assert(marked==(expected=="Selecionar..." and 0 or 1),expected)
    end
    do
        local profile=controls.performanceProfile
        local menu=profile.Frame:FindFirstChildOfClass("ScrollingFrame")
        local drop=profile.Frame:FindFirstChildOfClass("TextButton")
        for _,value in ipairs({"Econômico","Alta atualização","Equilibrado"}) do
            click(drop)
            trigger(menu,value)
            click(drop)
            assert(r.Profile==value and profile.Get()==value)
            checkMarkers(menu,drop,value)
            click(drop)
        end
        click(drop)
        profile.Set("Econômico")
        checkMarkers(menu,drop,"Econômico")
        profile.Set("Equilibrado")
        checkMarkers(menu,drop,"Equilibrado")
        click(drop)
        print("[PASS] Perfil aplicado, caixa e destaque coincidem nas três opções e na alteração com lista aberta")
    end
    local function testList(c,k)
        local drop=find(c.Frame,"Selecionar...")
        assert(#matching(c.Frame,function(o) return label(o)=="Adicionar" end)==0)
        click(drop)
        local menu=c.Frame:FindFirstChildOfClass("ScrollingFrame")
        local options=matching(menu,wired)
        assert(#options>0 and menu.Visible,k)
        assert(menu.Position.Y.Offset+menu.Size.Y.Offset<=c.Frame.Size.Y.Offset,k)
        local original={}
        for i,opt in ipairs(options) do
            original[i]=opt.LayoutOrder
            click(opt)
            assert(menu.Visible and opt.SelectionMark.Visible and opt.LayoutOrder==-i,k)
            assert(#c.Get()==i and c.Get()[i]==label(opt),k)
            opt.MouseEnter:Fire()
            opt.MouseLeave:Fire()
            assert(opt.TextColor3.R==1 and opt.TextColor3.G==119/255 and opt.TextColor3.B==198/255,k)
        end
        click(drop)
        assert(not menu.Visible and c.Frame.Size.Y.Offset==46 and #c.Get()==#options,k)
        click(drop)
        for i,opt in ipairs(options) do
            assert(opt.SelectionMark.Visible,k)
            click(opt)
            assert(menu.Visible and not opt.SelectionMark.Visible and opt.LayoutOrder==original[i],k)
            assert(#c.Get()==#options-i,k)
        end
        c.Set({label(options[1])})
        assert(options[1].SelectionMark.Visible and label(drop)==label(options[1]),k)
        c.Set({})
        click(drop)
        assert(label(drop)=="Selecionar..." and not menu.Visible,k)
    end
    local function testDropdown(row,c)
        local menu=assert(row:FindFirstChildOfClass("ScrollingFrame"))
        local drop=assert(row:FindFirstChildOfClass("TextButton"))
        assert(not menu.Visible)
        local options=matching(menu,wired)
        assert(#options>0)
        for _,opt in ipairs(options) do
            click(drop)
            assert(menu.Visible and menu.Position.Y.Offset+menu.Size.Y.Offset<=row.Size.Y.Offset)
            assert(drop.Chevron.Rotation==180)
            checkMarkers(menu,drop,c and c.Get() or label(drop))
            click(opt)
            assert(drop.Chevron.Rotation==0)
            assert(not menu.Visible and label(drop)==label(opt),label(opt))
            if c then assert(c.Get()==label(opt),label(opt)) end
            checkMarkers(menu,drop,label(opt))
            click(drop)
            checkMarkers(menu,drop,label(opt))
            click(drop)
        end
        click(drop)
        click(drop)
        assert(not menu.Visible)
    end
    local function testSlider(c,k)
        local bar=assert(matching(c.Frame,function(o) return #o.InputBegan._listeners>0 end)[1],k)
        local function value() return c.Get() end
        table.insert(sliders,bar)
        bar.AbsolutePosition=Vector2.new(30,0)
        bar.AbsoluteSize=Vector2.new(180,24)
        bar.Rail.AbsolutePosition=Vector2.new(30,9)
        bar.Rail.AbsoluteSize=Vector2.new(180,6)
        local fill=bar.Rail.Progress
        local box=c.Frame.Value
        assert(not bar:FindFirstChild("Thumb") and bar.Rail.Size.Y.Offset==6 and box:IsA("TextBox"),k)
        bar.MouseEnter:Fire()
        assert(bar.Rail.Outline.Transparency<1)
        bar.MouseLeave:Fire()
        assert(bar.Rail.Outline.Transparency==1)
        local before=value()
        bar.InputBegan:Fire({UserInputType=Enum.UserInputType.Touch,Position=Vector3.new(-1,0,0)})
        UserInputService.InputChanged:Fire(mouse("MouseMovement",300))
        assert(value()==before,"Entrada inesperada no slider "..k)
        bar.InputBegan:Fire(mouse("MouseButton1",-1))
        local low=value()
        assert(not fill.Visible,k)
        UserInputService.InputChanged:Fire(mouse("MouseMovement",300))
        local high=value()
        assert(fill.Visible and not fill.Boundary.Enabled,k)
        assert(low<high,k)
        UserInputService.InputChanged:Fire(mouse("MouseMovement",120))
        assert(math.abs(value()-(low+high)*0.5)<=1,k)
        UserInputService.InputChanged:Fire(mouse("MouseMovement",91))
        local final=value()
        assert(math.abs(fill.Boundary.Offset.X+0.5-(final-low)/(high-low))<0.0001,k)
        UserInputService.InputEnded:Fire(mouse("MouseButton1",120))
        UserInputService.InputChanged:Fire(mouse("MouseMovement",301))
        assert(value()==final,k)
        bar.InputBegan:Fire(mouse("MouseButton1",30))
        UserInputService.WindowFocusReleased:Fire()
        UserInputService.InputChanged:Fire(mouse("MouseMovement",204))
        assert(value()==low,"Arraste continuou sem foco em "..k)
        local caret=c.Frame.EndCaret
        assert(not caret.Visible and caret.Position.X.Offset>box.Position.X.Offset+box.Size.X.Offset,k)
        box.CursorPosition,box.SelectionStart=#box.Text+1,-1
        box.Focused:Fire()
        assert(caret.Visible,k)
        box.CursorPosition=1
        assert(not caret.Visible,k)
        box.Text=""
        assert(caret.Visible,k)
        box.Text="30"
        box.CursorPosition=3
        assert(caret.Visible,k)
        box.SelectionStart=1
        assert(not caret.Visible,k)
        box.SelectionStart=-1
        assert(caret.Visible,k)
        box.FocusLost:Fire(false,{KeyCode=Enum.KeyCode.Escape})
        assert(not caret.Visible and value()==low,k)
        local function typeValue(text,enter,key)
            box.CursorPosition,box.SelectionStart=2,-1
            box.Focused:Fire()
            assert(box.BackgroundTransparency==1 and box.BorderSizePixel==0 and not box:FindFirstChildOfClass("UIStroke"),k)
            assert(box.CursorPosition==2 and box.SelectionStart==-1 and not box.ClearTextOnFocus,k)
            box.Text=text
            box.FocusLost:Fire(enter,key and {KeyCode=key})
            assert(math.abs(fill.Boundary.Offset.X+0.5-(value()-low)/(high-low))<0.0001,k)
        end
        typeValue("9999999",true)
        assert(value()==high and fill.Visible and not fill.Boundary.Enabled,k)
        typeValue("-999",false)
        assert(value()==low and not fill.Visible,k)
        if k=="flightLevel" then
            typeValue("200",true)
            assert(box.Text=="200/400",box.Text)
        elseif k=="freeShiftLockOffset" then
            typeValue("2,3",false)
            assert(box.Text=="2.3" and value()==23,k)
        elseif k=="aimbotFOV" then
            c.Set(130)
            box.CursorPosition,box.SelectionStart=3,-1
            box.Focused:Fire()
            assert(box.Text=="130" and box.CursorPosition==3 and box.SelectionStart==-1)
            local index=box.CursorPosition
            box.Text=box.Text:sub(1,index-2)..box.Text:sub(index)
            assert(box.Text=="10")
            box.Text=box.Text:sub(1,1).."8"..box.Text:sub(2)
            box.FocusLost:Fire(true)
            assert(value()==180 and box.Text=="180")
            typeValue("81",true)
            typeValue("200",true)
            assert(value()==200 and box.Text=="200",k)
        else
            typeValue(tostring(low+1),false)
            assert(value()==low+1,k)
        end
        local saved,shown=value(),box.Text
        for _,text in ipairs({"","abc","1.2.3","NaN"}) do
            typeValue(text,false)
            assert(value()==saved and box.Text==shown,k)
        end
        typeValue("999",false,Enum.KeyCode.Escape)
        assert(value()==saved,k)
        c.Set(final)
    end
    local function testControl(c,k)
        local row=c.Frame
        local original=c.Get()
        if k:match("^lista:") then
            testList(c,k)
        elseif k=="avatarPreviewEnabled" or k=="minimapHeadingUp" then
            local boat=k=="avatarPreviewEnabled"
            assert(row.Text=="" and row.Name==(boat and "Outline" or "HeadingUp"))
            if boat then
                assert(row.Parent.Name=="ESP Jogadores" and row.Parent==controls.espEnabled.Frame.Parent.Parent)
                assert(row.Position.Y.Offset==0 and #matching(row,function(node) return node.Name=="Segment" end)==8)
                assert(row.Position.X.Scale==1 and row.Position.X.Offset+row.Size.X.Offset/2==-25)
                local eye=main.Tabs.Visual.Index
                local bands={}
                for _,band in ipairs(eye:GetChildren()) do
                    assert(band.Name=="Lid" and band.Size.X.Offset==18 and band.Size.Y.Offset==1)
                    local mask=band.UIGradient.Transparency.Keypoints
                    assert(#mask==20)
                    for i=1,10 do assert(mask[i].Value==mask[21-i].Value) end
                    bands[band.Position.Y.Offset]=mask
                end
                for i=3,8 do
                    for j=1,20 do assert(bands[i][j].Value==bands[17-i][j].Value) end
                end
                assert(bands[8][10].Value==0 and bands[8][7].Value>0.95 and bands[7][8].Value==1)
            else
                assert(row.Parent==controls.minimapRound.Frame and row.Position.X.Offset==-98)
            end
            local shape=controls.minimapRound.Get()
            row.MouseEnter:Fire()
            assert(row.BackgroundTransparency==0)
            row.MouseLeave:Fire()
            click(row)
            assert(c.Get()~=original and controls.minimapRound.Get()==shape)
            if boat then
                assert(gui.AvatarPreview.Visible and getgenv().RegisteredSockets.Outline.get())
            else
                assert(r.Modules.MinimapCore:IsHeadingUp())
                assert(row.Ring.UIStroke.Color:ToHex()=="FF8999")
            end
            click(row)
            assert(c.Get()==original and row.BackgroundTransparency==1)
        elseif k=="minimapRound" then
            local buttons=matching(row,function(b) return wired(b) and b.Name~="HeadingUp" end)
            assert(#buttons==2)
            click(buttons[2])
            assert(c.Get()==false)
            click(buttons[1])
            assert(c.Get()==true)
        elseif k:match("^esp.*RGB$") then
            local picker=gui:FindFirstChild("ColorPicker",true)
            local fixed=controls[k:gsub("RGB$","Color")]
            click(row)
            fixed.Set("546E7A")
            picker.RGB.MouseEnter:Fire()
            assert(visible(picker.RGBHint))
            picker.RGB.MouseLeave:Fire()
            assert(not visible(picker.RGBHint))
            click(picker.RGB)
            assert(c.Get() and not picker.Hex.TextEditable)
            local first=row.BackgroundColor3:ToHex()
            picker.Hex.Text="#123456"
            picker.Hex.FocusLost:Fire(true)
            picker.Saturation.Hit.InputBegan:Fire(mouse("MouseButton1",0,0))
            UserInputService.InputEnded:Fire(mouse("MouseButton1",0,0))
            tickUI(0.25)
            assert(fixed.Get()=="546E7A" and first~=row.BackgroundColor3:ToHex())
            click(picker.RGB)
            assert(not c.Get() and picker.Hex.TextEditable and picker.Hex.Text=="#546E7A")
            fixed.Set("FFFFFF")
            click(row)
        elseif k=="aimbotBodyParts" then
            local buttons=matching(row,wired)
            assert(#buttons==6,#buttons)
            local before=c.Get()
            assert(#before==6 and c.Validate(before))
            for _,button in ipairs(buttons) do click(button) end
            assert(#c.Get()==0 and c.Validate({}) and not c.Validate({"Cabeça","Cabeça"}) and not c.Validate({"Braço"}))
            click(buttons[1])
            assert(#c.Get()==1 and c.Get()[1]=="Cabeça")
            assert(buttons[1].BackgroundColor3~=buttons[2].BackgroundColor3)
            assert(c.Set({"Cabeça","Torso"}))
            local selected=c.Get()
            assert(#selected==2 and selected[1]=="Cabeça" and selected[2]=="Torso")
            assert(buttons[2].BackgroundColor3==buttons[1].BackgroundColor3 and buttons[3].BackgroundColor3~=buttons[1].BackgroundColor3)
            assert(c.Set(before))
            assert(#c.Get()==6 and buttons[1].BackgroundColor3==buttons[6].BackgroundColor3)
        elseif type(original)=="boolean" then
            local function value()
                return c.Get()
            end
            local state=value()
            local toggle=find(row,"")
            toggle.MouseEnter:Fire()
            assert(toggle.CheckBox.BackgroundTransparency==0)
            toggle.MouseButton1Down:Fire()
            assert(toggle.CheckBox.BackgroundTransparency==0.65)
            toggle.MouseButton1Up:Fire()
            toggle.MouseLeave:Fire()
            assert(toggle.CheckBox.BackgroundTransparency==0.15)
            click(toggle)
            assert(toggle.CheckBox.Check.Visible==value(),k)
            assert(value()~=state,k)
            click(toggle)
            assert(value()==state and toggle.CheckBox.Check.Visible==state,k)
        elseif k:match("^esp.*Color$") then
            local picker=gui:FindFirstChild("ColorPicker",true)
            assert(c.Get()=="FFFFFF")
            click(row)
            assert(visible(picker) and picker.Hex.Text=="#FFFFFF")
            local hue,plane=picker.Hue,picker.Saturation
            hue.AbsolutePosition=Vector2.new(10,20)
            hue.AbsoluteSize=Vector2.new(150,7)
            plane.AbsolutePosition=Vector2.new(10,30)
            plane.AbsoluteSize=Vector2.new(150,100)
            hue.Hit.InputBegan:Fire(mouse("MouseButton1",60,22))
            UserInputService.InputEnded:Fire(mouse("MouseButton1",60,22))
            plane.Hit.InputBegan:Fire(mouse("MouseButton1",160,30))
            assert(c.Get()=="00FF00" and picker.Hex.Text=="#00FF00")
            UserInputService.InputChanged:Fire(mouse("MouseMovement",160,145))
            assert(c.Get()=="000000")
            UserInputService.InputEnded:Fire(mouse("MouseButton1",160,145))
            for _,hex in ipairs({"546e7a","#000000","FFFFFF"}) do
                picker.Hex.Text=hex
                picker.Hex.FocusLost:Fire(true)
                assert(c.Get()==hex:gsub("#",""):upper())
            end
            picker.Hex.Text="#XYZ"
            picker.Hex.FocusLost:Fire(false)
            assert(picker.Hex.Text=="#FFFFFF" and c.Get()=="FFFFFF")
            click(row)
            assert(not visible(picker))
        elseif k=="autoClickTarget" then
            local buttons=matching(row,wired)
            assert(#buttons==40,#buttons)
            for _,button in ipairs(buttons) do
                click(button)
                local mouse=label(button):match("^M(%d)")
                assert(c.Get()==(mouse and "MouseButton"..mouse or label(button)),label(button))
            end
        elseif type(original)=="string" then
            testDropdown(row,c)
        elseif type(original)=="number" then
            local field=row:FindFirstChildOfClass("TextBox")
            if field and not row:FindFirstChild("Track") then
                field.Text="75"
                field.FocusLost:Fire(true)
                assert(c.Get()==75,k)
                field.Text="abc"
                field.FocusLost:Fire(false)
                assert(c.Get()==75 and field.Text:match("75"),k)
            else testSlider(c,k) end
        else error(k) end
        visited[k]=true
        check()
    end
    local function exercise(root)
        for k,c in pairs(controls) do
            if c.Frame and c.Frame:IsDescendantOf(root) then testControl(c,k) end
        end
    end
    local gears=0
    for i,name in ipairs(tabs) do
        trigger(main,name)
        local page=pages[i]
        exercise(page)
        if i==1 then
            local icon=page["Aimbot Principal"].Figure
            icon.MouseEnter:Fire()
            assert(icon.BackgroundTransparency<1)
            icon.MouseLeave:Fire()
            click(icon)
            local sheet=gui.Drawer["Figure_Aimbot Principal"]
            assert(visible(sheet) and controls.aimbotRandomParts.Frame:IsDescendantOf(sheet))
            local figure=sheet:FindFirstChild("Silhouette",true)
            local parts=matching(figure,wired)
            assert(gui.Drawer.Size.X.Offset==184 and gui.Drawer.Size.Y.Offset<=275)
            assert(sheet.BackgroundColor3==main.BackgroundColor3 and sheet.Content["Partes do corpo"].BackgroundTransparency==1)
            local random=controls.aimbotRandomParts
            local before=random.Get()
            random.Set(false)
            assert(#parts==6 and figure.Summary.Text:find("6 partes marcadas"))
            random.Set(true)
            assert(figure.Summary.Text:find("16,67%%"))
            for index,part in ipairs(parts) do
                click(part)
                if index==2 then assert(figure.Summary.Text:find("25%%")) end
                if index==4 then
                    assert(figure.Summary.Text:find("50%%"))
                    random.Set(false)
                    assert(figure.Summary.Text:find("2 partes marcadas"))
                end
                if index==5 then assert(figure.Summary.Text:find("1 parte marcada")) end
            end
            assert(figure.Summary.Text:find("Nenhuma"))
            random.Set(true)
            assert(figure.Summary.Text:find("Nenhuma"))
            for _,part in ipairs(parts) do click(part) end
            random.Set(before)
            exercise(sheet)
            click(icon)
            tickUI(0.2)
            assert(not visible(sheet))
        end
        local eyes=matching(page,function(o) return o.Name=="Eye" end)
        assert(#eyes==(i==1 and 3 or i==2 and 1 or 0))
        for _,eye in ipairs(eyes) do
            local pupil=eye.EyeFill.Iris.Pupil
            assert(pupil.BackgroundColor3.R==1 and pupil.BackgroundColor3.G==1 and pupil.BackgroundColor3.B==1)
            assert(eye.Size.X.Offset==26 and eye.Size.Y.Offset==22)
            eye.MouseEnter:Fire()
            assert(eye.BackgroundTransparency<1)
            eye.MouseLeave:Fire()
            click(eye)
            local drawer=gui.Drawer
            local list=drawer["Lists_"..eye.Parent.Name]
            assert(visible(list) and drawer.ZIndex<main.ZIndex)
            exercise(list)
            for _,obj in ipairs(list:GetDescendants()) do
                if obj:IsA("TextLabel") and label(obj)=="Tecla de Disparo" then testDropdown(obj.Parent) end
            end
            click(eye)
            tickUI(0.2)
            assert(not visible(list),list.Name)
        end
        for _,gear in ipairs(matching(page,function(o) return o:IsA("ImageButton") and wired(o) end)) do
            click(gear)
            tickUI()
            local windows=matching(gui,function(o) return o.Name:match("^SubHub_") and visible(o) end)
            assert(#windows==1,name)
            local sub=windows[1]
            local down=mouse("MouseButton1",500,240)
            sub.Header.InputBegan:Fire(down)
            main.InputBegan:Fire(down)
            assert(getgenv().CurrentlyDraggingObj==sub and sub.ZIndex>main.ZIndex,sub.Name)
            UserInputService.InputEnded:Fire(down)
            exercise(sub)
            if sub:FindFirstChild("ColorPicker") then
                assert(sub.Header:FindFirstChildOfClass("TextLabel").Text=="ESP")
                local picker=sub.ColorPicker
                click(controls.espBoxColor.Frame)
                picker.Hex.Text="#0077CC"
                picker.Hex.FocusLost:Fire(true)
                click(controls.espNamesColor.Frame)
                assert(visible(picker) and picker.Hex.Text=="#FFFFFF")
                click(controls.espBoxColor.Frame)
                assert(picker.Hex.Text=="#0077CC")
                local row=controls.espTeamColors.Frame
                local switch=find(row,"")
                local hint=sub.Header.TeamColorHint
                row.MouseEnter:Fire()
                assert(visible(hint) and hint.Text:find("RGB"))
                click(switch)
                assert(not visible(picker) and hint.Text:find("bloqueados"))
                row.MouseLeave:Fire()
                assert(not hint.Visible)
                for _,key in ipairs({"espBoxColor","espNamesColor","espTracersColor"}) do
                    local chip=controls[key].Frame
                    chip.MouseEnter:Fire()
                    assert(visible(hint))
                    click(chip)
                    assert(not visible(picker))
                    chip.MouseLeave:Fire()
                end
                picker.Hex.Text="#000000"
                picker.Hex.FocusLost:Fire(true)
                click(switch)
                click(controls.espBoxColor.Frame)
                assert(visible(picker) and picker.Hex.Text=="#0077CC" and not hint.Visible)
                controls.espBoxColor.Set("FFFFFF")
                print("[PASS] Cor do time bloqueia as três paletas, explica o bloqueio e restaura a cor")
            end
            trigger(sub,"X")
            tickUI()
            assert(not sub.Visible,sub.Name)
            gears+=1
        end
    end
    assert(#sliders==8,#sliders)
    assert(gears==7,gears)
    do
        local parent=controls.aimbotEnabled.Frame.Parent
        local rows=parent:GetChildren()
        local previous=0
        for _,key in ipairs({"aimbotEnabled","aimAssistEnabled","aimSmoothness","aimbotFOV"}) do
            local index=assert(table.find(rows,controls[key].Frame),key)
            assert(index>previous,key)
            previous=index
        end
    end
    local serverRow=controls.autoReexecuteReload.Frame
    assert(serverRow.Parent==find(pages[5],"Reconectar").Parent.Parent)
    assert(visible(serverRow.Branch) and serverRow.Branch:FindFirstChildOfClass("Frame").Size.X.Offset==10)
    assert(not gui:FindFirstChild("SubHub_ReloadnoServer"))
    local n=0
    for k in pairs(controls) do n+=1; assert(visited[k],k) end
    print("[PASS] "..gears.." submenus e "..n.." controles")
    local menu=gui.ShiKopoContextMenu
    local shortcuts=gui.ShiKopoFavHUD
    local binds,favorites=0,0
    local cursor
    local cas=game:GetService("ContextActionService")
    local action
    local bind,unbind=cas.BindActionAtPriority,cas.UnbindAction
    function cas:BindActionAtPriority(name,callback,touch,priority,...)
        if name=="ShiKopoClearBinding" then action=callback end
        return bind(self,name,callback,touch,priority,...)
    end
    function cas:UnbindAction(name)
        if name=="ShiKopoClearBinding" then action=nil end
        return unbind(self,name)
    end
    for i,name in ipairs(tabs) do
        trigger(main,name)
        local page=pages[i]
        if i==1 then
            local icon=page["Aimbot Principal"].Figure
            click(icon)
            click(controls.aimbotRandomParts.Frame.FavoriteTarget,true)
            assert(menu.Visible)
            trigger(menu,"★")
            press("MouseButton1")
            favorites+=1
            if visible(gui.Drawer["Figure_Aimbot Principal"]) then click(icon) end
        end
        for _,obj in ipairs(page:GetDescendants()) do
            if obj.Name=="FavoriteTarget" then
                click(obj,true)
                assert(menu.Visible)
                trigger(menu,"★")
                press("MouseButton1")
                assert(not menu.Visible)
                favorites+=1
            elseif obj.Name=="KeyBinding" then
                local original=label(obj)
                local picker=gui.Drawer.MousePicker
                -- The mock does not compute absolute geometry from UDim2.
                gui.Drawer.AbsolutePosition=Vector2.new(100,100)
                gui.Drawer.AbsoluteSize=Vector2.new(110,120)
                for _,side in ipairs({"M1","M2"}) do
                    click(obj)
                    tickUI()
                    assert(visible(picker) and gui.Drawer.Size.X.Offset==110)
                    local half=picker.Mouse[side]
                    half.MouseEnter:Fire()
                    local p=gui.Drawer.AbsolutePosition+Vector2.new(22+half.Position.X.Offset,12)
                    UserInputService.InputBegan:Fire({UserInputType=Enum.UserInputType.MouseButton1,KeyCode=Enum.KeyCode.Unknown,Position=Vector3.new(p.X+8,p.Y+10,0)},true)
                    assert(getgenv().IsBindingKey,"Clique consumido antes da escolha")
                    click(half)
                    tickUI()
                    assert(label(obj)==side and not visible(picker) and not getgenv().IsBindingKey)
                    if original=="P" then
                        local before=r.Modules.MouseUnlocker:IsUnlocked()
                        press(side=="M1" and "MouseButton1" or "MouseButton2")
                        assert(r.Modules.MouseUnlocker:IsUnlocked()~=before)
                    end
                end
                click(obj)
                UserInputService.WindowFocusReleased:Fire()
                assert(not getgenv().IsBindingKey and label(obj)=="M2","Captura sobreviveu ao foco")
                click(obj)
                MockRoblox.input("MouseButton1",true,true)
                MockRoblox.input("MouseButton1",false,true)
                assert(not getgenv().IsBindingKey and label(obj)=="M2","Clique da interface virou atalho")
                click(obj)
                trigger(main,"User")
                assert(not getgenv().IsBindingKey and label(obj)=="M2","Captura sobreviveu à navegação")
                trigger(main,name)
                click(obj)
                assert(getgenv().IsBindingKey and obj.BackgroundTransparency==0)
                assert(obj.TextColor3==main.Filter.FocusRing.Color)
                assert(action)
                if original=="J" then
                    assert(action("ShiKopoClearBinding",Enum.UserInputState.Begin)==Enum.ContextActionResult.Sink)
                else
                    MockRoblox.input("Escape",true,true)
                    MockRoblox.input("Escape",false,true)
                end
                assert(not action)
                assert(not obj:FindFirstChild("KeyEdge") and obj.Text=="—")
                assert(label(obj)=="—" and not getgenv().IsBindingKey)
                click(obj)
                press("K")
                assert(label(obj)=="K" and not getgenv().IsBindingKey)
                click(obj)
                press("Backspace")
                assert(label(obj)=="—" and not action)
                click(obj)
                press("K")
                obj.MouseEnter:Fire()
                assert(visible(gui.KeyHint))
                click(obj,true)
                assert(label(obj)=="—" and not action and not menu.Visible and not gui.KeyHint.Visible)
                click(obj)
                press("MouseButton2")
                assert(label(obj)=="M2")
                click(obj)
                MockRoblox.input("MouseButton2",true,true)
                MockRoblox.input("MouseButton2",false,true)
                click(obj,true)
                assert(label(obj)=="—" and not action and not menu.Visible and not getgenv().IsBindingKey)
                click(obj)
                press("K")
                click(obj)
                press("MouseButton3")
                assert(label(obj)=="M3" and not getgenv().IsBindingKey)
                if original=="P" then cursor=obj; click(obj); press("K") end
                binds+=1
            elseif obj:IsA("TextLabel") and label(obj)=="Medir custo das funções" then
                trigger(obj.Parent,"")
                assert(r.Profiling)
                trigger(obj.Parent,"")
                assert(not r.Profiling)
            end
        end
    end
    assert(binds==8 and favorites==#getgenv().FavoritedOrder,binds)
    print("[PASS] Seletor M1/M2 e remoção nos sete campos, M2 fora do campo e Favoritos no nome")
    print("[PASS] "..binds.." atalhos com cancelamento por foco, navegação e clique processado, "..favorites.." favoritos")
    local function actions(root)
        trigger(root,"Ir ao alvo")
        trigger(root,"Escolher alvo")
        assert(CoreGui:FindFirstChild("ClickTPPLScreenOverlay"))
        trigger(root,"Escolher alvo")
        assert(not CoreGui:FindFirstChild("ClickTPPLScreenOverlay"))
    end
    trigger(main,"User")
    local flingGroup=assert(pages[2]["Fling"])
    assert(not pages[2]:FindFirstChild("Proteção"))
    assert(controls.antiFlingEnabled.Frame:IsDescendantOf(flingGroup) and controls.flingEnabled.Frame:IsDescendantOf(flingGroup))
    do
        local rows=controls.antiFlingEnabled.Frame.Parent:GetChildren()
        local anti,fling=table.find(rows,controls.antiFlingEnabled.Frame),table.find(rows,controls.flingEnabled.Frame)
        assert(anti and fling and fling>anti,"Fling deve ficar abaixo do Anti-Fling")
        local function hasText(frame,text)
            for _,obj in ipairs(frame:GetDescendants()) do
                if obj:IsA("TextLabel") and obj.Text==text then return true end
            end
            return false
        end
        assert(hasText(controls.antiFlingEnabled.Frame,"Anti-Fling") and hasText(controls.flingEnabled.Frame,"Fling"))
        assert(not controls.flingEnabled.Get() and not r.Modules.FlingCore:IsEnabled())
    end
    actions(pages[2])
    trigger(main,"Local")
    trigger(main,"Restaurar cursor")
    tickUI()
    assert(not r.Modules.MouseUnlocker:IsUnlocked())
    trigger(main,"Configs")
    local settings=pages[5]
    getgenv().FavoritedMods["Legado"]=true
    table.insert(getgenv().FavoritedOrder,1,"Legado")
    click(bar.Favorites)
    assert(visible(shortcuts))
    actions(shortcuts)
    local items=matching(shortcuts,function(o) return o.ModNameVal~=nil end)
    assert(#items==favorites and shortcuts.Header.Badge.Count.Text==tostring(favorites))
    for i,item in ipairs(items) do
        local socket=getgenv().RegisteredSockets[item.ModNameVal.Value]
        local initial=socket.get()
        trigger(item,"")
        assert(socket.get()~=initial and item.Switch.CheckBox.Check.Visible==socket.get())
        trigger(item,"")
        assert(socket.get()==initial)
        item.AbsolutePosition=Vector2.new(0,i*40)
    end
    shortcuts:FindFirstChildOfClass("ScrollingFrame").AbsoluteSize=Vector2.new(300,200)
    local drag=matching(items[1],function(o) return #o.InputBegan._listeners>0 end)[1]
    for _=1,4 do
        drag.InputBegan:Fire(mouse("MouseButton1",0,40))
        drag.InputBegan:Fire(mouse("MouseButton1",0,40))
        UserInputService.WindowFocusReleased:Fire()
        UserInputService.InputChanged:Fire(mouse("MouseMovement",0,85))
        assert(not items[1].DragStroke and getgenv().FavoritedOrder[2]==items[1].ModNameVal.Value,"Arraste órfão")
    end
    drag.InputBegan:Fire(mouse("MouseButton1",0,40))
    UserInputService.InputChanged:Fire(mouse("MouseMovement",0,85))
    UserInputService.InputEnded:Fire(mouse("MouseButton1",0,85))
    assert(getgenv().FavoritedOrder[3]==items[1].ModNameVal.Value)
    local stored=HttpService:JSONDecode(readfile("ShiKopo/Favorites.json"))
    assert(stored.Order[1]=="Legado" and stored.Order[3]==items[1].ModNameVal.Value)
    drag.InputBegan:Fire(mouse("MouseButton1",0,40))
    trigger(shortcuts,"X")
    assert(not visible(shortcuts) and not items[1].DragStroke)
    trigger(settings,"Reconectar")
    assert(#MockRoblox.Teleports==1)
    do
        local notices=game:GetService("StarterGui")._notifications
        local reload=controls.autoReexecuteReload
        reload.Set(true)
        trigger(settings,"Reconectar")
        assert(#MockRoblox.Teleports==2,"A opção indisponível bloqueou a reconexão")
        assert(notices[#notices].Text:find("sem reexecução",1,true) and reload.Get())
        reload.Set(false)
        local service=game:GetService("TeleportService")
        local teleport,instance=service.Teleport,service.TeleportToPlaceInstance
        local function reject() error("teleporte recusado") end
        service.Teleport,service.TeleportToPlaceInstance=reject,reject
        trigger(settings,"Reconectar")
        service.Teleport,service.TeleportToPlaceInstance=teleport,instance
        assert(notices[#notices].Text:find("teleporte recusado",1,true))
        trigger(settings,"Reconectar")
        assert(#MockRoblox.Teleports==3)
    end
    do
        local auto=r.ConfigManager.Automatic
        click(auto.Frame.Switch)
        assert(auto.Get() and readfile("ShiKopo/Automatic.txt")=="1")
        click(auto.Frame.Switch)
        assert(not auto.Get() and readfile("ShiKopo/Automatic.txt")=="0")
        local saves=assert(settings:FindFirstChild("SavePanel",true))
        click(saves.Open)
        local editor=saves.Editor
        assert(visible(editor))
        editor.ProfileName.Text="Perfil UI"
        click(editor.Save)
        assert(isfile("ShiKopo/Perfil-Perfil UI.json"))
        editor.ProfileName.Text=""
        click(editor.Profiles.Profile)
        assert(editor.ProfileName.Text=="Perfil UI")
        click(editor.Save)
        assert(editor.Save.Text=="Substituir")
        click(editor.Save)
        assert(editor.Save.Text=="Salvar")
        click(editor.Load)
        assert(editor.Status.Text=="Perfil carregado",editor.Status.Text)
        click(editor.Delete)
        assert(editor.Delete.Text=="Confirmar exclusão" and isfile("ShiKopo/Perfil-Perfil UI.json"))
        editor.ProfileName.Text="Outro"
        assert(editor.Delete.Text=="Excluir")
        click(editor.Profiles.Profile)
        click(editor.Delete)
        MockRoblox.advance(6.2)
        assert(editor.Delete.Text=="Excluir" and isfile("ShiKopo/Perfil-Perfil UI.json"))
        -- O executor ainda devolve a listagem anterior após delfile.
        local originalList=listfiles
        local stale=listfiles("ShiKopo")
        listfiles=function() return stale end
        click(editor.Delete)
        click(editor.Delete)
        assert(editor.ProfileName.Text=="" and editor.Profiles.CanvasSize.Y.Offset==0,"Save excluído ainda listado")
        assert(not editor.Profiles.Profile.Visible and editor.Profiles.Profile.Text=="")
        click(saves.Open)
        click(saves.Open)
        assert(not editor.Profiles.Profile.Visible)
        editor.ProfileName.Text="Perfil UI"
        click(editor.Save)
        assert(editor.Profiles.Profile.Visible and editor.Profiles.Profile.Text=="Perfil UI")
        listfiles=originalList
        click(editor.Delete)
        click(editor.Delete)
        assert(not isfile("ShiKopo/Perfil-Perfil UI.json") and editor.Status.Text=="Save excluído")
        click(saves.Open)
        assert(not visible(editor))
    end
    trigger(settings,"Salvar ajustes")
    assert(isfile("ShiKopo/Config.json"))
    trigger(main,"Local")
    click(cursor)
    press("R")
    assert(label(cursor)=="R")
    trigger(main,"Configs")
    local deco=controls.decorationsEnabled
    local old=deco.Get()
    trigger(deco.Frame,"")
    assert(deco.Get()~=old)
    trigger(settings,"Carregar ajustes")
    assert(deco.Get()==old,r.ConfigManager.LastError)
    assert(getgenv().UnlockMouseKey.Name=="K" and label(cursor)=="K")
    trigger(main,"Local")
    click(cursor)
    click(gui.Drawer.MousePicker.Mouse.M2)
    assert(r.ConfigManager:Save())
    click(cursor,true)
    assert(r.ConfigManager:Load())
    assert(label(cursor)=="M2" and getgenv().UnlockMouseKey==Enum.UserInputType.MouseButton2)
    click(cursor)
    press("K")
    assert(r.ConfigManager:Save())
    trigger(main,"Configs")
    print("[PASS] M2 restaurado pelo arquivo de ajustes")
    local notices=game:GetService("StarterGui")._notifications
    local before=#notices
    trigger(settings,"Mostrar diagnóstico")
    trigger(settings,"Ver versão")
    assert(#notices==before+2)
    print("[PASS] Ações, HUD flutuante, ordem persistida e restauração da configuração")
    -- Resolve dimensões declaradas e o espaçamento básico dos layouts horizontais.
    -- Rolagem vertical, recorte dos glifos e oclusão por ZIndex exigem o cliente.
    local function pixels(unit,length)
        return unit.Scale*length+unit.Offset
    end
    local function dimensions(node)
        if node==gui then return gui.AbsoluteSize.X,gui.AbsoluteSize.Y end
        local width,height=dimensions(node.Parent)
        local pad=node.Parent:FindFirstChildOfClass("UIPadding")
        if pad then
            for _,side in ipairs({"PaddingLeft","PaddingRight"}) do
                if pad[side] then width-=pixels(pad[side],width) end
            end
        end
        return pixels(node.Size.X,width),pixels(node.Size.Y,height)
    end
    local function rect(o)
        local w,h=dimensions(o)
        local pw,ph=dimensions(o.Parent)
        local x=pixels(o.Position.X,pw)-o.AnchorPoint.X*w
        local y=pixels(o.Position.Y,ph)-o.AnchorPoint.Y*h
        return x,y,w,h,pw,ph
    end
    local function inside(o)
        local x,y,w,h,pw,ph=rect(o)
        assert(w>0 and h>0 and x>=-0.01 and y>=-0.01 and x+w<=pw+0.01 and y+h<=ph+0.01,
            string.format("%s %s em %s: %.1f,%.1f %.1fx%.1f de %.1fx%.1f",o.Name,label(o),o.Parent.Name,x,y,w,h,pw,ph))
    end
    local function distinct(a,b)
        local x,y,w,h=rect(a)
        local u,v,p,q=rect(b)
        assert(x+w<=u+0.01 or y+h<=v+0.01 or u+p<=x+0.01 or v+q<=y+0.01,
            "Sobreposição: "..a.Name.." "..label(a).." e "..b.Name.." "..label(b))
    end
    local function moveHandle(handle,to)
        local input=mouse("MouseButton1",0,0)
        input.Changed=MockRoblox.createSignal()
        handle.InputBegan:Fire(input)
        local move=mouse("MouseMovement",to,to)
        handle.InputChanged:Fire(move)
        UserInputService.InputChanged:Fire(move)
        input.UserInputState=Enum.UserInputState.End
        input.Changed:Fire()
        UserInputService.InputEnded:Fire(input)
        check()
    end
    assert(visible(bar) and bar.ZIndex>main.ZIndex)
    assert(gui.IgnoreGuiInset and bar.Size.X.Offset==130 and bar.Size.Y.Offset==30)
    local service=game:GetService("GuiService")
    local function topInset(x,maxX)
        service.TopbarInset={Min=Vector2.new(x,0),Max=Vector2.new(maxX,58),Height=58}
        tickUI()
    end
    gui.AbsoluteSize=Vector2.new(1919,1079)
    topInset(368,1919)
    do
        local meter=gui.PerformanceMeter
        assert(visible(meter) and meter.Position.X.Offset==708 and meter.Size.Y.Offset==26)
        distinct(meter,bar)
        local function grab()
            meter.InputBegan:Fire(mouse("MouseButton1",meter.Position.X.Offset+89,25))
        end
        local function move(x,expected)
            UserInputService.InputChanged:Fire(mouse("MouseMovement",x,930))
            assert(meter.Position.X.Offset==expected and meter.Position.Y.Offset==12)
            distinct(meter,bar)
        end
        grab()
        move(813,708)
        move(960,708)
        move(1023,708)
        move(1024,1032)
        move(1400,1311)
        move(2200,1735)
        move(895,1032)
        move(894,708)
        move(-50,374)
        UserInputService.InputEnded:Fire(mouse("MouseButton1",0))
        move(1430,374)
        grab()
        move(1600,1511)
        UserInputService.WindowFocusReleased:Fire()
        move(700,1511)
        grab()
        move(890,708)
        topInset(368,1919)
        move(1500,708)
        print("[PASS] Arraste horizontal, salto nas duas direções, limites, soltura, foco e resize")
        local seconds,calls=nil,0
        local player=game:GetService("Players").LocalPlayer
        local original=player.GetNetworkPing
        function player:GetNetworkPing()
            calls+=1
            if not seconds then error("offline") end
            return seconds
        end
        local function sample(dt) game:GetService("RunService").RenderStepped:Fire(dt) end
        local function color(node)
            local c=node.TextColor3
            return math.round(c.R*255)
        end
        sample(1)
        assert(meter.Ping.Text=="PING —")
        for _,case in ipairs({{29,0,255,94},{30,49,255,94},{59,50,255,255},{60,99,94,255},{61,100,94,255},{120,149,94,255},{144,150,94,255}}) do
            local hz,ms=case[1],case[2]
            seconds=ms/1000
            local prev=calls
            for i=1,math.ceil(hz/4)+1 do sample(1/hz) end
            assert(calls==prev+1 and meter.FPS.Text=="FPS "..hz and meter.Ping.Text=="PING "..ms.." ms")
            assert(color(meter.FPS)==case[3] and color(meter.Ping)==case[4])
            assert(math.round(meter.FPS.TextColor3.G*255)==(hz<30 and 101 or hz<60 and 163 or 232))
            assert(math.round(meter.Ping.TextColor3.G*255)==(ms<50 and 232 or ms<100 and 220 or ms<150 and 163 or 101))
            sample(1)
        end
        seconds=0/0
        sample(3)
        assert(meter.FPS.Text=="FPS 0" and meter.Ping.Text=="PING —")
        player.GetNetworkPing=original
        click(bar.Menu)
        assert(visible(meter) and not main.Visible)
        click(bar.Menu)
        print("[PASS] FPS e ping, limites de cores, leitura ausente e HUD minimizado")
    end
    assert(main.Position.X.Offset==1919-456-16 and main.Size.Y.Offset==700)
    for _,name in ipairs(tabs) do
        trigger(main,name)
        main.Filter.Text="sem correspondência"
        assert(main.Size.Y.Offset==700 and main.Position.X.Offset==1919-456-16)
        main.Filter.Text=""
        click(main.ExitSearch)
    end
    print("[PASS] Painel à direita com altura fixa nas cinco abas e no filtro vazio")
    assert(bar.Position.Y.Offset==10 and bar.Position.X.Offset==894)
    gui.AbsoluteSize=Vector2.new(1280,720)
    topInset(368,1280)
    assert(bar.Position.Y.Offset==10 and bar.Position.X.Offset==575)
    topInset(530,740)
    assert(gui.PerformanceMeter.Position.Y.Offset==bar.Position.Y.Offset+2 and bar.Position.Y.Offset>=58)
    distinct(gui.PerformanceMeter,bar)
    topInset(620,1280)
    assert(gui.PerformanceMeter.Position.X.Offset==bar.Position.X.Offset+138)
    distinct(gui.PerformanceMeter,bar)
    assert(bar.Position.X.Offset>=626 and bar.Position.Y.Offset==10)
    topInset(1200,1280)
    assert(bar.Position.Y.Offset>=58 and main.Position.Y.Offset>=bar.Position.Y.Offset+30)
    service.TopbarInset=nil
    tickUI()
    assert(not bar:FindFirstChild("Music") and not bar:FindFirstChild("Center") and not bar:FindFirstChild("Configs"))
    assert(not bar:FindFirstChild("Divider") and #matching(bar,wired)==4)
    for id,title in pairs({Menu="Menu",Favorites="Favoritos",Search="Buscar",Players="Jogadores"}) do
        bar[id].MouseEnter:Fire()
        assert(visible(bar.Tooltip) and bar.Tooltip.Text==title)
        bar[id].MouseLeave:Fire()
        assert(not visible(bar.Tooltip))
    end
    assert(not gui:FindFirstChild("MusicPlayer") and not settings:FindFirstChild("Acessibilidade",true))
    do
        local players = game:GetService("Players")
        local panel = gui.PlayerPanel
        local details = panel.Details
        click(bar.Players)
        assert(visible(panel) and panel.Position.Y.Offset>=bar.Position.Y.Offset+30)
        local x,y = panel.Position.X.Offset,panel.Position.Y.Offset
        panel.Header.InputBegan:Fire(mouse("MouseButton1",x+10,y+10))
        UserInputService.InputChanged:Fire(mouse("MouseMovement",x+40,y+30))
        UserInputService.InputEnded:Fire(mouse("MouseButton1",x+40,y+30))
        assert(panel.Position.X.Offset==x+30 and panel.Position.Y.Offset==y+20)
        for _,p in ipairs(players:GetPlayers()) do click(panel.Roster["User"..p.UserId]) end
        click(panel.Roster["User"..players.LocalPlayer.UserId])
        assert(not details.Watch.Visible)
        local other = MockRoblox.createMockPlayer("Visitante",7654321)
        panel.Search.Text="@visitante"
        assert(panel.Roster.User7654321.Visible and not panel.Roster["User"..players.LocalPlayer.UserId].Visible)
        panel.Search.Text=""
        click(panel.Roster.User7654321)
        assert(panel.Roster.User7654321.Ring.Enabled and panel.AvatarPreview.Visible)
        assert(details.Ally.Text=="" and details.Enemy.Text=="" and details.Watch.Text=="")
        assert(details.Account.Text=="@Visitante" and details.Display.Text=="Visitante")
        assert(details.Portrait.Image:find("7654321",1,true))
        click(details.Ally)
        assert(panel.Roster.User7654321.Badge:FindFirstChild("Aliado"))
        assert(details.Status.Text=="Aliado" and r.Marks[other]=="Aliado")
        click(details.Enemy)
        assert(panel.Roster.User7654321.Badge:FindFirstChild("Inimigo"))
        assert(details.Status.Text=="Inimigo" and r.Enemies[other]==other)
        click(details.Enemy)
        assert(details.Status.Text=="Neutro" and not r.Marks[other] and not r.Jobs.PlayerMarkers)
        local cam = workspace.CurrentCamera
        local before = players.LocalPlayer.Character:FindFirstChildOfClass("Humanoid")
        cam.CameraSubject = before
        click(details.Watch)
        assert(cam.CameraSubject==other.Character:FindFirstChildOfClass("Humanoid"))
        local previous = other.Character
        other.Character = nil
        game:GetService("RunService").Heartbeat:Fire(0.21)
        assert(details.Waiting.Visible and details.Watch.Text=="")
        other.Character = MockRoblox.createMockCharacter("Visitante",Vector3.new(0,3,55),other.TeamColor)
        game:GetService("RunService").Heartbeat:Fire(0.21)
        assert(cam.CameraSubject==other.Character:FindFirstChildOfClass("Humanoid"))
        previous:Destroy()
        click(panel.Close)
        assert(cam.CameraSubject==before and not r.Jobs.RosterCamera)
        click(bar.Players)
        click(details.Watch)
        players.PlayerRemoving:Fire(other)
        other:Destroy()
        assert(not panel.AvatarPreview.Visible and panel.Size.X.Offset==432)
        assert(not panel.Roster:FindFirstChild("User7654321") and not details.Watch.Visible)
        assert(cam.CameraSubject==before and not r.Jobs.RosterCamera)
        click(bar.Players)
        print("[PASS] Jogadores, arraste, marcações e restauração da câmera")
    end
    print("[PASS] Barra compacta, quatro rótulos e três áreas livres no topo")
    click(bar.Menu)
    assert(not visible(main) and visible(bar))
    click(bar.Search)
    assert(visible(main) and main.Filter:IsFocused() and visible(main.Results))
    main.Filter:ReleaseFocus()
    trigger(main,"Local")
    trigger(main,"Configs")
    assert(visible(pages[5]))
    click(bar.Favorites)
    assert(visible(shortcuts) and shortcuts.ZIndex>main.ZIndex)
    do
        local down=mouse("MouseButton1",410,210)
        shortcuts.Header.InputBegan:Fire(down)
        main.InputBegan:Fire(down)
        assert(shortcuts.ZIndex>main.ZIndex,"Menu cobriu Favoritos durante o arraste")
        UserInputService.InputEnded:Fire(down)
    end
    local desktopGear=matching(settings,function(o) return o:IsA("ImageButton") and wired(o) end)
    click(desktopGear[1])
    local front=matching(gui,function(o) return o.Name:match("^SubHub_") and visible(o) end)[1]
    assert(front and front.ZIndex>shortcuts.ZIndex and front.ZIndex<bar.ZIndex)
    -- Inject overlapping rectangles because the simulator does not perform hit testing.
    shortcuts.AbsolutePosition=Vector2.new(300,200)
    shortcuts.AbsoluteSize=Vector2.new(320,240)
    front.AbsolutePosition=Vector2.new(400,200)
    front.AbsoluteSize=Vector2.new(414,352)
    local function overlap(upper,lower,lowerFirst)
        local down=mouse("MouseButton1",450,214)
        local old=upper.Position
        local behind=lower.Position
        local function covered()
            main.MainTopDragBar.InputBegan:Fire(down)
            lower.InputBegan:Fire(down)
            lower.Header.InputBegan:Fire(down)
        end
        if lowerFirst then covered() end
        upper.Header.InputBegan:Fire(down)
        if not lowerFirst then covered() end
        main.InputBegan:Fire(down)
        assert(getgenv().CurrentlyDraggingObj==upper,"Arraste capturado pela janela coberta")
        UserInputService.InputChanged:Fire(mouse("MouseMovement",465,225))
        assert(upper.Position.X.Offset==old.X.Offset+15 and lower.Position==behind)
        assert(upper.ZIndex>lower.ZIndex and lower.ZIndex>main.ZIndex)
        UserInputService.InputEnded:Fire(down)
        assert(not getgenv().CurrentlyDraggingObj and upper.ZIndex>lower.ZIndex)
        upper.Position=old
    end
    overlap(front,shortcuts,true)
    overlap(front,shortcuts,false)
    shortcuts.InputBegan:Fire(mouse("MouseButton1",330,214))
    assert(shortcuts.ZIndex>front.ZIndex)
    overlap(shortcuts,front,true)
    overlap(shortcuts,front,false)
    main.InputBegan:Fire(mouse("MouseButton1",270,180))
    assert(shortcuts.ZIndex>front.ZIndex and front.ZIndex>main.ZIndex)
    local mini=gui.AFKHud
    mini.AbsolutePosition=Vector2.new(400,200)
    mini.AbsoluteSize=Vector2.new(220,100)
    mini.Visible=true
    local down=mouse("MouseButton1",450,214)
    shortcuts.Header.InputBegan:Fire(down)
    mini.InputBegan:Fire(down)
    main.InputBegan:Fire(down)
    assert(getgenv().CurrentlyDraggingObj==mini and mini.ZIndex>shortcuts.ZIndex)
    mini.Visible=false
    assert(not getgenv().CurrentlyDraggingObj)
    print("[PASS] Sobreposição em ambas as ordens de eventos, troca de foco, soltura e mini-HUD")
    click(bar.Favorites)
    assert(not visible(shortcuts))
    trigger(main,"Configs")
    assert(not visible(front))
    local initialPosition=main.Position
    main.MainTopDragBar.InputBegan:Fire(mouse("MouseButton1",0,0))
    assert(getgenv().CurrentlyDraggingObj==main)
    UserInputService.WindowFocusReleased:Fire()
    UserInputService.InputChanged:Fire(mouse("MouseMovement",45,20))
    assert(not getgenv().CurrentlyDraggingObj and main.Position==initialPosition)
    print("[PASS] Barra, foco da busca, ações rápidas, camadas e interrupção do arraste")
    local finger={UserInputType=Enum.UserInputType.Touch,Position=Vector3.new(0,0,0),Changed=MockRoblox.createSignal()}
    main.MainTopDragBar.InputBegan:Fire(finger)
    finger.Position=Vector3.new(100,80,0)
    main.MainTopDragBar.InputChanged:Fire(finger)
    UserInputService.InputChanged:Fire(finger)
    assert(main.Position==initialPosition and not getgenv().CurrentlyDraggingObj)
    do
        local launcher=matching(settings,function(o) return o.Name=="FavoriteTarget" end)[1]
        local origin=gui.AbsolutePosition
        local point=Vector2.new(420,180)
        function UserInputService:GetMouseLocation() return point end
        for _,inset in ipairs({0,36,58}) do
            gui.AbsolutePosition=Vector2.new(0,-inset)
            click(launcher,true)
            local star=find(menu,"★")
            local x,y,w,h=rect(star)
            assert(menu.Position.Y.Offset==point.Y+6 and menu.Position.X.Offset+x+w/2==point.X)
            assert(w==36 and h==36 and star.BackgroundTransparency==1)
            inside(menu)
            inside(star)
            star.MouseEnter:Fire()
            assert(star.BackgroundTransparency>0 and star.BackgroundTransparency<1)
            star.MouseButton1Down:Fire()
            assert(star.BackgroundTransparency==0)
            star.MouseButton1Up:Fire()
            star.MouseLeave:Fire()
            assert(star.BackgroundTransparency==1)
            local old=point
            point=Vector2.new(menu.Position.X.Offset+x+1,menu.Position.Y.Offset+y+1)
            UserInputService.InputBegan:Fire(mouse("MouseButton1",point.X,point.Y))
            assert(menu.Visible)
            point=old
            UserInputService.InputBegan:Fire(mouse("MouseButton1",point.X,point.Y))
            assert(not menu.Visible)
        end
        gui.AbsolutePosition=origin
        point=Vector2.new(gui.AbsoluteSize.X-1,gui.AbsoluteSize.Y-1)
        click(launcher,true)
        inside(menu)
        assert(menu.Position.Y.Offset+menu.Size.Y.Offset==point.Y-6)
        print("[PASS] Favoritar a 6 px do cursor, 3 recuos, borda inferior, estrela 36x36 e realce")
    end
    for _,target in ipairs({-10000,10000}) do
        moveHandle(main.MainTopDragBar,target)
        inside(main)
        assert(main.Position.X.Offset==(target<0 and 0 or gui.AbsoluteSize.X-main.Size.X.Offset))
        function UserInputService:GetMouseLocation() return Vector2.new(target,target) end
        local triggerButton=matching(settings,function(o) return o.Name=="FavoriteTarget" end)[1]
        click(triggerButton,true)
        inside(menu)
        press("MouseButton1")
    end
    click(bar.Favorites)
    local grip=matching(shortcuts,function(o) return o.Text=="//" end)[1]
    local pointer=Vector2.new(0,0)
    function UserInputService:GetMouseLocation() return pointer end
    local event={UserInputType=Enum.UserInputType.MouseButton1}
    for _,target in ipairs({10000,-10000}) do
        shortcuts.AbsoluteSize=Vector2.new(dimensions(shortcuts))
        grip.InputBegan:Fire(event)
        pointer=Vector2.new(target,target)
        UserInputService.InputChanged:Fire({UserInputType=Enum.UserInputType.MouseMovement})
        UserInputService.InputEnded:Fire(event)
        inside(shortcuts)
        assert(shortcuts.Size.X.Offset~=shortcuts.AbsoluteSize.X)
    end
    shortcuts.AbsoluteSize=Vector2.new(dimensions(shortcuts))
    grip.InputBegan:Fire(event)
    pointer=Vector2.new(pointer.X+170,pointer.Y+230)
    UserInputService.InputChanged:Fire({UserInputType=Enum.UserInputType.MouseMovement})
    UserInputService.InputEnded:Fire(event)
    for _,item in ipairs(shortcuts:GetDescendants()) do
        if item:FindFirstChild("Reorder") then
            for _,button in ipairs(item:GetChildren()) do
                if wired(button) then distinct(item.Reorder,button) end
            end
        end
    end
    local resized=shortcuts.Size
    assert(resized.Y.Offset>256)
    gui.AbsoluteSize=Vector2.new(568,320)
    tickUI()
    inside(shortcuts)
    gui.AbsoluteSize=Vector2.new(1280,720)
    tickUI()
    assert(shortcuts.Size.Y.Offset==resized.Y.Offset,"Favoritos perdeu o tamanho escolhido")
    print("[PASS] Favoritos com entrada legada, arraste interrompido e tamanho restaurado")
    do
        trigger(main,"User")
        moveHandle(main.MainTopDragBar,-10000)
        click(pages[2].TP.Eye)
        local drawer=gui.Drawer
        checkJoin(drawer.Lists_TP,1)
        assert(drawer.Position.X.Offset==main.Position.X.Offset+main.Size.X.Offset)
        moveHandle(main.MainTopDragBar,10000)
        assert(drawer.Position.X.Offset==main.Position.X.Offset+main.Size.X.Offset)
        assert(drawer.Position.Y.Offset==main.Position.Y.Offset)
        inside(drawer)
        click(bar.Menu)
        assert(not drawer.Visible)
        checkJoin(nil,nil)
        print("[PASS] Cantos externos de 10 px e encaixe reversível à direita e à esquerda")
        click(bar.Menu)
        trigger(main,"Configs")
        print("[PASS] Extensão à direita acompanha arraste e fecha ao minimizar")
    end
    assert(shortcuts.Size.X.Offset==resized.X.Offset and shortcuts.Size.Y.Offset==resized.Y.Offset)
    trigger(shortcuts,"X")
    main.MainTopDragBar.InputBegan:Fire(mouse("MouseButton1",0,0))
    click(bar.Menu)
    assert(not getgenv().CurrentlyDraggingObj and not visible(main))
    click(bar.Menu)
    -- The mock does not measure UIListLayout. Inject unequal content heights in all five pages.
    local pageGroups={}
    for i,page in ipairs(pages) do
        pageGroups[i]={}
        for _,group in ipairs(page:GetChildren()) do
            if group:IsA("Frame") then
                table.insert(pageGroups[i],group)
                local list=matching(group,function(o) return o:IsA("UIListLayout") and o.Parent.Parent==group end)[1]
                assert(list and list.Parent.Parent==group)
                list.AbsoluteContentSize=Vector2.new(320,60+#pageGroups[i]*19)
            end
        end
        assert(#pageGroups[i]==groups[i])
    end
    local function verifyPage(i,wide)
        local bottom,hasRight=0,false
        for j,group in ipairs(pageGroups[i]) do
            local x,y,width,height,pw=rect(group)
            assert(x>=0 and width>=210 and x+width<=pw and height>44,group.Name)
            if x>pw/3 then hasRight=true end
            assert(group.Size.X.Scale==(wide and 0.5 or 1),group.Name)
            for k=1,j-1 do distinct(group,pageGroups[i][k]) end
            bottom=math.max(bottom,y+height)
        end
        assert(hasRight==wide and pages[i].CanvasSize.Y.Offset==bottom+6,tabs[i])
    end
    local sizes={{1920,1080},{1366,768},{1024,768},{800,600},{776,600},{775,600},{640,480},{635,431},{568,320}}
    local dialogs=matching(gui,function(o) return o.Name:match("^SubHub_") end)
    local espDialog=assert(matching(gui,function(o) return o.Name:match("^SubHub_") and o.Name:find("AtivarESP(Box)",1,true) end)[1])
    assert(espDialog.Size.X.Offset==320 and espDialog.Size.Y.Offset==352,espDialog.Name.." "..espDialog.Size.X.Offset.."x"..espDialog.Size.Y.Offset)
    for _,size in ipairs(sizes) do
        gui.AbsoluteSize=Vector2.new(size[1],size[2])
        tickUI()
        local scale=assert(main:FindFirstChildOfClass("UIScale")).Scale
        local x,y,w,h=rect(main)
        assert(x>=0 and y>=0 and x+w*scale<=size[1] and y+h*scale<=size[2])
        inside(bar)
        inside(gui.PerformanceMeter)
        assert(gui.PerformanceMeter.Position.Y.Offset==bar.Position.Y.Offset+2)
        distinct(gui.PerformanceMeter,bar)
        assert(y>=bar.Position.Y.Offset+bar.Size.Y.Offset)
        for _,button in ipairs(bar:GetChildren()) do
            if wired(button) then
                inside(button)
                for _,other in ipairs(bar:GetChildren()) do
                    if other~=button and wired(other) then distinct(button,other) end
                end
            end
        end
        assert(scale>0 and scale<=1 and w==456 and h>=416 and h<=700)
        trigger(main,"User")
        click(pages[2].TP.Eye)
        local dock=gui.Drawer
        local k=dock:FindFirstChildOfClass("UIScale").Scale
        local dx,dy,dw,dh=rect(dock)
        assert(dx>=-0.01 and dx+dw*k<=size[1]+0.01 and dy+dh*k<=size[2]+0.01)
        local left=main.Position.X.Offset
        assert(math.abs(dx+dw*k-left)<0.01 or math.abs(dx-left-w*k)<0.01)
        click(pages[2]:FindFirstChild("KeyBinding",true))
        tickUI()
        assert(visible(dock.MousePicker) and not visible(dock.Lists_TP))
        local mx,my,mw,mh=rect(dock)
        local factor=dock:FindFirstChildOfClass("UIScale").Scale
        assert(mw==110 and mx>=-0.01 and mx+mw*factor<=size[1]+0.01 and my+mh*factor<=size[2]+0.01)
        distinct(dock.MousePicker.Mouse.M1,dock.MousePicker.Mouse.M2)
        click(pages[2].TP.Eye)
        tickUI()
        assert(visible(dock.Lists_TP) and not getgenv().IsBindingKey and dock.Size.X.Offset==232)
        trigger(main,"Configs")
        assert(not dock.Visible and main:FindFirstChildOfClass("UIScale").Scale==scale)
        assert(not main:FindFirstChild("Sidebar") and visible(main.Header.Title))
        for i,name in ipairs(tabs) do
            verifyPage(i,true)
            local tab=main.Tabs[name]
            assert(tab.Position.X.Scale==(i-1)/5 and tab.Position.Y.Offset==0 and visible(tab.Index))
            if i>1 then distinct(tab,main.Tabs[tabs[i-1]]) end
            inside(tab)
        end
        for _,node in ipairs({main.Header,main.Tabs,main.Pages,main.Filter,main.Minimize,shortcuts}) do inside(node) end
        for _,button in ipairs(expected) do
            if button.Name=="KeyBinding" then
                local target=button.Parent:FindFirstChild("FavoriteTarget")
                if target then distinct(target,button) end
            end
        end
        distinct(main.Header.Version,main.Header.Profile)
        distinct(main.Tabs,main.Pages)
        assert(main.Tabs.Size.X.Offset==-20 and main.Tabs.Configs.Position.X.Scale==0.8)
        distinct(main.MainTopDragBar,main.Tabs)
        distinct(main.MainTopDragBar,main.Filter)
        distinct(main.Filter,main.Minimize)
        distinct(main.Filter,main.Pages)
        for _,dialog in ipairs(dialogs) do
            inside(dialog)
            assert(dialog.Size.X.Offset==(dialog==espDialog and 320 or 414),dialog.Name)
        end
        for _,slider in ipairs(sliders) do
            inside(slider)
            inside(slider.Rail)
            assert(slider.Size.Y.Offset>=24,"Faixa de arraste estreita")
        end
        for _,node in ipairs(expected) do
            if node:IsDescendantOf(gui) and (node:IsDescendantOf(main) or node:FindFirstAncestorOfClass("ScrollingFrame")) then
                local layout=node.Parent:FindFirstChildOfClass("UIListLayout")
                if not layout then
                    inside(node)
                    if wired(node) then
                        for _,other in ipairs(node.Parent:GetChildren()) do
                            if other~=node and wired(other) then distinct(node,other) end
                        end
                    end
                elseif layout.FillDirection==Enum.FillDirection.Horizontal then
                    inside(node.Parent)
                    local used,n=0,0
                    for _,key in ipairs(node.Parent:GetChildren()) do
                        if key:IsA("GuiObject") then used+=dimensions(key); n+=1 end
                    end
                    used+=layout.Padding.Offset*(n-1)
                    assert(used<=dimensions(node.Parent)+0.01,"Teclado fora da linha em "..size[1])
                end
            end
        end
    end
    print("[PASS] Limites geométricos de janelas e controles em "..#sizes.." resoluções")
    gui.AbsoluteSize=Vector2.new(1024,768)
    tickUI()
    local leftGroup=pages[5]["Aparência"]
    local rightGroup=pages[5].Servidores
    local layout=matching(leftGroup,function(o) return o:IsA("UIListLayout") and o.Parent.Parent==leftGroup end)[1]
    local rightY=rightGroup.Position.Y.Offset
    trigger(main,"Configs")
    for _,height in ipairs({1000,36}) do
        layout.AbsoluteContentSize=Vector2.new(320,height)
        assert(rightGroup.Position.Y.Offset==rightY)
        verifyPage(5,true)
        assert(main.Size.Y.Offset==math.floor(768*0.84))
    end
    print("[PASS] Cinco páginas, colunas estáveis e rolagem pela maior altura")
    local scrollers=matching(gui,function(o)
        return o:IsA("ScrollingFrame") and o:FindFirstChildOfClass("UIListLayout")
    end)
    for _,scroller in ipairs(scrollers) do
        local layout=scroller:FindFirstChildOfClass("UIListLayout")
        for _,height in ipairs({1000,36}) do
            layout.AbsoluteContentSize=Vector2.new(210,height)
            local canvas=scroller.CanvasSize.Y.Offset
            assert(canvas>=height and canvas<=height+40,"CanvasSize desatualizado: "..scroller.Name.." "..canvas)
        end
    end
    assert(#scrollers+#pages==23)
    tickUI()
    print("[PASS] Crescimento e redução tardios em "..#scrollers.." áreas de rolagem")
    trigger(main,"User")
    click(pages[2].TP.Eye)
    local team=controls.tpTeam
    assert(team.Get()=="Azul")
    game:GetService("Teams").Azul:Destroy()
    assert(team.Get()=="Nada" and label(team.Frame:FindFirstChildOfClass("TextButton"))=="Nada")
    local target=controls.tpTarget
    local player=MockRoblox.createMockPlayer("Novo",1234)
    local drop=target.Frame:FindFirstChildOfClass("TextButton")
    click(drop)
    trigger(target.Frame,"Novo")
    assert(target.Get()=="Novo")
    Players.PlayerRemoving:Fire(player)
    player:Destroy()
    tickUI()
    assert(target.Get()=="Todos" and label(drop)=="Todos" and not target.Validate("Novo"))
    trigger(main,"Configs")
    trigger(settings,"Salvar ajustes")
    assert(not r.ConfigManager.LastError,r.ConfigManager.LastError)
    print("[PASS] Remoção de opção selecionada e gravação após perder a equipe")
    trigger(main,"Combate")
    click(pages[1]["Aimbot Principal"].Eye)
    local exclusions=controls["lista:Aimbot Principal:Exceção Times"]
    local row=exclusions.Frame
    local dropTeam=find(row,"Selecionar...")
    click(dropTeam)
    assert(#matching(row,function(o) return visible(o) and label(o)=="Sem opções disponíveis" end)==1)
    click(dropTeam)
    local teams={}
    for i=1,30 do
        local entry=Instance.new("Team")
        entry.Name=string.format("Equipe %02d",i)
        entry.Parent=game:GetService("Teams")
        teams[i]=entry
    end
    click(dropTeam)
    local last=find(row,"Equipe 30")
    assert(#matching(last.Parent,wired)==30)
    teams[30]:Destroy()
    click(last)
    assert(#exclusions.Get()==0 and label(dropTeam)=="Selecionar...")
    trigger(row:FindFirstChildOfClass("ScrollingFrame"),"Equipe 29")
    assert(exclusions.Get()[1]=="Equipe 29")
    click(dropTeam)
    teams[29]:Destroy()
    click(dropTeam)
    trigger(row:FindFirstChildOfClass("ScrollingFrame"),"Equipe 29")
    assert(#exclusions.Get()==0)
    click(dropTeam)
    for i=1,28 do teams[i]:Destroy() end
    tickUI()
    print("[PASS] Lista vazia, 30 opções, seleção expirada e última opção válida")
    local search=main.Filter
    local results=main.Results
    search:CaptureFocus()
    assert(visible(results) and not visible(main.Pages) and not visible(main.Tabs) and not visible(results.Empty))
    assert(visible(main.Header.Title) and visible(main.Header.Profile))
    search.Text="  hITbox "
    assert(visible(results.Hitbox) and results.Hitbox.Origin.Text=="Combate")
    search.Text="excecao"
    assert(visible(results.AutoShot) and visible(results["Aimbot Principal"]) and not results:FindFirstChild("Hitbox"))
    search.Text="FOV"
    assert(visible(results["Aimbot Principal"]))
    for query,expected in pairs({tp={"TP","User"},aimbot={"Aimbot Principal","Combate"},["aim assist"]={"Aimbot Principal","Combate"},["auto shot"]={"AutoShot","Combate"},
        renascer={"Personagem","Local"},antiafk={"Anti-AFK","Local"},["visual radar"]={"Minimapa (Radar)","Visual"},
        fling={"Fling","User"},["anti-fling"]={"Fling","User"},
        ["configS aparencia"]={"Aparência","Configs"},["velocidade shift"]={"Voo","User"}}) do
        search.Text=query
        local hit=assert(results:FindFirstChild(expected[1]),query)
        assert(visible(hit) and hit.Origin.Text==expected[2],query)
    end
    search.Text="renascre"
    assert(visible(results.Personagem) and results.Personagem.Origin.Text=="Local")
    search.Text="gerenciamnto"
    assert(visible(results.Gerenciamento))
    search.Text="Gerenciamento"
    local group=results.Gerenciamento
    assert(find(group,"Salvar ajustes") and find(group,"Carregar ajustes"))
    search.Text="salvar ajustes"
    assert(visible(find(group,"Salvar ajustes")))
    assert(#matching(group,function(o) return visible(o) and label(o)=="Carregar ajustes" end)==0)
    search.Text="[%"
    assert(visible(results.Empty))
    trigger(results.Empty,"Limpar busca")
    assert(search:IsFocused() and search.Text=="" and not results.Empty.Visible)
    search:ReleaseFocus()
    assert(visibleGroups()==3 and visible(pages[1]))
    search.Text="tp"
    click(results.TP.Eye)
    tickUI()
    assert(visible(gui.Drawer.Lists_TP))
    search.Text="efeitos decorativos"
    assert(not gui.Drawer.Visible and visible(deco.Frame))
    local oldDecorations=deco.Get()
    trigger(deco.Frame,"")
    click(main.ExitSearch)
    assert(deco.Get()~=oldDecorations and settings.Desempenho and not results:FindFirstChild("Desempenho"))
    deco.Set(oldDecorations)
    search.Text="tp"
    click(main.ExitSearch)
    assert(visible(pages[1]) and visible(main.Tabs) and pages[2].TP and not results.Visible)
    trigger(main,"Configs")
    assert(search.Text=="" and not results.Empty.Visible and visibleGroups()==6)
    print("[PASS] Busca global nas cinco páginas, aliases, categorias, controles e restauração")
    trigger(main,"Visual")
    local gear=matching(pages[3],function(o) return o:IsA("ImageButton") and wired(o) end)
    click(gear[1])
    click(gear[2])
    local function openDialogs()
        return #matching(gui,function(o) return o.Name:match("^SubHub_") and visible(o) end)
    end
    assert(openDialogs()==1)
    search.Text="inexistente"
    assert(openDialogs()==0 and visible(main.Results.Empty.Clear))
    click(main.Results.Empty.Clear)
    search:ReleaseFocus()
    click(gear[2])
    assert(openDialogs()==1)
    search:CaptureFocus()
    click(main.Minimize)
    assert(visible(bar) and not search:IsFocused() and not visible(main) and openDialogs()==0)
    assert(not gui:FindFirstChild("MobileToggle",true))
    for _=1,5 do
        press("RightShift")
        assert(not visible(main) and visible(bar))
        click(bar.Menu)
        press("RightShift")
        assert(visible(main) and visible(bar))
        click(bar.Menu)
    end
    click(bar.Menu)
    trigger(main,"Configs")
    gear=desktopGear
    print("[PASS] Filtro, foco, minimizar e restaurar pela barra, RightShift sem efeito")
    -- Keep entrances in flight. The default mock completes tweens immediately.
    do
        local service=game:GetService("TweenService")
        local create=service.Create
        local pending={}
        function service:Create(node,info,goal)
            local tween=create(self,node,info,goal)
            if goal.Scale or (goal.Position and node:IsA("ScrollingFrame")) then
                function tween:Play()
                    self.PlaybackState=Enum.PlaybackState.Playing
                    pending[node]=self
                end
            end
            return tween
        end
        local function interrupted(window,open,close)
            local scale=assert(window:FindFirstChildOfClass("UIScale"))
            local initial=scale.Scale
            for _=1,2 do
                open()
                local tween=assert(pending[scale])
                assert(window.Visible and scale.Scale<initial and tween.Properties.Scale==initial)
                assert(tween.PlaybackState==Enum.PlaybackState.Playing)
                close()
                assert(not window.Visible and scale.Scale==initial)
                assert(tween.PlaybackState==Enum.PlaybackState.Cancelled)
            end
        end
        local function toggleMenu() click(bar.Menu) end
        local function toggleFav() click(bar.Favorites) end
        toggleMenu()
        interrupted(main,toggleMenu,toggleMenu)
        interrupted(shortcuts,toggleFav,toggleFav)
        toggleMenu()
        click(gear[1])
        local dialog=matching(gui,function(o) return o.Name:match("^SubHub_") and visible(o) end)[1]
        local function toggleDialog() click(gear[1]) end
        trigger(dialog,"X")
        interrupted(dialog,toggleDialog,function() trigger(dialog,"X") end)
        trigger(main,"Configs")
        local x=pages[1].Position.X.Offset
        trigger(main,"Combate")
        assert(pages[1].Position.X.Offset<x)
        trigger(main,"User")
        assert(pending[pages[1]].PlaybackState==Enum.PlaybackState.Cancelled)
        assert(pages[1].Position.X.Offset==x and pages[2].Position.X.Offset>x)
        service.Create=create
        trigger(main,"Configs")
        assert(pages[2].Position.X.Offset==x)
        toggleMenu()
        toggleMenu()
        print("[PASS] Entradas interrompidas em Menu, Favoritos, subjanela e abas nos dois sentidos")
    end
    local function listeners()
        local counts={}
        for _,signal in ipairs({UserInputService.InputBegan,UserInputService.InputEnded,UserInputService.InputChanged,UserInputService.WindowFocusReleased}) do
            table.insert(counts,tostring(#signal._listeners))
        end
        return table.concat(counts,",")
    end
    local baseline=listeners()
    for cycle=1,20 do
        for _,name in ipairs(tabs) do
            trigger(main,name)
            checkSelection(name)
            search.Text="a"
            assert(visible(results) and visible(results.Gerenciamento))
            search.Text="tp"
            assert(visible(results.TP) and results.TP.Origin.Text=="User")
            search.Text=string.rep("Filtro inexistente ",16)
            assert(visible(main.Results.Empty.Clear))
            click(main.Results.Empty.Clear)
            assert(not main.Results.Empty.Visible and search.Text=="")
            search:ReleaseFocus()
        end
        click(bar.Favorites)
        click(bar.Favorites)
        assert(not visible(shortcuts) and listeners()==baseline)
    end
    print("[PASS] 100 trocas de aba e filtros longos, 20 reaberturas de Favoritos sem acumular eventos globais")
    trigger(settings,"Fechar ShiKopo")
    assert(not r.Alive and not gui.Parent and not audio.Parent)
    for _,obj in ipairs(expected) do
        assert(clicked[obj],"Sem cobertura: "..obj.Name.." "..label(obj))
    end
    local total=0
    for _ in pairs(clicked) do total+=1 end
    print("[PASS] "..#expected.." botões iniciais e "..(total-#expected).." dinâmicos com evento de clique")
    tickUI()
end
runUI(setup)
