    -- One clipped viewport behind Main. Each owner keeps its own live controls.
    local Drawer = {}
    do
        local listWidth,width = 232,232
        desk.drawerWidth = width
        local mask = panel(ScreenGui,"Drawer",Themes.Background)
        mask.BackgroundTransparency = 1
        mask.ClipsDescendants = true
        mask.ZIndex = 0
        mask.Visible = false
        local scale = Instance.new("UIScale")
        scale.Scale = 1
        scale.Parent = mask
        local current,wanted,tween,connection
        local round = MainCorner.CornerRadius
        local square = UDim.new(0,0)
        local headerCorner = Header:FindFirstChildOfClass("UICorner")
        local function join(side,shell)
            -- Only the upper corner facing the drawer is covered on the HUD.
            for _,corner in ipairs({MainCorner,headerCorner}) do
                corner.TopLeftRadius = side==-1 and square or round
                corner.TopRightRadius = side==1 and square or round
            end
            if shell then
                local corner = shell:FindFirstChildOfClass("UICorner")
                corner.TopLeftRadius = side==-1 and round or square
                corner.BottomLeftRadius = corner.TopLeftRadius
                corner.TopRightRadius = side==1 and round or square
                corner.BottomRightRadius = corner.TopRightRadius
            end
        end
        local slideIn = TweenInfo.new(0.21,Enum.EasingStyle.Quart,Enum.EasingDirection.Out)
        local slideOut = TweenInfo.new(0.14,Enum.EasingStyle.Cubic,Enum.EasingDirection.In)

        local function layout()
            if not current then return end
            local k = desktopScale.Scale
            scale.Scale = k
            local x = desk.side<0 and -width or Main.Size.X.Offset
            mask.Position = Main.Position + UDim2.fromOffset(x*k,0)
            local height = current.body.Size.Y.Offset+12
            mask.Size = UDim2.fromOffset(width,math.min(height,Main.Size.Y.Offset))
            if current.scroll then current.scroll.CanvasSize = UDim2.fromOffset(0,height-12) end
        end
        Runtime:Connect(Main:GetPropertyChangedSignal("Position"),layout)
        Runtime:Connect(Main:GetPropertyChangedSignal("Size"),layout)
        Runtime:Connect(desktopScale:GetPropertyChangedSignal("Scale"),layout)

        local function stop()
            Runtime:Disconnect(connection)
            connection = nil
            if tween then tween:Cancel(); tween=nil end
        end
        Runtime:AddCleanup(stop)
        local function paint(item)
            if not item.eye then return end
            local active = item==wanted
            Style.paint(item.eye,"BackgroundColor3",active and not item.hover and "Selected" or "Background")
            TweenService:Create(item.eye,Style.Motion,{BackgroundTransparency=item.hover and 0.18 or active and 0 or 1}):Play()
            for _,part in ipairs(item.lids) do
                Style.paint(part,"BackgroundColor3",active and "Accent" or "TextDim")
            end
        end
        local function request(nextItem,immediate)
            local old = wanted
            wanted = nextItem
            if old and old~=wanted then paint(old) end
            if wanted then paint(wanted) end
            stop()
            local function swap()
                if current then current.shell.Visible=false end
                current = wanted
                mask.Visible = current~=nil
                if not current then
                    if desk.side then join(nil); desk.side=nil; reflow() end
                    return
                end
                local previous = width
                width = current.width or listWidth
                desk.drawerWidth = width
                if not desk.side or previous~=width then
                    settle(Main)
                    local w = viewport()
                    local left = Main.Position.X.Offset
                    local right = w-left-Main.Size.X.Offset*desktopScale.Scale
                    desk.side = (left>=width*desktopScale.Scale or left>=right) and -1 or 1
                    reflow()
                end
                join(desk.side,current.shell)
                layout()
                current.shell.Position = UDim2.new(-desk.side,0,0,0)
                current.shell.Visible = true
                tween = TweenService:Create(current.shell,slideIn,{Position=UDim2.fromOffset(0,0)})
                tween:Play()
            end
            if not current or immediate then swap(); return end
            if wanted==current then
                tween = TweenService:Create(current.shell,slideIn,{Position=UDim2.fromOffset(0,0)})
            else
                local outgoing = TweenService:Create(current.shell,slideOut,{Position=UDim2.new(-desk.side,0,0,0)})
                tween = outgoing
                connection = Runtime:Once(outgoing.Completed,function(state)
                    if tween==outgoing and state==Enum.PlaybackState.Completed then swap() end
                end)
            end
            tween:Play()
        end
        function Drawer.close(owner)
            if not owner or (current and current.owner==owner) or (wanted and wanted.owner==owner) then
                request(nil,true)
            end
        end
        Runtime:Connect(Main:GetPropertyChangedSignal("Visible"),function()
            if not Main.Visible then Drawer.close() end
        end)

        --[[
Bootstrap Icons eye-fill — https://icons.getbootstrap.com/icons/eye-fill/
The MIT License (MIT)

Copyright (c) 2019-2024 The Bootstrap Authors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
        ]]
        -- Bootstrap Icons eye-fill, adapted to local 18 x 12 spans.
        local function drawEye(button)
            local icon = panel(button,"EyeFill",Themes.Background)
            icon.BackgroundTransparency = 1
            icon.Position = UDim2.fromOffset(4,5)
            icon.Size = UDim2.fromOffset(18,12)
            local lids = {}
            for row,span in ipairs({6,10,12,14,16,18}) do
                local band = panel(icon,"Lid",Themes.TextDim,1)
                band.Position = UDim2.fromOffset((18-span)/2,row-1)
                band.Size = UDim2.fromOffset(span,14-row*2)
                table.insert(lids,band)
            end
            local iris = panel(icon,"Iris",Themes.Background,4)
            iris.ZIndex = 2
            iris.Position = UDim2.fromOffset(5,2)
            iris.Size = UDim2.fromOffset(8,8)
            local pupil = panel(iris,"Pupil",Themes.White,2)
            pupil.Position = UDim2.fromOffset(2,2)
            pupil.Size = UDim2.fromOffset(4,4)
            return lids
        end

        -- One illustrated selector for every binding, sharing the list drawer's seam and slide.
        do
            local shell = panel(mask,"MousePicker",Themes.Sidebar,0)
            shell.Visible = false
            shell.Size = UDim2.fromScale(1,1)
            local body = panel(shell,"Mouse",Themes.Field,30)
            body.Position = UDim2.fromOffset(22,6)
            body.Size = UDim2.fromOffset(66,96)
            local item = {shell=shell,body=body,width=110}
            local choose
            local function half(name,x,key)
                local button = Instance.new("TextButton")
                button.Name = name
                button.Text = name
                button.Font = Style.Font.Control
                button.TextSize = Style.Size.Detail
                button.BorderSizePixel = 0
                button.Position = UDim2.fromOffset(x,0)
                button.Size = UDim2.fromOffset(32,44)
                button.AutoButtonColor = false
                button.Parent = body
                local corner = Instance.new("UICorner")
                corner.CornerRadius = square
                if x==0 then corner.TopLeftRadius=UDim.new(0,26) else corner.TopRightRadius=UDim.new(0,26) end
                corner.Parent = button
                local function tint(hover)
                    Style.paint(button,"BackgroundColor3",hover and "Selected" or "Hover")
                    Style.paint(button,"TextColor3",hover and "Accent" or "Text")
                end
                tint(false)
                Runtime:Connect(button.MouseEnter,function() tint(true) end)
                Runtime:Connect(button.MouseLeave,function() tint(false) end)
                Runtime:Connect(button.MouseButton1Click,function()
                    tint(false)
                    if choose and wanted==item and current==item then choose(key) end
                end)
            end
            half("M1",0,Enum.UserInputType.MouseButton1)
            half("M2",34,Enum.UserInputType.MouseButton2)
            local wheel = panel(body,"Wheel",Themes.TextDim,3)
            wheel.Position = UDim2.fromOffset(30,13)
            wheel.Size = UDim2.fromOffset(6,18)
            wheel.ZIndex = 3
            function Parts.showMouse(callback)
                choose = callback
                request(item)
            end
            function Parts.hideMouse()
                choose = nil
                if wanted==item then request(nil) end
            end
            function Parts.overMouse(p)
                if current~=item or wanted~=item then return false end
                local pos,size = mask.AbsolutePosition,mask.AbsoluteSize
                return p.X>=pos.X and p.X<pos.X+size.X and p.Y>=pos.Y and p.Y<pos.Y+size.Y
            end
        end

        local function figureIcon(button)
            local pieces = {}
            for _,rect in ipairs({{11,2,4,4},{10,7,6,7},{7,7,2,6},{17,7,2,6},{10,15,2,5},{14,15,2,5}}) do
                local part = panel(button,"Segment",Themes.TextDim,1)
                part.Position = UDim2.fromOffset(rect[1],rect[2])
                part.Size = UDim2.fromOffset(rect[3],rect[4])
                table.insert(pieces,part)
            end
            return pieces
        end

        function Drawer.attach(owner,title,body,figure)
            -- UICorner belongs to the sliding shell. Keep scrolling inside its rim.
            local shell = panel(mask,(figure and "Figure_" or "Lists_")..owner.Name,figure and Themes.Background or Themes.Sidebar,0)
            if figure then body.BackgroundTransparency=1 end
            shell.Visible = false
            shell.Size = UDim2.new(1,0,1,0)
            local scroll = Instance.new("ScrollingFrame")
            scroll.Name = "Content"
            scroll.Position = UDim2.fromOffset(0,6)
            scroll.Size = UDim2.new(1,0,1,-12)
            scroll.BackgroundTransparency = 1
            scroll.BorderSizePixel = 0
            scroll.ScrollBarThickness = 3
            Style.paint(scroll,"ScrollBarImageColor3","Accent")
            scroll.Parent = shell
            body.Parent = scroll
            body.Position = UDim2.fromOffset(6,0)
            body.Size = UDim2.new(1,-12,0,Style.Gap.Header+Style.Gap.Inset)
            local eye = Instance.new("TextButton")
            eye.Name = figure and "Figure" or "Eye"
            eye.Text = ""
            eye.Size = UDim2.fromOffset(26,22)
            eye.BackgroundTransparency = 1
            eye.AutoButtonColor = false
            eye.BorderSizePixel = 0
            eye.Parent = owner
            local corner = Instance.new("UICorner")
            corner.CornerRadius = UDim.new(0,4)
            corner.Parent = eye
            local function align()
                eye.Position = figure and UDim2.new(1,-38,0,0) or UDim2.fromOffset(14+math.min(title.TextBounds.X,154),0)
            end
            Runtime:Connect(title:GetPropertyChangedSignal("TextBounds"),align)
            align()
            local item = {owner=owner,body=body,shell=shell,scroll=scroll,eye=eye,width=figure and 184 or nil,lids=figure and figureIcon(eye) or drawEye(eye)}
            paint(item)
            Runtime:Connect(body:GetPropertyChangedSignal("Size"),function()
                if current==item then layout() end
            end)
            Runtime:Connect(eye.MouseEnter,function() item.hover=true; paint(item) end)
            Runtime:Connect(eye.MouseLeave,function() item.hover=false; paint(item) end)
            Runtime:Connect(eye.MouseButton1Click,function()
                Parts.stopInteraction()
                showDialog(nil)
                ContextMenuFrame.Visible = false
                if wanted==item then request(nil) else request(item) end
            end)
        end
    end
