-- [5] HIGH ALERT CORE (Directional Threat Pulse - Estilo COD Warzone)
local HighAlertCore = (function()
    if not Drawing then return {
        SetEnabled=function(_,v) assert(not v,"API Drawing indisponível neste executor") end,
        IsEnabled=function() return false end, SetTeamCheck=function() end, IsTeamCheck=function() return true end,
        SetArrowEnabled=function(_,v) assert(not v,"API Drawing indisponível neste executor") end,
        IsArrowEnabled=function() return false end, GetBorderThickness=function() return 18 end,
        GetArrowRadius=function() return 90 end, GetArrowSize=function() return 22 end,
        SetBorderThickness=function() end, SetArrowRadius=function() end, SetArrowSize=function() end,
        Destroy=function() end
    } end

    local RunService = game:GetService("RunService")
    local Players = game:GetService("Players")
    local LocalPlayer = Players.LocalPlayer

    local HighAlert = {}
    local isEnabled = false
    local teamCheckEnabled = true

    -- ============================================
    -- CONFIG
    -- ============================================
    local DIST_CLOSE = 50       -- Vermelho: < 50 studs
    local DIST_MEDIUM = 100     -- Amarelo: 50-100 studs
    -- Verde: > 100 studs
    local LOOK_THRESHOLD = 0.82 -- cos(~35°) - cone de visão do inimigo
    local BORDER_THICKNESS = getgenv().HighAlertThickness or 18  -- Espessura da borda pulsante (pixels)
    local PULSE_SPEED = 4       -- Velocidade do pulso
    local MAX_ALPHA = 0.85      -- Transparência máxima do pulso
    local MIN_ALPHA = 0.15      -- Transparência mínima do pulso

    -- Cores por distância
    local COLOR_CLOSE  = Color3.fromRGB(255, 50, 50)    -- Vermelho
    local COLOR_MEDIUM = Color3.fromRGB(255, 200, 0)     -- Amarelo
    local COLOR_FAR    = Color3.fromRGB(50, 255, 100)    -- Verde

    -- ============================================
    -- DRAWING OBJECTS (4 bordas + 4 cantos)
    -- ============================================
    -- Bordas: Top, Bottom, Left, Right
    -- Cada borda é um retângulo fino na extremidade da tela
    local borders = {}
    local borderNames = {"Top", "Bottom", "Left", "Right"}
    -- Estado por borda: {active, color, distance, alpha}
    local borderState = {}
    for _, name in ipairs(borderNames) do
        borderState[name] = {
            active = false,
            color = COLOR_FAR,
            distance = 9999,
            alpha = 0
        }
    end

    -- ============================================
    -- ARROW/CHEVRON SYSTEM (Seta Direcional Centro)
    -- ============================================
    local arrowEnabled = getgenv().HighAlertArrowEnabled or false
    local ARROW_RADIUS = getgenv().HighAlertArrowRadius or 90   -- Distância do centro da tela
    local ARROW_SIZE = getgenv().HighAlertArrowSize or 22       -- Tamanho do chevron
    local MAX_ARROWS = 10 -- Pool máximo de setas simultâneas

    -- Cada seta é feita de 2 linhas (chevron ">")
    local arrowPool = {}
    local function ensureDrawings()
        if next(borders) then return end
    for _, name in ipairs(borderNames) do
        local rect = Runtime:Own(Drawing.new("Square"), "Remove")
        rect.Filled = true
        rect.Visible = false
        rect.Transparency = 0
        rect.Color = COLOR_CLOSE
        rect.Thickness = 0
        borders[name] = rect
    end

    for i = 1, MAX_ARROWS do
        local line1 = Runtime:Own(Drawing.new("Line"), "Remove")
        line1.Visible = false
        line1.Thickness = 3
        line1.Transparency = 1
        line1.Color = COLOR_CLOSE

        local line2 = Runtime:Own(Drawing.new("Line"), "Remove")
        line2.Visible = false
        line2.Thickness = 3
        line2.Transparency = 1
        line2.Color = COLOR_CLOSE

        arrowPool[i] = {
            line1 = line1,
            line2 = line2,
            active = false
        }
    end

    end

    -- Lista de ameaças detectadas no frame (para setas)
    local detectedThreats = {}

    -- ============================================
    -- HELPER FUNCTIONS
    -- ============================================

    local function IsAlly(targetPlayer)
        if not teamCheckEnabled then return false end
        return TeamManager.IsAlly(targetPlayer)
    end

    local function GetColorByDistance(dist)
        if dist < DIST_CLOSE then
            return COLOR_CLOSE
        elseif dist < DIST_MEDIUM then
            return COLOR_MEDIUM
        else
            return COLOR_FAR
        end
    end

    local function HasLineOfSight(fromPos, toPos, ignoreList)
        local rayParams = RaycastParams.new()
        rayParams.FilterType = Enum.RaycastFilterType.Exclude
        rayParams.FilterDescendantsInstances = ignoreList
        rayParams.IgnoreWater = true

        local direction = (toPos - fromPos)
        local result = workspace:Raycast(fromPos, direction, rayParams)

        -- Se não acertou nada, tem visão direta
        if not result then return true end

        -- Se acertou algo, verificar se é parte do character alvo
        -- (o raycast vai bater no character antes do destino)
        -- Precisamos verificar se a distância do hit é >= ~distância real
        local hitDist = (result.Position - fromPos).Magnitude
        local totalDist = direction.Magnitude

        -- Se o hit está muito perto do destino (dentro de 5 studs), conta como visão
        if totalDist - hitDist < 5 then return true end

        return false
    end

    -- Determina qual borda(s) da tela o inimigo está em relação ao player
    -- Retorna a borda dominante baseado na direção relativa
    local function GetThreatBorder(myRoot, myCF, enemyPos)
        -- Vetor do player para o inimigo em espaço local do player
        local toEnemy = (enemyPos - myRoot.Position)
        local localDir = myCF:VectorToObjectSpace(toEnemy).Unit

        -- localDir.X: positivo = direita, negativo = esquerda
        -- localDir.Z: positivo = costas (atrás), negativo = frente
        -- localDir.Y: cima/baixo (menos relevante)

        local absX = math.abs(localDir.X)
        local absZ = math.abs(localDir.Z)

        -- Determinar borda(s) ativas
        local activeBorders = {}

        -- Componente lateral (Left/Right)
        if absX > 0.3 then
            if localDir.X > 0 then
                table.insert(activeBorders, "Right")
            else
                table.insert(activeBorders, "Left")
            end
        end

        -- Componente frontal/traseiro (Top = frente visual, Bottom = costas)
        -- No Warzone, Bottom = atrás de você
        if absZ > 0.3 then
            if localDir.Z > 0 then
                table.insert(activeBorders, "Bottom") -- Atrás = borda de baixo
            else
                table.insert(activeBorders, "Top")    -- Frente = borda de cima
            end
        end

        -- Se nenhuma borda foi selecionada (improvável), usar a dominante
        if #activeBorders == 0 then
            if absX > absZ then
                table.insert(activeBorders, localDir.X > 0 and "Right" or "Left")
            else
                table.insert(activeBorders, localDir.Z > 0 and "Bottom" or "Top")
            end
        end

        return activeBorders
    end

    -- ============================================
    -- MAIN UPDATE LOOP
    -- ============================================
    local pulseTime = 0
    local renderConnection = nil

    local function UpdateHighAlert(dt)
        if not isEnabled and not arrowEnabled then
            for _, name in ipairs(borderNames) do
                if borders[name] then borders[name].Visible = false end
                borderState[name].active = false
                borderState[name].alpha = 0
            end
            for _, arrow in ipairs(arrowPool) do
                arrow.line1.Visible = false
                arrow.line2.Visible = false
                arrow.active = false
            end
            return
        end

        local camera = workspace.CurrentCamera
        if not camera then return end
        local viewportSize = camera.ViewportSize

        local myChar = LocalPlayer.Character
        local myRoot = myChar and myChar:FindFirstChild("HumanoidRootPart")
        local myHumanoid = myChar and myChar:FindFirstChild("Humanoid")
        if not myRoot or not myHumanoid or myHumanoid.Health <= 0 then
            for _, name in ipairs(borderNames) do
                if borders[name] then borders[name].Visible = false end
                borderState[name].active = false
            end
            for _, arrow in ipairs(arrowPool) do
                arrow.line1.Visible = false
                arrow.line2.Visible = false
                arrow.active = false
            end
            return
        end

        local myCF = myRoot.CFrame
        local myPos = myRoot.Position

        -- Reset border states
        for _, name in ipairs(borderNames) do
            borderState[name].active = false
            borderState[name].distance = 9999
        end

        -- Reset threat list para setas
        detectedThreats = {}

        -- Checar todos os jogadores
        for _, player in pairs(Runtime:GetPlayers()) do
            if player == LocalPlayer then continue end
            if IsAlly(player) then continue end

            local character = player.Character
            if not character then continue end

            local enemyRoot = character:FindFirstChild("HumanoidRootPart")
            local enemyHead = character:FindFirstChild("Head")
            local enemyHumanoid = character:FindFirstChild("Humanoid")

            if not enemyRoot or not enemyHumanoid or enemyHumanoid.Health <= 0 then continue end

            local enemyCF = enemyRoot.CFrame
            local enemyPos = enemyRoot.Position
            local distance = (enemyPos - myPos).Magnitude

            -- 1. Verificar se o inimigo está olhando na nossa direção
            local enemyLookVector = enemyCF.LookVector
            local enemyToMe = (myPos - enemyPos).Unit
            local lookDot = enemyLookVector:Dot(enemyToMe)

            -- Se o dot product for alto, o inimigo está olhando para nós
            if lookDot < LOOK_THRESHOLD then continue end

            -- 2. Verificar linha de visão (Raycast)
            -- Ignorar character do inimigo e nosso character
            local ignoreList = {character}
            if myChar then table.insert(ignoreList, myChar) end

            -- Raycast da cabeça do inimigo até nosso torso
            local eyePos = enemyHead and (enemyHead.Position + Vector3.new(0, 0.5, 0)) or enemyPos
            if not HasLineOfSight(eyePos, myPos, ignoreList) then continue end

            -- 3. Determinar bordas ativas (modo borda)
            if isEnabled then
                local activeBorders = GetThreatBorder(myRoot, myCF, enemyPos)
                local color = GetColorByDistance(distance)

                for _, borderName in ipairs(activeBorders) do
                    local state = borderState[borderName]
                    state.active = true
                    -- Manter o inimigo mais próximo por borda
                    if distance < state.distance then
                        state.distance = distance
                        state.color = color
                    end
                end
            end

            -- 4. Registrar ameaça para seta direcional (modo arrow)
            if arrowEnabled and #detectedThreats < MAX_ARROWS then
                local toEnemy = (enemyPos - myPos)
                local localDir = myCF:VectorToObjectSpace(toEnemy).Unit
                -- Calcular ângulo 2D no plano XZ local (ao redor do player)
                -- atan2(X, Z) onde Z+ = atrás, X+ = direita
                local angle = math.atan2(localDir.X, localDir.Z)
                table.insert(detectedThreats, {
                    angle = angle,
                    distance = distance,
                    color = GetColorByDistance(distance)
                })
            end
        end

        -- ============================================
        -- RENDER BORDERS WITH PULSE
        -- ============================================
        pulseTime = pulseTime + dt * PULSE_SPEED
        local pulseFactor = (math.sin(pulseTime) + 1) / 2 -- 0 a 1 suave
        local currentAlpha = MIN_ALPHA + (MAX_ALPHA - MIN_ALPHA) * pulseFactor

        for _, name in ipairs(borderNames) do
            local state = borderState[name]
            local rect = borders[name]

            if state.active then
                rect.Visible = true
                rect.Color = state.color
                rect.Transparency = currentAlpha

                -- Posicionar retângulo na borda correta
                if name == "Top" then
                    rect.Position = Vector2.new(0, 0)
                    rect.Size = Vector2.new(viewportSize.X, BORDER_THICKNESS)
                elseif name == "Bottom" then
                    rect.Position = Vector2.new(0, viewportSize.Y - BORDER_THICKNESS)
                    rect.Size = Vector2.new(viewportSize.X, BORDER_THICKNESS)
                elseif name == "Left" then
                    rect.Position = Vector2.new(0, 0)
                    rect.Size = Vector2.new(BORDER_THICKNESS, viewportSize.Y)
                elseif name == "Right" then
                    rect.Position = Vector2.new(viewportSize.X - BORDER_THICKNESS, 0)
                    rect.Size = Vector2.new(BORDER_THICKNESS, viewportSize.Y)
                end
            else
                -- Fade out suave
                if rect.Visible then
                    state.alpha = state.alpha - dt * 3
                    if state.alpha <= 0 then
                        state.alpha = 0
                        rect.Visible = false
                    else
                        rect.Transparency = state.alpha
                    end
                end
            end
        end

        -- ============================================
        -- RENDER ARROWS (Setas Direcionais no Centro)
        -- ============================================
        local screenCenter = Vector2.new(viewportSize.X / 2, viewportSize.Y / 2)

        for i, arrow in ipairs(arrowPool) do
            local threat = detectedThreats[i]
            if threat and arrowEnabled then
                arrow.active = true
                -- Ângulo: 0 = atrás (baixo da tela), PI = frente (cima)
                -- Converter para ângulo de tela: 0 = cima, rotaciona horário
                -- Na tela: Y- = cima, Y+ = baixo, X+ = direita
                -- angle do atan2: 0 = atrás(Z+), PI/2 = direita(X+), PI = frente(Z-), -PI/2 = esquerda(X-)
                -- Para tela: atrás = baixo, frente = cima
                local screenAngle = threat.angle -- Já está correto: 0=baixo, PI=cima

                -- Posição do centro do chevron no círculo ao redor do centro da tela
                local cx = screenCenter.X + math.sin(screenAngle) * ARROW_RADIUS
                local cy = screenCenter.Y + math.cos(screenAngle) * ARROW_RADIUS

                -- Desenhar chevron ">": duas linhas formando um V apontando para fora
                -- O chevron aponta na direção do inimigo (para fora do centro)
                local halfSize = ARROW_SIZE / 2
                local chevronAngle = math.rad(35) -- Abertura do chevron

                -- Direção para fora (do centro para o ponto)
                local outDirX = math.sin(screenAngle)
                local outDirY = math.cos(screenAngle)

                -- Ponta do chevron (mais longe do centro)
                local tipX = cx + outDirX * halfSize * 0.5
                local tipY = cy + outDirY * halfSize * 0.5

                -- Perpendicular para os braços do chevron
                local perpX = -outDirY
                local perpY = outDirX

                -- Ponto traseiro do chevron (mais perto do centro)
                local backX = cx - outDirX * halfSize * 0.5
                local backY = cy - outDirY * halfSize * 0.5

                -- Braço 1: da ponta até canto esquerdo traseiro
                local arm1EndX = backX + perpX * halfSize * 0.6
                local arm1EndY = backY + perpY * halfSize * 0.6

                -- Braço 2: da ponta até canto direito traseiro
                local arm2EndX = backX - perpX * halfSize * 0.6
                local arm2EndY = backY - perpY * halfSize * 0.6

                arrow.line1.From = Vector2.new(tipX, tipY)
                arrow.line1.To = Vector2.new(arm1EndX, arm1EndY)
                arrow.line1.Color = threat.color
                arrow.line1.Transparency = currentAlpha
                arrow.line1.Visible = true

                arrow.line2.From = Vector2.new(tipX, tipY)
                arrow.line2.To = Vector2.new(arm2EndX, arm2EndY)
                arrow.line2.Color = threat.color
                arrow.line2.Transparency = currentAlpha
                arrow.line2.Visible = true
            else
                arrow.line1.Visible = false
                arrow.line2.Visible = false
                arrow.active = false
            end
        end
    end

    -- ============================================
    -- PUBLIC API
    -- ============================================
    local function sync()
        if isEnabled or arrowEnabled then ensureDrawings() end
        Runtime:SetJob("HighAlert",isEnabled or arrowEnabled,RunService.Heartbeat,"HighAlert",UpdateHighAlert)
    end
    function HighAlert:SetEnabled(enabled)
        isEnabled=enabled==true
        sync()
        if getgenv then getgenv().HighAlertEnabled = isEnabled end
        if not enabled then
            for _, name in ipairs(borderNames) do
                if borders[name] then borders[name].Visible = false end
                borderState[name].active = false
                borderState[name].alpha = 0
            end
        end
    end

    function HighAlert:IsEnabled()
        return isEnabled
    end

    function HighAlert:SetArrowEnabled(enabled)
        arrowEnabled=enabled==true
        sync()
        if getgenv then getgenv().HighAlertArrowEnabled = arrowEnabled end
        if not enabled then
            for _, arrow in ipairs(arrowPool) do
                arrow.line1.Visible = false
                arrow.line2.Visible = false
                arrow.active = false
            end
        end
    end

    function HighAlert:IsArrowEnabled()
        return arrowEnabled
    end

    function HighAlert:SetArrowRadius(value)
        ARROW_RADIUS = math.clamp(value, 30, 300)
        if getgenv then getgenv().HighAlertArrowRadius = ARROW_RADIUS end
    end

    function HighAlert:GetArrowRadius()
        return ARROW_RADIUS
    end

    function HighAlert:SetArrowSize(value)
        ARROW_SIZE = math.clamp(value, 8, 50)
        if getgenv then getgenv().HighAlertArrowSize = ARROW_SIZE end
    end

    function HighAlert:GetArrowSize()
        return ARROW_SIZE
    end

    function HighAlert:SetTeamCheck(enabled)
        teamCheckEnabled = enabled
        if getgenv then getgenv().HighAlertTeamCheck = enabled end
    end

    function HighAlert:IsTeamCheck()
        return teamCheckEnabled
    end

    function HighAlert:SetBorderThickness(value)
        BORDER_THICKNESS = math.clamp(value, 3, 50)
        if getgenv then getgenv().HighAlertThickness = BORDER_THICKNESS end
    end

    function HighAlert:GetBorderThickness()
        return BORDER_THICKNESS
    end

    function HighAlert:Destroy()
        Runtime:SetJob("HighAlert",false)
        if renderConnection then
            Runtime:Disconnect(renderConnection)
            renderConnection = nil
        end
        for _, name in ipairs(borderNames) do
            if borders[name] then
                borders[name]:Remove()
            end
        end
        for _, arrow in ipairs(arrowPool) do
            if arrow.line1 then Runtime:Release(arrow.line1, "Remove") end
            if arrow.line2 then Runtime:Release(arrow.line2, "Remove") end
        end
    end

    -- Init
    if getgenv then
        isEnabled = getgenv().HighAlertEnabled or false
        teamCheckEnabled = (getgenv().HighAlertTeamCheck == nil) and true or getgenv().HighAlertTeamCheck
    end

    sync()
    Runtime:AddCleanup(function() HighAlert:Destroy() end)

    return HighAlert
end)()

