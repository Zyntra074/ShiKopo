local Music = {
    soundId = "rbxassetid://126967842691483",
    title = "mono larp 333",
    startSeconds = 13,
    introDuration = 1.5,
    volume = 10, status = "Sem áudio", paused = false,
}
do
    function Music:start()
        if self.sound or not Runtime.Alive then return end
        local sound = Runtime:Own(Instance.new("Sound"))
        local started = pcall(function()
            sound.Name = "ShiKopoMusic"
            sound.Looped = true
            sound.Volume = self.volume/100
            sound.SoundId = self.soundId
            sound.Parent = game:GetService("SoundService")
            sound.TimePosition = self.startSeconds
            Runtime:Connect(sound.DidLoop,function()
                sound.TimePosition = self.startSeconds
            end)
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

    function Music:fadeTo(target,duration)
        Runtime:SetJob("MusicFade",false)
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
    if Music.sound then Music:fadeTo(30,Music.introDuration) end
end
