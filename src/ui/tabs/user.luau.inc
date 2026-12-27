-- >>> TAB: USER
do
    local User = Win:Tab("User")

    local flightGroup = User:Group("Voo",2)
    local flightKey = Enum.KeyCode.J
    local flightToggle = flightGroup:ToggleKeybind("Fly",false,flightKey,Flight.enable,function(key)
        flightKey = key
    end,function(options)
        local level = options:Slider("Velocidade / Shift",0,100,50,Flight.setLevel,function(value)
            local speed = Flight.speedAt(value)
            return speed.."/"..(speed*2)
        end)
        ConfigManager:Register("flightLevel",level)
    end)
    ConfigManager:Register("flightEnabled",flightToggle)
    Runtime:Connect(UserInputService.InputBegan,function(input,processed)
        if not processed and Runtime:Matches(input,flightKey) and Flight.canReceiveInput() then
            flightToggle.Set(not flightToggle.Get())
        end
    end)

    local protection = User:Group("Proteção",2)
    ConfigManager:Register("antiFlingEnabled",protection:Toggle("Anti-Fling",false,enableAntiFling))

    do
        local fling = User:Group("Fling",2)
        local prompt = "Selecione um jogador"
        local function names(leaving)
            local options = {}
            for _,other in ipairs(Players:GetPlayers()) do
                if other ~= player and other ~= leaving then
                    table.insert(options,other.Name)
                end
            end
            table.sort(options)
            table.insert(options,1,prompt)
            return options
        end
        local target
        local picker = fling:Dropdown("Alvo do Fling",names(),prompt,function(name)
            target = name~=prompt and Players:FindFirstChild(name) or nil
        end)
        Runtime:Connect(Players.PlayerAdded,function() picker:Refresh(names()) end)
        Runtime:Connect(Players.PlayerRemoving,function(other)
            if target == other then picker.Set(prompt) end
            picker:Refresh(names(other))
        end)
        local nextRequest = 0
        fling:Button("Lançar jogador",function()
            if not target or target==player or target.Parent~=Players or not target:IsA("Player") then
                Notify("Fling: selecione outro jogador.")
                return
            end
            local remote = game:GetService("ReplicatedStorage"):FindFirstChild("ShiKopoFling")
            if not remote or not remote:IsA("RemoteEvent") then
                Notify("Fling indisponível. Esta experiência não tem o servidor do ShiKopo.")
                return
            end
            local admin = remote:GetAttribute("AdminUserId")
            if not studioTest and admin~=player.UserId and not (admin==nil and flingPanel) then
                Notify("Fling disponível apenas para o administrador da experiência.")
                return
            end
            local now = os.clock()
            if now<nextRequest then
                Notify("Fling: aguarde dois segundos entre lançamentos.")
                return
            end
            for _,participant in ipairs({player,target}) do
                local character = participant.Character
                local humanoid = character and character:FindFirstChildOfClass("Humanoid")
                local root = character and character:FindFirstChild("HumanoidRootPart")
                if not humanoid or humanoid.Health<=0 or humanoid.Sit or not root or not root:IsA("BasePart") or root.Anchored then
                    Notify("Fling: os dois jogadores precisam estar de pé.")
                    return
                end
            end
            nextRequest = now+2
            remote:FireServer(target)
        end)
    end

    -- >>> SUB-TAB: TP
    local TP = User:Group("TP")

    pcall(function()
        -- >>> CLICK TP PL (Teleporte ao clicar no contorno do jogador na tela)
        local ClickTPPLActive = false
        local ClickTPPLOverlay = nil
        local ClickTPPLConnections = {}
        local ClickTPPLButtonRef = nil

        local function DisableClickTPPL()
            ClickTPPLActive = false
            if ClickTPPLOverlay and ClickTPPLOverlay.Parent then
                ClickTPPLOverlay:Destroy()
                ClickTPPLOverlay = nil
            end
            for _, conn in pairs(ClickTPPLConnections) do
                pcall(function() Runtime:Disconnect(conn) end)
            end
            ClickTPPLConnections = {}
            
            -- Limpar destaques de contorno (Highlight) e nomes
            for _, p in pairs(game:GetService("Players"):GetPlayers()) do
                if p.Character then
                    local hl = p.Character:FindFirstChild("ClickTPPLHighlight")
                    if hl then hl:Destroy() end
                    local nb = p.Character:FindFirstChild("ClickTPPLName")
                    if nb then nb:Destroy() end
                end
            end
            
            if ClickTPPLButtonRef then
                Style.paint(ClickTPPLButtonRef,"BackgroundColor3","Field")
                Style.paint(ClickTPPLButtonRef,"TextColor3","Text")
            end
        end

        Runtime:AddCleanup(DisableClickTPPL)

        local function EnableClickTPPL(btnRef)
            ClickTPPLButtonRef = btnRef
            ClickTPPLActive = true
            
            if btnRef then
                Style.paint(btnRef,"BackgroundColor3","Selected")
                Style.paint(btnRef,"TextColor3","Accent")
            end

            -- 1. Fundo escuro na tela
            local CoreGui = game:GetService("CoreGui")
            local overlayGui = Runtime:Own(Instance.new("ScreenGui"))
            overlayGui.Name = "ClickTPPLScreenOverlay"
            overlayGui.DisplayOrder = 1 -- ZIndex baixo para ficar atrás do ESP e da UI
            overlayGui.ResetOnSpawn = false
            
            local darkFrame = Instance.new("Frame")
            darkFrame.Size = UDim2.new(1, 0, 1, 0)
            darkFrame.BackgroundColor3 = Color3.fromRGB(0, 0, 0)
            darkFrame.BackgroundTransparency = 0.45 -- Tela escura ativada!
            darkFrame.ZIndex = 1
            darkFrame.Parent = overlayGui
            
            overlayGui.Parent = CoreGui
            ClickTPPLOverlay = overlayGui

            -- 2. Ativar contorno (Highlight) brilhante visível através de paredes (AlwaysOnTop)
            local function ApplyPlayerESP(p)
                if p == game:GetService("Players").LocalPlayer then return end
                if not p.Character then return end

                local teamColor = TeamManager.GetPlayerColor(p)

                if not p.Character:FindFirstChild("ClickTPPLHighlight") then
                    local hl = Instance.new("Highlight")
                    hl.Name = "ClickTPPLHighlight"
                    hl.Adornee = p.Character
                    hl.FillColor = teamColor
                    hl.FillTransparency = 0.3 -- Mais forte e brilhante!
                    hl.OutlineColor = teamColor
                    hl.OutlineTransparency = 0
                    hl.DepthMode = Enum.HighlightDepthMode.AlwaysOnTop -- Funciona ATRAVÉS DAS PAREDES!
                    hl.Parent = p.Character
                end

                -- Se o ESP de nomes nativo já estiver ligado, NÃO exibe o nome do Click TP PL para não duplicar!
                local isMainESPNamesOn = (getgenv().ESPEnabled or (ESPCore and ESPCore:IsEnabled())) and getgenv().ESPNames

                if not isMainESPNamesOn then
                    if not p.Character:FindFirstChild("ClickTPPLName") then
                        local head = p.Character:FindFirstChild("Head") or p.Character.PrimaryPart
                        if head then
                            local bGui = Instance.new("BillboardGui")
                            bGui.Name = "ClickTPPLName"
                            bGui.Adornee = head
                            bGui.Size = UDim2.new(0, 180, 0, 30)
                            bGui.StudsOffset = Vector3.new(0, 2.8, 0)
                            bGui.AlwaysOnTop = true -- Visível através das paredes!
                            
                            local text = Instance.new("TextLabel")
                            text.Size = UDim2.new(1, 0, 1, 0)
                            text.BackgroundTransparency = 1
                            text.Font = Style.Font.Title
                            text.TextSize = Style.Size.Control
                            text.TextColor3 = teamColor
                            text.TextStrokeTransparency = 0
                            text.TextStrokeColor3 = Color3.fromRGB(0, 0, 0)
                            text.Text = (p.DisplayName or p.Name)
                            text.Parent = bGui
                            bGui.Parent = p.Character
                        end
                    end
                else
                    -- Se o ESP principal de nomes estiver ligado, remove qualquer nome do Click TP PL para não ter nomes duplicados
                    local existingName = p.Character:FindFirstChild("ClickTPPLName")
                    if existingName then existingName:Destroy() end
                end
            end

            local function watch(p)
                if p==player then return end
                Runtime:Try("destaque TP",ApplyPlayerESP,p)
                table.insert(ClickTPPLConnections,Runtime:Connect(p.CharacterAdded,function()
                    Runtime:Delay(0.2,function() if ClickTPPLActive then Runtime:Try("destaque TP",ApplyPlayerESP,p) end end)
                end))
            end
            for _,p in ipairs(Runtime:GetPlayers()) do watch(p) end
            table.insert(ClickTPPLConnections,Runtime:Connect(Players.PlayerAdded,watch))

            -- 3. Ao clicar em um jogador (mesmo ATRÁS DE PAREDES), dá TP e respeita a Posição configurada (Em Cima, Atrás, Dentro)!
            local UIS = game:GetService("UserInputService")
            local LocalPlayer = game:GetService("Players").LocalPlayer

            local connClick = Runtime:Connect(UIS.InputBegan, function(input, gpe)
                if not ClickTPPLActive then return end
                if input.UserInputType == Enum.UserInputType.MouseButton1 then
                    local mousePos = UIS:GetMouseLocation()
                    local camera = workspace.CurrentCamera
                    if not camera then return end

                    -- Raycast da câmera ou busca em 2D na tela pelo jogador sob o cursor
                    local targetPlayer = nil
                    local closestScreenDist = 50 -- Raio de tolerância em pixels no clique da tela

                    for _, p in pairs(game:GetService("Players"):GetPlayers()) do
                        if p ~= LocalPlayer and p.Character then
                            local hrp = p.Character:FindFirstChild("HumanoidRootPart")
                            local head = p.Character:FindFirstChild("Head")
                            local hum=p.Character:FindFirstChildOfClass("Humanoid")
                            if hrp and head and hum and hum.Health>0 then
                                local screenPos, onScreen = camera:WorldToViewportPoint(hrp.Position)
                                if onScreen then
                                    local dist2D = (Vector2.new(screenPos.X, screenPos.Y) - Vector2.new(mousePos.X, mousePos.Y)).Magnitude
                                    if dist2D < closestScreenDist then
                                        closestScreenDist = dist2D
                                        targetPlayer = p
                                    end
                                end
                            end
                        end
                    end

                    if targetPlayer and targetPlayer.Character and targetPlayer.Character:FindFirstChild("HumanoidRootPart") then
                        local myChar = LocalPlayer.Character
                        if myChar and myChar:FindFirstChild("HumanoidRootPart") then
                            local targetHRP = targetPlayer.Character.HumanoidRootPart
                            
                            -- Respeitar a configuração de posição do TP ("Em Cima", "Atrás", "Dentro")
                            local posMode = (KillAuraCore and KillAuraCore.GetPositionMode and KillAuraCore:GetPositionMode()) or "Em Cima"
                            local targetCFrame = targetHRP.CFrame

                            if posMode == "Atrás" then
                                targetCFrame = targetHRP.CFrame * CFrame.new(0, 0, 4)
                            elseif posMode == "Dentro" then
                                targetCFrame = targetHRP.CFrame
                            else -- "Em Cima" (Padrão)
                                targetCFrame = targetHRP.CFrame * CFrame.new(0, 4.5, 0)
                            end

                            myChar:SetPrimaryPartCFrame(targetCFrame)
                            
                            game:GetService("StarterGui"):SetCore("SendNotification", {
                                Title = "ShiKopo",
                                Text = "Teleportado para: " .. (targetPlayer.DisplayName or targetPlayer.Name) .. " (" .. posMode .. ")",
                                Duration = 2.5
                            })

                            -- Auto desativa o sistema e restaura a tela!
                            DisableClickTPPL()
                        end
                    end
                end
            end)
            table.insert(ClickTPPLConnections, connClick)
        end

        local function ToggleClickTPPL(btnRef)
            if ClickTPPLActive then
                DisableClickTPPL()
            else
                EnableClickTPPL(btnRef)
            end
        end

        -- Os seletores de destino pertencem à extensão de TP.
        local killAuraToggle = TP:Toggle("Tp player", (KillAuraCore and KillAuraCore.IsEnabled and KillAuraCore:IsEnabled()) or false, function(v)
            if KillAuraCore then KillAuraCore:SetEnabled(v) end
        end, nil, "Click TP", function()
            if KillAuraCore and KillAuraCore.TeleportOnce then
                local res = KillAuraCore:TeleportOnce()
                if res then
                    game:GetService("StarterGui"):SetCore("SendNotification", {Title="ShiKopo", Text="Teleportado para: " .. (res.DisplayName or res.Name), Duration=2})
                else
                    game:GetService("StarterGui"):SetCore("SendNotification", {Title="ShiKopo", Text="Nenhum alvo encontrado para TP!", Duration=2})
                end
            end
        end, "Click TP PL", ToggleClickTPPL)
        ConfigManager:Register("killAuraEnabled", killAuraToggle)
    
        local function GetPlayersList(leaving)
            local list = {"Todos", "Amigos"}
            for _, p in pairs(game:GetService("Players"):GetPlayers()) do
                if p ~= leaving and p ~= game:GetService("Players").LocalPlayer then
                    table.insert(list, p.Name)
                end
            end
            return list
        end
    
        local destination = TP:Lists("Destino")
        local TargetDrop = destination:Dropdown("Alvo", GetPlayersList(), "Todos", function(val)
            if KillAuraCore then KillAuraCore:SetTargetMode(val) end
        end)
    
        Runtime:Connect(game:GetService("Players").PlayerAdded, function() pcall(function() TargetDrop:Refresh(GetPlayersList()) end) end)
        Runtime:Connect(game:GetService("Players").PlayerRemoving, function(leaving) TargetDrop:Refresh(GetPlayersList(leaving)) end)
    
        local function GetTeamsList()
            local list = {"Nada"}
            pcall(function()
                for _, t in pairs(game:GetService("Teams"):GetTeams()) do
                    table.insert(list, t.Name)
                end
            end)
            return list
        end
    
        ConfigManager:Register("tpTarget",TargetDrop)
        local TeamDrop = destination:Dropdown("TP Time", GetTeamsList(), "Nada", function(val)
            if KillAuraCore then KillAuraCore:SetTeamTarget(val) end
        end)
    
        ConfigManager:Register("tpTeam",TeamDrop)
        local posDrop = destination:Dropdown("Posição do TP", {"Em Cima", "Atrás", "Dentro"}, (KillAuraCore and KillAuraCore:GetPositionMode()) or "Em Cima", function(val)
            if KillAuraCore then KillAuraCore:SetPositionMode(val) end
        end)
        ConfigManager:Register("tpPositionMode", posDrop)
        Runtime:Connect(game:GetService("Teams").ChildAdded, function() pcall(function() TeamDrop:Refresh(GetTeamsList()) end) end)
        Runtime:Connect(game:GetService("Teams").ChildRemoved, function() pcall(function() TeamDrop:Refresh(GetTeamsList()) end) end)

        -- >>> TP CLICK MOD (Teleporte ao Segurar Tecla + Clique M1)
        local tpClickEnabled = false
        local tpClickKey = Enum.KeyCode.E

        local tpClickToggle = TP:ToggleKeybind("TP Click", false, Enum.KeyCode.E, function(v)
            tpClickEnabled = v
        end, function(k)
            tpClickKey = k
        end)
        ConfigManager:Register("tpClickEnabled", tpClickToggle)

        local UIS = game:GetService("UserInputService")
        local Players = game:GetService("Players")

        Runtime:Connect(UIS.InputBegan, function(input, gameProcessed)
            if gameProcessed then return end
            if not tpClickEnabled then return end

            if input.UserInputType == Enum.UserInputType.MouseButton1 then
                if Runtime:KeyDown(tpClickKey) then
                    local player = Players.LocalPlayer
                    if player and player.Character then
                        local mouse = player:GetMouse()
                        if mouse and mouse.Hit then
                            local hrp = player.Character:FindFirstChild("HumanoidRootPart")
                            if hrp then
                                local targetPos = mouse.Hit.Position + Vector3.new(0, 3.5, 0)
                                player.Character:SetPrimaryPartCFrame(CFrame.new(targetPos))
                            end
                        end
                    end
                end
            end
        end)
    end)
end -- End User Block

