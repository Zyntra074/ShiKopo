do
    local markers = {}
    local colors = {Aliado=Color3.fromRGB(40,135,255), Inimigo=Color3.fromRGB(255,45,45)}
    local params = RaycastParams.new()
    params.FilterType = Enum.RaycastFilterType.Exclude
    params.IgnoreWater = true

    local function visibleTorso(character,camera,throughWalls)
        if not camera or not character or not character:IsDescendantOf(workspace) then return end
        local humanoid = character:FindFirstChildOfClass("Humanoid")
        if not humanoid or humanoid.Health<=0 then return end
        local torso = character:FindFirstChild("UpperTorso") or character:FindFirstChild("Torso")
            or character:FindFirstChild("HumanoidRootPart")
        if not torso or not torso:IsA("BasePart") then return end
        local point,onScreen = camera:WorldToViewportPoint(torso.Position)
        if not onScreen or point.Z<=0 then return end
        if not throughWalls then
            local origin = camera.CFrame.Position
            local hit = workspace:Raycast(origin,torso.Position-origin,params)
            if hit and not hit.Instance:IsDescendantOf(character) then return end
        end
        return torso
    end

    local function update()
        local camera,throughWalls = workspace.CurrentCamera,ESPCore:IsEnabled()
        if camera and not throughWalls then params.FilterDescendantsInstances = {camera,player.Character} end
        for target,gui in pairs(markers) do
            local torso = visibleTorso(target.Character,camera,throughWalls)
            gui.Adornee = torso
            gui.Enabled = torso~=nil
        end
    end

    function Runtime:MarkColor(target)
        return colors[self.Marks[target]]
    end

    function Runtime:SetMark(target,mark)
        if target==player or self.Marks[target]==mark then return end
        self.Marks[target] = mark
        self.Enemies[target] = mark=="Inimigo" and target or nil
        local gui = markers[target]
        if not mark then
            self:Release(gui)
            markers[target] = nil
        else
            if not gui then
                gui = self:Own(Instance.new("BillboardGui"))
                gui.Name = "ShiKopoMark"..target.UserId
                gui.Size = UDim2.fromOffset(8,8)
                gui.Enabled,gui.AlwaysOnTop,gui.ResetOnSpawn = false,true,false
                gui.LightInfluence = 0
                local dot = Instance.new("Frame")
                dot.Name,dot.Size,dot.BorderSizePixel = "Dot",UDim2.fromScale(1,1),0
                Instance.new("UICorner",dot).CornerRadius = UDim.new(1,0)
                dot.Parent = gui
                gui.Parent = playerGui
                markers[target] = gui
            end
            gui.Dot.BackgroundColor3 = self:MarkColor(target)
        end
        self:SetJob("PlayerMarkers",next(markers)~=nil,RunService.Heartbeat,"ESP",update)
    end
end
