    Main.ClipsDescendants = true
    Runtime.ToggleMenu = function()
        if not welcomed then return end
        Main.Visible = not Main.Visible
        if ToggleBtn then ToggleBtn.Visible = not Main.Visible end
        if not Main.Visible then
            showDialog(nil)
            ContextMenuFrame.Visible = false
            if filter.IsFocused and filter:IsFocused() then filter:ReleaseFocus() end
        end
    end
    Runtime:Connect(minimize.MouseButton1Click, Runtime.ToggleMenu)
    Runtime:Connect(UserInputService.InputBegan, function(input, gp)
        if not gp and not getgenv().IsBindingKey and input.KeyCode == Enum.KeyCode.RightShift then
            Runtime.ToggleMenu()
        end
    end)
    local function resizeWindow()
        reflow()
        center(FavHUDFrame,FavHUDFrame.Size.X.Offset,FavHUDFrame.Size.Y.Offset)
        ContextMenuFrame.Visible = false
    end
    Runtime:Connect(ScreenGui:GetPropertyChangedSignal("AbsoluteSize"), resizeWindow)
    resizeWindow()

    return Window, ScreenGui
end

