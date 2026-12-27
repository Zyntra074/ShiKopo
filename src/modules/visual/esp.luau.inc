-- [4] ESP CORE
local ESPCore = (function()
    if not Drawing then return {
        SetEnabled=function(_,value) assert(not value,"API Drawing indisponível neste executor") end,
        IsEnabled=function() return false end
    } end
    local RunService = game:GetService("RunService")
    local Players = game:GetService("Players")
    local LocalPlayer = Players.LocalPlayer
    local ESPCore = {}
    local isEnabled = false
    local neutral = Color3.new(1,1,1)
    function ESPCore.TeamColor(target)
        if not getgenv().ESPTeamColors then return nil end
        local team = TeamManager.GetValidTeam(target)
        return team and team.TeamColor and team.TeamColor.Color or neutral
    end

    local drawingPool = {Boxes = {}, NameTags = {}, HealthBars = {}, Tracers = {}}
    local playerDrawings = {}

    local function GetDrawingFromPool(type)
        local pool
        if type == "Square" then pool = drawingPool.Boxes
        elseif type == "Text" then pool = drawingPool.NameTags
        elseif type == "HealthBar" then pool = drawingPool.HealthBars
        elseif type == "Line" then pool = drawingPool.Tracers end
        
        if pool and #pool > 0 then return table.remove(pool) end
        
        local drawType = (type == "HealthBar") and "Square" or type
        local drawing = Runtime:Own(Drawing.new(drawType), "Remove")
        drawing.Visible = false
        drawing.Transparency = 1
        if type == "Square" then
            drawing.Color = Color3.new(1, 1, 1)
            drawing.Thickness = 2
            drawing.Filled = false
        elseif type == "Text" then
            drawing.Center = true
            drawing.Outline = true
            drawing.OutlineColor = Color3.new(0, 0, 0)
            drawing.Size = 14
        elseif type == "HealthBar" then
            drawing.Filled = true
            drawing.Thickness = 0 -- No outline for the bar itself
            drawing.Transparency = 0.6
        elseif type == "Line" then
            drawing.Thickness = 1.5
            drawing.Transparency = 1
        end
        return drawing
    end

    local function ReturnDrawingToPool(type, drawing)
        if not drawing then return end
        drawing.Visible = false
        local pool
        if type == "Square" then pool = drawingPool.Boxes
        elseif type == "Text" then pool = drawingPool.NameTags
        elseif type == "HealthBar" then pool = drawingPool.HealthBars
        elseif type == "Line" then pool = drawingPool.Tracers end
        
        if pool and #pool<32 then table.insert(pool,drawing)
        else Runtime:Release(drawing,"Remove") end
    end

    local function CreateDrawings(playerName)
        if playerDrawings[playerName] then return playerDrawings[playerName] end
        local invSlots = {}
        local invTexts = {}
        local drawings = {
            Box = GetDrawingFromPool("Square"), 
            NameTag = GetDrawingFromPool("Text"),
            HealthBg = GetDrawingFromPool("HealthBar"),
            HealthFg = GetDrawingFromPool("HealthBar"),
            Tracer = GetDrawingFromPool("Line"),
            InvSlots = invSlots,
            InvTexts = invTexts
        }
        playerDrawings[playerName] = drawings
        return drawings
    end

    local function RemoveDrawings(playerName)
        local drawings = playerDrawings[playerName]
        if drawings then
            if drawings.Box then ReturnDrawingToPool("Square", drawings.Box) end
            if drawings.NameTag then ReturnDrawingToPool("Text", drawings.NameTag) end
            if drawings.HealthBg then ReturnDrawingToPool("HealthBar", drawings.HealthBg) end
            if drawings.HealthFg then ReturnDrawingToPool("HealthBar", drawings.HealthFg) end
            if drawings.Tracer then ReturnDrawingToPool("Line", drawings.Tracer) end
            if drawings.InvSlots then
                for _, s in ipairs(drawings.InvSlots) do pcall(function() Runtime:Release(s, "Remove") end) end
            end
            if drawings.InvTexts then
                for _, t in ipairs(drawings.InvTexts) do pcall(function() Runtime:Release(t, "Remove") end) end
            end
            playerDrawings[playerName] = nil
        end
    end

    local function UpdateESP()
        if not isEnabled then
            for _, drawings in pairs(playerDrawings) do 
                drawings.Box.Visible = false
                drawings.NameTag.Visible = false
                drawings.HealthBg.Visible = false
                drawings.HealthFg.Visible = false
                drawings.Tracer.Visible = false
                if drawings.InvSlots then
                    for i = 1, #drawings.InvSlots do
                        drawings.InvSlots[i].Visible = false
                        drawings.InvTexts[i].Visible = false
                    end
                end
            end
            return
        end
        local camera = workspace.CurrentCamera
        if not camera then return end

        for _, player in pairs(Runtime:GetPlayers()) do
            if player ~= LocalPlayer then
                local character = player.Character
                local drawings = playerDrawings[player.Name]
                if character then
                    local root = character:FindFirstChild("HumanoidRootPart")
                    local head = character:FindFirstChild("Head")
                    local humanoid = character:FindFirstChild("Humanoid")
                    if root and head and humanoid and humanoid.Health>0 then
                        if not drawings then drawings = CreateDrawings(player.Name) end
                        local rootPos, rootVis = camera:WorldToViewportPoint(root.Position)
                        if rootVis then
                            local headPos, _ = camera:WorldToViewportPoint(head.Position + Vector3.new(0, 0.5, 0))
                            local legPos, _ = camera:WorldToViewportPoint(root.Position - Vector3.new(0, 3, 0))
                            local boxHeight = math.abs(headPos.Y - legPos.Y)
                            local boxWidth = boxHeight * 0.6
                            local boxPos = Vector2.new(rootPos.X - boxWidth/2, headPos.Y)
                            local env = getgenv()
                            local teamColor = ESPCore.TeamColor(player)
                            drawings.Box.Visible = env.ESPBox==true
                            if drawings.Box.Visible then
                                drawings.Box.Color = teamColor or env.ESPBoxColor
                                drawings.Box.Size = Vector2.new(boxWidth, boxHeight)
                                drawings.Box.Position = boxPos
                            end
                            if getgenv().ESPNames then
                                local nameFontSize = 12
                                drawings.NameTag.Visible = true
                                drawings.NameTag.Text = player.Name
                                drawings.NameTag.Size = nameFontSize
                                drawings.NameTag.Color = teamColor or env.ESPNamesColor
                                drawings.NameTag.Position = Vector2.new(rootPos.X, headPos.Y - (nameFontSize + 3))
                            else
                                drawings.NameTag.Visible = false
                            end
                            
                            if getgenv().ESPHealth then
                                local healthPercent = math.clamp(humanoid.Health / humanoid.MaxHealth, 0, 1)
                                local barWidth = 3
                                local barOffset = 4
                                local barFullHeight = boxHeight
                                local barHeight = barFullHeight * healthPercent
                                local barLostHeight = barFullHeight - barHeight
                                
                                drawings.HealthBg.Visible = barLostHeight > 1 -- Only show if there is significant lost health
                                drawings.HealthBg.Color = Color3.fromRGB(255, 0, 0)
                                drawings.HealthBg.Size = Vector2.new(barWidth, barLostHeight)
                                drawings.HealthBg.Position = Vector2.new(boxPos.X + boxWidth + barOffset, boxPos.Y)
                                
                                drawings.HealthFg.Visible = barHeight > 1 -- Only show if there is health
                                drawings.HealthFg.Color = Color3.fromRGB(0, 255, 0)
                                drawings.HealthFg.Size = Vector2.new(barWidth, barHeight)
                                -- Grow from bottom
                                drawings.HealthFg.Position = Vector2.new(boxPos.X + boxWidth + barOffset, (boxPos.Y + boxHeight) - barHeight)
                            else
                                drawings.HealthBg.Visible = false
                                drawings.HealthFg.Visible = false
                            end

                            -- HAKI DA OBSERVAÇÃO V2 / ESP INVENTÁRIO (BLOXI FRUITS STYLE)
                            if getgenv().ESPInventory and (root.Position-camera.CFrame.Position).Magnitude<=Runtime.MaxInventoryDistance then
                                if #drawings.InvSlots==0 then
                                    local invSlots,invTexts=drawings.InvSlots,drawings.InvTexts
        for i = 1, 9 do
            local sq = Runtime:Own(Drawing.new("Square"), "Remove")
            sq.Visible = false
            sq.Thickness = 1
            sq.Filled = true
            table.insert(invSlots, sq)

            local txt = Runtime:Own(Drawing.new("Text"), "Remove")
            txt.Visible = false
            txt.Center = true
            txt.Outline = true
            txt.OutlineColor = Color3.new(0, 0, 0)
            txt.Size = 10
            table.insert(invTexts, txt)
        end

                                end

                                local items=drawings.Items or {}
                                if os.clock()>=(drawings.NextItems or 0) then
                                items={}
                                pcall(function()
                                    -- 1. Item na mão (Tool equipada)
                                    for _, child in pairs(character:GetChildren()) do
                                        if child:IsA("Tool") then
                                            table.insert(items, {Name = child.Name, Equipped = true})
                                        end
                                    end
                                    -- 2. Itens no Backpack (Mochila / Barra rápida)
                                    local backpack = player:FindFirstChild("Backpack")
                                    if backpack then
                                        for _, item in pairs(backpack:GetChildren()) do
                                            if item:IsA("Tool") and #items < 9 then
                                                table.insert(items, {Name = item.Name, Equipped = false})
                                            end
                                        end
                                    end
                                end)

                                drawings.Items,drawings.NextItems=items,os.clock()+0.5
                                end
                                local slotSize = 22
                                local slotSpacing = 4
                                local totalWidth = (#items * slotSize) + (math.max(0, #items - 1) * slotSpacing)
                                local startX = rootPos.X - (totalWidth / 2)
                                local startY = (boxPos.Y + boxHeight) + 8 -- Abaixo do pé do jogador

                                for i = 1, #drawings.InvSlots do
                                    local slotBox = drawings.InvSlots[i]
                                    local slotText = drawings.InvTexts[i]

                                    if i <= #items then
                                        local itemData = items[i]
                                        local posX = startX + (i - 1) * (slotSize + slotSpacing)

                                        slotBox.Visible = true
                                        slotBox.Size = Vector2.new(slotSize, slotSize)
                                        slotBox.Position = Vector2.new(posX, startY)
                                        slotBox.Color = itemData.Equipped and Color3.fromRGB(255, 200, 0) or Color3.fromRGB(35, 35, 45)
                                        slotBox.Transparency = 0.85
                                        slotBox.Filled = true

                                        slotText.Visible = true
                                        slotText.Text = string.sub(itemData.Name, 1, 3) -- 3 primeiras letras do item (ex: M9, Tas, Col)
                                        slotText.Size = 10
                                        slotText.Color = itemData.Equipped and Color3.fromRGB(255, 255, 255) or Color3.fromRGB(200, 200, 210)
                                        slotText.Position = Vector2.new(posX + (slotSize / 2), startY + 5)
                                    else
                                        slotBox.Visible = false
                                        slotText.Visible = false
                                    end
                                end
                            else
                                for i = 1, #drawings.InvSlots do
                                    drawings.InvSlots[i].Visible = false
                                    drawings.InvTexts[i].Visible = false
                                end
                            end

                            if getgenv().ESPTracers then
                                drawings.Tracer.Visible = true
                                drawings.Tracer.Color = teamColor or env.ESPTracersColor
                                drawings.Tracer.From = Vector2.new(camera.ViewportSize.X / 2, camera.ViewportSize.Y) -- Bottom Center
                                drawings.Tracer.To = Vector2.new(rootPos.X, rootPos.Y) -- To RootPart
                            else
                                drawings.Tracer.Visible = false
                            end

                        else
                            if drawings then 
                                drawings.Box.Visible = false; drawings.NameTag.Visible = false 
                                drawings.HealthBg.Visible = false; drawings.HealthFg.Visible = false
                                drawings.Tracer.Visible = false
                                for i = 1, #drawings.InvSlots do drawings.InvSlots[i].Visible = false; drawings.InvTexts[i].Visible = false end
                            end
                        end
                    else
                        if drawings then 
                            drawings.Box.Visible = false; drawings.NameTag.Visible = false 
                            drawings.HealthBg.Visible = false; drawings.HealthFg.Visible = false
                            drawings.Tracer.Visible = false
                            for i = 1, #drawings.InvSlots do drawings.InvSlots[i].Visible = false; drawings.InvTexts[i].Visible = false end
                        end
                    end
                else
                    if drawings then 
                        drawings.Box.Visible = false; drawings.NameTag.Visible = false 
                        drawings.HealthBg.Visible = false; drawings.HealthFg.Visible = false
                        drawings.Tracer.Visible = false
                        for i = 1, #drawings.InvSlots do drawings.InvSlots[i].Visible = false; drawings.InvTexts[i].Visible = false end
                    end
                end
            end
        end
    end

    function ESPCore:SetEnabled(enabled)
        isEnabled = enabled
        Runtime:SetJob("ESP",enabled,RunService.Heartbeat,"ESP",UpdateESP)
        if getgenv then getgenv().ESPEnabled = enabled end
        if not enabled then for player, _ in pairs(playerDrawings) do RemoveDrawings(player) end end
    end
    function ESPCore:IsEnabled() return isEnabled end
    if getgenv then isEnabled = getgenv().ESPEnabled or false else isEnabled = false end
    Runtime:Connect(Players.PlayerRemoving, function(player) RemoveDrawings(player.Name) end)
    ESPCore:SetEnabled(isEnabled)
    Runtime:AddCleanup(function() ESPCore:SetEnabled(false) end)
    return ESPCore
end)()

