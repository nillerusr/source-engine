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

-- Build a `self` userdata for a method-style SWEP from its entity index.
-- Uses the compat layer's CBaseEntity/CBaseCombatWeapon metatables so the
-- SWEP methods (GetOwner/Clip1/WeaponSound/...) resolve on it.
local function weapon_self(entindex)
    if ents and ents.GetByIndex then
        return ents.GetByIndex(entindex)
    end
    return nil
end

-- Wrap a method-style SWEP function (SWEP:PrimaryAttack) into the plugin
-- runtime's callback signature function(entindex, damage, attacker, ...).
local function wrap_method(SWEP, methodName)
    local fn = SWEP[methodName]
    if type(fn) ~= "function" then
        return nil
    end
    return function(entindex, ...)
        local self = weapon_self(entindex)
        if self and SWEP[methodName] then
            return SWEP[methodName](self, ...)
        end
        return nil
    end
end

function weapon.register(SWEP, name)
    if type(SWEP) ~= "table" then return false end
    name = name or ""
    local def = {}
    def.model = SWEP.WorldModel or SWEP.__model
    def.view_model = SWEP.ViewModel or SWEP.__viewmodel
    def.ammo_type = SWEP.Primary and SWEP.Primary.Ammo or SWEP.__ammo or "AR2"
    def.clip_size = (SWEP.Primary and SWEP.Primary.ClipSize) or SWEP.__clipsize or 30
    def.clip1 = SWEP.Primary and SWEP.Primary.DefaultClip or SWEP.__clip1 or nil
    def.damage = SWEP.Damage or SWEP.__damage or nil
    def.spread = SWEP.Spread or SWEP.__spread or nil
    def.fire_rate = SWEP.Primary and SWEP.Primary.Delay or SWEP.__firerate or nil
    def.shots = SWEP.Primary and SWEP.Primary.NumShots or SWEP.__shots or nil
    def.distance = SWEP.__distance or nil

    -- Method-style SWEP: wrap each lifecycle method so `self` is the weapon.
    def.OnSpawn = wrap_method(SWEP, "Initialize") or wrap_method(SWEP, "OnSpawn")
    def.Think = wrap_method(SWEP, "Think")
    def.PrimaryAttack = wrap_method(SWEP, "PrimaryAttack")
    def.SecondaryAttack = wrap_method(SWEP, "SecondaryAttack")
    def.Reload = wrap_method(SWEP, "Reload")
    def.OnDeploy = wrap_method(SWEP, "Deploy")
    def.OnHolster = wrap_method(SWEP, "Holster")
    def.OnRemove = wrap_method(SWEP, "OnRemove")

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
end