-- [6] MINIMAP CORE (Radar Arrastável Otimizado & Elevação Multi-Andar)
local MinimapCore = (function()
    local RunService = game:GetService("RunService")
    local Players = game:GetService("Players")
    local LocalPlayer = Players.LocalPlayer
    local CoreGui = game:GetService("CoreGui")

    local Minimap = {}
    local isEnabled = false
    local isRound = true
    local isLocked = false
    local isTerrainEnabled = false
    local mapSize = 150
    local mapZoom = 250
    local mapRender = 500 -- Raio de renderização de estruturas (chunks)

    local container = nil
    local mapFrame = nil
    local mapCorner = nil
    local centerBlip = nil
    local blips = {} -- { [Player] = Frame com TextLabel ElevIndicator }
    -- Arquitetura Zero-Flicker: Cache de Sólidos e Object Pool de Frames
    local cachedMapParts = {} -- Array de estruturas {part, pos, size, right}
    local framePool = {} -- Array de UI Frames reutilizáveis
    local activeFrameCount = 0
    local isScanningMap = false
    local mapGeneration=0
    local lastScanTime = 0
    local lastScanPos = Vector3.new(0, 0, 0) -- Posição da última varredura

    local dragging = false
    local dragInput = nil
    local dragStart = nil
    local startPos = nil

    -- Obter UI Frame do Object Pool sem instanciar/destruir (0% GC Leak / Zero Lag)
    local function getPooledFrame()
        activeFrameCount = activeFrameCount + 1
        local frame = framePool[activeFrameCount]
        if not frame then
            frame = Instance.new("Frame")
            frame.BackgroundColor3 = Color3.fromRGB(90, 90, 95)
            frame.BackgroundTransparency = 0.5
            frame.BorderSizePixel = 1
            frame.BorderColor3 = Color3.fromRGB(40, 40, 45)
            frame.ZIndex = 1
            frame.Parent = mapFrame
            table.insert(framePool, frame)
        end
        return frame
    end

    -- Esconder frames excedentes no pool ao final do frame
    local function cleanUnusedFrames()
        while #framePool>Runtime.MaxMapParts do Runtime:Release(table.remove(framePool)) end
        for i = activeFrameCount + 1, #framePool do
            framePool[i].Visible = false
        end
    end

    -- Classificação inteligente de estrutura vs. decoração
    -- Retorna true apenas para partes que são paredes, chão, teto, obstáculos grandes
    local IGNORE_CLASSNAMES = {
        MeshPart = true, -- Geralmente modelos detalhados (roupas, objetos 3D)
        UnionOperation = true, -- CSG unions (decoração complexa, não confiável como estrutura)
    }
    local STRUCTURE_NAMES = {
        wall = true, parede = true, floor = true, chao = true, piso = true,
        ceiling = true, teto = true, roof = true, telhado = true,
        base = true, ground = true, platform = true, plataforma = true,
        barrier = true, barreira = true, door = true, porta = true,
        stair = true, escada = true, ramp = true, rampa = true,
    }

    local function isStructuralPart(part)
        -- Ignorar personagens, ferramentas, acessórios, hats
        local parent = part.Parent
        if not parent then return false end
        if parent:FindFirstChild("Humanoid") then return false end
        if parent:IsA("Accessory") or parent:IsA("Tool") or parent:IsA("Hat") then return false end
        -- Ignorar partes dentro de modelos de personagens (checagem 2 níveis)
        local grandparent = parent.Parent
        if grandparent then
            if grandparent:FindFirstChild("Humanoid") then return false end
            if grandparent:IsA("Accessory") or grandparent:IsA("Tool") or grandparent:IsA("Hat") then return false end
        end

        -- Invisíveis intangíveis
        if part.Transparency >= 1 and not part.CanCollide then return false end

        -- Tamanho mínimo: pelo menos 2 studs em X ou Z, e 0.5 de altura
        local sx, sy, sz = part.Size.X, part.Size.Y, part.Size.Z
        if (sx < 2 and sz < 2) then return false end
        if sy < 0.5 then return false end
        -- Tamanho máximo: evitar terreno gigante
        if sx > 2048 or sz > 2048 then return false end

        -- MeshParts geralmente são modelos detalhados EXCETO se forem grandes (paredes modulares)
        -- Peças pequenas de MeshPart/Union são quase sempre decoração
        if IGNORE_CLASSNAMES[part.ClassName] then
            local footprint = sx * sz
            -- Só aceita MeshParts/Unions grandes (>= 16 studs² de footprint = parede real)
            if footprint < 16 then return false end
        end

        -- Nome heurístico: se o nome parece estrutural, aceitar sempre
        local lowerName = string.lower(part.Name)
        for keyword, _ in pairs(STRUCTURE_NAMES) do
            if string.find(lowerName, keyword) then return true end
        end

        -- Peça ancorada com colisão e tamanho razoável = provavelmente estrutura
        if part.CanCollide then return true end

        -- Peça ancorada sem colisão mas grande = provavelmente chão/plataforma visual
        if sx >= 4 or sz >= 4 then return true end

        return false
    end

    -- Varredura de Sólidos do Mapa baseada em Render Distance (estilo Chunks)
    -- Só cacheia parts dentro do raio de render ao redor do jogador
    local function ScanMapTerrain(forcePos)
        if not Runtime.Alive or not isEnabled or not isTerrainEnabled or isScanningMap then return end
        isScanningMap=true
        local token=mapGeneration
        local ok,err=pcall(function()
            local char=LocalPlayer.Character
            local root=char and char:FindFirstChild("HumanoidRootPart")
            local center=forcePos or (root and root.Position)
            if not center then return end
            -- Consulta espacial do motor: não enumerar todos os descendentes do mapa.
            local params=OverlapParams.new()
            params.MaxParts=math.min(2400,Runtime.MaxMapParts*4)
            params.FilterType=Enum.RaycastFilterType.Exclude
            params.FilterDescendantsInstances=char and {char} or {}
            local candidates=workspace:GetPartBoundsInRadius(center,mapRender,params)
            local cache={}
            for i,part in ipairs(candidates) do
                if not Runtime.Alive or not isEnabled or not isTerrainEnabled or token~=mapGeneration then return end
                if part.Parent and part.Anchored and isStructuralPart(part) then
                    table.insert(cache,{part=part,pos=part.Position,size=part.Size,right=part.CFrame.RightVector,
                        distance=(part.Position-center).Magnitude})
                end
                if i%100==0 then task.wait() end
            end
            table.sort(cache,function(a,b) return a.distance<b.distance end)
            while #cache>Runtime.MaxMapParts do table.remove(cache) end
            if Runtime.Alive and isEnabled and isTerrainEnabled and token==mapGeneration then
                cachedMapParts=cache
                lastScanPos=center
            end
        end)
        lastScanTime=token==mapGeneration and os.clock() or (os.clock()-11)
        isScanningMap=false
        if not ok then Runtime:Report("minimapa: consulta espacial",err) end
    end

    -- Inicializa a GUI
    local function initUI()
        if container then return end

        local targetGui = CoreGui:FindFirstChild("ShiKopoGui") or CoreGui:FindFirstChild("RobloxGui")
        if not targetGui then return end

        container = Instance.new("Frame")
        container.Name = "ShiKopoMinimap"
        container.Size = UDim2.new(0, mapSize, 0, mapSize)
        container.Position = UDim2.new(1, -mapSize - 20, 0, 20)
        container.BackgroundTransparency = 1
        container.Active = true
        container.Parent = targetGui

        local successCanvas = pcall(function()
            mapFrame = Instance.new("CanvasGroup")
        end)
        if not successCanvas or not mapFrame then
            mapFrame = Instance.new("Frame")
        end
        mapFrame.Size = UDim2.new(1, 0, 1, 0)
        mapFrame.BackgroundColor3 = Color3.fromRGB(30, 30, 35)
        mapFrame.BackgroundTransparency = 0.3
        mapFrame.BorderSizePixel = 2
        mapFrame.BorderColor3 = Color3.fromRGB(150, 150, 150)
        mapFrame.ClipsDescendants = true
        mapFrame.Parent = container

        mapCorner = Instance.new("UICorner")
        mapCorner.CornerRadius = UDim.new(1, 0)
        mapCorner.Parent = mapFrame

        centerBlip = Instance.new("Frame")
        centerBlip.Size = UDim2.new(0, 6, 0, 6)
        centerBlip.Position = UDim2.new(0.5, -3, 0.5, -3)
        centerBlip.BackgroundColor3 = Color3.fromRGB(255, 255, 255)
        centerBlip.ZIndex = 5
        centerBlip.Parent = mapFrame

        local centerCorner = Instance.new("UICorner")
        centerCorner.CornerRadius = UDim.new(1, 0)
        centerCorner.Parent = centerBlip
        
        -- Campo de visão "cone" simulado
        local dirLine = Instance.new("Frame")
        dirLine.Size = UDim2.new(0, 2, 0, 15)
        dirLine.Position = UDim2.new(0.5, -1, 0.5, -15)
        dirLine.BackgroundColor3 = Color3.fromRGB(255, 255, 255)
        dirLine.BackgroundTransparency = 0.5
        dirLine.BorderSizePixel = 0
        dirLine.ZIndex = 4
        dirLine.Parent = mapFrame

        -- Drag Logic
        Runtime:Connect(container.InputBegan, function(input)
            if isLocked then return end
            if input.UserInputType == Enum.UserInputType.MouseButton1 or input.UserInputType == Enum.UserInputType.Touch then
                dragging = true
                dragStart = input.Position
                startPos = container.Position
                
                Runtime:InputEnd(input,function() dragging=false end)
            end
        end)

        Runtime:Connect(container.InputChanged, function(input)
            if isLocked then return end
            if input.UserInputType == Enum.UserInputType.MouseMovement or input.UserInputType == Enum.UserInputType.Touch then
                dragInput = input
            end
        end)

        -- Listener global para drag suave
        Runtime:Connect(game:GetService("UserInputService").InputChanged, function(input)
            if dragging and not isLocked and (input.UserInputType == Enum.UserInputType.MouseMovement or input.UserInputType == Enum.UserInputType.Touch) then
                dragInput = input
            end
        end)
    end

    local function updateDrag()
        if isLocked then dragging = false return end
        if dragging and dragInput then
            local delta = dragInput.Position - dragStart
            container.Position = UDim2.new(
                startPos.X.Scale, startPos.X.Offset + delta.X,
                startPos.Y.Scale, startPos.Y.Offset + delta.Y
            )
        end
    end

    local function getTeamColor(player)
        if player.TeamColor then return player.TeamColor.Color end
        if player.Team and player.Team.TeamColor then return player.Team.TeamColor.Color end
        
        if player ~= LocalPlayer then
             if LocalPlayer.Team then
                 return Color3.fromRGB(255, 50, 50)
             end
        end
        return Color3.fromRGB(255, 50, 50) 
    end

    local function createBlip(player)
        if blips[player] then return blips[player] end

        local blip = Instance.new("Frame")
        blip.Size = UDim2.new(0, 6, 0, 6)
        blip.BackgroundColor3 = getTeamColor(player)
        blip.BorderSizePixel = 1
        blip.BorderColor3 = Color3.fromRGB(0, 0, 0)
        blip.ZIndex = 3
        
        local corner = Instance.new("UICorner")
        corner.CornerRadius = UDim.new(1, 0)
        corner.Parent = blip

        -- Indicador de Elevação Multi-Andar (Opção B: ▲ / ▼)
        local elevLabel = Instance.new("TextLabel")
        elevLabel.Name = "ElevIndicator"
        elevLabel.Size = UDim2.new(1, 0, 1, 0)
        elevLabel.Position = UDim2.new(0, 0, 0, 0)
        elevLabel.BackgroundTransparency = 1
        elevLabel.Font = Enum.Font.GothamBold
        elevLabel.TextSize = 9
        elevLabel.TextColor3 = Color3.fromRGB(255, 255, 255)
        elevLabel.Text = ""
        elevLabel.ZIndex = 4
        elevLabel.Parent = blip

        blip.Parent = mapFrame
        blips[player] = blip
        return blip
    end

    local function removeBlip(player)
        if blips[player] then
            blips[player]:Destroy()
            blips[player] = nil
        end
    end

    local function updateMap()
        if not isEnabled or not mapFrame then return end
        
        updateDrag()

        local myChar = LocalPlayer.Character
        local myRoot = myChar and (myChar:FindFirstChild("HumanoidRootPart") or myChar:FindFirstChild("Head"))
        if not myRoot then
            for _, blip in pairs(blips) do blip.Visible = false end
            cleanUnusedFrames()
            return
        end

        local myPos = myRoot.Position
        local camera = workspace.CurrentCamera
        if not camera then return end
        local camLook = camera.CFrame.LookVector
        local camLookFlat = Vector3.new(camLook.X, 0, camLook.Z)
        if camLookFlat.Magnitude > 0.001 then
            camLookFlat = camLookFlat.Unit
        else
            camLookFlat = Vector3.new(0, 0, -1)
        end
        local camRight = Vector3.new(-camLookFlat.Z, 0, camLookFlat.X)
        local mapScale = (mapSize / 2) / mapZoom

        -- Re-scan inteligente baseado em render distance:
        -- 1) Cache vazio -> scan imediato
        -- 2) Jogador andou mais de 30% do render -> re-scan incremental
        -- 3) Timeout de 60 segundos como fallback
        if isTerrainEnabled and not isScanningMap and os.clock()-lastScanTime>=1 then
            local moved=(Vector3.new(myPos.X,0,myPos.Z)-Vector3.new(lastScanPos.X,0,lastScanPos.Z)).Magnitude
            if #cachedMapParts==0 or moved>math.max(20,mapRender*0.3) or os.clock()-lastScanTime>10 then
                Runtime:Spawn(ScanMapTerrain)
            end
        end

        -- Renderizar Terreno Instantâneo com Object Pool (ZERO FLICKERING / ZERO APAGÕES)
        activeFrameCount = 0
        if isTerrainEnabled and #cachedMapParts > 0 then
            local maxRadius = mapZoom * 1.15

            for index, data in ipairs(cachedMapParts) do
                if index>Runtime.MaxMapParts then break end
                local part = data.part
                if not part or not part.Parent then continue end

                -- FILTRO 1: Altura do mesmo andar! Apenas o andar do jogador (±7.5 studs)
                local yDiff = math.abs(data.pos.Y - myPos.Y)
                if yDiff > 7.5 then continue end

                -- FILTRO 2: Distância no raio do Zoom atual do minimapa
                local offset = data.pos - myPos
                local relX = offset:Dot(camRight)
                local relZ = offset:Dot(camLookFlat)

                if math.abs(relX) <= maxRadius and math.abs(relZ) <= maxRadius then
                    local frame = getPooledFrame()
                    local uiX = relX * mapScale
                    local uiY = -relZ * mapScale

                    local sx = math.max(2, data.size.X * mapScale)
                    local sy = math.max(2, data.size.Z * mapScale)

                    frame.Size = UDim2.new(0, sx, 0, sy)
                    frame.Position = UDim2.new(0.5, uiX - (sx/2), 0.5, uiY - (sy/2))

                    -- Rotação exata projetada via RightVector da peça
                    local rx = data.right:Dot(camRight)
                    local rz = data.right:Dot(camLookFlat)
                    frame.Rotation = math.deg(math.atan2(-rz, rx))
                    frame.Visible = true
                end
            end
        end
        cleanUnusedFrames()

        -- Renderizar TODOS os Jogadores até a distância total de Zoom
        for _, player in pairs(Runtime:GetPlayers()) do
            if player == LocalPlayer then continue end

            local character = player.Character
            local enemyRoot = character and (character:FindFirstChild("HumanoidRootPart") or character:FindFirstChild("Head"))
            local humanoid = character and character:FindFirstChild("Humanoid")

            if not enemyRoot or not humanoid or humanoid.Health <= 0 then
                if blips[player] then blips[player].Visible = false end
                continue
            end

            local enemyPos = enemyRoot.Position
            local dist = (Vector3.new(enemyPos.X, 0, enemyPos.Z) - Vector3.new(myPos.X, 0, myPos.Z)).Magnitude

            local blip = createBlip(player)
            blip.BackgroundColor3 = getTeamColor(player)

            if dist > mapZoom then
                blip.Visible = false
            else
                blip.Visible = true
                
                local offset = enemyPos - myPos
                local relX = offset:Dot(camRight)
                local relZ = offset:Dot(camLookFlat)

                local uiX = relX * mapScale
                local uiY = -relZ * mapScale

                -- Sistema de Elevação Multi-Andar em Blips (Opção B)
                local yDiff = enemyPos.Y - myPos.Y
                local absY = math.abs(yDiff)
                local elevLabel = blip:FindFirstChild("ElevIndicator")

                -- Deadzone de 8 studs (muro/degrau = mesmo nível)
                if absY <= 8 then
                    blip.Size = UDim2.new(0, 6, 0, 6)
                    blip.Position = UDim2.new(0.5, uiX - 3, 0.5, uiY - 3)
                    if elevLabel then elevLabel.Text = "" end
                else
                    blip.Size = UDim2.new(0, 10, 0, 10)
                    blip.Position = UDim2.new(0.5, uiX - 5, 0.5, uiY - 5)

                    if elevLabel then
                        if yDiff > 8 then
                            if absY > 22 then
                                elevLabel.Text = "▲▲"
                                elevLabel.TextColor3 = Color3.fromRGB(255, 220, 50)
                            else
                                elevLabel.Text = "▲"
                                elevLabel.TextColor3 = Color3.fromRGB(255, 255, 255)
                            end
                        else
                            if absY > 22 then
                                elevLabel.Text = "▼▼"
                                elevLabel.TextColor3 = Color3.fromRGB(100, 200, 255)
                            else
                                elevLabel.Text = "▼"
                                elevLabel.TextColor3 = Color3.fromRGB(200, 200, 200)
                            end
                        end
                    end
                end
            end
        end
        
        -- Limpar blips de jogadores que saíram
        local toRemoveBlips = {}
        for p, blip in pairs(blips) do
            if not p.Parent then
                table.insert(toRemoveBlips, p)
            end
        end
        for _, p in ipairs(toRemoveBlips) do
            removeBlip(p)
        end
    end

    local renderConnection = nil

    function Minimap:SetEnabled(enabled)
        mapGeneration=mapGeneration+1
        isEnabled = enabled
        if getgenv then getgenv().MinimapEnabled = enabled end
        
        if enabled then
            initUI()
            if container then container.Visible = true end
            if #cachedMapParts == 0 then
                Runtime:Spawn(ScanMapTerrain)
            end
            if not renderConnection then
                Runtime:SetJob("Minimap",true,RunService.Heartbeat,"Minimap",updateMap)
                renderConnection=true
            end
        else
            if container then container.Visible = false end
            if renderConnection then
                Runtime:SetJob("Minimap",false)
                renderConnection=nil
            end
        end
    end

    function Minimap:IsEnabled()
        return isEnabled
    end

    function Minimap:SetSize(size)
        size=math.clamp(tonumber(size) or 150,100,300)
        mapSize = size
        if getgenv then getgenv().MinimapSize = size end
        if container then
            container.Size = UDim2.new(0, size, 0, size)
        end
    end

    function Minimap:GetSize()
        return mapSize
    end

    function Minimap:SetRound(round)
        isRound = round
        if getgenv then getgenv().MinimapRound = round end
        if mapCorner then
            mapCorner.CornerRadius = round and UDim.new(1, 0) or UDim.new(0, 0)
        end
    end

    function Minimap:IsRound()
        return isRound
    end
    
    function Minimap:SetLocked(locked)
        isLocked = locked
        if getgenv then getgenv().MinimapLocked = locked end
    end
    
    function Minimap:IsLocked()
        return isLocked
    end
    
    function Minimap:SetTerrain(enabled)
        mapGeneration=mapGeneration+1
        isTerrainEnabled = enabled
        if getgenv then getgenv().MinimapTerrain = enabled end
        if enabled then
            if #cachedMapParts == 0 then
                Runtime:Spawn(ScanMapTerrain)
            end
        else
            cachedMapParts={}
            activeFrameCount=0
            for _,frame in ipairs(framePool) do Runtime:Release(frame) end
            framePool={}
        end
    end
    
    function Minimap:IsTerrain()
        return isTerrainEnabled
    end
    
    function Minimap:SetZoom(zoom)
        zoom=math.clamp(tonumber(zoom) or 250,50,500)
        mapZoom = zoom
        if getgenv then getgenv().MinimapZoom = zoom end
    end
    
    function Minimap:GetZoom()
        return mapZoom
    end

    function Minimap:SetRender(render)
        mapGeneration=mapGeneration+1
        render=math.clamp(tonumber(render) or 500,100,2000)
        mapRender = render
        if getgenv then getgenv().MinimapRender = render end
        -- Re-scan imediato ao alterar render distance
        if isEnabled and isTerrainEnabled then
            Runtime:Spawn(ScanMapTerrain)
        end
    end

    function Minimap:GetRender()
        return mapRender
    end

    function Minimap:Destroy()
        if renderConnection then
            Runtime:SetJob("Minimap",false)
            renderConnection=nil
        end
        if container then
            container:Destroy()
        end
    end

    Runtime:Connect(Players.PlayerRemoving, removeBlip)

    -- Init
    if getgenv then
        mapSize = getgenv().MinimapSize or 150
        isRound = (getgenv().MinimapRound == nil) and true or getgenv().MinimapRound
        isLocked = getgenv().MinimapLocked == true
        isTerrainEnabled = getgenv().MinimapTerrain == true
        mapZoom = getgenv().MinimapZoom or 250
        mapRender = getgenv().MinimapRender or 500
        
        if getgenv().MinimapEnabled then
            Minimap:SetEnabled(true)
        end
    end

    Runtime:AddCleanup(function() Minimap:Destroy() end)
    return Minimap
end)()

