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
    ["Acesso Rápido (Favoritos)"]="Favoritos", ["Reload no Server"]="Servidor",
    ["Reload"]="Reconectar", ["Salvar Configurações"]="Salvar ajustes",
    ["Carregar Configurações"]="Carregar ajustes", ["Descarregar HUB"]="Fechar ShiKopo",
    ["Resetar Cursor (Emergência)"]="Restaurar cursor", ["Tecla Soltar Cursor"]="Soltar cursor",
    ["Aimbot Principal"]="Aimbot", ["Ativar Aimbot"]="Ativar", ["Ativar AutoShot"]="Ativar",
    ["Ativar Anti-AFK"]="Ativar", ["Selecionar/Ativar Auto Click"]="Ativar",
    ["Shift Lock Livre (Corpo Desbloqueado)"]="Shift Lock",
    ["Ativar ESP (Box)"]="ESP", ["Alerta de Ameaça (High Alert)"]="Alerta de ameaça",
    ["High Alert (Bordas)"]="Mostrar nas bordas", ["Minimapa (Radar)"]="Minimapa",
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
function ConfigManager:Save()
    self.LastError=nil
    EnsureFolder()
    if not writefile then self.LastError="Executor sem escrita de arquivos"; return false end
    local data={SchemaVersion=2,Controls={},Keys={},UnlockKey=getgenv().UnlockMouseKey.Name}
    for key,control in pairs(self.Controls) do
        local ok,value=pcall(control.Get)
        if not ok or not self:Validate(key,value) then self.LastError="Não foi possível ler "..key; return false end
        data.Controls[key]=value
        if control.GetKey then
            local keyOk,binding=pcall(control.GetKey)
            if not keyOk or not binding or not Runtime:Binding(binding) then self.LastError="Atalho inválido: "..key; return false end
            data.Keys[key]=binding.Name
        end
    end
    local ok,encoded=pcall(function() return HttpService:JSONEncode(data) end)
    if not ok then self.LastError=tostring(encoded); return false end
    local saved,err=pcall(function()
        if isfile and readfile and isfile(FILE_PATH) then
            local previous=readfile(FILE_PATH)
            local valid=pcall(function() return HttpService:JSONDecode(previous) end)
            if valid then writefile(FILE_PATH..".bak",previous) end
        end
        -- Staging e backup: não assumir renamefile/atomicidade em APIs de executor.
        writefile(FILE_PATH..".tmp",encoded)
        if readfile then assert(readfile(FILE_PATH..".tmp")==encoded,"Verificação da escrita falhou") end
        writefile(FILE_PATH,encoded)
        if readfile then assert(readfile(FILE_PATH)==encoded,"Arquivo final incompleto") end
        if delfile then pcall(delfile,FILE_PATH..".tmp") end
    end)
    if not saved then self.LastError=tostring(err) end
    return saved
end
function ConfigManager:Decode(path)
    local ok,value=pcall(function()
        assert(isfile and readfile and isfile(path),"Arquivo não encontrado")
        local content=readfile(path)
        assert(#content<=1024*1024,"Arquivo de configuração muito grande")
        local decodedOk,decoded=pcall(function() return HttpService:JSONDecode(content) end)
        if not decodedOk then decoded=HttpService:JSONDecode(DecodeData(content)) end
        assert(type(decoded)=="table","Configuração precisa ser um objeto")
        return decoded
    end)
    if ok then return value end
    return nil,value
end
function ConfigManager:Load()
    self.LastError,self.LastRecovery=nil,false
    local data,err=self:Decode(FILE_PATH)
    if not data then
        data,err=self:Decode(FILE_PATH..".bak")
        self.LastRecovery=data~=nil
    end
    if not data then self.LastError=tostring(err); return false end
    if data.SchemaVersion and data.SchemaVersion~=2 then self.LastError="Versão de configuração não suportada"; return false end
    local values=data.SchemaVersion==2 and data.Controls or data
    local bindings=data.SchemaVersion==2 and data.Keys or {}
    if type(values)~="table" or type(bindings)~="table" then self.LastError="Estrutura de configuração inválida"; return false end
    -- Old name settings included a size slider. Preserve the switch only.
    if type(values.espNames)=="table" and type(values.espNames.Enabled)=="boolean" then
        values.espNames=values.espNames.Enabled
    end
    local unlock=data.UnlockKey or data.unlockKey
    if unlock then
        local key=Runtime:Binding(unlock)
        if not key then self.LastError="Tecla de cursor inválida"; return false end
    end
    local old,oldKeys,ordered={},{},{}
    for key,value in pairs(values) do
        if self.Controls[key] then
            if not self:Validate(key,value) then self.LastError="Tipo ou valor inválido em "..key; return false end
            table.insert(ordered,key)
        end
    end
    for key,value in pairs(bindings) do
        local control=self.Controls[key]
        if control then
            if not control.SetKey or not Runtime:Binding(value) then self.LastError="Atalho inválido em "..key; return false end
        end
    end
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
    end)
    if not ok then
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
    return true
end


