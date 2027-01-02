    function desk.mountPlayers(bar,tool)
        local frame = panel(ScreenGui,"PlayerPanel",Themes.Background,12)
        frame.Visible = false
        local compactScale = 0.88
        local header = label(frame,"Header","Jogadores",Style.Size.Control,Themes.Text)
        header.Position = UDim2.fromOffset(14,0)
        header.Size = UDim2.fromOffset(206,40)
        header.Active = true
        MakeDraggable(header,frame)
        local scale = frame:FindFirstChildOfClass("UIScale")
        local preview = createAvatarPreview(frame)
        local selected,watching,camera,original,subject
        function desk.layoutPlayers()
            settle(frame)
            local w,h = viewport()
            local width = selected and 626 or 432
            frame.Size = UDim2.fromOffset(width,284)
            local fit = math.min(compactScale,(w-12)/width,(h-desk.top-6)/284)
            scale.Scale = math.max(0.01,fit)
            if desk.moved[frame] then
                contain(frame,frame.Position.X.Offset,frame.Position.Y.Offset)
            else
                contain(frame,math.floor(bar.Position.X.Offset+(bar.Size.X.Offset-432*scale.Scale)/2),desk.top)
            end
        end
        local function button(parent,name,text,x,y,width)
            local b = Instance.new("TextButton")
            b.Name,b.Text = name,text
            b.Font,b.TextSize = Style.Font.Control,Style.Size.Control
            b.Position,b.Size = UDim2.fromOffset(x,y),UDim2.fromOffset(width,32)
            b.BorderSizePixel = 0
            b.BackgroundColor3,b.TextColor3 = Themes.Element,Themes.Text
            b.TextTruncate = Enum.TextTruncate.AtEnd
            b.Parent = parent
            Instance.new("UICorner",b).CornerRadius = UDim.new(0,7)
            return b
        end
        local close = button(frame,"Close","×",394,4,32)
        local search = Instance.new("TextBox")
        search.Name,search.PlaceholderText,search.Text = "Search","Buscar jogador",""
        search.Position,search.Size = UDim2.fromOffset(233,7),UDim2.fromOffset(153,26)
        search.BackgroundColor3,search.BorderSizePixel = Themes.Element,0
        search.TextColor3,search.PlaceholderColor3 = Themes.Text,Themes.TextDim
        search.Font,search.TextSize,search.ClearTextOnFocus = Style.Font.Body,Style.Size.Control,false
        search.Parent = frame
        Instance.new("UICorner",search).CornerRadius = UDim.new(0,7)
        local list = Instance.new("ScrollingFrame")
        list.Name = "Roster"
        list.Position,list.Size = UDim2.fromOffset(10,42),UDim2.fromOffset(412,140)
        list.BackgroundTransparency,list.BorderSizePixel,list.ScrollBarThickness = 1,0,4
        list.CanvasPosition = Vector2.new(0,0)
        list.ScrollingDirection = Enum.ScrollingDirection.Y
        Style.paint(list,"ScrollBarImageColor3","Accent")
        list.Parent = frame
        local card = panel(frame,"Details",Themes.Sidebar,9)
        card.Position,card.Size = UDim2.fromOffset(10,192),UDim2.fromOffset(412,82)
        local function text(name,value,x,y,w,h,size,color)
            local item = label(card,name,value,size,color)
            item.Position,item.Size = UDim2.fromOffset(x,y),UDim2.fromOffset(w,h)
            return item
        end
        local title = text("Display","Selecione alguém",80,9,180,19,15,Themes.Text)
        local account = text("Account","",80,28,180,17,Style.Size.Control,Themes.TextDim)
        account.Font = Style.Font.Body
        local status = text("Status","",80,50,64,20,Style.Size.Detail,Themes.Text)
        status.TextXAlignment,status.BackgroundTransparency = Enum.TextXAlignment.Center,0
        Instance.new("UICorner",status).CornerRadius = UDim.new(0,6)
        local function portrait(parent,x,y,size)
            local image = Instance.new("ImageLabel")
            image.Name,image.Image = "Portrait",""
            image.Position,image.Size = UDim2.fromOffset(x,y),UDim2.fromOffset(size,size)
            image.BackgroundColor3,image.BorderSizePixel = Themes.Field,0
            image.Parent = parent
            Instance.new("UICorner",image).CornerRadius = UDim.new(0,8)
            return image
        end
        local photo = portrait(card,10,10,62)
        local mint,forest = Color3.fromHex("#6EE1BC"),Color3.fromHex("#1B3734")
        local function glyph(parent,kind,color)
            local icon = panel(parent,"Icon",color)
            icon.BackgroundTransparency = 1
            icon.Size,icon.Position = UDim2.fromOffset(20,20),UDim2.new(0.5,-10,0.5,-10)
            local function path(points)
                for i=3,#points,2 do
                    local x,y = points[i-2],points[i-1]
                    local dx,dy = points[i]-x,points[i+1]-y
                    local line = panel(icon,"Line",color,1)
                    line.AnchorPoint = Vector2.new(0.5,0.5)
                    line.Position = UDim2.fromOffset(x+dx/2,y+dy/2)
                    line.Size = UDim2.fromOffset(math.sqrt(dx*dx+dy*dy)+1,2)
                    line.Rotation = math.deg(math.atan2(dy,dx))
                end
            end
            if kind=="Watch" then
                path({1,10,5,6,10,4,15,6,19,10,15,14,10,16,5,14,1,10})
                local pupil = panel(icon,"Pupil",color,4)
                pupil.Position,pupil.Size = UDim2.fromOffset(7,7),UDim2.fromOffset(6,6)
            elseif kind=="Ally" then
                path({10,1,18,4,17,12,14,16,10,19,6,16,3,12,2,4,10,1})
                path({6,9,9,12,14,7})
            else
                path({18,18,3,3,6,4})
                path({3,3,4,6})
                path({12,17,17,12})
                path({2,18,17,3,14,4})
                path({17,3,16,6})
                path({3,12,8,17})
            end
            return icon
        end
        local hint = label(frame,"Hint","",Style.Size.Detail,Themes.Text)
        hint.BackgroundColor3,hint.BackgroundTransparency = Themes.Field,0
        hint.TextXAlignment,hint.Visible,hint.ZIndex = Enum.TextXAlignment.Center,false,5
        hint.Size = UDim2.fromOffset(140,24)
        Instance.new("UICorner",hint).CornerRadius = UDim.new(0,6)
        local function help(node,caption,x,y)
            node.MouseEnter:Connect(function()
                local center = x or node.Position.X.Offset+41
                local top = y or node.Position.Y.Offset-list.CanvasPosition.Y+42
                hint.Position = UDim2.fromOffset(math.clamp(center-70,8,284),top>72 and top-27 or top+65)
                hint.Text,hint.Visible = caption(),true
            end)
            node.MouseLeave:Connect(function()
                hint.Visible = false
            end)
        end
        Runtime:Connect(list:GetPropertyChangedSignal("CanvasPosition"),function() hint.Visible=false end)
        local function action(kind,x,color)
            local b = button(card,kind,"",x,21,40)
            b.Size = UDim2.fromOffset(40,40)
            b.AutoButtonColor = false
            glyph(b,kind,color)
            return b
        end
        local watch = action("Watch",268,Themes.Accent)
        local ally = action("Ally",315,mint)
        local enemy = action("Enemy",362,Themes.Danger)
        local waiting = text("Waiting","Aguardando",268,1,134,18,Style.Size.Detail,Themes.TextDim)
        waiting.TextXAlignment = Enum.TextXAlignment.Center
        local teamName = text("Team","",162,50,100,20,Style.Size.Control,Themes.Text)
        local dot = panel(card,"TeamDot",Themes.TextDim,4)
        dot.Position,dot.Size = UDim2.fromOffset(150,56),UDim2.fromOffset(8,8)
        help(teamName,function() return teamName.Text end,221,232)
        local teamEvents = {}
        local function bindTeam()
            for _,connection in ipairs(teamEvents) do Runtime:Disconnect(connection) end
            table.clear(teamEvents)
            local owner = frame.Visible and selected or nil
            local team = owner and not owner.Neutral and owner.Team or nil
            teamName.Visible,dot.Visible = owner~=nil,team~=nil
            teamName.Text = team and team.Name or "Sem time"
            if not owner then return end
            local function listen(node,field)
                table.insert(teamEvents,Runtime:Connect(node:GetPropertyChangedSignal(field),bindTeam))
            end
            listen(owner,"Team")
            listen(owner,"Neutral")
            if team then
                dot.BackgroundColor3 = team.TeamColor and team.TeamColor.Color or Themes.TextDim
                listen(team,"TeamColor")
                listen(team,"Name")
            end
        end
        local function paint(b,on,ink,surface)
            b.BackgroundColor3 = on and ink or surface
            for _,piece in ipairs(b.Icon:GetChildren()) do
                piece.BackgroundColor3 = on and Themes.Background or ink
            end
        end
        -- Personal notes only. Never override the game team or TeamManager.
        local rows,marks = {},Runtime.Marks
        help(watch,function() return watching and "Parar de espectar" or "Espectar" end,298,182)
        help(ally,function() return marks[selected]=="Aliado" and "Voltar a neutro" or "Marcar aliado" end,345,182)
        help(enemy,function() return marks[selected]=="Inimigo" and "Voltar a neutro" or "Marcar inimigo" end,392,182)
        local function humanoid(p)
            return p and p.Character and p.Character:FindFirstChildOfClass("Humanoid")
        end
        local function restore()
            if camera and subject and camera.CameraSubject==subject then
                camera.CameraSubject = original and original.Parent and original or humanoid(player)
            end
            Runtime.SpectatedPlayer = nil
            camera,original,subject = nil,nil,nil
        end
        local function stop()
            Runtime:SetJob("RosterCamera",false)
            watching = false
            restore()
            AimbotCore:SetSpectating(false)
        end
        Runtime:AddCleanup(stop)
        local function follow()
            if camera~=workspace.CurrentCamera then
                restore()
                camera = workspace.CurrentCamera
                original = camera and camera.CameraSubject
            end
            local hum = humanoid(selected)
            if camera and hum and hum.Health>0 then
                if camera.CameraSubject~=hum then camera.CameraSubject = hum end
                subject = hum
                Runtime.SpectatedPlayer = selected
                waiting.Visible = false
            else
                Runtime.SpectatedPlayer = nil
                waiting.Visible = true
            end
        end
        local function badgeFor(row,mark)
            local badge = row:FindFirstChild("Badge")
            if not mark then
                if badge then badge:Destroy() end
                return
            end
            if badge and badge:FindFirstChild(mark) then return end
            if badge then badge:Destroy() end
            badge = panel(row,"Badge",Themes.Background,6)
            badge.Position,badge.Size = UDim2.fromOffset(39,39),UDim2.fromOffset(21,21)
            local friendly = mark=="Aliado"
            local symbol = glyph(badge,friendly and "Ally" or "Enemy",friendly and mint or Themes.Danger)
            symbol.Name = mark
            symbol.AnchorPoint,symbol.Position = Vector2.new(0.5,0.5),UDim2.fromScale(0.5,0.5)
            Instance.new("UIScale",symbol).Scale = 0.72
        end
        local function refresh()
            hint.Visible = false
            local enabled = selected~=nil and selected~=player
            watch.Visible,ally.Visible,enemy.Visible = enabled,enabled,enabled
            local mark = marks[selected]
            title.Text = selected and selected.DisplayName or "Selecione um jogador"
            title.Position = selected and UDim2.fromOffset(80,9) or UDim2.fromOffset(16,31)
            account.Text = selected and "@"..selected.Name or ""
            photo.Visible,status.Visible = selected~=nil,selected~=nil
            photo.Image = selected and rows[selected].Portrait.Image or ""
            status.Text = enabled and (mark or "Neutro") or selected and "Você" or ""
            status.TextColor3 = mark=="Aliado" and mint or mark=="Inimigo" and Themes.Danger or Themes.TextDim
            status.BackgroundColor3 = mark=="Aliado" and forest or mark=="Inimigo" and Themes.DangerSurface or Themes.Field
            if not watching then waiting.Visible=false end
            paint(watch,watching,Themes.Accent,Themes.Selected)
            paint(ally,mark=="Aliado",mint,forest)
            paint(enemy,mark=="Inimigo",Themes.Danger,Themes.DangerSurface)
            for p,row in pairs(rows) do
                row.Ring.Enabled = p==selected
                badgeFor(row,marks[p])
            end
            preview(frame.Visible and selected or nil)
        end
        local function arrange()
            local order = {}
            local query = search.Text:lower():gsub("^@","")
            for p,row in pairs(rows) do
                row.Visible = p.Name:lower():find(query,1,true)~=nil or p.DisplayName:lower():find(query,1,true)~=nil
                if row.Visible then table.insert(order,p) end
            end
            table.sort(order,function(a,b) return a.Name:lower()<b.Name:lower() end)
            for i,p in ipairs(order) do
                rows[p].Position = UDim2.fromOffset(3+68*((i-1)%6),3+72*math.floor((i-1)/6))
            end
            list.CanvasSize = UDim2.fromOffset(0,math.max(0,math.ceil(#order/6)*72-4))
            header.Text = "Jogadores  ·  "..#order
            refresh()
        end
        Runtime:Connect(search:GetPropertyChangedSignal("Text"),function()
            list.CanvasPosition = Vector2.new(0,0)
            arrange()
        end)
        local function add(p)
            if rows[p] then return end
            local row = button(list,"User"..p.UserId,"",0,0,62)
            row.Size = UDim2.fromOffset(62,62)
            row.AutoButtonColor = false
            local image = portrait(row,0,0,62)
            image.Image = "rbxthumb://type=AvatarHeadShot&id="..p.UserId.."&w=150&h=150"
            local ring = Instance.new("UIStroke")
            ring.Name,ring.Thickness,ring.Enabled = "Ring",2,false
            ring.ApplyStrokeMode = Enum.ApplyStrokeMode.Border
            Style.paint(ring,"Color","Accent")
            ring.Parent = row
            local fallback = label(row,"Fallback",p.Name:sub(1,2):upper(),16,Themes.TextDim)
            fallback.Size,fallback.TextXAlignment = UDim2.fromScale(1,1),Enum.TextXAlignment.Center
            fallback.Visible = not image.IsLoaded
            image:GetPropertyChangedSignal("IsLoaded"):Connect(function()
                fallback.Visible = not image.IsLoaded
            end)
            rows[p] = row
            help(row,function() return "@"..p.Name end)
            row.MouseButton1Click:Connect(function()
                if not rows[p] then return end
                if selected~=p then stop() end
                local expand = not selected
                selected = p
                bindTeam()
                if expand then desk.layoutPlayers() end
                refresh()
            end)
        end
        bindTeam()
        for _,p in ipairs(Players:GetPlayers()) do add(p) end
        arrange()
        Runtime:Connect(Players.PlayerAdded,function(p) add(p) arrange() end)
        Runtime:Connect(Players.PlayerRemoving,function(p)
            if selected==p then
                stop()
                selected = nil
                bindTeam()
                desk.layoutPlayers()
            end
            if rows[p] then rows[p]:Destroy() end
            rows[p] = nil
            Runtime:SetMark(p,nil)
            arrange()
        end)
        Runtime:Connect(watch.MouseButton1Click,function()
            if watching then
                stop()
            elseif selected and selected~=player then
                watching = true
                AimbotCore:SetSpectating(true)
                follow()
                Runtime:SetJob("RosterCamera",true,RunService.Heartbeat,0.2,follow)
            end
            refresh()
        end)
        for _,b in ipairs({ally,enemy}) do
            local role = b==ally and "Aliado" or "Inimigo"
            Runtime:Connect(b.MouseButton1Click,function()
                if not selected or selected==player then return end
                Runtime:SetMark(selected,marks[selected]~=role and role or nil)
                refresh()
            end)
        end
        local update = tool("Players","Jogadores",97,function()
            if not frame.Visible then desk.layoutPlayers() end
            frame.Visible = not frame.Visible
        end,function() return frame.Visible end)
        Runtime:Connect(close.MouseButton1Click,function() frame.Visible=false end)
        Runtime:Connect(frame:GetPropertyChangedSignal("Visible"),function()
            if not frame.Visible then stop() end
            bindTeam()
            refresh()
            update()
        end)
    end
