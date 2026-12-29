// Built-in weapon scripts for the custom HL2 weapons added by this project.
// They match the scripts shipped with the legacy data, and are used only when
// the active game/mod does not provide scripts/<weapon>.txt (e.g. the 20th
// Anniversary data set).
#pragma once

static const char s_WeaponRPGPistolScript[] = R"WEAPON_SCRIPT(
// RPG PISTOL - STANDALONE WEAPON SCRIPT
WeaponData
{
	"printname"			"RPG PISTOL"
	"viewmodel"			"models/weapons/v_pistol.mdl"
	"playermodel"			"models/weapons/w_pistol.mdl"
	"anim_prefix"			"pistol"
	"bucket"			"1"
	"bucket_position"		"2" // 排在马格南 (.357) 后面

	"clip_size"			"18"
	"default_clip"			"18"
	"primary_ammo"			"Pistol"
	"secondary_ammo"		"None"

	"weight"			"5"
	"item_flags"			"0"

	SoundData
	{
		"reload"		"Weapon_Pistol.Reload"
		"reload_npc"		"Weapon_Pistol.NPC_Reload"
		"single_shot"		"Weapon_Pistol.Single"
		"single_shot_npc"	"Weapon_Pistol.NPC_Single"
		"empty"			"Weapon_Pistol.Empty"
	}

	TextureData
	{
		"weapon"
		{
				"font"		"WeaponIcons"
				"character"	"d"
		}
		"weapon_s"
		{
				"font"		"WeaponIconsSelected"
				"character"	"d"
		}
		"ammo"
		{
				"font"		"WeaponIcons"
				"character"	"p"
		}
		"crosshair"
		{
				"font"		"Crosshairs"
				"character"	"Q"
		}
	}
}
)WEAPON_SCRIPT";

static const char s_WeaponAR3FireScript[] = R"WEAPON_SCRIPT(
// AR3FIRE - RAPID FIRE COMBINE BALLS
WeaponData
{
	"printname"			"AR3FIRE"
	"viewmodel"			"models/weapons/v_irifle.mdl"
	"playermodel"			"models/weapons/w_irifle.mdl"
	"anim_prefix"			"ar2"
	"bucket"			"2"
	"bucket_position"		"2" // 排在脉冲步枪 (AR2) 后面

	"clip_size"			"30"
	"default_clip"			"30"
	"primary_ammo"			"AR2"
	"secondary_ammo"		"None"

	"weight"			"10"
	"item_flags"			"0"

	SoundData
	{
		"reload"		"Weapon_AR2.Reload"
		"single_shot"		"Weapon_AR2.Single"
		"special1"		"Weapon_CombineGuard.Special1"
		"empty"			"Weapon_IRifle.Empty"
	}

	TextureData
	{
		"weapon"
		{
				"font"		"WeaponIcons"
				"character"	"l"
		}
		"weapon_s"
		{
				"font"		"WeaponIconsSelected"
				"character"	"l"
		}
		"ammo"
		{
				"font"		"WeaponIcons"
				"character"	"u"
		}
		"crosshair"
		{
				"font"		"Crosshairs"
				"character"	"Q"
		}
	}
}
)WEAPON_SCRIPT";

static inline const char *GetFallbackWeaponScript( const char *szWeaponName )
{
	if ( szWeaponName == NULL )
		return NULL;
	if ( !Q_stricmp( szWeaponName, "weapon_rpgpistol" ) )
		return s_WeaponRPGPistolScript;
	if ( !Q_stricmp( szWeaponName, "weapon_ar3fire" ) )
		return s_WeaponAR3FireScript;
	return NULL;
}
