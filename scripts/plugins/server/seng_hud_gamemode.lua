-- ============================================================================
--  seng_hud_gamemode.lua
--  Demonstrates the _GAMEMODE/GM bookkeeping plus timer/Color/HUD helpers.
--  Shows a gamemode-style Think loop that pulses a color every few seconds.
-- ============================================================================

plugin.log("[seng] hud_gamemode loading")

-- hlsbpp-style gamemode registration.
gamemode.register({
    __name = "seng_demo",
    __base = "base",
    Initialize = function()
        plugin.log("[seng] gamemode Initialize")
    end,
    Think = function()
        -- called from the hook below
    end,
    PlayerSpawn = function(ply)
        if ply and ply:IsValid() then
            ply:SetHealth(ply:GetMaxHealth())
            ply:SetArmor(50)
            plugin.log("[seng] gamemode PlayerSpawn -> health " .. tostring(ply:GetHealth())
                .. " armor " .. tostring(ply:GetArmor()))
        end
    end
}, "seng_demo", "base")

plugin.log("[seng] gamemode.get() = " .. tostring(gamemode.get()))
plugin.log("[seng] _GAMEMODE.__name = " .. tostring(_GAMEMODE.__name))

-- Pulse a HUD color + message periodically to prove timer + Color + HUD.
local pulse_count = 0
timer.Create("seng_hud_pulse", 5.0, 0, function()
    pulse_count = pulse_count + 1
    local col = Color(255, pulse_count * 8 % 255, 0, 255)
    plugin.hud.message("[seng] pulse #" .. tostring(pulse_count))
    plugin.log("[seng] timer pulse #" .. tostring(pulse_count)
        .. " color=( " .. tostring(col.r) .. ", " .. tostring(col.g) .. " )")
end)

-- A one-shot after 1s.
timer.Simple(1.0, function()
    plugin.log("[seng] one-shot timer fired; GM == _GAMEMODE : "
        .. tostring(GM == _GAMEMODE))
end)

hook.Add("PlayerSpawn", "seng_hud_gamemode_spawn", function(ply)
    if _GAMEMODE and _GAMEMODE.PlayerSpawn then
        _GAMEMODE.PlayerSpawn(ply)
    end
end)

plugin.log("[seng] hud_gamemode loaded")