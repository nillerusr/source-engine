-- ============================================================================
--  seng_phys_demo.lua
--  Demonstrates physenv/UTIL/gpGlobals/mathlib/random + CTakeDamageInfo via
--  real ConCommands (console-friendly on singleplayer).
--
--  Commands:
--     seng_gravity     -> read gravity/timestep/globals/random/math
--     seng_dmgtest     -> build + read a CTakeDamageInfo
-- ============================================================================

plugin.log("[seng] phys_demo loading")

local function local_player()
    local players = player.GetAll()
    if #players > 0 then
        return players[1]
    end
    return nil
end

local function read_physics()
    local grav = physenv.GetGravity()
    local step = physenv.GetSimulationTimestep()
    plugin.log("[seng] gravity=(%.0f,%.0f,%.0f) step=%.4f",
        grav.x, grav.y, grav.z, step)
    plugin.log("[seng] gpGlobals tick=" .. tostring(gpGlobals.tickcount)
        .. " curtime=" .. tostring(gpGlobals.curtime)
        .. " framecount=" .. tostring(gpGlobals.framecount))
    plugin.log("[seng] random.Int(1,6)=" .. tostring(random.Int(1, 6))
        .. " mathlib.NormalizeAngle(400)=" .. tostring(mathlib.NormalizeAngle(400)))
    plugin.log("[seng] cvar.GetString('sv_gravity')=" .. tostring(cvar.GetString("sv_gravity")))
end

plugin.register_command("seng_gravity", function(command, args)
    read_physics()
end, "Read gravity/timestep/globals/random/mathlib/cvar")

plugin.register_command("seng_dmgtest", function(command, args)
    local ply = local_player()
    local dmg = CTakeDamageInfo(nil, ply, 5, 0)
    dmg:SetDamage(3)
    local attacker = dmg:GetAttacker()
    plugin.log("[seng] CTakeDamageInfo damage=" .. tostring(dmg:GetDamage())
        .. " type=" .. tostring(dmg:GetDamageType())
        .. " attacker=" .. tostring(attacker and attacker:GetClassname())
        .. " attacker_valid=" .. tostring(attacker and attacker:IsValid()))
end, "Build and inspect a CTakeDamageInfo")

-- Multiplayer chat aliases.
hook.Add("PlayerSay", "seng_phys_chat", function(ply, text)
    if not (ply and ply:IsValid()) then return end
    if text == "!gravity" then
        read_physics()
        return ""
    end
    if text == "!dmgtest" then
        local dmg = CTakeDamageInfo(nil, ply, 5, 0)
        plugin.log("[seng] chat dmg=" .. tostring(dmg:GetDamage()))
        return ""
    end
end)

plugin.log("[seng] phys_demo loaded")