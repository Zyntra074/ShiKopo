do
    local prefix = FOLDER_NAME.."/Perfil-"
    local flag = FOLDER_NAME.."/Automatic.txt"
    local timer,enabled,starting=nil,false,false
    -- listfiles pode continuar retornando um caminho que isfile já confirmou ausente.
    local deleted={}
    local function normalizeName(name)
        if type(name)~="string" then return end
        name=name:match("^%s*(.-)%s*$")
        if name=="" or #name>96 or not utf8.len(name) or utf8.len(name)>40
            or name:find('[%c<>:"/\\|?*]') or name:find("..",1,true) or name:sub(-1)=="." then return end
        return name
    end
    function ConfigManager:Profiles()
        if not listfiles then return {},"Digite o nome para carregar" end
        EnsureFolder()
        local ok,paths=pcall(listfiles,FOLDER_NAME)
        if not ok or type(paths)~="table" then return {},"Falha ao listar saves" end
        local names,stale={},{}
        for _,path in ipairs(paths) do
            local file=path:gsub("\\","/"):match("([^/]+)$")
            local name=file and file:match("^Perfil%-(.+)%.json$")
            if name and name==normalizeName(name) then
                local key=name:lower()
                if deleted[key] then
                    local checked,exists=pcall(isfile,prefix..name..".json")
                    if not checked or not exists then stale[key]=true; continue end
                end
                table.insert(names,name)
            end
        end
        deleted=stale
        table.sort(names)
        return names
    end
    function ConfigManager:Profile(name,writing,overwrite)
        name=normalizeName(name)
        if not name then return false,"Use um nome válido de até 40 caracteres" end
        if not (isfile and readfile) then return false,"Leitura de arquivos indisponível" end
        local path=prefix..name..".json"
        if writing then
            local ok,exists=pcall(isfile,path)
            if not ok then return false,"Falha ao consultar o perfil" end
            if exists and not overwrite then return false,"Confirme a substituição",true end
            if self:Save(path) then
                deleted[name:lower()]=nil
                return true,"Perfil salvo"
            end
        elseif self:Load(path) then
            return true,self.LastRecovery and "Backup carregado" or "Perfil carregado"
        end
        return false,self.LastError
    end
    function ConfigManager:DeleteProfile(name,confirmed)
        name=normalizeName(name)
        if not name then return false,"Escolha um save válido" end
        if not (isfile and delfile) then return false,"Exclusão indisponível" end
        local path=prefix..name..".json"
        local ok,removed=pcall(function()
            local found=false
            -- O principal fica por último para evitar que o backup ressuscite o perfil.
            for _,suffix in ipairs({".tmp",".bak",""}) do
                local file=path..suffix
                if isfile(file) then
                    if confirmed~=name then return "confirm" end
                    delfile(file)
                    assert(not isfile(file))
                    found=true
                end
            end
            return found
        end)
        if not ok then return false,"Falha ao excluir o save" end
        if removed=="confirm" then return false,"Excluir "..name.."?",name end
        deleted[name:lower()]=true
        if not removed then return false,"Save não encontrado",nil,name end
        return true,"Save excluído",nil,name
    end
    local function alert(message)
        pcall(function()
            game:GetService("StarterGui"):SetCore("SendNotification",{Title="ShiKopo",Text=message,Duration=5})
        end)
    end
    function ConfigManager:Flush()
        if not enabled or self.Flushing then return true end
        self.Flushing=true
        local ok,result=pcall(self.Save,self,autoPath)
        self.Flushing=false
        if not ok or not result then
            if not self.AutoError then alert("Falha ao salvar sessão. "..tostring(ok and self.LastError or result)) end
            self.AutoError=true
            return false
        end
        self.AutoError=nil
        return true
    end
    local function poll()
        if not enabled or not Runtime.Alive then return end
        ConfigManager:Flush()
        if enabled and Runtime.Alive then timer=Runtime:Delay(2,poll) end
    end
    function ConfigManager:SetAutomatic(on)
        if enabled==on then return true end
        if not starting then
            local ok,err=pcall(function()
                assert(readfile and isfile and writefile,"O executor precisa ler e gravar arquivos")
                EnsureFolder()
                if on then
                    self.LastAuto=nil
                    assert(self:Save(autoPath),self.LastError)
                end
                local value=on and "1" or "0"
                writefile(flag,value)
                assert(readfile(flag)==value,"Preferência não confirmada")
            end)
            if not ok then alert(tostring(err)); return false end
        end
        Runtime:Cancel(timer)
        enabled=on
        if on then timer=Runtime:Delay(2,poll) end
        return true
    end
    function ConfigManager:StartAutomatic()
        Runtime:AddCleanup(function() self:Flush() end)
        Runtime:Connect(Players.PlayerRemoving,function(other)
            if other==player then self:Flush() end
        end)
        if not (isfile and readfile) then return end
        local ok,state=pcall(function() return isfile(flag) and readfile(flag) end)
        if not ok then alert("Falha ao ler a preferência de salvamento"); return end
        if state~="1" then return end
        local loaded,success=pcall(self.Load,self,autoPath)
        if not loaded or not success then
            alert("Sessão não carregada. Salvamento pausado. "..tostring(loaded and self.LastError or success))
            return
        end
        if self.LastRecovery then alert("Sessão recuperada do backup") end
        starting=true
        self.Automatic.Set(true)
        starting=false
    end
end
