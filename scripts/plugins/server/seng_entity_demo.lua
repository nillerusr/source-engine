-- ============================================================================
--  seng_entity_demo.lua
--  hlsbpp(/gmod)-style scripted entity registered through the compat bridge.
--  The ENT table uses hlsbpp conventions (__base/__factory/Model/Health/
--  Think/OnTakeDamage); entity.register() forwards it to npcs.Register.
--
--  Spawn from console:   lua_server_exec "seng_demo_spawn"   (see cmd below)
--  In-game via !doll command.
-- ============================================================================

plugin.Manifest({
    version = "1.0.0",
    permissions = { "entity.create", "entity.remove", "resource.precache" }
})

local DOLL_MODEL = "models/props_c17/doll01.mdl"

plugin.log("[seng] entity_demo loading")

-- hlsbpp-style scripted entity table.
ENT = {
    __base   = "CBaseAnimating",
    __factory = "CBaseAnimating",
    __folder = "entities/seng_doll",
    Model    = DOLL_MODEL,
    Health   = 25,

    OnSpawn = function(entindex)
        local ent = ents.GetByIndex(entindex)
        if ent then
            plugin.log("[seng] doll spawned index=" .. tostring(entindex)
                .. " class=" .. tostring(ent:GetClassname()))
        end
    end,

    Think = function(entindex)
        local ent = ents.GetByIndex(entindex)
        if ent and ent:IsValid() then
            -- Pulse a colour once in a while to show the Think hook fires.
            local seq = ent:GetSequence()
            local scale = ent:GetModelScale()
            if (gpGlobals.curtime % 2.0) < 0.05 then
                plugin.log("[seng] doll think seq=" .. tostring(seq)
                    .. " scale=" .. tostring(scale))
            end
        end
    end,

    OnTakeDamage = function(entindex, dmg)
        plugin.log("[seng] doll took damage ent=" .. tostring(entindex)
            .. " dmg=" .. tostring(dmg and dmg:GetDamage()))
    end
}

local ok = entity.register(ENT, "seng_doll")
plugin.log("[seng] entity.register(seng_doll) = " .. tostring(ok))

-- Console helper to spawn one where the player is looking.
local function spawn_doll_for(ply)
    local pos = ply:GetPos() or ply:GetLocalOrigin()
    local doll = ents.Create("seng_doll")
    if not doll then
        plugin.log("[seng] failed to create seng_doll")
        return
    end
    doll:SetPos(pos + Vector(0, 0, 16))
    doll:SetModelScale(1.2)
    plugin.log("[seng] spawned seng_doll at (%.0f,%.0f,%.0f)",
        pos.x, pos.y, pos.z)
end

hook.Add("PlayerSay", "seng_entity_demo_cmd", function(ply, text)
    if ply and ply:IsValid() and text == "!doll" then
        spawn_doll_for(ply)
        return ""
    end
end)

plugin.register_command("seng_demo_spawn", function(command, args)
    local players = player.GetAll()
    if #players > 0 then
        spawn_doll_for(players[1])
    end
end, "Spawn a seng_doll test entity")

plugin.log("[seng] entity_demo loaded")