#pragma once
// Auto-generated from seng_entity_bridge.lua by the build helper.
static const char s_SEngEntityBridge[] =
R"SEENG(
-- ============================================================================
--  seng_entity_bridge.lua
--  hlsbpp(/gmod)-style ENT/SWEP/gamemode conventions bridged onto the
--  existing plugin runtime's custom weapon/npc registration.
--
--  Installed into every plugin's environment by InstallLuaSEngCompat via
--  luaL_loadstring. Scripts can use either the hlsbpp table style
--      ENT = { __base = "CBaseAnimating", __factory = "CBaseAnimating",
--              Model = "models/x.mdl", ... }
--      entity.register(ENT, "my_ent")
--  or the native plugin API (npcs.Register / weapons.Register).
-- ============================================================================

-- entity.register(ENT, name): register a scripted entity through the plugin
-- runtime's custom-npc path (it supports model/health + Think/OnSpawn hooks).
entity = entity or {}
function entity.register(ENT, name)
    if type(ENT) ~= "table" then return false end
    name = name or ""
    local def = {}
    def.model = ENT.Model or ENT.__model
    def.health = ENT.Health or ENT.__health or 100
    def.native_ai = false
    def.OnSpawn = ENT.OnSpawn or ENT.Initialize
    def.Think = ENT.Think
    def.OnTakeDamage = ENT.OnTakeDamage
    if npcs and npcs.Register then
        npcs.Register(name, def)
        return true
    end
    return false
end

-- weapon.register(SWEP, name): register a scripted weapon through the plugin
-- runtime's custom-weapon path.
weapon = weapon or {}
function weapon.register(SWEP, name)
    if type(SWEP) ~= "table" then return false end
    name = name or ""
    local def = {}
    def.model = SWEP.WorldModel or SWEP.__model
    def.view_model = SWEP.ViewModel or SWEP.__viewmodel
    def.ammo_type = SWEP.Primary and SWEP.Primary.Ammo or SWEP.__ammo or "AR2"
    def.clip_size = (SWEP.Primary and SWEP.Primary.ClipSize) or SWEP.__clipsize or 30
    def.OnSpawn = SWEP.OnSpawn or SWEP.Initialize
    def.Think = SWEP.Think
    def.PrimaryAttack = SWEP.PrimaryAttack
    def.SecondaryAttack = SWEP.SecondaryAttack
    def.Reload = SWEP.Reload
    if weapons and weapons.Register then
        weapons.Register(name, def)
        return true
    end
    return false
end

-- entity.get(name): look up a registered scripted entity (compat shim).
function entity.get(name)
    local ents = ents
    if ents and ents.FindByClass then
        local list = ents.FindByClass(name)
        if list and #list > 0 then return list[1] end
    end
    return nil
end

-- gamemode table + _GAMEMODE/GM bookkeeping (pure Lua, hlsbpp semantics).
-- gamemode.register(GM, name, base) is called from the gamemode's init.lua.
gamemode = gamemode or {}
_GAMEMODE = _GAMEMODE or {}
GM = _GAMEMODE

function gamemode.register(GMTable, name, base)
    _GAMEMODE = GMTable or {}
    _GAMEMODE.__name = name
    _GAMEMODE.__base = base or "base"
    GM = _GAMEMODE
    return true
end

-- Returns the active gamemode name (fallback to the cvar).
function gamemode.get()
    if _GAMEMODE and _GAMEMODE.__name then return _GAMEMODE.__name end
    return "base"
end)SEENG";
