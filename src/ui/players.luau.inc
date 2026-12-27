    function desk.mountPlayers(bar,tool)
        local frame = panel(ScreenGui,"PlayerPanel",Themes.Background,12)
        frame.Visible = false
        local header = label(frame,"Header","Jogadores",Style.Size.Body,Themes.Text)
        header.Position = UDim2.fromOffset(14,0)
        header.Size = UDim2.new(1,-56,0,40)
        header.Active = true
        MakeDraggable(header,frame)
        local scale = frame:FindFirstChildOfClass("UIScale")
        function desk.layoutPlayers()
            settle(frame)
            local w,h = viewport()
            frame.Size = UDim2.fromOffset(432,284)
            local fit = math.min(1,(w-12)/432,(h-desk.top-6)/284)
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
            b.Font,b.TextSize = Style.Font.Control,Style.Size.Body
            b.Position,b.Size = UDim2.fromOffset(x,y),UDim2.fromOffset(width,32)
            b.BorderSizePixel = 0
            b.BackgroundColor3,b.TextColor3 = Themes.Element,Themes.Text
            b.TextTruncate = Enum.TextTruncate.AtEnd
            b.Parent = parent
            Instance.new("UICorner",b).CornerRadius = UDim.new(0,7)
            return b
        end
        local close = button(frame,"Close","×",394,4,32)
        local list = Instance.new("ScrollingFrame")
        list.Name = "Roster"
        list.Position,list.Size = UDim2.fromOffset(10,42),UDim2.fromOffset(202,230)
        list.BackgroundTransparency,list.BorderSizePixel,list.ScrollBarThickness = 1,0,4
        list.ScrollBarImageColor3 = Themes.Accent
        list.Parent = frame
        local card = panel(frame,"Details",Themes.Sidebar,9)
        card.Position,card.Size = UDim2.fromOffset(220,42),UDim2.fromOffset(202,230)
        local title = label(card,"Display","Selecione alguém",Style.Size.Body,Themes.Text)
        title.Position,title.Size = UDim2.fromOffset(12,10),UDim2.fromOffset(178,22)
        local account = label(card,"Account","",Style.Size.Caption,Themes.TextDim)
        account.Position,account.Size = UDim2.fromOffset(12,32),UDim2.fromOffset(178,20)
        local status = label(card,"Status","",Style.Size.Caption,Themes.Accent)
        status.Position,status.Size = UDim2.fromOffset(12,54),UDim2.fromOffset(178,20)
        local watch = button(card,"Watch","Espectar",12,86,178)
        local ally = button(card,"Ally","Aliado",12,132,178)
        local enemy = button(card,"Enemy","Inimigo",12,172,178)
        -- Personal notes only. Never override the game team or TeamManager.
        local rows,marks = {},Runtime.Marks
        local selected,watching,camera,original,subject
        local function humanoid(p)
            return p and p.Character and p.Character:FindFirstChildOfClass("Humanoid")
        end
        local function restore()
            if camera and subject and camera.CameraSubject==subject then
                camera.CameraSubject = original and original.Parent and original or humanoid(player)
            end
            camera,original,subject = nil,nil,nil
        end
        local function stop()
            Runtime:SetJob("RosterCamera",false)
            watching = false
            restore()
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
                watch.Text = "Parar de espectar"
            else
                watch.Text = "Parar (aguardando)"
            end
        end
        local function highlight(b,on)
            Style.paint(b,"BackgroundColor3",on and "Selected" or "Element")
            Style.paint(b,"TextColor3",on and "Accent" or "Text")
        end
        local function refresh()
            local enabled = selected~=nil and selected~=player
            watch.Visible,ally.Visible,enemy.Visible = enabled,enabled,enabled
            title.Text = selected and selected.DisplayName or "Selecione alguém"
            account.Text = selected and "@"..selected.Name or ""
            status.Text = enabled and (marks[selected] or "Neutro") or selected and "Você" or ""
            if not watching then watch.Text = "Espectar" end
            highlight(watch,watching)
            highlight(ally,marks[selected]=="Aliado")
            highlight(enemy,marks[selected]=="Inimigo")
            for p,row in pairs(rows) do
                row.Text = (p==player and "Você · " or marks[p] and marks[p].." · " or "").."@"..p.Name
                highlight(row,p==selected)
            end
        end
        local function arrange()
            local order = {}
            for p in pairs(rows) do table.insert(order,p) end
            table.sort(order,function(a,b) return a.Name:lower()<b.Name:lower() end)
            for i,p in ipairs(order) do rows[p].Position = UDim2.fromOffset(0,(i-1)*37) end
            list.CanvasSize = UDim2.fromOffset(0,#order*37)
            header.Text = "Jogadores  ·  "..#order
            refresh()
        end
        local function add(p)
            if rows[p] then return end
            local row = button(list,"User"..p.UserId,"",0,0,194)
            rows[p] = row
            -- Destroying the row disconnects its own click listener.
            row.MouseButton1Click:Connect(function()
                if selected~=p then stop() end
                selected = p
                refresh()
            end)
        end
        for _,p in ipairs(Players:GetPlayers()) do add(p) end
        arrange()
        Runtime:Connect(Players.PlayerAdded,function(p) add(p) arrange() end)
        Runtime:Connect(Players.PlayerRemoving,function(p)
            if selected==p then stop() selected=nil end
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
                follow()
                Runtime:SetJob("RosterCamera",true,RunService.Heartbeat,0.2,follow)
            end
            refresh()
        end)
        for _,b in ipairs({ally,enemy}) do
            Runtime:Connect(b.MouseButton1Click,function()
                if not selected or selected==player then return end
                Runtime:SetMark(selected,marks[selected]~=b.Text and b.Text or nil)
                refresh()
            end)
        end
        local update = tool("Players","Jogadores",97,function()
            if not frame.Visible then desk.layoutPlayers() end
            frame.Visible = not frame.Visible
        end,function() return frame.Visible end)
        Runtime:Connect(close.MouseButton1Click,function() frame.Visible=false end)
        Runtime:Connect(frame:GetPropertyChangedSignal("Visible"),function()
            if not frame.Visible then stop() refresh() end
            update()
        end)
    end
