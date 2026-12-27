-- ============================================================================
--  lua_seng_compat_test.lua
--  Server-side smoke test for the hlsbpp(/gmod)-style compat layer
--  (InstallLuaSEngCompat): globals, enums, named tables and class metatables.
--
--  Install: copy to scripts/plugins/server/ (or the device's srceng game dir)
--  then either run the map normally or:  lua_server_load lua_seng_compat_test.lua
--
--  NOTE: the first part runs at plugin load (before the map is up, so the
--  world/physics are unavailable). Map-dependent checks run from the first
--  game_frame hook instead.
-- ============================================================================

plugin.log("[seng] compat test loading")

-- ---------------------------------------------------------------------------
-- 1. Globals: _R, _E, CLIENT/SERVER, print/type/include (load-time safe)
-- ---------------------------------------------------------------------------
plugin.log("[seng] _R type = " .. type(_R))
plugin.log("[seng] _E type = " .. type(_E))
plugin.log("[seng] CLIENT = " .. tostring(CLIENT) .. " SERVER = " .. tostring(SERVER))

-- ---------------------------------------------------------------------------
-- 2. Enums (load-time safe)
-- ---------------------------------------------------------------------------
plugin.log("[seng] CONTENTS.SOLID = " .. tostring(_E.CONTENTS.SOLID))
plugin.log("[seng] CONTENTS.WATER = " .. tostring(CONTENTS.WATER))
plugin.log("[seng] MASK.SHOT      = " .. tostring(MASK.SHOT))
plugin.log("[seng] SURF.SKY       = " .. tostring(SURF.SKY))
plugin.log("[seng] CONTENTS.SOLID == 1 : " .. tostring(CONTENTS.SOLID == 1))

-- ---------------------------------------------------------------------------
-- 3. Named tables safe at load (mathlib/random; engine has partial data)
-- ---------------------------------------------------------------------------
plugin.log("[seng] random.Int(1,100)        = " .. tostring(random.Int(1, 100)))
plugin.log("[seng] random.Float(0,1)        = " .. tostring(random.Float(0, 1)))
plugin.log("[seng] mathlib.NormalizeAngle(380) = " .. tostring(mathlib.NormalizeAngle(380)))

-- Vector constructor + field access.
local a = Vector(3, 4, 5)
plugin.log("[seng] vector table x=" .. tostring(a.x) .. " y=" .. tostring(a.y) .. " z=" .. tostring(a.z))

-- ---------------------------------------------------------------------------
-- 5. Newly added: include() + value-type classes + more enums.
-- ---------------------------------------------------------------------------
plugin.log("[seng] IN.ATTACK = " .. tostring(IN.ATTACK))
plugin.log("[seng] IN.JUMP   = " .. tostring(IN.JUMP))
plugin.log("[seng] FCVAR.CHEAT = " .. tostring(FCVAR.CHEAT))
plugin.log("[seng] FCVAR.ARCHIVE = " .. tostring(FCVAR.ARCHIVE))
plugin.log("[seng] COLLISION_GROUP.PLAYER = " .. tostring(COLLISION_GROUP.PLAYER))
plugin.log("[seng] COLLISION_GROUP.NONE   = " .. tostring(COLLISION_GROUP.NONE))

plugin.log("[seng] type(Color(1,2,3,4))  = " .. type(Color(1, 2, 3, 4)))
local c = Color(10, 20, 30, 255)
plugin.log("[seng] Color r,g,b,a = " .. tostring(c.r) .. "," .. tostring(c.g) .. ","
    .. tostring(c.b) .. "," .. tostring(c.a))
c.r = 99
plugin.log("[seng] Color after c.r=99 -> r=" .. tostring(c.r))

plugin.log("[seng] QAngle(30,60,90) = " .. tostring(QAngle(30, 60, 90)))
local qa = QAngle(1, 2, 3)
plugin.log("[seng] QAngle pitch,yaw,roll = " .. tostring(qa.pitch) .. "," .. tostring(qa.yaw) .. ","
    .. tostring(qa.roll))

-- ---------------------------------------------------------------------------
-- 4. Map-dependent checks: deferred until the first game frame.
-- ---------------------------------------------------------------------------
local done_diag = false

hook.Add("PlayerInitialSpawn", "seng_compat_join", function(ply, playerName)
    if ply and ply:IsValid() then
        plugin.log("[seng] " .. tostring(playerName) .. " joined")
        plugin.log("[seng]   class=" .. tostring(ply:GetClassname())
            .. " name=" .. tostring(ply:GetName())
            .. " type()=" .. type(ply))
        plugin.log("[seng]   team=" .. tostring(ply:GetTeam())
            .. " onground=" .. tostring(ply:IsOnGround()))
    end
end)

hook.Add("PlayerSpawn", "seng_compat_spawn", function(ply)
    if not (ply and ply:IsValid()) then return end
    plugin.log("[seng] player spawn health=" .. tostring(ply:GetHealth())
        .. " maxhealth=" .. tostring(ply:GetMaxHealth()))
    ply:SetHealth(ply:GetMaxHealth())
    plugin.log("[seng]   after SetHealth: " .. tostring(ply:GetHealth()))
end)

hook.Add("Think", "seng_compat_diag", function()
    if done_diag then return end
    done_diag = true

    plugin.log("[seng] === map-active diagnostics ===")

    -- engine / globals
    plugin.log("[seng] engine.GetLevelName()    = " .. tostring(engine.GetLevelName()))
    plugin.log("[seng] engine.GetMaxClients()   = " .. tostring(engine.GetMaxClients()))
    plugin.log("[seng] engine.GetGameDirectory()= " .. tostring(engine.GetGameDirectory()))
    plugin.log("[seng] gpGlobals.tickcount      = " .. tostring(gpGlobals.tickcount))
    plugin.log("[seng] gpGlobals.curtime        = " .. tostring(gpGlobals.curtime))
    plugin.log("[seng] gpGlobals.framecount     = " .. tostring(gpGlobals.framecount))
    plugin.log("[seng] gpGlobals.maxClients     = " .. tostring(gpGlobals.maxClients))

    -- filesystem / cvar
    plugin.log("[seng] filesystem.FileExists('scripts/plugins/server/lua_seng_compat_test.lua') = "
        .. tostring(filesystem.FileExists("scripts/plugins/server/lua_seng_compat_test.lua")))
    plugin.log("[seng] cvar.GetString('sv_cheats') = " .. tostring(cvar.GetString("sv_cheats")))
    plugin.log("[seng] cvar.GetInt('sv_cheats')    = " .. tostring(cvar.GetInt("sv_cheats")))

    -- physenv
    local grav = physenv.GetGravity()
    plugin.log("[seng] physenv.GetGravity() = (" .. tostring(grav.x) .. ","
        .. tostring(grav.y) .. "," .. tostring(grav.z) .. ")")
    plugin.log("[seng] physenv.GetSimulationTimestep() = " .. tostring(physenv.GetSimulationTimestep()))

    -- entity class metatables via gEntList (CBaseHandle userdata)
    local world = gEntList.FindEntityByClassname(nil, "worldspawn")
    plugin.log("[seng] worldspawn class    = " .. tostring(world and world:GetClassname()))
    plugin.log("[seng] worldspawn IsValid  = " .. tostring(world and world:IsValid()))
    plugin.log("[seng] worldspawn EntIndex = " .. tostring(world and world:EntIndex()))
    plugin.log("[seng] worldspawn type()   = " .. type(world))  -- "entity" via __type
    plugin.log("[seng] gEntList.Count()    = " .. tostring(gEntList.Count()))

    -- UTIL.TraceLine: returns CBaseHandle-backed entity when it hits something.
    local hit = UTIL.TraceLine(Vector(0, 0, 0), Vector(0, 0, 4096))
    plugin.log("[seng] UTIL.TraceLine hit = " .. tostring(hit and hit:GetClassname()))

    -- include(): loads a file in the plugin sandbox environment.
    include("scripts/plugins/server/included_lib")
    plugin.log("[seng] include() seng_lib_hello = " .. tostring(seng_lib_hello()))

    -- CTakeDamageInfo
    local dmg = CTakeDamageInfo(world, world, 25, 0)  -- 0 == DMG_GENERIC
    dmg:SetDamage(50)
    plugin.log("[seng] CTakeDamageInfo damage = " .. tostring(dmg:GetDamage())
        .. " attacker=" .. tostring(dmg:GetAttacker() and dmg:GetAttacker():GetClassname()))

    -- Sequence / model scale methods on an animated entity (the player once present).
    local p0 = player.GetAll()[1]
    if p0 then
        plugin.log("[seng] player seq=" .. tostring(p0:GetSequence())
            .. " scale=" .. tostring(p0:GetModelScale()))
        p0:SetModelScale(1.5)
        plugin.log("[seng] player scale after SetModelScale(1.5) = " .. tostring(p0:GetModelScale()))
        p0:SetModelScale(1.0)
    end

    -- player list (legacy runtime userdata, now with hlsbpp method names folded in)
    local players = player.GetAll()
    plugin.log("[seng] player.GetAll() count = " .. tostring(#players))
    for _, p in ipairs(players) do
        if p:IsValid() then
            plugin.log("[seng]   player " .. tostring(p:Nick())
                .. " userid=" .. tostring(p:GetUserID())
                .. " health=" .. tostring(p:GetHealth()))
        end
    end

    plugin.log("[seng] === compat test complete ===")
end)

plugin.log("[seng] compat test loaded, waiting for map activation")

-- ---------------------------------------------------------------------------
-- 6. ENT/SWEP/gamemode bridge (hlsbpp table conventions -> native registers).
-- ---------------------------------------------------------------------------
plugin.log("[seng] entity table    = " .. tostring(type(entity)))
plugin.log("[seng] weapon table    = " .. tostring(type(weapon)))
plugin.log("[seng] gamemode table  = " .. tostring(type(gamemode)))
plugin.log("[seng] _GAMEMODE type  = " .. type(_GAMEMODE))
plugin.log("[seng] GM == _GAMEMODE : " .. tostring(GM == _GAMEMODE))

-- hlsbpp-style SWEP register (no spawning here, just exercising the bridge).
local ok = weapon.register({
    __base = "weapon_hl2mpbase_scriptedweapon",
    WorldModel = "models/weapons/w_pistol.mdl",
    ViewModel = "models/weapons/v_pistol.mdl",
    Primary = { Ammo = "Pistol", ClipSize = 17 },
    OnSpawn = function(entindex) plugin.log("[seng] swep OnSpawn ent=" .. tostring(entindex)) end,
    PrimaryAttack = function(entindex) plugin.log("[seng] swep PrimaryAttack ent=" .. tostring(entindex)) end,
}, "seng_test_pistol")
plugin.log("[seng] weapon.register(seng_test_pistol) = " .. tostring(ok))

-- hlsbpp-style ENT register (exercises the bridge only).
local okEnt = entity.register({
    __base = "CBaseAnimating",
    __factory = "CBaseAnimating",
    Model = "models/props_c17/doll01.mdl",
    Health = 50,
    Think = function(entindex) plugin.log("[seng] ent Think ent=" .. tostring(entindex)) end,
}, "seng_test_doll")
plugin.log("[seng] entity.register(seng_test_doll) = " .. tostring(okEnt))

-- gamemode.register sets the _GAMEMODE/GM bookkeeping.
gamemode.register({ __name = "seng_test_gm" }, "seng_test_gm", "base")
plugin.log("[seng] gamemode.get() = " .. tostring(gamemode.get()))
plugin.log("[seng] _GAMEMODE.__name = " .. tostring(_GAMEMODE.__name))