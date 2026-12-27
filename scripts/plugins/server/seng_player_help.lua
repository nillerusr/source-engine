-- ============================================================================
--  seng_player_help.lua
--  Player query/demo commands exposed as real ConCommands (usable from the
--  console on singleplayer, since "!xxx" in console is parsed as a command
--  by the engine, not as chat). Chat versions remain for multiplayer.
--
--  Commands:
--     seng_help            -> list commands
--     seng_pos [player]    -> position/angles/velocity
--     seng_self            -> your stats (health/armor/team/grounded)
--     seng_give <class>    -> give a weapon/item classname
-- ============================================================================

plugin.log("[seng] player_help loading")

local function local_player()
    local players = player.GetAll()
    if #players > 0 then
        return players[1]
    end
    return nil
end

local function tell(ply, msg)
    if ply and ply.ChatPrint then
        ply:ChatPrint(msg)
    else
        plugin.log(msg)
    end
end

plugin.register_command("seng_help", function(command, args)
    local ply = local_player()
    tell(ply, "[seng] commands: seng_pos  seng_self  seng_give <class>")
end, "List seng player-help commands")

plugin.register_command("seng_pos", function(command, args)
    local ply = local_player()
    if not ply then
        plugin.log("[seng] no player found")
        return
    end
    local pos = ply:GetPos() or ply:GetLocalOrigin()
    local ang = ply:GetAngles()
    local vel = ply:GetVelocity()
    local msg = string.format("[seng] pos=(%.0f,%.0f,%.0f) ang=(%.0f,%.0f,%.0f) vel=(%.1f,%.1f,%.1f)",
        pos.x, pos.y, pos.z, ang.x, ang.y, ang.z, vel.x, vel.y, vel.z)
    tell(ply, msg)
end, "Print your position/angles/velocity")

plugin.register_command("seng_self", function(command, args)
    local ply = local_player()
    if not ply then
        plugin.log("[seng] no player found")
        return
    end
    local name = ply:Nick() or ply:GetName()
    local msg = string.format("[seng] name=%s health=%d maxhealth=%d team=%d onground=%s",
        tostring(name), ply:GetHealth(), ply:GetMaxHealth(), ply:GetTeam(),
        tostring(ply:IsOnGround()))
    tell(ply, msg)
end, "Print your health/armor/team/ground state")

plugin.register_command("seng_give", function(command, args)
    local ply = local_player()
    local classname = args and args[1]
    if not ply then
        plugin.log("[seng] no player found")
        return
    end
    if not classname or classname == "" then
        tell(ply, "[seng] usage: seng_give <classname>")
        return
    end
    local item = ply:Give(classname)
    if item then
        tell(ply, "[seng] gave " .. classname .. " (index " .. tostring(item:EntIndex()) .. ")")
    else
        tell(ply, "[seng] could not give " .. classname)
    end
end, "Give a weapon/item classname")

-- Multiplayer chat aliases (kept for MP servers).
hook.Add("PlayerSay", "seng_player_help_chat", function(ply, text)
    if not (ply and ply:IsValid()) then return end
    if text == "!help" then
        tell(ply, "[seng] commands: !pos  !self  !give <class>  (or console: seng_pos etc)")
        return ""
    end
    if text == "!pos" then
        local pos = ply:GetPos() or ply:GetLocalOrigin()
        tell(ply, string.format("[seng] pos=(%.0f,%.0f,%.0f)", pos.x, pos.y, pos.z))
        return ""
    end
    if text == "!self" then
        tell(ply, string.format("[seng] health=%d maxhealth=%d team=%d onground=%s",
            ply:GetHealth(), ply:GetMaxHealth(), ply:GetTeam(), tostring(ply:IsOnGround())))
        return ""
    end
end)

plugin.log("[seng] player_help loaded")