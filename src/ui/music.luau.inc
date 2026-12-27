local Music = {
    soundId = "rbxassetid://126967842691483",
    startSeconds = 13, fadeSeconds = 16.5, stopSeconds = 19,
    introDuration = 1.5,
    volume = 10,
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
        self.volume = 0
        if not sound then return end
        sound.Volume = 0
        if sound.IsPlaying then sound:Stop() end
        Runtime:Release(sound)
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
        local opened = os.clock()
        local sound = Runtime:Own(Instance.new("Sound"))
        local started = pcall(function()
            sound.Name = "ShiKopoMusic"
            sound.Looped = false
            sound.Volume = self.volume/100
            sound.SoundId = self.soundId
            sound.Parent = game:GetService("SoundService")
        end)
        if not started then
            Runtime:Release(sound)
            return
        end
        self.sound = sound
        local playing = false
        local function update()
            local elapsed = os.clock()-opened
            if elapsed>=self.stopSeconds-self.startSeconds then
                self:stop()
                return
            end
            if not playing then
                if elapsed>=self.introDuration then
                    self:stop()
                    return
                end
                if not sound.IsLoaded then return end
                local ok = pcall(function()
                    sound.TimePosition = self.startSeconds+elapsed
                    sound:Play()
                end)
                if not ok then self:stop(); return end
                playing = true
            end
            local position = math.max(sound.TimePosition,self.startSeconds+elapsed)
            if position>=self.stopSeconds then
                self:stop()
                return
            end
            if position<self.fadeSeconds then return end
            if not self.exitLevel then
                Runtime:SetJob("MusicFade",false)
                self.exitLevel = self.volume
            end
            local remaining = (self.stopSeconds-position)/(self.stopSeconds-self.fadeSeconds)
            self.volume = self.exitLevel*smooth(remaining)
            sound.Volume = self.volume/100
        end
        Runtime:SetJob("MusicExit",true,RunService.Heartbeat,0,update)
        update()
    end

    function Music:fadeTo(target,duration)
        if self.exitLevel then return end
        Runtime:SetJob("MusicFade",false)
        if not self.sound then
            self.volume = target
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
            if t==1 then Runtime:SetJob("MusicFade",false) end
        end)
    end

    if not Music:muted() then
        Music:start()
        if Music.sound then Music:fadeTo(30,Music.introDuration) end
    end
end
