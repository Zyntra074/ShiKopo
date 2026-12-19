local Music = {
    soundId = "rbxassetid://126967842691483",
    title = "mono larp 333",
    startSeconds = 13, fadeSeconds = 16.5, stopSeconds = 19,
    introDuration = 1.5,
    volume = 10, status = "Sem áudio", paused = false,
}
do
    local function smooth(t)
        return t*t*(3-2*t)
    end

    function Music:stop()
        Runtime:SetJob("MusicFade",false)
        Runtime:SetJob("MusicExit",false)
        local sound = self.sound
        self.sound,self.exitLevel = nil,nil
        self.volume,self.paused,self.finished,self.status = 0,false,true,"Encerrada"
        sound.Volume = 0
        sound:Stop()
        Runtime:Release(sound)
        self.refresh()
    end

    -- A restricted settings API must never prevent normal playback.
    local function masterVolume()
        return UserSettings():GetService("UserGameSettings").MasterVolume
    end
    function Music:muted()
        local ok,value = pcall(masterVolume)
        return ok and value==0
    end

    function Music:start()
        if self.sound or not Runtime.Alive then return end
        if self:muted() then
            self.status = "Roblox no mudo"
            self.refresh()
            return
        end
        Runtime:SetJob("MusicWaitVolume",false)
        if self.finished and self.volume==0 then self.volume = 10 end
        self.finished = false
        local sound = Runtime:Own(Instance.new("Sound"))
        local started = pcall(function()
            sound.Name = "ShiKopoMusic"
            sound.Looped = false
            sound.Volume = self.volume/100
            sound.SoundId = self.soundId
            sound.Parent = game:GetService("SoundService")
            sound.TimePosition = self.startSeconds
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
        -- Follow the track clock so pauses and buffering do not consume the outro.
        Runtime:SetJob("MusicExit",true,RunService.Heartbeat,0,function()
            local position = sound.TimePosition
            if position>=self.stopSeconds then
                self:stop()
                return
            end
            if self.paused or position<self.fadeSeconds then return end
            if not self.exitLevel then
                Runtime:SetJob("MusicFade",false)
                self.exitLevel = self.volume
            end
            local remaining = (self.stopSeconds-position)/(self.stopSeconds-self.fadeSeconds)
            self.volume = self.exitLevel*smooth(remaining)
            sound.Volume = self.volume/100
            self.refresh()
        end)
        Runtime:Delay(15,function()
            if self.sound==sound and not sound.IsLoaded then
                Runtime:SetJob("MusicExit",false)
                Runtime:SetJob("MusicFade",false)
                self.exitLevel = nil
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
        if self.exitLevel or self.finished then return end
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
            local blend = smooth(t)
            self.volume = initial+(target-initial)*blend
            self.sound.Volume = self.volume/100
            self.refresh()
            if t==1 then Runtime:SetJob("MusicFade",false) end
        end)
    end

    function Music:adjust(delta)
        Runtime:SetJob("MusicFade",false)
        self.volume = math.clamp(math.round(self.exitLevel or self.volume)+delta,0,100)
        if self.exitLevel then
            self.exitLevel = self.volume
            local remaining = math.clamp((self.stopSeconds-self.sound.TimePosition)/(self.stopSeconds-self.fadeSeconds),0,1)
            self.volume = self.exitLevel*smooth(remaining)
        end
        if self.sound then self.sound.Volume = self.volume/100 end
        self.refresh()
    end

    Music.refresh = function() end
    Music:start()
    if Music.sound then
        Music:fadeTo(30,Music.introDuration)
    elseif Music.status=="Roblox no mudo" then
        -- Keep the six-second clip intact while the user adjusts the game volume.
        local elapsed = 0
        Runtime:SetJob("MusicWaitVolume",true,RunService.Heartbeat,0.25,function(dt)
            elapsed += dt
            if elapsed>=15 then
                Runtime:SetJob("MusicWaitVolume",false)
                Music.status = "Aguardando play"
                Music.refresh()
            elseif not Music:muted() then
                Music:start()
                Music.refresh()
            end
        end)
    end
end
