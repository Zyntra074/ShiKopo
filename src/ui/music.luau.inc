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
        local duration,target = 3.5,15
        if not self.sound then
            self.volume = target
            self.refresh()
            return
        end
        local initial,elapsed = self.volume,0
        Runtime:SetJob("MusicFade",true,RunService.Heartbeat,0,function(dt)
            elapsed += dt
            local t = elapsed+1e-6>=duration and 1 or elapsed/duration
            -- Smoothstep keeps the slope continuous at both ends.
            local blend = t*t*(3-2*t)
            self.volume = initial+(target-initial)*blend
            self.sound.Volume = self.volume/100
            self.refresh()
            if t==1 then Runtime:SetJob("MusicFade",false) end
        end)
    end

    function Music:adjust(delta)
        Runtime:SetJob("MusicFade",false)
        self.volume = math.clamp(math.round(self.volume)+delta,0,100)
        if self.sound then self.sound.Volume = self.volume/100 end
        self.refresh()
    end

    Music.refresh = function() end
    Music:start()
end
