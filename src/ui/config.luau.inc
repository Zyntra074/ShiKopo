-- ==========================================
-- VOIDWARE UI LIBRARY
-- ==========================================
local VoidLib = {}
local function Notify(msg)
    pcall(function()
        game:GetService("StarterGui"):SetCore("SendNotification", {Title="ShiKopo", Text=tostring(msg), Duration=3})
    end)
end

-- Shared desktop styles. Only explicit roles change when switching palettes.
local Style = {
    Font = {Body=Enum.Font.Roboto, Control=Enum.Font.Roboto, Title=Enum.Font.GothamMedium},
    Size = {Micro=10, Caption=12, Detail=12, Body=12, Control=13, Brand=15, Heading=21},
    Radius = {Panel=4, Control=3},
    Gap = {Row=1, Section=6, Inset=4, Header=22},
    Motion = TweenInfo.new(0.11, Enum.EasingStyle.Quad, Enum.EasingDirection.Out),
    Names = {"Iris", "Jade", "Rosa"},
    Palettes = {
        Iris = {Accent="#B8ACFF", Action="#6649C5", Selected="#302949", Hover="#303139"},
        Jade = {Accent="#72E4C6", Action="#116F60", Selected="#183D37", Hover="#303139"},
        Rosa = {Accent="#FFA9CB", Action="#AB346A", Selected="#472338", Hover="#303139"},
    },
    Bindings = setmetatable({}, {__mode="k"}),
}
local Themes = {
    Background = Color3.fromHex("#101115"),
    Sidebar = Color3.fromHex("#15161B"),
    GroupDB = Color3.fromHex("#1A1B21"),
    Element = Color3.fromHex("#1E2027"),
    Field = Color3.fromHex("#2B2D37"),
    Border = Color3.fromHex("#32343F"),
    Track = Color3.fromHex("#626778"),
    Text = Color3.fromHex("#F5F5FA"),
    White = Color3.fromHex("#FFFFFF"),
    Danger = Color3.fromHex("#FF8999"),
    DangerSurface = Color3.fromHex("#40212B"),
    MultiSelected = Color3.fromHex("#FF77C6"),
    Favorite = Color3.fromHex("#FFD66B"),
    TextDim = Color3.fromHex("#B1B4C4"),
}

-- Keep original names in persisted settings, favorites and search.
local captions = {
    ["Click TP PL"]="Escolher alvo", ["Click TP"]="Ir ao alvo", ["Ativar Minimapa"]="Ativar",
    ["Reload no Server"]="Servidor",
    ["Reload"]="Reconectar", ["Salvar Configurações"]="Salvar ajustes",
    ["Carregar Configurações"]="Carregar ajustes", ["Descarregar HUB"]="Fechar ShiKopo",
    ["Resetar Cursor (Emergência)"]="Restaurar cursor", ["Tecla Soltar Cursor"]="Soltar cursor",
    ["Aimbot Principal"]="Aim", ["Ativar Aimbot"]="Aimbot", ["Ativar AutoShot"]="Ativar",
    ["Ativar Anti-AFK"]="Ativar", ["Selecionar/Ativar Auto Click"]="Ativar",
    ["Shift Lock Livre (Corpo Desbloqueado)"]="Shift Lock",
    ["Ativar ESP (Box)"]="ESP", ["Minimapa (Radar)"]="Minimapa",
    ["Respawn Onde Morreu"]="Renascer no local", ["TP Time"]="Equipe",
    ["Tp player"]="TP de jogador", ["TP Click"]="TP por clique",
    ["Partes do Corpo"]="Partes do corpo", ["Perfil de desempenho"]="Perfil",
    ["Exceção Jogadores"]="Ignorar jogadores", ["Exceção Times"]="Ignorar equipes",
}
local originalLabels = setmetatable({}, {__mode="k"})
function Style.caption(node,text)
    originalLabels[node] = captions[text] and text or nil
    node.Text = captions[text] or text
end

function Style.paint(node, property, role)
    local roles = Style.Bindings[node]
    if Style.Palettes.Iris[role] then
        roles = roles or {}
        Style.Bindings[node] = roles
        roles[property] = role
    elseif roles then
        roles[property] = nil
    end
    node[property] = Themes[role]
end

function Style.apply(name)
    for role,hex in pairs(Style.Palettes[name]) do
        Themes[role] = Color3.fromHex(hex)
    end
    for node,roles in pairs(Style.Bindings) do
        if node.Parent then
            for property,role in pairs(roles) do node[property] = Themes[role] end
        end
    end
end
Style.apply(Style.Names[1])

local HttpService = game:GetService("HttpService")
local FOLDER_NAME = "ShiKopo"
local FILE_PATH = FOLDER_NAME .. "/Config.json"

local function EnsureFolder()
    if isfolder and makefolder then
        pcall(function()
            if not isfolder(FOLDER_NAME) then
                makefolder(FOLDER_NAME)
            end
        end)
    end
end

-- Importa sem apagar os originais nem sobrescrever arquivos já existentes.
local function ImportLegacyData()
    if not (isfile and readfile and writefile) then return end
    EnsureFolder()
    for _, name in ipairs({"Config.json", "Config.json.bak", "Favorites.json"}) do
        local ok, err = pcall(function()
            local destination = FOLDER_NAME .. "/" .. name
            local source = Legacy.Folder .. "/" .. name
            if not isfile(destination) and isfile(source) then
                local content = readfile(source)
                assert(#content <= 1024*1024, "Arquivo legado muito grande")
                writefile(destination, content)
                assert(readfile(destination) == content, "Importação incompleta")
            end
        end)
        if not ok then Runtime:Report("importação de " .. name, err) end
    end
end
ImportLegacyData()

local function DecodeData(data)
    local b64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"
    data = string.gsub(data, '[^'..b64..'=]', '')
    return (data:gsub('.', function(x)
        if (x == '=') then return '' end
        local r,b='',b64:find(x)-1
        for i=6,1,-1 do r=r..(b%2^i-b%2^(i-1)>0 and '1' or '0') end
        return r
    end):gsub('%d%d%d%d%d%d%d%d', function(x)
        local c=0
        for i=1,8 do c=c+(x:sub(i,i)=='1' and 2^(8-i) or 0) end
        return string.char(c)
    end))
end

local ConfigManager = {Controls={}, LastError=nil, LastRecovery=false}
function ConfigManager:Register(key, control)
    assert(type(key)=="string" and control and type(control.Get)=="function" and type(control.Set)=="function","Contrato de configuração inválido: "..tostring(key))
    assert(not self.Controls[key],"Chave de configuração duplicada: "..key)
    self.Controls[key]=control
end
local function validData(value, depth)
    depth=depth or 0
    local kind=type(value)
    if kind=="boolean" then return true end
    if kind=="number" then return value==value and math.abs(value)<10000000 end
    if kind=="string" then return #value<=256 end
    if kind~="table" or depth>5 then return false end
    local count=0
    for key,item in pairs(value) do
        count=count+1
        if count>300 or (type(key)~="string" and type(key)~="number") or not validData(item,depth+1) then return false end
    end
    return true
end
function ConfigManager:Validate(key,value)
    local control=self.Controls[key]
    if not control then return true end
    if not validData(value) then return false end
    if control.Validate then return control.Validate(value) end
    local readOk,current=pcall(control.Get)
    if not readOk then return false end
    local expected=type(current)
    return type(value)==expected
end
local function transient(key)
    return key=="tpTarget" or key=="tpTeam" or key:match("^lista:.*:Exceção Times$")
end
local function playerList(key)
    return key:match("^lista:.*:Exceção Jogadores$")
end
local function sameData(a,b)
    if a==b then return true end
    if type(a)~="table" or type(b)~="table" then return false end
    for k,v in pairs(a) do if not sameData(v,b[k]) then return false end end
    for k in pairs(b) do if a[k]==nil then return false end end
    return true
end
local autoPath = FOLDER_NAME.."/Automatic.json"
function ConfigManager:Save(path)
    path=path or FILE_PATH
    self.LastError=nil
    if not writefile then self.LastError="Executor sem escrita de arquivos"; return false end
    local data={SchemaVersion=2,Controls={},Keys={},UnlockKey=getgenv().UnlockMouseKey.Name}
    for key,control in pairs(self.Controls) do
        if transient(key) then continue end
        local ok,value=pcall(control.Get)
        if not ok or not self:Validate(key,value) then self.LastError="Não foi possível ler "..key; return false end
        if playerList(key) then value=table.find(value,"Amigos") and {"Amigos"} or {} end
        data.Controls[key]=value
        if control.GetKey then
            local keyOk,binding=pcall(control.GetKey)
            if not keyOk or not binding or not Runtime:Binding(binding) then self.LastError="Atalho inválido: "..key; return false end
            data.Keys[key]=binding.Name
        end
    end
    data.Desktop=self.ReadDesktop()
    if path==autoPath and sameData(data,self.LastAuto) then return true end
    EnsureFolder()
    local ok,encoded=pcall(function() return HttpService:JSONEncode(data) end)
    if not ok then self.LastError=tostring(encoded); return false end
    local ready,reason=self:Prepare(encoded)
    if not ready then self.LastError=reason; return false end
    local saved,err=pcall(function()
        if isfile and readfile and isfile(path) then
            local previous=readfile(path)
            if previous==encoded then return end
            local valid,reason,unsupported=self:Prepare(previous)
            if unsupported then error(reason) end
            if valid then
                writefile(path..".bak",previous)
                assert(readfile(path..".bak")==previous,"Backup incompleto")
            end
        end
        -- Staging e backup: não assumir renamefile/atomicidade em APIs de executor.
        writefile(path..".tmp",encoded)
        if readfile then assert(readfile(path..".tmp")==encoded,"Verificação da escrita falhou") end
        writefile(path,encoded)
        if readfile then assert(readfile(path)==encoded,"Arquivo final incompleto") end
        if delfile then pcall(delfile,path..".tmp") end
    end)
    if not saved then self.LastError=tostring(err) end
    if saved and path==autoPath then self.LastAuto=HttpService:JSONDecode(encoded) end
    return saved
end
function ConfigManager:Prepare(content)
    local ok,result,reason,unsupported=pcall(function()
        assert(#content<=1024*1024,"Arquivo de configuração muito grande")
        local decoded,data=pcall(function() return HttpService:JSONDecode(content) end)
        if not decoded then data=HttpService:JSONDecode(DecodeData(content)) end
        assert(type(data)=="table","Configuração precisa ser um objeto")
        local values,bindings,unlock=data,{},data.UnlockKey
        if data.SchemaVersion==2 then
            values=data.Controls
            if data.Keys~=nil then bindings=data.Keys end
        elseif data.SchemaVersion~=nil then
            return nil,"Versão de configuração não suportada",true
        else
            assert(data.Controls==nil and data.Keys==nil,"Versão de configuração ausente")
            if unlock==nil then unlock=data.unlockKey end
        end
        assert(type(values)=="table" and type(bindings)=="table","Estrutura de configuração inválida")
        if values.aimbotAimAssist~=nil and values.aimAssistEnabled==nil then
            values.aimAssistEnabled = values.aimbotAimAssist==true and values.aimbotEnabled==true
            if values.aimAssistEnabled then values.aimbotEnabled=false end
            values.aimAssistFOV = values.aimbotFOV
            values.aimAssistSmoothness = values.aimbotSmoothness
            bindings.aimAssistEnabled = bindings.aimbotEnabled
        end
        if values.aimSmoothness==nil then
            if values.aimAssistEnabled==true or values.aimbotFOV==nil then
                values.aimbotFOV = values.aimAssistFOV or values.aimbotFOV
            end
            if values.aimbotEasing~=nil and values.aimAssistEnabled~=true then
                assert(type(values.aimbotEasing)=="number","Suavização inválida")
                values.aimSmoothness = math.round(20/math.clamp(values.aimbotEasing,1,10)-1)
            else
                values.aimSmoothness = values.aimAssistSmoothness
            end
        end
        if type(values.espNames)=="table" and type(values.espNames.Enabled)=="boolean" then
            values.espNames=values.espNames.Enabled
        end
        if unlock~=nil then
            assert(type(unlock)=="string" and Runtime:Binding(unlock),"Tecla de cursor inválida (UnlockKey)")
        end
        if data.Desktop~=nil then self.CheckDesktop(data.Desktop) end
        local ordered={}
        for key,value in pairs(values) do
            assert(type(key)=="string","Nome de controle inválido")
            if self.Controls[key] and not transient(key) then
                if playerList(key) then
                    assert(type(value)=="table","Lista inválida")
                    local keep=table.find(value,"Amigos") and {"Amigos"} or {}
                    for _,item in ipairs(self.Controls[key].Get()) do
                        if item~="Amigos" then table.insert(keep,item) end
                    end
                    values[key],value=keep,keep
                end
                assert(self:Validate(key,value),"Tipo ou valor inválido em "..key)
                table.insert(ordered,key)
            end
        end
        local hasBinding=false
        for key,value in pairs(bindings) do
            assert(type(key)=="string" and type(value)=="string","Atalho inválido em "..tostring(key))
            local control=self.Controls[key]
            if control then
                assert(control.SetKey and Runtime:Binding(value),"Atalho inválido em "..key)
                hasBinding=true
            end
        end
        assert(#ordered>0 or unlock~=nil or hasBinding,"Configuração sem ajustes reconhecidos")
        return {Values=values,Bindings=bindings,Unlock=unlock,Ordered=ordered,Desktop=data.Desktop}
    end)
    if not ok then return nil,tostring(result) end
    return result,reason,unsupported
end
function ConfigManager:Decode(path)
    local ok,content=pcall(function()
        assert(isfile and readfile and isfile(path),"Arquivo não encontrado")
        return readfile(path)
    end)
    if not ok then return nil,tostring(content) end
    return self:Prepare(content)
end
function ConfigManager:Load(path)
    path=path or FILE_PATH
    self.LastError,self.LastRecovery=nil,false
    local plan,err,unsupported=self:Decode(path)
    local recovery=false
    if not plan and not unsupported then
        plan=self:Decode(path..".bak")
        recovery=plan~=nil
    end
    if not plan then self.LastError=err; return false end
    local values,bindings,unlock,ordered=plan.Values,plan.Bindings,plan.Unlock,plan.Ordered
    local old,oldKeys={},{}
    table.sort(ordered,function(a,b)
        local function rank(key)
            if key=="performanceProfile" then return 0 end
            if key:match("Enabled$") then return 2 end
            return 1
        end
        if rank(a)==rank(b) then return a<b end
        return rank(a)<rank(b)
    end)
    for key,control in pairs(self.Controls) do
        local ok,value=pcall(control.Get)
        if not ok then self.LastError="Não foi possível ler estado anterior de "..key; return false end
        old[key]=value
        if control.GetKey then oldKeys[key]=control.GetKey() end
    end
    local oldUnlock=getgenv().UnlockMouseKey
    local oldDesktop=plan.Desktop and self.ReadDesktop()
    local function apply(control,value)
        local failures=Runtime.FailureSerial
        local ok,result=pcall(control.Set,value)
        assert(ok and result~=false and Runtime.FailureSerial==failures,"Falha ao aplicar controle")
    end
    local ok,failure=pcall(function()
        for key,control in pairs(self.Controls) do
            if key:match("Enabled$") and type(old[key])=="boolean" then apply(control,false) end
        end
        for key,value in pairs(bindings) do
            local control=self.Controls[key]
            if control then control.SetKey(Runtime:Binding(value)) end
        end
        for _,key in ipairs(ordered) do apply(self.Controls[key],values[key]) end
        -- Os toggles que não estavam no arquivo mantêm o estado anterior.
        for key,value in pairs(old) do
            if key:match("Enabled$") and values[key]==nil then apply(self.Controls[key],value) end
        end
        if unlock then
            getgenv().UnlockMouseKey=Runtime:Binding(unlock)
            if self.ShowCursorKey then self.ShowCursorKey(getgenv().UnlockMouseKey) end
        end
        if plan.Desktop then self.ApplyDesktop(plan.Desktop) end
    end)
    if not ok then
        if oldDesktop then pcall(self.ApplyDesktop,oldDesktop) end
        for key,value in pairs(old) do
            if key:match("Enabled$") and type(value)=="boolean" then pcall(self.Controls[key].Set,false) end
        end
        for key,value in pairs(oldKeys) do pcall(self.Controls[key].SetKey,value) end
        for _,key in ipairs(ordered) do pcall(self.Controls[key].Set,old[key]) end
        for key,value in pairs(old) do if values[key]==nil then pcall(self.Controls[key].Set,value) end end
        getgenv().UnlockMouseKey=oldUnlock
        if self.ShowCursorKey then self.ShowCursorKey(oldUnlock) end
        self.LastError=tostring(failure)
        return false
    end
    self.LastRecovery=recovery
    return true
end

