    -- Drag do Main é gerenciado por MakeDraggable(Main) na inicialização

    -- Toggle Logic (Right Shift)
    local uiOpen = true
    local expandedSize=isMobile and UDim2.new(0.7,0,0.7,0) or UDim2.new(0,650,0,480)
    Runtime.ToggleMenu=function()
        uiOpen=not uiOpen
        Main.Visible=uiOpen
        Main.Size=expandedSize
        Main.BackgroundTransparency=0
    end
    Main.ClipsDescendants = true -- Required for size animation
    Runtime:Connect(UserInputService.InputBegan, function(input, gp)
        if not gp and not getgenv().IsBindingKey and input.KeyCode == Enum.KeyCode.RightShift then
            uiOpen = not uiOpen
            if uiOpen then
                Main.Visible = true
                Main.ClipsDescendants = true
                TweenService:Create(Main, TweenInfo.new(0.5, Enum.EasingStyle.Back, Enum.EasingDirection.Out), {Size = expandedSize, BackgroundTransparency = 0}):Play()
                 if Main:FindFirstChild("UIStroke") then
                    TweenService:Create(Main.UIStroke, TweenInfo.new(0.5), {Transparency = 0.5}):Play()
                end
            else
                local tween = TweenService:Create(Main, TweenInfo.new(0.5, Enum.EasingStyle.Back, Enum.EasingDirection.In), {Size = UDim2.new(0, 650, 0, 0), BackgroundTransparency = 1})
                if Main:FindFirstChild("UIStroke") then
                    TweenService:Create(Main.UIStroke, TweenInfo.new(0.5), {Transparency = 1}):Play()
                end
                tween:Play()
                Runtime:Once(tween.Completed, function()
                    if not uiOpen then Main.Visible = false end
                end)
            end
        end
    end)

    return Window, ScreenGui
end

