-- Desktop flight. The slider is logarithmic, velocity is in studs/second.
local Flight = (function()
    local core = {}
    local zero = Vector3.new(0,0,0)
    local rig
    local speed = 65
    local focused = true
    local keys = Enum.KeyCode

    function core.speedAt(level)
        return math.round(65 * 2 ^ ((level-50)/25))
    end
    function core.levelAt(speed)
        speed = math.round(math.clamp(speed,core.speedAt(0),core.speedAt(100)))
        if speed==core.speedAt(0) then return 0 end
        return 50+25*math.log(speed/65)/math.log(2)
    end
    function core.setLevel(level)
        speed = core.speedAt(level)
    end
    function core.canReceiveInput()
        return focused and not env.IsBindingKey and not UserInputService:GetFocusedTextBox()
    end

    local function release()
        local old = rig
        if not old then return end
        rig = nil
        old.drive:Destroy()
        old.turn:Destroy()
        old.anchor:Destroy()
        if old.root.Parent and not old.root.Anchored and not old.hum.Sit then
            old.root.AssemblyLinearVelocity = zero
            old.root.AssemblyAngularVelocity = zero
        end
        if old.hum.Parent then old.hum.PlatformStand = old.stand end
    end

    local function attach(root,hum)
        local anchor = Instance.new("Attachment")
        local drive = Instance.new("LinearVelocity")
        local turn = Instance.new("AlignOrientation")
        rig = {root=root,hum=hum,stand=hum.PlatformStand,anchor=anchor,drive=drive,turn=turn,
            currentSpeed=0}
        anchor.Name = "FlightAnchor"
        anchor.Parent = root
        drive.Name = "FlightVelocity"
        drive.Attachment0 = anchor
        drive.RelativeTo = Enum.ActuatorRelativeTo.World
        drive.VelocityConstraintMode = Enum.VelocityConstraintMode.Vector
        drive.ForceLimitsEnabled = false
        drive.VectorVelocity = zero
        drive.Parent = root
        turn.Name = "FlightFacing"
        turn.Attachment0 = anchor
        turn.Mode = Enum.OrientationAlignmentMode.OneAttachment
        turn.Responsiveness = 32
        turn.MaxTorque = 1000000
        turn.MaxAngularVelocity = 18
        turn.CFrame = root.CFrame
        turn.Parent = root
        hum.PlatformStand = true
    end

    local function down(key)
        return UserInputService:IsKeyDown(key)
    end
    local function axis(a,b)
        return (down(a) and 1 or 0) - (down(b) and 1 or 0)
    end
    local function brake()
        if rig then
            rig.currentSpeed = 0
            rig.drive.VectorVelocity = zero
        end
    end
    local function step(dt)
        local char = player.Character
        local hum = char and char:FindFirstChildOfClass("Humanoid")
        local root = char and char:FindFirstChild("HumanoidRootPart")
        if not hum or not root or hum.Health<=0 or hum.Sit or root.Anchored then
            release()
            return
        end
        if rig and (root~=rig.root or hum~=rig.hum or rig.anchor.Parent~=root
            or rig.drive.Parent~=root or rig.turn.Parent~=root) then release() end
        if not rig then attach(root,hum) end
        local camera = workspace.CurrentCamera
        if not camera or not core.canReceiveInput() then brake() return end
        -- Use the camera basis directly, including pitch at the vertical poles.
        local view = camera.CFrame
        rig.turn.CFrame = view
        local direction = view.LookVector*axis(keys.W,keys.S) + view.RightVector*axis(keys.D,keys.A)
        if direction.Magnitude==0 then brake() return end
        local boost = down(keys.LeftShift) or down(keys.RightShift)
        local target = speed*(boost and 2 or 1)
        -- Smooth speed only. A camera turn must not retain the previous heading.
        rig.currentSpeed += (target-rig.currentSpeed)*(1-math.exp(-24*dt))
        rig.drive.VectorVelocity = direction.Unit*rig.currentSpeed
    end

    function core.enable(active)
        Runtime:SetJob("Flight",active,RunService.Stepped,0,step)
        if not active then release() end
    end
    Runtime:Connect(UserInputService.WindowFocusReleased,function() focused=false brake() end)
    Runtime:Connect(UserInputService.WindowFocused,function() focused=true end)
    Runtime:Connect(player.CharacterRemoving,function(char)
        if rig and rig.root.Parent==char then release() end
    end)
    Runtime:AddCleanup(release)
    return core
end)()
