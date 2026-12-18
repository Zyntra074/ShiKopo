-- Single local soundtrack. Never fetch or upload audio.
local Music = {volume=100, status="Sem áudio", paused=false}
do
    local function source()
        local id = tostring(env.ShiKopoMusicId or "")
        local fallback = id:match("^[1-9]%d*$") and "rbxassetid://"..id or nil
        if not isfile then return fallback end
        for _,ext in ipairs({"mp3","ogg","wav"}) do
            local path = "ShiKopo/panzerknacker."..ext
            if isfile(path) then
                local asset = getcustomasset or env.getcustomasset
                if type(asset)~="function" then return fallback,"Áudio local indisponível" end
                return asset(path)
            end
        end
        return fallback
    end

    function Music:start()
        if self.busy or self.sound then return end
        self.busy = true
        local ok,uri,reason = pcall(source)
        self.busy = false
        if not Runtime.Alive then return end
        if not ok or type(uri)~="string" or uri=="" then
            self.status = ok and (reason or "Arquivo ausente") or "Falha ao ler arquivo"
            return
        end
        local sound = Runtime:Own(Instance.new("Sound"))
        local started = pcall(function()
            sound.Name = "ShiKopoMusic"
            sound.Looped = true
            sound.Volume = self.volume/100
            sound.SoundId = uri
            sound.Parent = game:GetService("SoundService")
            sound:Play()
        end)
        if not started then
            Runtime:Release(sound)
            self.status = "Áudio indisponível"
            return
        end
        self.sound = sound
        self.paused = false
        self.status = "Carregando áudio"
        Runtime:Delay(15,function()
            if self.sound==sound and not sound.IsLoaded then
                self.sound = nil
                self.status = "Falha ao carregar"
                Runtime:Release(sound)
                self.refresh()
            end
        end)
    end

    function Music:toggle()
        local sound = self.sound
        if not sound then self:start()
        elseif self.paused then
            sound:Resume()
            self.paused = false
        else
            sound:Pause()
            self.paused = true
        end
        self.refresh()
    end

    function Music:finishIntro()
        self.volume = 15
        self.refresh()
        if self.sound then
            self.fade = TweenService:Create(self.sound,TweenInfo.new(0.35,Enum.EasingStyle.Quad,Enum.EasingDirection.Out),{Volume=self.volume/100})
            self.fade:Play()
        end
    end

    function Music:adjust(delta)
        if self.fade then
            self.fade:Cancel()
            self.fade = nil
        end
        self.volume = math.clamp(self.volume+delta,0,100)
        if self.sound then self.sound.Volume = self.volume/100 end
        self.refresh()
    end

    Music.refresh = function() end
    Music:start()
end
