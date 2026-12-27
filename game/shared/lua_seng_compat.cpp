//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: hlsbpp(/gmod)-style globals and class bindings layered on top of
// the CLuaPluginManager runtime. Independent implementation matching the
// historical hlsbpp Lua API surface (not a copy).
//
// Installed by InstallLuaSEngCompat() into the plugin manager's Lua state.
// All entities are pushed as userdata wrapping a CBaseHandle so dangling
// references are safe (expired entities return nil on access).
//
//=============================================================================

#include "cbase.h"
#include "lua_seng_compat.h"
#include "filesystem.h"
#include "tier1/convar.h"
#include "tier1/tier1.h"
#include "tier1/strtools.h"
#include "tier0/dbg.h"

#include "gamemovement.h"
#include "takedamageinfo.h"
#include "ammodef.h"
#include "bspflags.h"
#include "in_buttons.h"
#include "const.h"
#include "physics_shared.h"

#include "seng_entity_bridge.inc"

#ifndef CLIENT_DLL
#include "enginecallback.h"
#include "util.h"
#include "entitylist.h"
#include "recipientfilter.h"
#include "player.h"
#include "basecombatweapon.h"
#include "baseanimating.h"
#include "vphysics_interface.h"
extern IVEngineServer *engine;
#else
#include "cdll_int.h"
#include "c_ai_basenpc.h"
#include "c_baseanimating.h"
#include "c_basecombatweapon.h"
extern IVEngineClient *engine;
#endif

extern "C"
{
#include "lua.h"
#include "lauxlib.h"
}

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-------------------------------------------------------------------------------------------------
// Metatable names (hlsbpp/gmod compatible).
//-------------------------------------------------------------------------------------------------

static const char s_EntityMeta[]    = "CBaseEntity";
static const char s_PlayerMeta[]    = "CBasePlayer";
static const char s_WeaponMeta[]    = "CBaseCombatWeapon";
static const char s_ConVarMeta[]    = "ConVar";
static const char s_DamageMeta[]    = "CTakeDamageInfo";
static const char s_RecipientMeta[] = "CRecipientFilter";
static const char s_TraceMeta[]     = "CGameTrace";

//-------------------------------------------------------------------------------------------------
// Entity userdata: wraps a CBaseHandle. Expired entities resolve to NULL.
//-------------------------------------------------------------------------------------------------

struct SEngEntityUD
{
	CBaseHandle handle;
};

static bool SEng_EntityFromHandle( const CBaseHandle &h, CBaseEntity **pOut )
{
	if ( !h.IsValid() )
		return false;
	int index = h.GetEntryIndex();
	if ( index < 0 || index >= MAX_EDICTS )
		return false;
	CBaseEntity *ent = CBaseEntity::Instance( index );
	if ( !ent || ent->GetRefEHandle() != h )
		return false;
	if ( pOut )
		*pOut = ent;
	return true;
}

static bool SEng_IsEntityUD( lua_State *L, int idx )
{
	static const char *const metaNames[] =
	{
		s_EntityMeta,
		s_PlayerMeta,
		s_WeaponMeta,
		NULL
	};

	if ( !lua_getmetatable( L, idx ) )
		return false;

	for ( int i = 0; metaNames[i]; ++i )
	{
		luaL_getmetatable( L, metaNames[i] );
		bool matches = lua_rawequal( L, -1, -2 ) != 0;
		lua_pop( L, 1 );
		if ( matches )
		{
			lua_pop( L, 1 );
			return true;
		}
	}

	lua_pop( L, 1 );
	return false;
}

// The legacy plugin runtime pushes entities as userdata holding an int entity
// index with metatable "SourceEngine.Entity". Accept those too so scripts can
// mix both APIs (hlsbpp names and the older snake_case ones).
static const char s_LegacyEntityMeta[] = "SourceEngine.Entity";

static bool SEng_IsLegacyEntityUD( lua_State *L, int idx )
{
	if ( !lua_getmetatable( L, idx ) )
		return false;
	luaL_getmetatable( L, s_LegacyEntityMeta );
	bool matches = lua_rawequal( L, -1, -2 ) != 0;
	lua_pop( L, 2 );
	return matches;
}

static CBaseEntity *SEng_CheckEntity( lua_State *L, int idx )
{
	if ( SEng_IsLegacyEntityUD( L, idx ) )
	{
		// Legacy userdata stores the raw entity index.
		const int *index = (const int *)lua_touserdata( L, idx );
		if ( !index || *index < 0 || *index >= MAX_EDICTS )
			return NULL;
		return CBaseEntity::Instance( *index );
	}

	if ( !SEng_IsEntityUD( L, idx ) )
		return NULL;

	SEngEntityUD *ud = (SEngEntityUD *)lua_touserdata( L, idx );
	CBaseEntity *ent = NULL;
	if ( ud && SEng_EntityFromHandle( ud->handle, &ent ) )
		return ent;
	return NULL;
}

static void SEng_PushEntity( lua_State *L, CBaseEntity *ent )
{
	SEngEntityUD *ud = (SEngEntityUD *)lua_newuserdata( L, sizeof( *ud ) );
	ud->handle = ent ? ent->GetRefEHandle() : CBaseHandle();

	const char *metaName = s_EntityMeta;
	if ( ent )
	{
		if ( ent->IsPlayer() )
			metaName = s_PlayerMeta;
#ifndef CLIENT_DLL
		else if ( ent->GetClassname() && !Q_strncmp( ent->GetClassname(), "weapon_", 7 ) )
			metaName = s_WeaponMeta;
#endif
	}

	luaL_getmetatable( L, metaName );
	lua_setmetatable( L, -2 );
}

static CBasePlayer *SEng_CheckPlayer( lua_State *L, int idx )
{
	CBaseEntity *ent = SEng_CheckEntity( L, idx );
	if ( !ent )
		return NULL;
	return ent->IsPlayer() ? (CBasePlayer *)ent : NULL;
}

// Used by the game DLL to push a scripted weapon/entity `self` onto the Lua
// stack when invoking a hlsbpp-style SWEP/ENT method (CallScriptedMethod).
void SEng_PushEntityByIndex( lua_State *state, int entityIndex, void *ctx )
{
	(void)ctx;
	CBaseEntity *ent = CBaseEntity::Instance( entityIndex );
	SEng_PushEntity( state, ent );
}

//-------------------------------------------------------------------------------------------------
// Vector / Angle helpers: plain tables with the manager's vector metatable.
//-------------------------------------------------------------------------------------------------

static void SEng_PushVector( lua_State *L, const Vector &v )
{
	lua_createtable( L, 3, 3 );
	lua_pushnumber( L, v.x ); lua_rawseti( L, -2, 1 );
	lua_pushnumber( L, v.y ); lua_rawseti( L, -2, 2 );
	lua_pushnumber( L, v.z ); lua_rawseti( L, -2, 3 );
	lua_pushnumber( L, v.x ); lua_setfield( L, -2, "x" );
	lua_pushnumber( L, v.y ); lua_setfield( L, -2, "y" );
	lua_pushnumber( L, v.z ); lua_setfield( L, -2, "z" );
	luaL_getmetatable( L, "LuaVectorMeta" );
	if ( lua_istable( L, -1 ) )
		lua_setmetatable( L, -2 );
	else
		lua_pop( L, 1 );
}

static void SEng_PushAngle( lua_State *L, const QAngle &a )
{
	lua_createtable( L, 3, 3 );
	lua_pushnumber( L, a.x ); lua_rawseti( L, -2, 1 );
	lua_pushnumber( L, a.y ); lua_rawseti( L, -2, 2 );
	lua_pushnumber( L, a.z ); lua_rawseti( L, -2, 3 );
	lua_pushnumber( L, a.x ); lua_setfield( L, -2, "x" );
	lua_pushnumber( L, a.y ); lua_setfield( L, -2, "y" );
	lua_pushnumber( L, a.z ); lua_setfield( L, -2, "z" );
}

static bool SEng_ReadVector( lua_State *L, int idx, Vector &out )
{
	out = vec3_origin;
	if ( !lua_istable( L, idx ) )
		return false;
	float x = 0, y = 0, z = 0;
	lua_getfield( L, idx, "x" ); x = (float)luaL_optnumber( L, -1, 0 ); lua_pop( L, 1 );
	lua_getfield( L, idx, "y" ); y = (float)luaL_optnumber( L, -1, 0 ); lua_pop( L, 1 );
	lua_getfield( L, idx, "z" ); z = (float)luaL_optnumber( L, -1, 0 ); lua_pop( L, 1 );
	if ( x == 0 && y == 0 && z == 0 )
	{
		lua_rawgeti( L, idx, 1 ); x = (float)luaL_optnumber( L, -1, 0 ); lua_pop( L, 1 );
		lua_rawgeti( L, idx, 2 ); y = (float)luaL_optnumber( L, -1, 0 ); lua_pop( L, 1 );
		lua_rawgeti( L, idx, 3 ); z = (float)luaL_optnumber( L, -1, 0 ); lua_pop( L, 1 );
	}
	out.Init( x, y, z );
	return true;
}

static bool SEng_ReadAngle( lua_State *L, int idx, QAngle &out )
{
	out = vec3_angle;
	if ( !lua_istable( L, idx ) )
		return false;
	lua_getfield( L, idx, "x" ); out.x = (float)luaL_optnumber( L, -1, 0 ); lua_pop( L, 1 );
	lua_getfield( L, idx, "y" ); out.y = (float)luaL_optnumber( L, -1, 0 ); lua_pop( L, 1 );
	lua_getfield( L, idx, "z" ); out.z = (float)luaL_optnumber( L, -1, 0 ); lua_pop( L, 1 );
	return true;
}

//-------------------------------------------------------------------------------------------------
// Base library: print/type/include/includeC/_R/_E/CLIENT/SERVER.
//-------------------------------------------------------------------------------------------------

static int SEng_Print( lua_State *L )
{
	int n = lua_gettop( L );
	CUtlString line;
	for ( int i = 1; i <= n; ++i )
	{
		if ( i > 1 )
			line += "\t";
		const char *s = lua_tostring( L, i );
		if ( !s )
			line += "(non-string)";
		else
			line += s;
	}
	Msg( "[Lua] %s\n", line.Get() );
	return 0;
}

static int SEng_Type( lua_State *L )
{
	int t = lua_type( L, 1 );
	const char *name = lua_typename( L, t );
	if ( t == LUA_TUSERDATA && luaL_getmetafield( L, 1, "__type" ) )
	{
		if ( lua_isstring( L, -1 ) )
			name = lua_tostring( L, -1 );
		lua_pop( L, 1 );
	}
	lua_pushstring( L, name );
	return 1;
}

// Filesystem-backed include: loads a .lua file from the game search path and
// runs it in the caller's environment (the plugin sandbox table). Mirrors
// hlsbpp's include().
static int SEng_Include( lua_State *L )
{
	const char *path = luaL_checkstring( L, 1 );

	// Ensure extension.
	char fixed[ MAX_PATH ];
	Q_strncpy( fixed, path, sizeof( fixed ) );
	if ( !Q_stristr( fixed, ".lua" ) )
		Q_strncat( fixed, ".lua", sizeof( fixed ), COPY_ALL_CHARACTERS );

	// Read the file.
	CUtlBuffer buf;
	if ( !g_pFullFileSystem->ReadFile( fixed, "MOD", buf, 512 * 1024 ) )
		return luaL_error( L, "include: failed to read file '%s'", fixed );

	if ( luaL_loadbuffer( L, (const char *)buf.Base(), buf.TellPut(), fixed ) )
		return lua_error( L );

	// Run in the caller's environment so the included file sees the same
	// globals (and local tables) the calling plugin does.
	lua_getfenv( L, 1 );
	if ( lua_istable( L, -1 ) )
		lua_setfenv( L, -2 );
	else
		lua_pop( L, 1 );

	lua_pcall( L, 0, 0, 0 );
	return 0;
}

// includeC loads a compiled bytecode chunk. We attempt the same as include.
static int SEng_IncludeC( lua_State *L )
{
	return SEng_Include( L );
}

static void SEng_InitGlobals( lua_State *L )
{
	// _R = registry reference (like a weak reference to the registry itself).
	lua_pushnumber( L, LUA_REGISTRYINDEX );
	lua_setglobal( L, "_R" );

	// _E = enum table.
	lua_newtable( L );
	lua_setglobal( L, "_E" );

	// CLIENT/SERVER booleans (client DLL gets usermessage-driven client world
// handling; server DLL handles the simulation).
#ifdef CLIENT_DLL
	lua_pushboolean( L, 1 );
	lua_setglobal( L, "CLIENT" );
	lua_pushboolean( L, 0 );
	lua_setglobal( L, "SERVER" );
#else
	lua_pushboolean( L, 0 );
	lua_setglobal( L, "CLIENT" );
	lua_pushboolean( L, 1 );
	lua_setglobal( L, "SERVER" );
#endif

	// print/type overrides.
	lua_pushcfunction( L, SEng_Print );
	lua_setglobal( L, "print" );
	lua_pushcfunction( L, SEng_Type );
	lua_setglobal( L, "type" );
	lua_pushcfunction( L, SEng_Include );
	lua_setglobal( L, "include" );
	lua_pushcfunction( L, SEng_IncludeC );
	lua_setglobal( L, "includeC" );

	// hlsbpp(/gmod)-style ENT/SWEP/gamemode conventions bridged onto the
	// existing plugin runtime's npcs.Register / weapons.Register.
	if ( luaL_loadstring( L, s_SEngEntityBridge ) == 0 )
		lua_pcall( L, 0, 0, 0 );
	else
		lua_pop( L, 1 );
}

//-------------------------------------------------------------------------------------------------
// Enumerated libraries (CONTENTS/MASK/SURF) mirrored into _E and globals.
//-------------------------------------------------------------------------------------------------

struct SEngEnum
{
	const char *name;
	int value;
};

static void SEng_RegisterEnumLib( lua_State *L, const char *libName, const SEngEnum *enums )
{
	lua_getglobal( L, "_E" );
	lua_newtable( L );
	for ( int i = 0; enums[i].name; ++i )
	{
		lua_pushinteger( L, enums[i].value );
		lua_setfield( L, -2, enums[i].name );
	}
	lua_setfield( L, -2, libName ); // _E[libName] = table
	lua_pop( L, 1 );

	// Also the global table so `CONTENTS.SOLID` works in old scripts.
	lua_newtable( L );
	for ( int i = 0; enums[i].name; ++i )
	{
		lua_pushinteger( L, enums[i].value );
		lua_setfield( L, -2, enums[i].name );
	}
	lua_setglobal( L, libName );
}

static const SEngEnum s_CONTENTS[] =
{
	{ "EMPTY", CONTENTS_EMPTY },
	{ "SOLID", CONTENTS_SOLID },
	{ "WINDOW", CONTENTS_WINDOW },
	{ "AUX", CONTENTS_AUX },
	{ "GRATE", CONTENTS_GRATE },
	{ "SLIME", CONTENTS_SLIME },
	{ "WATER", CONTENTS_WATER },
	{ "BLOCKLOS", CONTENTS_BLOCKLOS },
	{ "OPAQUE", CONTENTS_OPAQUE },
	{ "MOVEABLE", CONTENTS_MOVEABLE },
	{ "AREAPORTAL", CONTENTS_AREAPORTAL },
	{ "PLAYERCLIP", CONTENTS_PLAYERCLIP },
	{ "MONSTERCLIP", CONTENTS_MONSTERCLIP },
	{ "CURRENT_0", CONTENTS_CURRENT_0 },
	{ "CURRENT_90", CONTENTS_CURRENT_90 },
	{ "CURRENT_180", CONTENTS_CURRENT_180 },
	{ "CURRENT_270", CONTENTS_CURRENT_270 },
	{ "CURRENT_UP", CONTENTS_CURRENT_UP },
	{ "CURRENT_DOWN", CONTENTS_CURRENT_DOWN },
	{ "ORIGIN", CONTENTS_ORIGIN },
	{ "MONSTER", CONTENTS_MONSTER },
	{ "DEBRIS", CONTENTS_DEBRIS },
	{ "DETAIL", CONTENTS_DETAIL },
	{ "TRANSLUCENT", CONTENTS_TRANSLUCENT },
	{ "LADDER", CONTENTS_LADDER },
	{ "HITBOX", CONTENTS_HITBOX },
	{ NULL, 0 },
};

static const SEngEnum s_MASK[] =
{
	{ "ALL", (int)(unsigned int)MASK_ALL },
	{ "SOLID", MASK_SOLID },
	{ "PLAYERSOLID", MASK_PLAYERSOLID },
	{ "NPCSOLID", MASK_NPCSOLID },
	{ "WATER", MASK_WATER },
	{ "OPAQUE", MASK_OPAQUE },
	{ "OPAQUE_AND_NPCS", MASK_OPAQUE_AND_NPCS },
	{ "BLOCKLOS", MASK_BLOCKLOS },
	{ "BLOCKLOS_AND_NPCS", MASK_BLOCKLOS_AND_NPCS },
	{ "VISIBLE", MASK_VISIBLE },
	{ "VISIBLE_AND_NPCS", MASK_VISIBLE_AND_NPCS },
	{ "SHOT", MASK_SHOT },
	{ "SHOT_HULL", MASK_SHOT_HULL },
	{ "SHOT_PORTAL", MASK_SHOT_PORTAL },
	{ "SOLID_BRUSHONLY", MASK_SOLID_BRUSHONLY },
	{ "PLAYERSOLID_BRUSHONLY", MASK_PLAYERSOLID_BRUSHONLY },
	{ "NPCSOLID_BRUSHONLY", MASK_NPCSOLID_BRUSHONLY },
	{ "NPCWORLDSTATIC", MASK_NPCWORLDSTATIC },
	{ "SPLITAREAPORTAL", MASK_SPLITAREAPORTAL },
	{ "CURRENT", MASK_CURRENT },
	{ "DEADSOLID", MASK_DEADSOLID },
	{ NULL, 0 },
};

static const SEngEnum s_SURF[] =
{
	{ "LIGHT", SURF_LIGHT },
	{ "SKY2D", SURF_SKY2D },
	{ "SKY", SURF_SKY },
	{ "WARP", SURF_WARP },
	{ "TRANS", SURF_TRANS },
	{ "NOPORTAL", SURF_NOPORTAL },
	{ "TRIGGER", SURF_TRIGGER },
	{ "NODRAW", SURF_NODRAW },
	{ "HINT", SURF_HINT },
	{ "SKIP", SURF_SKIP },
	{ "NOLIGHT", SURF_NOLIGHT },
	{ "BUMPLIGHT", SURF_BUMPLIGHT },
	{ "NOSHADOWS", SURF_NOSHADOWS },
	{ "NODECALS", SURF_NODECALS },
	{ "NOCHOP", SURF_NOCHOP },
	{ "HITBOX", SURF_HITBOX },
	{ NULL, 0 },
};

static const SEngEnum s_IN[] =
{
	{ "ATTACK", IN_ATTACK },
	{ "JUMP", IN_JUMP },
	{ "DUCK", IN_DUCK },
	{ "FORWARD", IN_FORWARD },
	{ "BACK", IN_BACK },
	{ "USE", IN_USE },
	{ "CANCEL", IN_CANCEL },
	{ "LEFT", IN_LEFT },
	{ "RIGHT", IN_RIGHT },
	{ "MOVELEFT", IN_MOVELEFT },
	{ "MOVERIGHT", IN_MOVERIGHT },
	{ "ATTACK2", IN_ATTACK2 },
	{ "RUN", IN_RUN },
	{ "RELOAD", IN_RELOAD },
	{ "ALT1", IN_ALT1 },
	{ "ALT2", IN_ALT2 },
	{ "SCORE", IN_SCORE },
	{ "SPEED", IN_SPEED },
	{ "WALK", IN_WALK },
	{ "ZOOM", IN_ZOOM },
	{ "WEAPON1", IN_WEAPON1 },
	{ "WEAPON2", IN_WEAPON2 },
	{ "GRENADE1", IN_GRENADE1 },
	{ "GRENADE2", IN_GRENADE2 },
	{ NULL, 0 },
};

static const SEngEnum s_FCVAR[] =
{
	{ "DEVELOPMENTONLY", FCVAR_DEVELOPMENTONLY },
	{ "GAMEDLL", FCVAR_GAMEDLL },
	{ "CLIENTDLL", FCVAR_CLIENTDLL },
	{ "HIDDEN", FCVAR_HIDDEN },
	{ "PROTECTED", FCVAR_PROTECTED },
	{ "SPONLY", FCVAR_SPONLY },
	{ "ARCHIVE", FCVAR_ARCHIVE },
	{ "NOTIFY", FCVAR_NOTIFY },
	{ "USERINFO", FCVAR_USERINFO },
	{ "PRINTABLEONLY", FCVAR_PRINTABLEONLY },
	{ "UNLOGGED", FCVAR_UNLOGGED },
	{ "NEVER_AS_STRING", FCVAR_NEVER_AS_STRING },
	{ "REPLICATED", FCVAR_REPLICATED },
	{ "CHEAT", FCVAR_CHEAT },
	{ "DEMO", FCVAR_DEMO },
	{ "DONTRECORD", FCVAR_DONTRECORD },
	{ "INTERNAL_USE", FCVAR_INTERNAL_USE },
	{ "RELOAD_MATERIALS", FCVAR_RELOAD_MATERIALS },
	{ "RELOAD_TEXTURES", FCVAR_RELOAD_TEXTURES },
	{ "NOT_CONNECTED", FCVAR_NOT_CONNECTED },
	{ "ARCHIVE_XBOX", FCVAR_ARCHIVE_XBOX },
	{ "SERVER_CAN_EXECUTE", FCVAR_SERVER_CAN_EXECUTE },
	{ "SERVER_CANNOT_QUERY", FCVAR_SERVER_CANNOT_QUERY },
	{ "CLIENTCMD_CAN_EXECUTE", FCVAR_CLIENTCMD_CAN_EXECUTE },
	{ NULL, 0 },
};

static const SEngEnum s_COLLISION_GROUP[] =
{
	{ "NONE", COLLISION_GROUP_NONE },
	{ "DEBRIS", COLLISION_GROUP_DEBRIS },
	{ "DEBRIS_TRIGGER", COLLISION_GROUP_DEBRIS_TRIGGER },
	{ "INTERACTIVE_DEBRIS", COLLISION_GROUP_INTERACTIVE_DEBRIS },
	{ "INTERACTIVE", COLLISION_GROUP_INTERACTIVE },
	{ "PLAYER", COLLISION_GROUP_PLAYER },
	{ "BREAKABLE_GLASS", COLLISION_GROUP_BREAKABLE_GLASS },
	{ "VEHICLE", COLLISION_GROUP_VEHICLE },
	{ "PLAYER_MOVEMENT", COLLISION_GROUP_PLAYER_MOVEMENT },
	{ "NPC", COLLISION_GROUP_NPC },
	{ "IN_VEHICLE", COLLISION_GROUP_IN_VEHICLE },
	{ "WEAPON", COLLISION_GROUP_WEAPON },
	{ "VEHICLE_CLIP", COLLISION_GROUP_VEHICLE_CLIP },
	{ "PROJECTILE", COLLISION_GROUP_PROJECTILE },
	{ "DOOR_BLOCKER", COLLISION_GROUP_DOOR_BLOCKER },
	{ "PASSABLE_DOOR", COLLISION_GROUP_PASSABLE_DOOR },
	{ "DISSOLVING", COLLISION_GROUP_DISSOLVING },
	{ "PUSHAWAY", COLLISION_GROUP_PUSHAWAY },
	{ NULL, 0 },
};

//-------------------------------------------------------------------------------------------------
// CBaseEntity metatable methods.
//-------------------------------------------------------------------------------------------------

static int SEng_Entity_IsValid( lua_State *L )
{
	lua_pushboolean( L, SEng_CheckEntity( L, 1 ) != NULL );
	return 1;
}

static int SEng_Entity_IsPlayer( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	lua_pushboolean( L, ent && ent->IsPlayer() );
	return 1;
}

static int SEng_Entity_GetIndex( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	lua_pushinteger( L, ent ? ent->entindex() : -1 );
	return 1;
}

static int SEng_Entity_GetClassname( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	lua_pushstring( L, ent ? ent->GetClassname() : "" );
	return 1;
}

static int SEng_Entity_GetName( lua_State *L )
{
#ifndef CLIENT_DLL
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	lua_pushstring( L, ent ? STRING( ent->GetEntityName() ) : "" );
#else
	(void)L;
	lua_pushstring( L, "" );
#endif
	return 1;
}

static int SEng_Entity_GetLocalOrigin( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	SEng_PushVector( L, ent ? ent->GetLocalOrigin() : vec3_origin );
	return 1;
}

static int SEng_Entity_SetLocalOrigin( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	Vector v;
	if ( ent && SEng_ReadVector( L, 2, v ) )
		ent->SetLocalOrigin( v );
	return 0;
}

static int SEng_Entity_GetAbsOrigin( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	SEng_PushVector( L, ent ? ent->GetAbsOrigin() : vec3_origin );
	return 1;
}

static int SEng_Entity_SetAbsOrigin( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	Vector v;
	if ( ent && SEng_ReadVector( L, 2, v ) )
		ent->SetAbsOrigin( v );
	return 0;
}

static int SEng_Entity_GetAbsAngles( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	SEng_PushAngle( L, ent ? ent->GetAbsAngles() : vec3_angle );
	return 1;
}

static int SEng_Entity_SetAbsAngles( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	QAngle ang;
	if ( ent && SEng_ReadAngle( L, 2, ang ) )
		ent->SetAbsAngles( ang );
	return 0;
}

static int SEng_Entity_GetAngles( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	SEng_PushAngle( L, ent ? ent->GetAbsAngles() : vec3_angle );
	return 1;
}

static int SEng_Entity_SetAngles( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	QAngle ang;
	if ( ent && SEng_ReadAngle( L, 2, ang ) )
		ent->SetAbsAngles( ang );
	return 0;
}

static int SEng_Entity_GetVelocity( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	SEng_PushVector( L, ent ? ent->GetAbsVelocity() : vec3_origin );
	return 1;
}

static int SEng_Entity_SetVelocity( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	Vector v;
	if ( ent && SEng_ReadVector( L, 2, v ) )
		ent->SetAbsVelocity( v );
	return 0;
}

static int SEng_Entity_GetHealth( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	lua_pushinteger( L, ent ? ent->GetHealth() : 0 );
	return 1;
}

static int SEng_Entity_SetHealth( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	if ( ent )
		ent->SetHealth( (int)luaL_checkinteger( L, 2 ) );
	return 0;
}

static int SEng_Entity_GetMaxHealth( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	lua_pushinteger( L, ent ? ent->GetMaxHealth() : 0 );
	return 1;
}

static int SEng_Entity_SetMaxHealth( lua_State *L )
{
#ifndef CLIENT_DLL
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	if ( ent )
		ent->SetMaxHealth( (int)luaL_checkinteger( L, 2 ) );
#endif
	return 0;
}

static int SEng_Entity_IsAlive( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	lua_pushboolean( L, ent && ent->IsAlive() );
	return 1;
}

static int SEng_Entity_Remove( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	if ( ent )
		ent->Remove();
	return 0;
}

static int SEng_Entity_GetOwner( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	SEng_PushEntity( L, ent ? ent->GetOwnerEntity() : NULL );
	return 1;
}

static int SEng_Entity_SetOwner( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	CBaseEntity *owner = SEng_CheckEntity( L, 2 );
	if ( ent )
		ent->SetOwnerEntity( owner );
	return 0;
}

static int SEng_Entity_GetParent( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	SEng_PushEntity( L, ent ? ent->GetMoveParent() : NULL );
	return 1;
}

static int SEng_Entity_GetMoveType( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	lua_pushinteger( L, ent ? (int)ent->GetMoveType() : 0 );
	return 1;
}

static int SEng_Entity_SetMoveType( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	if ( ent )
		ent->SetMoveType( (MoveType_t)luaL_checkinteger( L, 2 ) );
	return 0;
}

static int SEng_Entity_GetSolid( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	lua_pushinteger( L, ent ? (int)ent->GetSolid() : 0 );
	return 1;
}

static int SEng_Entity_SetSolid( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	if ( ent )
		ent->SetSolid( (SolidType_t)luaL_checkinteger( L, 2 ) );
	return 0;
}

static int SEng_Entity_GetModelName( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	lua_pushstring( L, ent ? STRING( ent->GetModelName() ) : "" );
	return 1;
}

static int SEng_Entity_SetModel( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	if ( ent )
		ent->SetModel( luaL_checkstring( L, 2 ) );
	return 0;
}

static int SEng_Entity_EmitSound( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	if ( ent )
	{
		CPASAttenuationFilter filter( ent );
		ent->EmitSound( filter, ent->entindex(), luaL_checkstring( L, 2 ) );
	}
	return 0;
}

static int SEng_Entity_GetTeam( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	lua_pushinteger( L, ent ? ent->GetTeamNumber() : TEAM_UNASSIGNED );
	return 1;
}

static int SEng_Entity_GetGroundEntity( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	SEng_PushEntity( L, ent ? ent->GetGroundEntity() : NULL );
	return 1;
}

static int SEng_Entity_WorldSpaceCenter( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	SEng_PushVector( L, ent ? ent->WorldSpaceCenter() : vec3_origin );
	return 1;
}

static int SEng_Entity_GetEyePosition( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	SEng_PushVector( L, ent ? ent->EyePosition() : vec3_origin );
	return 1;
}

static int SEng_Entity_IsNPC( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	lua_pushboolean( L, ent && ent->IsNPC() );
	return 1;
}

static int SEng_Entity_GetClass( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	lua_pushstring( L, ent ? ent->GetClassname() : "" );
	return 1;
}

static int SEng_Entity_EntIndex( lua_State *L )
{
	return SEng_Entity_GetIndex( L );
}

static int SEng_Entity_GetFlags( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	lua_pushinteger( L, ent ? (int)ent->GetFlags() : 0 );
	return 1;
}

static int SEng_Entity_CreateByName( lua_State *L )
{
#ifndef CLIENT_DLL
	const char *name = luaL_checkstring( L, 1 );
	CBaseEntity *ent = CreateEntityByName( name );
	if ( !ent )
	{
		lua_pushnil( L );
		return 1;
	}
	SEng_PushEntity( L, ent );
	return 1;
#else
	lua_pushnil( L );
	return 1;
#endif
}

static int SEng_Entity_GetAll( lua_State *L )
{
	lua_newtable( L );
	int resultIndex = 1;
	for ( int index = 0; index < MAX_EDICTS; ++index )
	{
		CBaseEntity *ent = CBaseEntity::Instance( index );
		if ( !ent )
			continue;
		SEng_PushEntity( L, ent );
		lua_rawseti( L, -2, resultIndex++ );
	}
	return 1;
}

static CBaseAnimating *SEng_CheckAnimating( lua_State *L, int idx )
{
	CBaseEntity *ent = SEng_CheckEntity( L, idx );
	if ( !ent )
		return NULL;
	return dynamic_cast<CBaseAnimating *>( ent );
}

static int SEng_Entity_GetSequence( lua_State *L )
{
	CBaseAnimating *anim = SEng_CheckAnimating( L, 1 );
	lua_pushinteger( L, anim ? anim->GetSequence() : 0 );
	return 1;
}

static int SEng_Entity_SetSequence( lua_State *L )
{
	CBaseAnimating *anim = SEng_CheckAnimating( L, 1 );
	if ( anim )
		anim->SetSequence( (int)luaL_checkinteger( L, 2 ) );
	return 0;
}

static int SEng_Entity_GetModelScale( lua_State *L )
{
	CBaseAnimating *anim = SEng_CheckAnimating( L, 1 );
	lua_pushnumber( L, anim ? anim->GetModelScale() : 1.0f );
	return 1;
}

static int SEng_Entity_SetModelScale( lua_State *L )
{
	CBaseAnimating *anim = SEng_CheckAnimating( L, 1 );
	if ( anim )
		anim->SetModelScale( (float)luaL_checknumber( L, 2 ) );
	return 0;
}

static const luaL_Reg s_EntityMethods[] =
{
	{ "IsValid",       &SEng_Entity_IsValid },
	{ "IsPlayer",      &SEng_Entity_IsPlayer },
	{ "IsNPC",         &SEng_Entity_IsNPC },
	{ "IsAlive",       &SEng_Entity_IsAlive },
	{ "EntIndex",      &SEng_Entity_GetIndex },
	{ "Index",         &SEng_Entity_GetIndex },
	{ "GetIndex",      &SEng_Entity_GetIndex },
	{ "GetClassname",  &SEng_Entity_GetClassname },
	{ "GetClass",      &SEng_Entity_GetClassname },
	{ "ClassName",     &SEng_Entity_GetClassname },
	{ "GetName",       &SEng_Entity_GetName },
	{ "GetLocalOrigin", &SEng_Entity_GetLocalOrigin },
	{ "SetLocalOrigin", &SEng_Entity_SetLocalOrigin },
	{ "GetPos",        &SEng_Entity_GetAbsOrigin },
	{ "SetPos",        &SEng_Entity_SetAbsOrigin },
	{ "GetAbsOrigin",  &SEng_Entity_GetAbsOrigin },
	{ "SetAbsOrigin",  &SEng_Entity_SetAbsOrigin },
	{ "GetAbsAngles",  &SEng_Entity_GetAbsAngles },
	{ "SetAbsAngles",  &SEng_Entity_SetAbsAngles },
	{ "GetAngles",     &SEng_Entity_GetAngles },
	{ "SetAngles",     &SEng_Entity_SetAngles },
	{ "GetVelocity",   &SEng_Entity_GetVelocity },
	{ "SetVelocity",   &SEng_Entity_SetVelocity },
	{ "GetHealth",     &SEng_Entity_GetHealth },
	{ "SetHealth",     &SEng_Entity_SetHealth },
	{ "GetMaxHealth",  &SEng_Entity_GetMaxHealth },
	{ "SetMaxHealth",  &SEng_Entity_SetMaxHealth },
	{ "GetOwner",      &SEng_Entity_GetOwner },
	{ "SetOwner",      &SEng_Entity_SetOwner },
	{ "GetParent",     &SEng_Entity_GetParent },
	{ "GetMoveType",   &SEng_Entity_GetMoveType },
	{ "SetMoveType",   &SEng_Entity_SetMoveType },
	{ "GetSolid",      &SEng_Entity_GetSolid },
	{ "SetSolid",      &SEng_Entity_SetSolid },
	{ "GetModel",      &SEng_Entity_GetModelName },
	{ "SetModel",      &SEng_Entity_SetModel },
	{ "GetSequence",   &SEng_Entity_GetSequence },
	{ "SetSequence",   &SEng_Entity_SetSequence },
	{ "GetModelScale", &SEng_Entity_GetModelScale },
	{ "SetModelScale", &SEng_Entity_SetModelScale },
	{ "EmitSound",     &SEng_Entity_EmitSound },
	{ "GetTeam",       &SEng_Entity_GetTeam },
	{ "GetGroundEntity", &SEng_Entity_GetGroundEntity },
	{ "WorldSpaceCenter", &SEng_Entity_WorldSpaceCenter },
	{ "EyePosition",   &SEng_Entity_GetEyePosition },
	{ "Remove",        &SEng_Entity_Remove },
	{ "CreateEntityByName", &SEng_Entity_CreateByName },
	{ "GetAll",        &SEng_Entity_GetAll },
	{ NULL, NULL }
};

//-------------------------------------------------------------------------------------------------
// CBasePlayer metatable methods.
//-------------------------------------------------------------------------------------------------

static int SEng_Player_GetName( lua_State *L )
{
	CBasePlayer *player = SEng_CheckPlayer( L, 1 );
	lua_pushstring( L, player ? player->GetPlayerName() : "" );
	return 1;
}

static int SEng_Player_GetUserID( lua_State *L )
{
	CBasePlayer *player = SEng_CheckPlayer( L, 1 );
	lua_pushinteger( L, player ? player->GetUserID() : 0 );
	return 1;
}

static int SEng_Player_GetSteamID( lua_State *L )
{
#ifndef CLIENT_DLL
	CBasePlayer *player = SEng_CheckPlayer( L, 1 );
	if ( !player )
	{
		lua_pushstring( L, "" );
		return 1;
	}
	CSteamID steamID;
	const char *steamIDTitle = player->GetSteamID( &steamID ) ? "STEAM_0" : "BOT";
	uint64 rawID = player->GetSteamIDAsUInt64();
	char buf[64];
	// Format as "STEAM_0:A:B" using the standard valve decomposition.
	uint64 account = rawID;
	uint64 iServer = ( account & 1ULL ) ? 1ULL : 0ULL;
	account >>= 1;
	Q_snprintf( buf, sizeof( buf ), "%s:%llu:%llu", steamIDTitle, iServer, account );
	lua_pushstring( L, buf );
	return 1;
#else
	lua_pushstring( L, "" );
	return 1;
#endif
}

static int SEng_Player_GetArmor( lua_State *L )
{
#ifndef CLIENT_DLL
	CBasePlayer *player = SEng_CheckPlayer( L, 1 );
	lua_pushinteger( L, player ? player->ArmorValue() : 0 );
	return 1;
#else
	lua_pushinteger( L, 0 );
	return 1;
#endif
}

static int SEng_Player_SetArmor( lua_State *L )
{
#ifndef CLIENT_DLL
	CBasePlayer *player = SEng_CheckPlayer( L, 1 );
	if ( player )
		player->SetArmorValue( (int)luaL_checkinteger( L, 2 ) );
#else
	(void)L;
#endif
	return 0;
}

static int SEng_Player_GetAmmoCount( lua_State *L )
{
#ifndef CLIENT_DLL
	CBasePlayer *player = SEng_CheckPlayer( L, 1 );
	if ( !player )
	{
		lua_pushinteger( L, 0 );
		return 1;
	}
	if ( lua_isnumber( L, 2 ) )
	{
		lua_pushinteger( L, player->GetAmmoCount( (int)luaL_checkinteger( L, 2 ) ) );
		return 1;
	}
	const char *ammoName = luaL_checkstring( L, 2 );
	lua_pushinteger( L, player->GetAmmoCount( (char *)ammoName ) );
	return 1;
#else
	lua_pushinteger( L, 0 );
	return 1;
#endif
}

static int SEng_Player_GiveAmmo( lua_State *L )
{
#ifndef CLIENT_DLL
	CBasePlayer *player = SEng_CheckPlayer( L, 1 );
	if ( !player )
	{
		lua_pushinteger( L, 0 );
		return 1;
	}
	int ammo = (int)luaL_checkinteger( L, 2 );
	if ( lua_isnumber( L, 3 ) )
	{
		lua_pushinteger( L, player->GiveAmmo( ammo, (int)luaL_checkinteger( L, 3 ) ) );
		return 1;
	}
	const char *ammoName = luaL_checkstring( L, 3 );
	lua_pushinteger( L, player->GiveAmmo( ammo, (char *)ammoName ) );
	return 1;
#else
	lua_pushinteger( L, 0 );
	return 1;
#endif
}

static int SEng_Player_SetTeam( lua_State *L )
{
#ifndef CLIENT_DLL
	CBasePlayer *player = SEng_CheckPlayer( L, 1 );
	if ( player )
		player->ChangeTeam( (int)luaL_checkinteger( L, 2 ) );
#endif
	return 0;
}

static int SEng_Player_GetTeam( lua_State *L )
{
	CBasePlayer *player = SEng_CheckPlayer( L, 1 );
	lua_pushinteger( L, player ? player->GetTeamNumber() : TEAM_UNASSIGNED );
	return 1;
}

static int SEng_Player_IsOnGround( lua_State *L )
{
	CBasePlayer *player = SEng_CheckPlayer( L, 1 );
	lua_pushboolean( L, player && player->GetGroundEntity() != NULL );
	return 1;
}

static int SEng_Player_GetActiveWeapon( lua_State *L )
{
	CBasePlayer *player = SEng_CheckPlayer( L, 1 );
	SEng_PushEntity( L, player ? player->GetActiveWeapon() : NULL );
	return 1;
}

static int SEng_Player_StripWeapons( lua_State *L )
{
#ifndef CLIENT_DLL
	CBasePlayer *player = SEng_CheckPlayer( L, 1 );
	if ( player )
		player->RemoveAllItems( true );
#endif
	return 0;
}

static int SEng_Player_Give( lua_State *L )
{
#ifndef CLIENT_DLL
	CBasePlayer *player = SEng_CheckPlayer( L, 1 );
	if ( player )
	{
		CBaseEntity *item = player->GiveNamedItem( luaL_checkstring( L, 2 ) );
		if ( item )
			SEng_PushEntity( L, item );
		else
			lua_pushnil( L );
		return 1;
	}
#endif
	lua_pushnil( L );
	return 1;
}

static int SEng_Player_GetEyePosition( lua_State *L )
{
	CBasePlayer *player = SEng_CheckPlayer( L, 1 );
	SEng_PushVector( L, player ? player->EyePosition() : vec3_origin );
	return 1;
}

static int SEng_Player_GetEyeAngles( lua_State *L )
{
	CBasePlayer *player = SEng_CheckPlayer( L, 1 );
	SEng_PushAngle( L, player ? player->EyeAngles() : vec3_angle );
	return 1;
}

static int SEng_Player_GetWeapons( lua_State *L )
{
#ifndef CLIENT_DLL
	CBasePlayer *player = SEng_CheckPlayer( L, 1 );
	lua_newtable( L );
	if ( player )
	{
		int resultIndex = 1;
		for ( int i = 0; i < MAX_WEAPONS; ++i )
		{
			CBaseCombatWeapon *weapon = player->GetWeapon( i );
			if ( !weapon )
				continue;
			SEng_PushEntity( L, weapon );
			lua_rawseti( L, -2, resultIndex++ );
		}
	}
	return 1;
#else
	lua_newtable( L );
	return 1;
#endif
}

static int SEng_Player_IsBot( lua_State *L )
{
#ifndef CLIENT_DLL
	CBasePlayer *player = SEng_CheckPlayer( L, 1 );
	lua_pushboolean( L, player && player->IsFakeClient() );
	return 1;
#else
	lua_pushboolean( L, 0 );
	return 1;
#endif
}

static int SEng_Player_Kill( lua_State *L )
{
#ifndef CLIENT_DLL
	CBasePlayer *player = SEng_CheckPlayer( L, 1 );
	if ( player )
		player->TakeDamage( CTakeDamageInfo( player, player, player->GetHealth() + 100.0f, DMG_GENERIC ) );
#endif
	return 0;
}

static int SEng_Player_Spawn( lua_State *L )
{
#ifndef CLIENT_DLL
	CBasePlayer *player = SEng_CheckPlayer( L, 1 );
	if ( player )
		player->Spawn();
#endif
	return 0;
}

static const luaL_Reg s_PlayerMethods[] =
{
	{ "GetName",        &SEng_Player_GetName },
	{ "Nick",           &SEng_Player_GetName },
	{ "Name",           &SEng_Player_GetName },
	{ "GetUserID",      &SEng_Player_GetUserID },
	{ "UserID",         &SEng_Player_GetUserID },
	{ "GetSteamID",     &SEng_Player_GetSteamID },
	{ "GetArmor",       &SEng_Player_GetArmor },
	{ "SetArmor",       &SEng_Player_SetArmor },
	{ "GetAmmoCount",   &SEng_Player_GetAmmoCount },
	{ "GiveAmmo",       &SEng_Player_GiveAmmo },
	{ "SetTeam",        &SEng_Player_SetTeam },
	{ "GetTeam",        &SEng_Player_GetTeam },
	{ "IsOnGround",     &SEng_Player_IsOnGround },
	{ "GetActiveWeapon", &SEng_Player_GetActiveWeapon },
	{ "StripWeapons",   &SEng_Player_StripWeapons },
	{ "Give",           &SEng_Player_Give },
	{ "GetWeapons",     &SEng_Player_GetWeapons },
	{ "EyePos",         &SEng_Player_GetEyePosition },
	{ "GetEyePosition", &SEng_Player_GetEyePosition },
	{ "EyeAngles",      &SEng_Player_GetEyeAngles },
	{ "GetEyeAngles",   &SEng_Player_GetEyeAngles },
	{ "IsBot",          &SEng_Player_IsBot },
	{ "Kill",           &SEng_Player_Kill },
	{ "Spawn",          &SEng_Player_Spawn },
	{ NULL, NULL }
};

//-------------------------------------------------------------------------------------------------
// CBaseCombatWeapon metatable methods (server-only bindings here).
//-------------------------------------------------------------------------------------------------

static CBaseCombatWeapon *SEng_CheckWeapon( lua_State *L, int idx )
{
	CBaseEntity *ent = SEng_CheckEntity( L, idx );
	if ( !ent )
		return NULL;
	if ( ent->GetClassname() && !Q_strncmp( ent->GetClassname(), "weapon_", 7 ) )
		return (CBaseCombatWeapon *)ent;
	return NULL;
}

static int SEng_Weapon_GetClip1( lua_State *L )
{
	CBaseCombatWeapon *weapon = SEng_CheckWeapon( L, 1 );
	lua_pushinteger( L, weapon ? weapon->Clip1() : 0 );
	return 1;
}

static int SEng_Weapon_SetClip1( lua_State *L )
{
#ifndef CLIENT_DLL
	CBaseCombatWeapon *weapon = SEng_CheckWeapon( L, 1 );
	if ( weapon )
		weapon->m_iClip1 = (int)luaL_checkinteger( L, 2 );
#endif
	return 0;
}

static int SEng_Weapon_GetMaxClip1( lua_State *L )
{
	CBaseCombatWeapon *weapon = SEng_CheckWeapon( L, 1 );
	lua_pushinteger( L, weapon ? weapon->GetMaxClip1() : 0 );
	return 1;
}

static int SEng_Weapon_GetPrimaryAmmoType( lua_State *L )
{
	CBaseCombatWeapon *weapon = SEng_CheckWeapon( L, 1 );
	lua_pushinteger( L, weapon ? weapon->GetPrimaryAmmoType() : -1 );
	return 1;
}

static int SEng_Weapon_GetOwner( lua_State *L )
{
	CBaseCombatWeapon *weapon = SEng_CheckWeapon( L, 1 );
	SEng_PushEntity( L, weapon ? weapon->GetOwner() : NULL );
	return 1;
}

static int SEng_Weapon_GetClassname( lua_State *L )
{
	return SEng_Entity_GetClassname( L );
}

static int SEng_Weapon_GetClip2( lua_State *L )
{
#ifndef CLIENT_DLL
	CBaseCombatWeapon *weapon = SEng_CheckWeapon( L, 1 );
	lua_pushinteger( L, weapon ? weapon->Clip2() : 0 );
	return 1;
#else
	lua_pushinteger( L, 0 );
	return 1;
#endif
}

static int SEng_Weapon_SetClip2( lua_State *L )
{
#ifndef CLIENT_DLL
	CBaseCombatWeapon *weapon = SEng_CheckWeapon( L, 1 );
	if ( weapon )
		weapon->m_iClip2 = (int)luaL_checkinteger( L, 2 );
#endif
	return 0;
}

static int SEng_Weapon_GetMaxClip2( lua_State *L )
{
	CBaseCombatWeapon *weapon = SEng_CheckWeapon( L, 1 );
	lua_pushinteger( L, weapon ? weapon->GetMaxClip2() : 0 );
	return 1;
}

static int SEng_Weapon_GetDefaultClip1( lua_State *L )
{
	CBaseCombatWeapon *weapon = SEng_CheckWeapon( L, 1 );
	lua_pushinteger( L, weapon ? weapon->GetDefaultClip1() : 0 );
	return 1;
}

static int SEng_Weapon_WeaponSound( lua_State *L )
{
#ifndef CLIENT_DLL
	CBaseCombatWeapon *weapon = SEng_CheckWeapon( L, 1 );
	if ( weapon )
		weapon->WeaponSound( (WeaponSound_t)luaL_optinteger( L, 2, SINGLE ) );
#endif
	return 0;
}

static int SEng_Weapon_SendWeaponAnim( lua_State *L )
{
#ifndef CLIENT_DLL
	CBaseCombatWeapon *weapon = SEng_CheckWeapon( L, 1 );
	if ( weapon )
		weapon->SendWeaponAnim( (Activity)luaL_checkinteger( L, 2 ) );
#endif
	return 0;
}

static int SEng_Weapon_DefaultReload( lua_State *L )
{
#ifndef CLIENT_DLL
	CBaseCombatWeapon *weapon = SEng_CheckWeapon( L, 1 );
	if ( weapon )
	{
		int clip1 = (int)luaL_optinteger( L, 2, -1 );
		int clip2 = (int)luaL_optinteger( L, 3, -1 );
		int activity = (int)luaL_optinteger( L, 4, ACT_VM_RELOAD );
		lua_pushboolean( L, weapon->DefaultReload( clip1, clip2, activity ) );
		return 1;
	}
#endif
	lua_pushboolean( L, 0 );
	return 1;
}

static int SEng_Weapon_GetSlot( lua_State *L )
{
	CBaseCombatWeapon *weapon = SEng_CheckWeapon( L, 1 );
	lua_pushinteger( L, weapon ? weapon->GetSlot() : 0 );
	return 1;
}

static int SEng_Weapon_GetWeight( lua_State *L )
{
	CBaseCombatWeapon *weapon = SEng_CheckWeapon( L, 1 );
	lua_pushinteger( L, weapon ? weapon->GetWeight() : 0 );
	return 1;
}

static int SEng_Weapon_GetPrintName( lua_State *L )
{
	CBaseCombatWeapon *weapon = SEng_CheckWeapon( L, 1 );
	lua_pushstring( L, weapon ? weapon->GetPrintName() : "" );
	return 1;
}

static int SEng_Weapon_AllowsAutoSwitchTo( lua_State *L )
{
	CBaseCombatWeapon *weapon = SEng_CheckWeapon( L, 1 );
	lua_pushboolean( L, weapon && weapon->AllowsAutoSwitchTo() );
	return 1;
}

static int SEng_Weapon_IsMeleeWeapon( lua_State *L )
{
	CBaseCombatWeapon *weapon = SEng_CheckWeapon( L, 1 );
	lua_pushboolean( L, weapon && weapon->IsMeleeWeapon() );
	return 1;
}

static int SEng_Weapon_GetWeaponFlags( lua_State *L )
{
	CBaseCombatWeapon *weapon = SEng_CheckWeapon( L, 1 );
	lua_pushinteger( L, weapon ? weapon->GetWeaponFlags() : 0 );
	return 1;
}

static const luaL_Reg s_WeaponMethods[] =
{
	{ "GetClip1",          &SEng_Weapon_GetClip1 },
	{ "SetClip1",          &SEng_Weapon_SetClip1 },
	{ "GetClip2",          &SEng_Weapon_GetClip2 },
	{ "SetClip2",          &SEng_Weapon_SetClip2 },
	{ "Clip1",             &SEng_Weapon_GetClip1 },
	{ "Clip2",             &SEng_Weapon_GetClip2 },
	{ "GetMaxClip1",       &SEng_Weapon_GetMaxClip1 },
	{ "GetMaxClip2",       &SEng_Weapon_GetMaxClip2 },
	{ "GetDefaultClip1",   &SEng_Weapon_GetDefaultClip1 },
	{ "GetPrimaryAmmoType", &SEng_Weapon_GetPrimaryAmmoType },
	{ "GetOwner",          &SEng_Weapon_GetOwner },
	{ "GetClassname",      &SEng_Weapon_GetClassname },
	{ "WeaponSound",       &SEng_Weapon_WeaponSound },
	{ "SendWeaponAnim",    &SEng_Weapon_SendWeaponAnim },
	{ "DefaultReload",     &SEng_Weapon_DefaultReload },
	{ "GetSlot",           &SEng_Weapon_GetSlot },
	{ "GetWeight",         &SEng_Weapon_GetWeight },
	{ "GetPrintName",      &SEng_Weapon_GetPrintName },
	{ "AllowsAutoSwitchTo", &SEng_Weapon_AllowsAutoSwitchTo },
	{ "IsMeleeWeapon",     &SEng_Weapon_IsMeleeWeapon },
	{ "GetWeaponFlags",    &SEng_Weapon_GetWeaponFlags },
	{ NULL, NULL }
};

//-------------------------------------------------------------------------------------------------
// Field-style access for hlsbpp SWEP/ENT scripts: self.m_iClip1 etc.
// Falls back to the metatable's method table when the field isn't a known
// weapon/entity field, so `self:GetOwner()` style calls still work.
//-------------------------------------------------------------------------------------------------

static CBaseCombatWeapon *SEng_EntityToWeapon( CBaseEntity *ent )
{
	if ( !ent )
		return NULL;
	if ( ent->GetClassname() && !Q_strncmp( ent->GetClassname(), "weapon_", 7 ) )
		return (CBaseCombatWeapon *)ent;
	return NULL;
}

static int SEng_Entity_FieldIndex( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	const char *key = luaL_checkstring( L, 2 );
	if ( !ent )
	{
		lua_pushnil( L );
		return 1;
	}

	CBaseCombatWeapon *weapon = SEng_EntityToWeapon( ent );
	if ( weapon )
	{
		if ( !Q_stricmp( key, "m_iClip1" ) )            { lua_pushinteger( L, weapon->Clip1() ); return 1; }
		if ( !Q_stricmp( key, "m_iClip2" ) )            { lua_pushinteger( L, weapon->Clip2() ); return 1; }
		if ( !Q_stricmp( key, "m_iPrimaryAmmoType" ) )  { lua_pushinteger( L, weapon->GetPrimaryAmmoType() ); return 1; }
		if ( !Q_stricmp( key, "m_flNextPrimaryAttack" ) ) { lua_pushnumber( L, weapon->m_flNextPrimaryAttack ); return 1; }
		if ( !Q_stricmp( key, "m_flNextSecondaryAttack" ) ) { lua_pushnumber( L, weapon->m_flNextSecondaryAttack ); return 1; }
		if ( !Q_stricmp( key, "m_bFireOnEmpty" ) )      { lua_pushboolean( L, weapon->m_bFireOnEmpty ); return 1; }
		if ( !Q_stricmp( key, "m_bReloadsSingly" ) )    { lua_pushboolean( L, weapon->m_bReloadsSingly ); return 1; }
		if ( !Q_stricmp( key, "m_bFiresUnderwater" ) )  { lua_pushboolean( L, weapon->m_bFiresUnderwater ); return 1; }
		if ( !Q_stricmp( key, "m_iViewModelIndex" ) )   { lua_pushinteger( L, weapon->m_iViewModelIndex ); return 1; }
		if ( !Q_stricmp( key, "m_iWorldModelIndex" ) )  { lua_pushinteger( L, weapon->m_iWorldModelIndex ); return 1; }
	}

	// Generic entity fields.
	if ( !Q_stricmp( key, "m_iHealth" ) )               { lua_pushinteger( L, ent->GetHealth() ); return 1; }
	if ( !Q_stricmp( key, "m_iMaxHealth" ) )            { lua_pushinteger( L, ent->GetMaxHealth() ); return 1; }

	// Unknown field: fall back to the method table (allows :Method() calls).
	luaL_getmetatable( L, s_LegacyEntityMeta );
	lua_pushvalue( L, 2 );
	lua_rawget( L, -2 );
	return 1;
}

static int SEng_Entity_FieldNewIndex( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	const char *key = luaL_checkstring( L, 2 );
	if ( !ent )
		return 0;

	CBaseCombatWeapon *weapon = SEng_EntityToWeapon( ent );
	if ( weapon )
	{
		if ( !Q_stricmp( key, "m_iClip1" ) )
		{
#ifndef CLIENT_DLL
			weapon->m_iClip1 = (int)luaL_checkinteger( L, 3 );
#endif
			return 0;
		}
		if ( !Q_stricmp( key, "m_iClip2" ) )
		{
#ifndef CLIENT_DLL
			weapon->m_iClip2 = (int)luaL_checkinteger( L, 3 );
#endif
			return 0;
		}
		if ( !Q_stricmp( key, "m_flNextPrimaryAttack" ) )
		{
			weapon->m_flNextPrimaryAttack = (float)luaL_checknumber( L, 3 );
			return 0;
		}
		if ( !Q_stricmp( key, "m_flNextSecondaryAttack" ) )
		{
			weapon->m_flNextSecondaryAttack = (float)luaL_checknumber( L, 3 );
			return 0;
		}
		if ( !Q_stricmp( key, "m_bFireOnEmpty" ) )
		{
			weapon->m_bFireOnEmpty = lua_toboolean( L, 3 ) != 0;
			return 0;
		}
		if ( !Q_stricmp( key, "m_bReloadsSingly" ) )
		{
			weapon->m_bReloadsSingly = lua_toboolean( L, 3 ) != 0;
			return 0;
		}
		if ( !Q_stricmp( key, "m_bFiresUnderwater" ) )
		{
			weapon->m_bFiresUnderwater = lua_toboolean( L, 3 ) != 0;
			return 0;
		}
	}
	return 0;
}

//-------------------------------------------------------------------------------------------------
// Named library tables: UTIL / engine / filesystem / cvar / gpGlobals / physenv / random / mathlib.
//-------------------------------------------------------------------------------------------------

static int SEng_UTIL_TraceLine( lua_State *L )
{
	Vector start, end;
	if ( !SEng_ReadVector( L, 1, start ) || !SEng_ReadVector( L, 2, end ) )
		return luaL_error( L, "UTIL.TraceLine expects start and end vectors" );
	trace_t trace;
	UTIL_TraceLine( start, end, MASK_SHOT, NULL, COLLISION_GROUP_NONE, &trace );
	if ( trace.DidHit() )
		SEng_PushEntity( L, trace.m_pEnt );
	else
		lua_pushnil( L );
	return 1;
}

static int SEng_UTIL_TraceHull( lua_State *L )
{
	Vector start, end;
	if ( !SEng_ReadVector( L, 1, start ) || !SEng_ReadVector( L, 2, end ) )
		return luaL_error( L, "UTIL.TraceHull expects start and end vectors" );
	trace_t trace;
	UTIL_TraceHull( start, end, vec3_origin, vec3_origin, MASK_SHOT, NULL, COLLISION_GROUP_NONE, &trace );
	if ( trace.DidHit() )
		SEng_PushEntity( L, trace.m_pEnt );
	else
		lua_pushnil( L );
	return 1;
}

static int SEng_UTIL_PointContents( lua_State *L )
{
	Vector point;
	if ( !SEng_ReadVector( L, 1, point ) )
		return luaL_error( L, "UTIL.PointContents expects a vector" );
	lua_pushinteger( L, UTIL_PointContents( point ) );
	return 1;
}

#ifndef CLIENT_DLL
static int SEng_UTIL_Remove( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	if ( ent )
		ent->Remove();
	return 0;
}

static int SEng_UTIL_PlayerByIndex( lua_State *L )
{
	int index = (int)luaL_checkinteger( L, 1 );
	CBasePlayer *player = UTIL_PlayerByIndex( index );
	if ( player )
		SEng_PushEntity( L, player );
	else
		lua_pushnil( L );
	return 1;
}

static int SEng_UTIL_GetLocalPlayer( lua_State *L )
{
	CBasePlayer *player = UTIL_GetLocalPlayer();
	if ( player )
		SEng_PushEntity( L, player );
	else
		lua_pushnil( L );
	return 1;
}
#endif

static const luaL_Reg s_UTILMethods[] =
{
	{ "TraceLine",        &SEng_UTIL_TraceLine },
	{ "TraceHull",        &SEng_UTIL_TraceHull },
	{ "PointContents",    &SEng_UTIL_PointContents },
	{ "TraceLineEx",      &SEng_UTIL_TraceLine },
#ifndef CLIENT_DLL
	{ "Remove",           &SEng_UTIL_Remove },
	{ "PlayerByIndex",    &SEng_UTIL_PlayerByIndex },
	{ "GetLocalPlayer",   &SEng_UTIL_GetLocalPlayer },
	{ "GetLocalPlayerByIndex", &SEng_UTIL_PlayerByIndex },
#endif
	{ NULL, NULL }
};

//-------------------------------------------------------------------------------------------------

static int SEng_engine_GetLevelName( lua_State *L )
{
	const char *name = IGameSystem::MapName();
	lua_pushstring( L, name ? name : "" );
	return 1;
}

static int SEng_engine_GetMaxClients( lua_State *L )
{
	lua_pushinteger( L, gpGlobals ? gpGlobals->maxClients : 0 );
	return 1;
}

static int SEng_engine_GetGameDirectory( lua_State *L )
{
#ifdef CLIENT_DLL
	const char *dir = engine->GetGameDirectory();
	lua_pushstring( L, dir ? dir : "" );
#else
	char dir[MAX_PATH];
	engine->GetGameDir( dir, sizeof( dir ) );
	lua_pushstring( L, dir );
#endif
	return 1;
}

static int SEng_engine_Time( lua_State *L )
{
	lua_pushnumber( L, gpGlobals ? gpGlobals->curtime : 0.0f );
	return 1;
}

#ifndef CLIENT_DLL
static int SEng_engine_PrecacheModel( lua_State *L )
{
	int index = engine->PrecacheModel( luaL_checkstring( L, 1 ) );
	lua_pushinteger( L, index );
	return 1;
}

static int SEng_engine_PrecacheSound( lua_State *L )
{
#ifndef CLIENT_DLL
	const char *sound = luaL_checkstring( L, 1 );
	int index = CBaseEntity::PrecacheSound( sound ) ? 1 : 0;
	lua_pushinteger( L, index );
	return 1;
#else
	(void)L;
	lua_pushinteger( L, 0 );
	return 1;
#endif
}

static int SEng_engine_LightStyle( lua_State *L )
{
	engine->LightStyle( (int)luaL_checkinteger( L, 1 ), luaL_checkstring( L, 2 ) );
	return 0;
}

static int SEng_engine_ServerCommand( lua_State *L )
{
	engine->ServerCommand( luaL_checkstring( L, 1 ) );
	return 0;
}
#endif

static const luaL_Reg s_EngineMethods[] =
{
	{ "GetLevelName",     &SEng_engine_GetLevelName },
	{ "GetMaxClients",    &SEng_engine_GetMaxClients },
	{ "GetGameDirectory", &SEng_engine_GetGameDirectory },
	{ "Time",             &SEng_engine_Time },
	{ "GetTick",          &SEng_engine_Time },
#ifndef CLIENT_DLL
	{ "PrecacheModel",    &SEng_engine_PrecacheModel },
	{ "PrecacheSound",    &SEng_engine_PrecacheSound },
	{ "LightStyle",       &SEng_engine_LightStyle },
	{ "ServerCommand",    &SEng_engine_ServerCommand },
#endif
	{ NULL, NULL }
};

//-------------------------------------------------------------------------------------------------

static int SEng_filesystem_FileExists( lua_State *L )
{
	const char *path = luaL_checkstring( L, 1 );
	const char *pathID = luaL_optstring( L, 2, "MOD" );
	lua_pushboolean( L, g_pFullFileSystem->FileExists( path, pathID ) );
	return 1;
}

static int SEng_filesystem_ReadFile( lua_State *L )
{
	const char *path = luaL_checkstring( L, 1 );
	CUtlBuffer buf;
	if ( !g_pFullFileSystem->ReadFile( path, "MOD", buf, 8 * 1024 * 1024 ) )
	{
		lua_pushnil( L );
		return 1;
	}
	lua_pushlstring( L, (const char *)buf.Base(), buf.TellPut() );
	return 1;
}

static int SEng_filesystem_GetFileSize( lua_State *L )
{
	const char *path = luaL_checkstring( L, 1 );
	int size = g_pFullFileSystem->Size( path, "MOD" );
	lua_pushinteger( L, size );
	return 1;
}

static int SEng_filesystem_FindFiles( lua_State *L )
{
	const char *path = luaL_checkstring( L, 1 );
	const char *pathID = luaL_optstring( L, 2, "MOD" );
	lua_newtable( L );
	FileFindHandle_t find = FILESYSTEM_INVALID_FIND_HANDLE;
	int n = 0;
	const char *fileName = g_pFullFileSystem->FindFirst( path, &find );
	while ( fileName )
	{
		if ( fileName[0] != '.' )
		{
			lua_pushstring( L, fileName );
			lua_rawseti( L, -2, ++n );
		}
		fileName = g_pFullFileSystem->FindNext( find );
	}
	g_pFullFileSystem->FindClose( find );
	return 1;
}

static const luaL_Reg s_FilesystemMethods[] =
{
	{ "FileExists",  &SEng_filesystem_FileExists },
	{ "Read",        &SEng_filesystem_ReadFile },
	{ "ReadFile",    &SEng_filesystem_ReadFile },
	{ "GetFileSize", &SEng_filesystem_GetFileSize },
	{ "Find",        &SEng_filesystem_FindFiles },
	{ "FindFiles",   &SEng_filesystem_FindFiles },
	{ NULL, NULL }
};

//-------------------------------------------------------------------------------------------------
// gEntList (server only).
//-------------------------------------------------------------------------------------------------

#ifndef CLIENT_DLL
static int SEng_gEntList_FindEntityByClassname( lua_State *L )
{
	CBaseEntity *start = SEng_CheckEntity( L, 1 );
	const char *classname = luaL_checkstring( L, 2 );
	CBaseEntity *ent = gEntList.FindEntityByClassname( start, classname );
	if ( ent )
		SEng_PushEntity( L, ent );
	else
		lua_pushnil( L );
	return 1;
}

static int SEng_gEntList_FindEntityByName( lua_State *L )
{
	CBaseEntity *start = SEng_CheckEntity( L, 1 );
	const char *name = luaL_checkstring( L, 2 );
	CBaseEntity *ent = gEntList.FindEntityByName( start, name );
	if ( ent )
		SEng_PushEntity( L, ent );
	else
		lua_pushnil( L );
	return 1;
}

static int SEng_gEntList_FirstEntity( lua_State *L )
{
	CBaseEntity *ent = gEntList.FirstEnt();
	if ( ent )
		SEng_PushEntity( L, ent );
	else
		lua_pushnil( L );
	return 1;
}

static int SEng_gEntList_NextEnt( lua_State *L )
{
	CBaseEntity *ent = SEng_CheckEntity( L, 1 );
	CBaseEntity *next = ent ? gEntList.NextEnt( ent ) : NULL;
	if ( next )
		SEng_PushEntity( L, next );
	else
		lua_pushnil( L );
	return 1;
}

static int SEng_gEntList_NumberOfEntities( lua_State *L )
{
	lua_pushinteger( L, gEntList.NumberOfEntities() );
	return 1;
}

static const luaL_Reg s_gEntListMethods[] =
{
	{ "FindEntityByClassname", &SEng_gEntList_FindEntityByClassname },
	{ "FindEntityByName",      &SEng_gEntList_FindEntityByName },
	{ "First",                 &SEng_gEntList_FirstEntity },
	{ "Next",                  &SEng_gEntList_NextEnt },
	{ "Count",                 &SEng_gEntList_NumberOfEntities },
	{ NULL, NULL }
};
#endif

//-------------------------------------------------------------------------------------------------
// physenv (shared: gravity + timestep).
//-------------------------------------------------------------------------------------------------

static int SEng_physenv_GetGravity( lua_State *L )
{
	IPhysicsEnvironment *env = physics ? physics->GetActiveEnvironmentByIndex( 0 ) : NULL;
	if ( !env )
	{
		SEng_PushVector( L, vec3_origin );
		return 1;
	}
	Vector gravity;
	env->GetGravity( &gravity );
	SEng_PushVector( L, gravity );
	return 1;
}

static int SEng_physenv_SetGravity( lua_State *L )
{
	IPhysicsEnvironment *env = physics ? physics->GetActiveEnvironmentByIndex( 0 ) : NULL;
	Vector gravity;
	if ( env && SEng_ReadVector( L, 1, gravity ) )
		env->SetGravity( gravity );
	return 0;
}

static int SEng_physenv_GetSimulationTimestep( lua_State *L )
{
	IPhysicsEnvironment *env = physics ? physics->GetActiveEnvironmentByIndex( 0 ) : NULL;
	lua_pushnumber( L, env ? env->GetSimulationTimestep() : 0.0f );
	return 1;
}

static int SEng_physenv_SetSimulationTimestep( lua_State *L )
{
	IPhysicsEnvironment *env = physics ? physics->GetActiveEnvironmentByIndex( 0 ) : NULL;
	if ( env )
		env->SetSimulationTimestep( (float)luaL_checknumber( L, 1 ) );
	return 0;
}

static const luaL_Reg s_PhysenvMethods[] =
{
	{ "GetGravity",            &SEng_physenv_GetGravity },
	{ "SetGravity",            &SEng_physenv_SetGravity },
	{ "GetSimulationTimestep", &SEng_physenv_GetSimulationTimestep },
	{ "SetSimulationTimestep", &SEng_physenv_SetSimulationTimestep },
	{ NULL, NULL }
};

//-------------------------------------------------------------------------------------------------

static int SEng_cvar_GetFloat( lua_State *L )
{
	ConVarRef cvar( luaL_checkstring( L, 1 ) );
	lua_pushnumber( L, cvar.IsValid() ? cvar.GetFloat() : 0.0f );
	return 1;
}

static int SEng_cvar_GetInt( lua_State *L )
{
	ConVarRef cvar( luaL_checkstring( L, 1 ) );
	lua_pushinteger( L, cvar.IsValid() ? cvar.GetInt() : 0 );
	return 1;
}

static int SEng_cvar_GetString( lua_State *L )
{
	ConVarRef cvar( luaL_checkstring( L, 1 ) );
	lua_pushstring( L, cvar.IsValid() ? cvar.GetString() : "" );
	return 1;
}

static int SEng_cvar_Set( lua_State *L )
{
#ifndef CLIENT_DLL
	ConVar *cvar = g_pCVar->FindVar( luaL_checkstring( L, 1 ) );
	if ( cvar && lua_isstring( L, 2 ) )
		cvar->SetValue( lua_tostring( L, 2 ) );
	else if ( cvar && lua_isnumber( L, 2 ) )
		cvar->SetValue( (float)lua_tonumber( L, 2 ) );
#endif
	return 0;
}

static int SEng_cvar_SetFloat( lua_State *L )
{
#ifndef CLIENT_DLL
	ConVar *cvar = g_pCVar->FindVar( luaL_checkstring( L, 1 ) );
	if ( cvar )
		cvar->SetValue( (float)luaL_checknumber( L, 2 ) );
#endif
	return 0;
}

static const luaL_Reg s_CVarMethods[] =
{
	{ "GetFloat",  &SEng_cvar_GetFloat },
	{ "GetInt",    &SEng_cvar_GetInt },
	{ "GetString", &SEng_cvar_GetString },
	{ "Set",       &SEng_cvar_Set },
	{ "SetFloat",  &SEng_cvar_SetFloat },
	{ NULL, NULL }
};

//-------------------------------------------------------------------------------------------------

//-------------------------------------------------------------------------------------------------
// gpGlobals: a read-only data table backed by CGlobalVars. Fields are values,
// not functions, matching hlsbpp usage (gpGlobals.curtime etc).
//-------------------------------------------------------------------------------------------------

static int SEng_gpGlobals_Index( lua_State *L )
{
	const char *key = luaL_checkstring( L, 2 );
	double value = 0.0;
	if ( !Q_stricmp( key, "curtime" ) )            value = gpGlobals ? gpGlobals->curtime : 0.0f;
	else if ( !Q_stricmp( key, "frametime" ) )     value = gpGlobals ? gpGlobals->frametime : 0.0f;
	else if ( !Q_stricmp( key, "realtime" ) )      value = gpGlobals ? gpGlobals->realtime : 0.0f;
	else if ( !Q_stricmp( key, "interval_per_tick" ) ) value = gpGlobals ? gpGlobals->interval_per_tick : 0.0f;
	else if ( !Q_stricmp( key, "tickcount" ) )     value = gpGlobals ? gpGlobals->tickcount : 0;
	else if ( !Q_stricmp( key, "maxClients" ) )    value = gpGlobals ? gpGlobals->maxClients : 0;
	else if ( !Q_stricmp( key, "framecount" ) )    value = gpGlobals ? gpGlobals->framecount : 0;
	else
	{
		lua_pushnil( L );
		return 1;
	}
	lua_pushnumber( L, value );
	return 1;
}

static const luaL_Reg s_gpGlobalsMethods[] =
{
	{ "__index", &SEng_gpGlobals_Index },
	{ NULL, NULL }
};

//-------------------------------------------------------------------------------------------------

static int SEng_random_Int( lua_State *L )
{
	int minVal = (int)luaL_checkinteger( L, 1 );
	int maxVal = (int)luaL_checkinteger( L, 2 );
	lua_pushinteger( L, RandomInt( minVal, maxVal ) );
	return 1;
}

static int SEng_random_Float( lua_State *L )
{
	float minVal = (float)luaL_checknumber( L, 1 );
	float maxVal = (float)luaL_checknumber( L, 2 );
	lua_pushnumber( L, RandomFloat( minVal, maxVal ) );
	return 1;
}

static const luaL_Reg s_RandomMethods[] =
{
	{ "Int",   &SEng_random_Int },
	{ "Float", &SEng_random_Float },
	{ NULL, NULL }
};

//-------------------------------------------------------------------------------------------------

static int SEng_mathlib_AngleDifference( lua_State *L )
{
	float dest = (float)luaL_checknumber( L, 1 );
	float src = (float)luaL_checknumber( L, 2 );
	lua_pushnumber( L, AngleDiff( dest, src ) );
	return 1;
}

static int SEng_mathlib_VecCross( lua_State *L )
{
	Vector a, b;
	if ( !SEng_ReadVector( L, 1, a ) || !SEng_ReadVector( L, 2, b ) )
		return luaL_error( L, "mathlib.VecCross expects two vectors" );
	SEng_PushVector( L, a.Cross( b ) );
	return 1;
}

static int SEng_mathlib_VecDot( lua_State *L )
{
	Vector a, b;
	if ( !SEng_ReadVector( L, 1, a ) || !SEng_ReadVector( L, 2, b ) )
		return luaL_error( L, "mathlib.VecDot expects two vectors" );
	lua_pushnumber( L, a.Dot( b ) );
	return 1;
}

static int SEng_mathlib_NormalizeAngle( lua_State *L )
{
	lua_pushnumber( L, AngleNormalize( (float)luaL_checknumber( L, 1 ) ) );
	return 1;
}

static const luaL_Reg s_MathlibMethods[] =
{
	{ "AngleDifference", &SEng_mathlib_AngleDifference },
	{ "AngleDiff",       &SEng_mathlib_AngleDifference },
	{ "VecCross",        &SEng_mathlib_VecCross },
	{ "VecDot",          &SEng_mathlib_VecDot },
	{ "NormalizeAngle",  &SEng_mathlib_NormalizeAngle },
	{ "AngleNormalize",  &SEng_mathlib_NormalizeAngle },
	{ NULL, NULL }
};

//-------------------------------------------------------------------------------------------------
// ConVar userdata.
//-------------------------------------------------------------------------------------------------

static int SEng_ConVar_GetFloat( lua_State *L )
{
	ConVarRef cvar( luaL_checkstring( L, 1 ) );
	lua_pushnumber( L, cvar.IsValid() ? cvar.GetFloat() : 0.0f );
	return 1;
}

static int SEng_ConVar_GetInt( lua_State *L )
{
	ConVarRef cvar( luaL_checkstring( L, 1 ) );
	lua_pushinteger( L, cvar.IsValid() ? cvar.GetInt() : 0 );
	return 1;
}

static int SEng_ConVar_GetString( lua_State *L )
{
	ConVarRef cvar( luaL_checkstring( L, 1 ) );
	lua_pushstring( L, cvar.IsValid() ? cvar.GetString() : "" );
	return 1;
}

static int SEng_ConVar_Create( lua_State *L )
{
	// ConVar(name) returns name; host scripts use plugin.convar instead.
	lua_pushstring( L, luaL_checkstring( L, 1 ) );
	return 1;
}

static const luaL_Reg s_ConVarFuncs[] =
{
	{ "GetFloat",  &SEng_ConVar_GetFloat },
	{ "GetInt",    &SEng_ConVar_GetInt },
	{ "GetString", &SEng_ConVar_GetString },
	{ NULL, NULL }
};

//-------------------------------------------------------------------------------------------------
// Metatable registration.
//-------------------------------------------------------------------------------------------------

// __index helper for classes with a base class: look up in this class's own
// method table, then fall back to the base class metatable.
static int SEng_ClassIndex( lua_State *L )
{
	// Stack: userdata, key
	lua_pushvalue( L, 2 );
	lua_rawget( L, lua_upvalueindex( 1 ) );
	if ( !lua_isnil( L, -1 ) )
		return 1;
	lua_pop( L, 1 );

	lua_pushvalue( L, 2 );
	lua_gettable( L, lua_upvalueindex( 2 ) );
	return 1;
}

static void SEng_RegisterClass( lua_State *L, const char *metaName, const char *typedName,
	const luaL_Reg *methods, const char *baseMetaName )
{
	luaL_newmetatable( L, metaName );

	if ( baseMetaName )
	{
		// __index falls back to the base class metatable.
		lua_pushvalue( L, -1 );                          // upvalue 1: this class's metatable (method table)
		luaL_getmetatable( L, baseMetaName );            // upvalue 2: base class metatable
		lua_pushcclosure( L, SEng_ClassIndex, 2 );
		lua_setfield( L, -2, "__index" );
	}
	else
	{
		// Base class: __index is the metatable itself.
		lua_pushvalue( L, -1 );
		lua_setfield( L, -2, "__index" );
	}

	if ( typedName )
	{
		lua_pushstring( L, typedName );
		lua_setfield( L, -2, "__type" );
	}

	luaL_register( L, NULL, methods );
	lua_pop( L, 1 );
}

static void SEng_RegisterLibs( lua_State *L )
{
	// Enum libraries.
	SEng_RegisterEnumLib( L, "CONTENTS", s_CONTENTS );
	SEng_RegisterEnumLib( L, "MASK", s_MASK );
	SEng_RegisterEnumLib( L, "SURF", s_SURF );
	SEng_RegisterEnumLib( L, "IN", s_IN );
	SEng_RegisterEnumLib( L, "FCVAR", s_FCVAR );
	SEng_RegisterEnumLib( L, "COLLISION_GROUP", s_COLLISION_GROUP );

	// Named tables (both as globals and under _G for convenience).
	static const struct
	{
		const char *name;
		const luaL_Reg *reg;
	} libs[] =
	{
		{ "UTIL", s_UTILMethods },
		{ "engine", s_EngineMethods },
		{ "filesystem", s_FilesystemMethods },
		{ "cvar", s_CVarMethods },
		{ "gpGlobals", s_gpGlobalsMethods },
		{ "random", s_RandomMethods },
		{ "mathlib", s_MathlibMethods },
		{ "physenv", s_PhysenvMethods },
#ifndef CLIENT_DLL
		{ "gEntList", s_gEntListMethods },
#endif
		{ NULL, NULL }
	};

	for ( int i = 0; libs[i].name; ++i )
	{
		lua_newtable( L );
		// If the method list is headed by a __index entry, install it as the
		// table's metatable (read-only data tables like gpGlobals) instead of
		// a plain member.
		if ( libs[i].reg[0].name && !Q_stricmp( libs[i].reg[0].name, "__index" ) )
		{
			// Stack: [table, meta]
			lua_newtable( L );
			lua_pushcfunction( L, libs[i].reg[0].func );
			lua_setfield( L, -2, "__index" );        // meta.__index = func; stack: [table, meta]
			lua_setmetatable( L, -2 );                // set table's metatable, pop meta
		}
		else
		{
			luaL_register( L, NULL, libs[i].reg );
		}
		lua_setglobal( L, libs[i].name );
	}

	// Class metatables.
	SEng_RegisterClass( L, s_EntityMeta, "entity", s_EntityMethods, NULL );
	SEng_RegisterClass( L, s_PlayerMeta, "player", s_PlayerMethods, s_EntityMeta );
	SEng_RegisterClass( L, s_WeaponMeta, "weapon", s_WeaponMethods, s_EntityMeta );

	// ConVar constructor + function library.
	lua_newtable( L );
	lua_pushvalue( L, -1 );
	lua_setfield( L, -2, "MetaTable" );
	luaL_register( L, NULL, s_ConVarFuncs );
	lua_setglobal( L, "ConVar" );
}

//-------------------------------------------------------------------------------------------------

// Fold the hlsbpp-style methods into the legacy "SourceEngine.Entity" metatable
// so scripts using the older runtime's entity userdata can also call the
// GetAbsOrigin/GetHealth/... names. Only adds entries; never replaces __index.
static void SEng_RegisterIntoLegacy( lua_State *L )
{
	luaL_getmetatable( L, s_LegacyEntityMeta );
	if ( !lua_istable( L, -1 ) )
	{
		lua_pop( L, 1 );
		return;
	}

	luaL_register( L, NULL, s_EntityMethods );
	luaL_register( L, NULL, s_PlayerMethods );
	luaL_register( L, NULL, s_WeaponMethods );

	// Field-style access used by hlsbpp SWEP/ENT scripts
	// (self.m_iClip1, self.m_flNextPrimaryAttack, self.m_bFireOnEmpty ...).
	lua_pushcfunction( L, SEng_Entity_FieldIndex );
	lua_setfield( L, -2, "__index" );
	lua_pushcfunction( L, SEng_Entity_FieldNewIndex );
	lua_setfield( L, -2, "__newindex" );

	lua_pop( L, 1 );
}

static void SEng_RegisterValueClasses( lua_State *L );

void InstallLuaSEngCompat( lua_State *state )
{
	if ( !state )
		return;

	SEng_InitGlobals( state );
	SEng_RegisterLibs( state );
	SEng_RegisterValueClasses( state );
	SEng_RegisterIntoLegacy( state );
}

//-------------------------------------------------------------------------------------------------
// Value-type class bindings: Color, QAngle, CTakeDamageInfo, CRecipientFilter.
// These are userdata holding a copy of the value (no dangling pointers).
//-------------------------------------------------------------------------------------------------

struct SEngColorUD   { Color value; };
struct SEngAngleUD   { QAngle value; };
struct SEngDamageUD  { CTakeDamageInfo value; };

static int SEng_Color_New( lua_State *L )
{
	SEngColorUD *ud = (SEngColorUD *)lua_newuserdata( L, sizeof( *ud ) );
	ud->value = Color(
		(int)luaL_optinteger( L, 1, 0 ),
		(int)luaL_optinteger( L, 2, 0 ),
		(int)luaL_optinteger( L, 3, 0 ),
		(int)luaL_optinteger( L, 4, 255 ) );
	luaL_getmetatable( L, "Color" );
	lua_setmetatable( L, -2 );
	return 1;
}

static int SEng_Color_Index( lua_State *L )
{
	SEngColorUD *ud = (SEngColorUD *)luaL_checkudata( L, 1, "Color" );
	const char *key = luaL_checkstring( L, 2 );
	if ( !ud ) { lua_pushnil( L ); return 1; }
	if ( !Q_stricmp( key, "r" ) )       lua_pushinteger( L, ud->value.r() );
	else if ( !Q_stricmp( key, "g" ) )  lua_pushinteger( L, ud->value.g() );
	else if ( !Q_stricmp( key, "b" ) )  lua_pushinteger( L, ud->value.b() );
	else if ( !Q_stricmp( key, "a" ) )  lua_pushinteger( L, ud->value.a() );
	else lua_pushnil( L );
	return 1;
}

static int SEng_Color_NewIndex( lua_State *L )
{
	SEngColorUD *ud = (SEngColorUD *)luaL_checkudata( L, 1, "Color" );
	const char *key = luaL_checkstring( L, 2 );
	int v = (int)luaL_checkinteger( L, 3 );
	if ( !ud ) return 0;
	if ( !Q_stricmp( key, "r" ) ) ud->value[0] = (unsigned char)v;
	else if ( !Q_stricmp( key, "g" ) ) ud->value[1] = (unsigned char)v;
	else if ( !Q_stricmp( key, "b" ) ) ud->value[2] = (unsigned char)v;
	else if ( !Q_stricmp( key, "a" ) ) ud->value[3] = (unsigned char)v;
	return 0;
}

static int SEng_Color_Tostring( lua_State *L )
{
	SEngColorUD *ud = (SEngColorUD *)luaL_checkudata( L, 1, "Color" );
	if ( !ud ) { lua_pushstring( L, "Color()" ); return 1; }
	char buf[64];
	Q_snprintf( buf, sizeof( buf ), "Color( %d, %d, %d, %d )", ud->value.r(), ud->value.g(), ud->value.b(), ud->value.a() );
	lua_pushstring( L, buf );
	return 1;
}

static int SEng_Angle_New( lua_State *L )
{
	SEngAngleUD *ud = (SEngAngleUD *)lua_newuserdata( L, sizeof( *ud ) );
	ud->value.Init(
		(float)luaL_optnumber( L, 1, 0 ),
		(float)luaL_optnumber( L, 2, 0 ),
		(float)luaL_optnumber( L, 3, 0 ) );
	luaL_getmetatable( L, "QAngle" );
	lua_setmetatable( L, -2 );
	return 1;
}

static int SEng_Angle_Index( lua_State *L )
{
	SEngAngleUD *ud = (SEngAngleUD *)luaL_checkudata( L, 1, "QAngle" );
	const char *key = luaL_checkstring( L, 2 );
	if ( !ud ) { lua_pushnil( L ); return 1; }
	if ( !Q_stricmp( key, "x" ) )       lua_pushnumber( L, ud->value.x );
	else if ( !Q_stricmp( key, "y" ) )  lua_pushnumber( L, ud->value.y );
	else if ( !Q_stricmp( key, "z" ) )  lua_pushnumber( L, ud->value.z );
	else if ( !Q_stricmp( key, "pitch" ) ) lua_pushnumber( L, ud->value.x );
	else if ( !Q_stricmp( key, "yaw" ) )   lua_pushnumber( L, ud->value.y );
	else if ( !Q_stricmp( key, "roll" ) )  lua_pushnumber( L, ud->value.z );
	else lua_pushnil( L );
	return 1;
}

static int SEng_Angle_Tostring( lua_State *L )
{
	SEngAngleUD *ud = (SEngAngleUD *)luaL_checkudata( L, 1, "QAngle" );
	if ( !ud ) { lua_pushstring( L, "QAngle()" ); return 1; }
	char buf[64];
	Q_snprintf( buf, sizeof( buf ), "QAngle( %.2f, %.2f, %.2f )", ud->value.x, ud->value.y, ud->value.z );
	lua_pushstring( L, buf );
	return 1;
}

//-------------------------------------------------------------------------------------------------
// CTakeDamageInfo: construct + getters/setters.
//-------------------------------------------------------------------------------------------------

static int SEng_Damage_New( lua_State *L )
{
	SEngDamageUD *ud = (SEngDamageUD *)lua_newuserdata( L, sizeof( *ud ) );
	CBaseEntity *inflictor = SEng_CheckEntity( L, 1 );
	CBaseEntity *attacker  = SEng_CheckEntity( L, 2 );
	float damage = (float)luaL_optnumber( L, 3, 0 );
	int damageType = (int)luaL_optinteger( L, 4, DMG_GENERIC );
	ud->value = CTakeDamageInfo( inflictor, attacker, damage, damageType );
	luaL_getmetatable( L, s_DamageMeta );
	lua_setmetatable( L, -2 );
	return 1;
}

static int SEng_Damage_GetDamage( lua_State *L )
{
	SEngDamageUD *ud = (SEngDamageUD *)luaL_checkudata( L, 1, s_DamageMeta );
	lua_pushnumber( L, ud ? ud->value.GetDamage() : 0.0f );
	return 1;
}

static int SEng_Damage_SetDamage( lua_State *L )
{
	SEngDamageUD *ud = (SEngDamageUD *)luaL_checkudata( L, 1, s_DamageMeta );
	if ( ud ) ud->value.SetDamage( (float)luaL_checknumber( L, 2 ) );
	return 0;
}

static int SEng_Damage_GetAttacker( lua_State *L )
{
	SEngDamageUD *ud = (SEngDamageUD *)luaL_checkudata( L, 1, s_DamageMeta );
	SEng_PushEntity( L, ud ? ud->value.GetAttacker() : NULL );
	return 1;
}

static int SEng_Damage_SetAttacker( lua_State *L )
{
	SEngDamageUD *ud = (SEngDamageUD *)luaL_checkudata( L, 1, s_DamageMeta );
	CBaseEntity *attacker = SEng_CheckEntity( L, 2 );
	if ( ud ) ud->value.SetAttacker( attacker );
	return 0;
}

static int SEng_Damage_GetInflictor( lua_State *L )
{
	SEngDamageUD *ud = (SEngDamageUD *)luaL_checkudata( L, 1, s_DamageMeta );
	SEng_PushEntity( L, ud ? ud->value.GetInflictor() : NULL );
	return 1;
}

static int SEng_Damage_SetInflictor( lua_State *L )
{
	SEngDamageUD *ud = (SEngDamageUD *)luaL_checkudata( L, 1, s_DamageMeta );
	CBaseEntity *inflictor = SEng_CheckEntity( L, 2 );
	if ( ud ) ud->value.SetInflictor( inflictor );
	return 0;
}

static int SEng_Damage_GetDamageType( lua_State *L )
{
	SEngDamageUD *ud = (SEngDamageUD *)luaL_checkudata( L, 1, s_DamageMeta );
	lua_pushinteger( L, ud ? ud->value.GetDamageType() : 0 );
	return 1;
}

static int SEng_Damage_SetDamageType( lua_State *L )
{
	SEngDamageUD *ud = (SEngDamageUD *)luaL_checkudata( L, 1, s_DamageMeta );
	if ( ud ) ud->value.SetDamageType( (int)luaL_checkinteger( L, 2 ) );
	return 0;
}

static int SEng_Damage_GetDamagePosition( lua_State *L )
{
	SEngDamageUD *ud = (SEngDamageUD *)luaL_checkudata( L, 1, s_DamageMeta );
	SEng_PushVector( L, ud ? ud->value.GetDamagePosition() : vec3_origin );
	return 1;
}

static int SEng_Damage_SetDamagePosition( lua_State *L )
{
	SEngDamageUD *ud = (SEngDamageUD *)luaL_checkudata( L, 1, s_DamageMeta );
	Vector v;
	if ( ud && SEng_ReadVector( L, 2, v ) )
		ud->value.SetDamagePosition( v );
	return 0;
}

static const luaL_Reg s_DamageMethods[] =
{
	{ "GetDamage",         &SEng_Damage_GetDamage },
	{ "SetDamage",         &SEng_Damage_SetDamage },
	{ "GetAttacker",       &SEng_Damage_GetAttacker },
	{ "SetAttacker",       &SEng_Damage_SetAttacker },
	{ "GetInflictor",      &SEng_Damage_GetInflictor },
	{ "SetInflictor",      &SEng_Damage_SetInflictor },
	{ "GetDamageType",     &SEng_Damage_GetDamageType },
	{ "SetDamageType",     &SEng_Damage_SetDamageType },
	{ "GetDamagePosition", &SEng_Damage_GetDamagePosition },
	{ "SetDamagePosition", &SEng_Damage_SetDamagePosition },
	{ NULL, NULL }
};

//-------------------------------------------------------------------------------------------------
// CRecipientFilter (server only).
//-------------------------------------------------------------------------------------------------

#ifndef CLIENT_DLL
static int SEng_Recipient_New( lua_State *L )
{
	CRecipientFilter *filter = new CRecipientFilter;
	filter->AddAllPlayers();
	*(CRecipientFilter **)lua_newuserdata( L, sizeof( CRecipientFilter * ) ) = filter;
	luaL_getmetatable( L, s_RecipientMeta );
	lua_setmetatable( L, -2 );
	return 1;
}

static int SEng_Recipient_GC( lua_State *L )
{
	CRecipientFilter **filter = (CRecipientFilter **)luaL_checkudata( L, 1, s_RecipientMeta );
	if ( filter && *filter )
	{
		delete *filter;
		*filter = NULL;
	}
	return 0;
}

static int SEng_Recipient_AddAllPlayers( lua_State *L )
{
	CRecipientFilter **filter = (CRecipientFilter **)luaL_checkudata( L, 1, s_RecipientMeta );
	if ( filter && *filter ) ( *filter )->AddAllPlayers();
	return 0;
}

static int SEng_Recipient_AddRecipient( lua_State *L )
{
	CRecipientFilter **filter = (CRecipientFilter **)luaL_checkudata( L, 1, s_RecipientMeta );
	CBasePlayer *player = SEng_CheckPlayer( L, 2 );
	if ( filter && *filter && player ) ( *filter )->AddRecipient( player );
	return 0;
}

static int SEng_Recipient_RemoveAllRecipients( lua_State *L )
{
	CRecipientFilter **filter = (CRecipientFilter **)luaL_checkudata( L, 1, s_RecipientMeta );
	if ( filter && *filter ) ( *filter )->RemoveAllRecipients();
	return 0;
}

static int SEng_Recipient_GetRecipientCount( lua_State *L )
{
	CRecipientFilter **filter = (CRecipientFilter **)luaL_checkudata( L, 1, s_RecipientMeta );
	lua_pushinteger( L, ( filter && *filter ) ? ( *filter )->GetRecipientCount() : 0 );
	return 1;
}

static const luaL_Reg s_RecipientMethods[] =
{
	{ "AddAllPlayers",        &SEng_Recipient_AddAllPlayers },
	{ "AddRecipient",         &SEng_Recipient_AddRecipient },
	{ "RemoveAllRecipients",  &SEng_Recipient_RemoveAllRecipients },
	{ "GetRecipientCount",    &SEng_Recipient_GetRecipientCount },
	{ "__gc",                 &SEng_Recipient_GC },
	{ NULL, NULL }
};
#endif

//-------------------------------------------------------------------------------------------------
// Register the value-type classes.
//-------------------------------------------------------------------------------------------------

static void SEng_RegisterValueClasses( lua_State *L )
{
	// Color
	luaL_newmetatable( L, "Color" );
	lua_pushvalue( L, -1 );
	lua_setfield( L, -2, "__index" );
	lua_pushcfunction( L, SEng_Color_Index );
	lua_setfield( L, -2, "__index" );
	lua_pushcfunction( L, SEng_Color_NewIndex );
	lua_setfield( L, -2, "__newindex" );
	lua_pushcfunction( L, SEng_Color_Tostring );
	lua_setfield( L, -2, "__tostring" );
	lua_pushstring( L, "color" );
	lua_setfield( L, -2, "__type" );
	lua_pop( L, 1 );
	lua_pushcfunction( L, SEng_Color_New );
	lua_setglobal( L, "Color" );

	// QAngle (constructor only; index handled above)
	luaL_newmetatable( L, "QAngle" );
	lua_pushvalue( L, -1 );
	lua_setfield( L, -2, "__index" );
	lua_pushcfunction( L, SEng_Angle_Index );
	lua_setfield( L, -2, "__index" );
	lua_pushcfunction( L, SEng_Angle_Tostring );
	lua_setfield( L, -2, "__tostring" );
	lua_pop( L, 1 );
	lua_pushcfunction( L, SEng_Angle_New );
	lua_setglobal( L, "QAngle" );

	// CTakeDamageInfo
	luaL_newmetatable( L, s_DamageMeta );
	lua_pushvalue( L, -1 );
	lua_setfield( L, -2, "__index" );
	luaL_register( L, NULL, s_DamageMethods );
	lua_pop( L, 1 );
	lua_pushcfunction( L, SEng_Damage_New );
	lua_setglobal( L, "CTakeDamageInfo" );

	// CRecipientFilter
#ifndef CLIENT_DLL
	luaL_newmetatable( L, s_RecipientMeta );
	lua_pushvalue( L, -1 );
	lua_setfield( L, -2, "__index" );
	luaL_register( L, NULL, s_RecipientMethods );
	lua_pop( L, 1 );
	lua_pushcfunction( L, SEng_Recipient_New );
	lua_setglobal( L, "CRecipientFilter" );
#endif
}
