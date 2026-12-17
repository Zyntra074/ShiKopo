-- ============================================
-- [1.5] GLOBAL DYNAMIC TEAM & FFA MANAGER
-- ============================================
local TeamManager = (function()
    local Players = game:GetService("Players")
    local Teams = game:GetService("Teams")
    local LocalPlayer = Players.LocalPlayer

    -- Valida se o time do jogador é uma instância real e ativa dentro do serviço Teams
    local function GetValidTeam(p)
        if not p then return nil end
        if p.Neutral then return nil end
        local t = p.Team
        if t and typeof(t) == "Instance" and t:IsA("Team") and t.Parent == Teams then
            return t
        end
        return nil
    end

    -- Detecta se o jogo está em modo FFA / Todos contra Todos (pasta Teams vazia ou com <= 1 time)
    local cachedFfa, cacheUntil = true, 0
    local function refreshTeams() cacheUntil=0 end
    Runtime:Connect(Teams.ChildAdded,refreshTeams)
    Runtime:Connect(Teams.ChildRemoved,refreshTeams)
    local function IsFFAMode()
        if os.clock()<cacheUntil then return cachedFfa end
        cacheUntil=os.clock()+1
        local success, allTeams = pcall(function() return Teams:GetTeams() end)
        if not success or not allTeams or #allTeams <= 1 then
            cachedFfa=true; return cachedFfa
        end

        local activeTeamsCount = 0
        for _, t in ipairs(allTeams) do
            if t.Parent == Teams then
                activeTeamsCount = activeTeamsCount + 1
            end
        end

        cachedFfa=activeTeamsCount<=1; return cachedFfa
    end

    local function IsAlly(targetPlayer)
        if not targetPlayer or targetPlayer == LocalPlayer then return true end
        
        -- Se a pasta Teams foi deletada ou só tem 1 time: é FFA (ninguém é aliado exceto você!)
        if IsFFAMode() then
            return false
        end

        local myTeam = GetValidTeam(LocalPlayer)
        local targetTeam = GetValidTeam(targetPlayer)

        -- 1. Se ambos têm times ativos e válidos dentro de Teams
        if myTeam and targetTeam then
            return myTeam == targetTeam
        end

        -- 2. Suporte para jogos que usam player.TeamColor diretamente (sem instâncias em Teams)
        if not LocalPlayer.Neutral and not targetPlayer.Neutral then
            if LocalPlayer.TeamColor and targetPlayer.TeamColor then
                return LocalPlayer.TeamColor == targetPlayer.TeamColor
            end
        end

        -- Se algum jogador não tem time dentro de Teams e não tem a mesma cor de time, é neutro/inimigo
        return false
    end

    local function GetPlayerColor(targetPlayer)
        if not targetPlayer then return Color3.fromRGB(255, 255, 255) end

        -- 1. Se estiver em modo Solo / FFA (pasta Teams vazia/deletada):
        -- Ignora cores antigas residuais que ficaram na memória e aplica cor limpa padrão para todos
        if IsFFAMode() then
            return Color3.fromRGB(255, 255, 255)
        end

        -- 2. Se estiver em modo de Times (Teams possui 2 ou mais times):
        local validTeam = GetValidTeam(targetPlayer)
        if validTeam then
            if validTeam.TeamColor and validTeam.TeamColor.Color then
                return validTeam.TeamColor.Color
            end
            if targetPlayer.TeamColor and targetPlayer.TeamColor.Color then
                return targetPlayer.TeamColor.Color
            end
        end

        -- 3. Fallback para jogadores sem time ativo
        return Color3.fromRGB(255, 255, 255)
    end

    return {
        GetValidTeam = GetValidTeam,
        IsFFAMode = IsFFAMode,
        IsAlly = IsAlly,
        IsEnemy = function(p) return not IsAlly(p) end,
        GetPlayerColor = GetPlayerColor
    }
end)()

