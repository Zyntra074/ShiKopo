    function Window:Tab(name)
        local TabBtn = Instance.new("TextButton")
        TabBtn.Size = UDim2.new(1, -20, 0, 35)
        TabBtn.Position = UDim2.new(0, 10, 0, 0)
        TabBtn.BackgroundColor3 = Themes.Sidebar
        TabBtn.BackgroundTransparency = 1
        TabBtn.Text = "    " .. name
        TabBtn.Font = Enum.Font.GothamMedium
        TabBtn.TextSize = 14
        TabBtn.TextColor3 = Themes.TextDim
        TabBtn.TextXAlignment = Enum.TextXAlignment.Left
        TabBtn.Parent = TabContainer
        local TabCorner = Instance.new("UICorner"); TabCorner.CornerRadius = UDim.new(0, 6); TabCorner.Parent = TabBtn

        local TabPage = Instance.new("ScrollingFrame")
        TabPage.Size = UDim2.new(1, -10, 1, -10) -- Margin Right and Bottom fixed
        TabPage.Position = UDim2.new(0, 5, 0, 0) -- Margin Left
        TabPage.BackgroundTransparency = 1
        TabPage.BorderSizePixel = 0
        TabPage.ScrollBarThickness = 2
        TabPage.ScrollBarImageColor3 = Themes.Accent
        TabPage.Visible = false
        TabPage.Parent = Pages
        
        -- Fix Scrolling & Padding
        local layout = Instance.new("UIListLayout"); layout.Padding = UDim.new(0, 8); layout.Parent = TabPage; layout.SortOrder = Enum.SortOrder.LayoutOrder
        local padding = Instance.new("UIPadding"); padding.PaddingTop = UDim.new(0, 2); padding.PaddingBottom = UDim.new(0, 10); padding.PaddingLeft = UDim.new(0, 2); padding.PaddingRight = UDim.new(0, 10); padding.Parent = TabPage

        -- Automatic Canvas Size
        Runtime:Connect(layout:GetPropertyChangedSignal("AbsoluteContentSize"), function()
            TabPage.CanvasSize = UDim2.new(0, 0, 0, layout.AbsoluteContentSize.Y + 20)
        end)

        local TabObj = {Active = false}
        
        Runtime:Connect(TabBtn.MouseButton1Click, function()
            for _, t in pairs(Window.Tabs) do
                if t.Page.Visible then
                    t.Page.Visible = false
                end
                t.Btn.TextColor3 = Themes.TextDim
                t.Btn.BackgroundTransparency = 1
            end
            
            TabPage.Visible = true
            -- Fade In Animation
            TabPage.CanvasPosition = Vector2.new(0,0) -- Reset scroll? Optional.
            -- Start transparent/offset?
            -- Since Roblox UI doesn't have "CanvasTransparency", we simulate by animating children or just slide in?
            -- Let's do a simple fade in effect if possible, but scrollingframes are tricky.
            -- Simplest valid animation: Update Button style instantly, pop page in.
            
            TabBtn.TextColor3 = Themes.Text
            TabBtn.BackgroundTransparency = 0
            TabBtn.BackgroundColor3 = Themes.Accent
            
            -- Slide/Pop Effect for Button
            TabBtn.Size = UDim2.new(1, -25, 0, 35)
            TweenService:Create(TabBtn, TweenInfo.new(0.3, Enum.EasingStyle.Elastic), {Size = UDim2.new(1, -20, 0, 35)}):Play()
        end)
        
        if #Window.Tabs == 0 then
            TabPage.Visible = true
            TabBtn.TextColor3 = Themes.Text
            TabBtn.BackgroundTransparency = 0
            TabBtn.BackgroundColor3 = Themes.Accent
        end
        table.insert(Window.Tabs, {Btn = TabBtn, Page = TabPage})
        
        -- Group Logic
        function TabObj:Group(text)
            local GroupFrame = Instance.new("Frame")
            GroupFrame.Size = UDim2.new(1, 0, 0, 0) -- Auto Size
            GroupFrame.BackgroundColor3 = Themes.GroupDB
            GroupFrame.BorderSizePixel = 0
            GroupFrame.ClipsDescendants = true -- Fix animation overflow
            GroupFrame.Parent = TabPage
            local GC = Instance.new("UICorner"); GC.CornerRadius = UDim.new(0, 8); GC.Parent = GroupFrame
            local GStroke = Instance.new("UIStroke"); GStroke.Color = Color3.fromRGB(50,50,55); GStroke.Thickness = 1; GStroke.Transparency = 0.5; GStroke.Parent = GroupFrame
            
            local GTitle = Instance.new("TextLabel")
            GTitle.Text = text
            GTitle.Size = UDim2.new(1, -20, 0, 30)
            GTitle.Position = UDim2.new(0, 10, 0, 0)
            GTitle.BackgroundTransparency = 1
            GTitle.Font = Enum.Font.GothamBold
            GTitle.TextSize = 12
            GTitle.TextColor3 = Themes.TextDim
            GTitle.TextXAlignment = Enum.TextXAlignment.Left
            GTitle.Parent = GroupFrame
            
            local Container = Instance.new("Frame")
            Container.Size = UDim2.new(1, -10, 0, 0)
            Container.Position = UDim2.new(0, 5, 0, 30)
            Container.BackgroundTransparency = 1
            Container.Parent = GroupFrame
            
            local GLayout = Instance.new("UIListLayout"); GLayout.Padding = UDim.new(0, 5); GLayout.Parent = Container; GLayout.SortOrder = Enum.SortOrder.LayoutOrder
            
            Runtime:Connect(GLayout:GetPropertyChangedSignal("AbsoluteContentSize"), function()
                local newHeight = GLayout.AbsoluteContentSize.Y
                Container.Size = UDim2.new(1, -10, 0, newHeight + 5)
                TweenService:Create(GroupFrame, TweenInfo.new(0.3, Enum.EasingStyle.Quad, Enum.EasingDirection.Out), {Size = UDim2.new(1, 0, 0, newHeight + 40)}):Play()
            end)
            
            local GroupObj = {ConfigPrefix=text}

            -- Helper for Element Backgrounds
            local function CreateElementFrame(modName)
                local EFrame = Instance.new("Frame")
                EFrame.Size = UDim2.new(1, 0, 0, 36)
                EFrame.BackgroundColor3 = Themes.Element
                EFrame.Parent = Container
                local EC = Instance.new("UICorner"); EC.CornerRadius = UDim.new(0, 6); EC.Parent = EFrame
                if modName then
                    AttachSocketInteractions(EFrame, modName)
                end
                return EFrame
            end

            -- Criador de Hubs Secundários (Sub-Windows/Modais Arrastáveis com Engrenagem)
            local function CreateSubWindow(titleText)
                local SubWindowFrame = Instance.new("Frame")
                SubWindowFrame.Name = "SubHub_" .. titleText:gsub("%s+", "")
                SubWindowFrame.Size = UDim2.new(0, 360, 0, 260)
                SubWindowFrame.Position = UDim2.new(0.5, -180, 0.5, -130)
                SubWindowFrame.BackgroundColor3 = Themes.Background
                SubWindowFrame.BorderSizePixel = 0
                SubWindowFrame.ZIndex = 80
                SubWindowFrame.Visible = false
                SubWindowFrame.Parent = ScreenGui

                local SubCorner = Instance.new("UICorner"); SubCorner.CornerRadius = UDim.new(0, 10); SubCorner.Parent = SubWindowFrame
                local SubStroke = Instance.new("UIStroke"); SubStroke.Color = Themes.Accent; SubStroke.Transparency = 0.4; SubStroke.Thickness = 1; SubStroke.Parent = SubWindowFrame

                -- Header do Hub Secundário
                local Header = Instance.new("Frame")
                Header.Size = UDim2.new(1, 0, 0, 40)
                Header.BackgroundColor3 = Themes.Sidebar
                Header.BorderSizePixel = 0
                Header.ZIndex = 81
                Header.Parent = SubWindowFrame

                MakeDraggable(Header, SubWindowFrame)
                local HeaderCorner = Instance.new("UICorner"); HeaderCorner.CornerRadius = UDim.new(0, 10); HeaderCorner.Parent = Header
                local HeaderFix = Instance.new("Frame"); HeaderFix.Size = UDim2.new(1, 0, 0, 10); HeaderFix.Position = UDim2.new(0, 0, 1, -10); HeaderFix.BackgroundColor3 = Themes.Sidebar; HeaderFix.BorderSizePixel = 0; HeaderFix.ZIndex = 81; HeaderFix.Parent = Header

                local GearIconHeader = Instance.new("ImageLabel")
                GearIconHeader.Size = UDim2.new(0, 18, 0, 18)
                GearIconHeader.Position = UDim2.new(0, 12, 0.5, -9)
                GearIconHeader.BackgroundTransparency = 1
                GearIconHeader.Image = "rbxassetid://6031280882"
                GearIconHeader.ImageColor3 = Themes.Accent
                GearIconHeader.ZIndex = 82
                GearIconHeader.Parent = Header

                local SubTitle = Instance.new("TextLabel")
                SubTitle.Text = titleText
                SubTitle.Font = Enum.Font.GothamBold
                SubTitle.TextSize = 13
                SubTitle.TextColor3 = Themes.Text
                SubTitle.Size = UDim2.new(1, -75, 1, 0)
                SubTitle.Position = UDim2.new(0, 36, 0, 0)
                SubTitle.BackgroundTransparency = 1
                SubTitle.TextXAlignment = Enum.TextXAlignment.Left
                SubTitle.ZIndex = 82
                SubTitle.Parent = Header

                -- Botão X Vermelho de Fechar
                local CloseBtn = Instance.new("TextButton")
                CloseBtn.Text = "X"
                CloseBtn.Font = Enum.Font.GothamBold
                CloseBtn.TextSize = 12
                CloseBtn.TextColor3 = Color3.fromRGB(255, 80, 80)
                CloseBtn.BackgroundColor3 = Color3.fromRGB(55, 25, 30)
                CloseBtn.Size = UDim2.new(0, 24, 0, 24)
                CloseBtn.Position = UDim2.new(1, -32, 0.5, -12)
                CloseBtn.ZIndex = 83
                CloseBtn.Parent = Header
                local CBCorner = Instance.new("UICorner"); CBCorner.CornerRadius = UDim.new(0, 6); CBCorner.Parent = CloseBtn

                Runtime:Connect(CloseBtn.MouseButton1Click, function()
                    local closeTween = TweenService:Create(SubWindowFrame, TweenInfo.new(0.2, Enum.EasingStyle.Quad, Enum.EasingDirection.In), {Size = UDim2.new(0, 360, 0, 0), BackgroundTransparency = 1})
                    closeTween:Play()
                    Runtime:Once(closeTween.Completed, function()
                        SubWindowFrame.Visible = false
                        SubWindowFrame.Size = UDim2.new(0, 360, 0, 260)
                        SubWindowFrame.BackgroundTransparency = 0
                    end)
                end)

                -- Container de Rolagem dos elementos
                local SubContent = Instance.new("ScrollingFrame")
                SubContent.Size = UDim2.new(1, -16, 1, -50)
                SubContent.Position = UDim2.new(0, 8, 0, 44)
                SubContent.BackgroundTransparency = 1
                SubContent.BorderSizePixel = 0
                SubContent.ScrollBarThickness = 2
                SubContent.ScrollBarImageColor3 = Themes.Accent
                SubContent.ZIndex = 81
                SubContent.Parent = SubWindowFrame

                local SubLayout = Instance.new("UIListLayout"); SubLayout.Padding = UDim.new(0, 6); SubLayout.SortOrder = Enum.SortOrder.LayoutOrder; SubLayout.Parent = SubContent
                local SubPad = Instance.new("UIPadding"); SubPad.PaddingTop = UDim.new(0, 4); SubPad.PaddingBottom = UDim.new(0, 8); SubPad.PaddingLeft = UDim.new(0, 4); SubPad.PaddingRight = UDim.new(0, 8); SubPad.Parent = SubContent

                Runtime:Connect(SubLayout:GetPropertyChangedSignal("AbsoluteContentSize"), function()
                    SubContent.CanvasSize = UDim2.new(0, 0, 0, SubLayout.AbsoluteContentSize.Y + 16)
                end)

                -- Construtor de Elementos do Sub-Hub
                local SubGroupObj = {}
                local function CreateSubElementFrame()
                    local SEFrame = Instance.new("Frame")
                    SEFrame.Size = UDim2.new(1, 0, 0, 36)
                    SEFrame.BackgroundColor3 = Themes.Element
                    SEFrame.ZIndex = 82
                    SEFrame.Parent = SubContent
                    local SEC = Instance.new("UICorner"); SEC.CornerRadius = UDim.new(0, 6); SEC.Parent = SEFrame
                    return SEFrame
                end

