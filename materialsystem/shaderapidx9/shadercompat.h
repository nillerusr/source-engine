// Auto-generated shader combo compatibility table for Half-Life 2 20th Anniversary .vcs layouts.
// Legacy layout comes from this tree's fxctmp9/*.inc; modern layout comes from the
// updated shader combo ranges shipped with the 20th Anniversary data.
// Only shaders whose dynamic combo layout changed are listed here.
#pragma once
#include <stdint.h>

struct ShaderDynamicComboCompat_t
{
	const char *m_pShaderName;
	int m_nLegacyDynamicCombos;
	int m_nModernDynamicCombos;
	const uint16_t *m_pLegacyToModern;
};

static const uint16_t s_ShaderComboMap_cable_ps20b[] = {
	0, 1, 3, 4,
};
static const uint16_t s_ShaderComboMap_decalmodulate_ps20b[] = {
	0, 1,
};
static const uint16_t s_ShaderComboMap_decalmodulate_ps30[] = {
	0, 1,
};
static const uint16_t s_ShaderComboMap_eye_refract_ps20b[] = {
	0, 1, 2, 3, 4, 5, 6, 7, 8, 9,
};
static const uint16_t s_ShaderComboMap_eye_refract_ps30[] = {
	0, 1, 2, 3, 4, 5, 6, 7, 8, 9,
};
static const uint16_t s_ShaderComboMap_eyes_flashlight_ps20b[] = {
	0, 1, 3, 4,
};
static const uint16_t s_ShaderComboMap_eyes_flashlight_ps30[] = {
	0, 1, 3, 4,
};
static const uint16_t s_ShaderComboMap_eyes_ps20b[] = {
	0, 1, 2, 3,
};
static const uint16_t s_ShaderComboMap_eyes_ps30[] = {
	0, 1, 2, 3,
};
static const uint16_t s_ShaderComboMap_lightmappedgeneric_decal_ps20b[] = {
	0, 1,
};
static const uint16_t s_ShaderComboMap_lightmappedgeneric_ps20b[] = {
	0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
	24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39,
	48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63,
	72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87,
	96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111,
	120, 121, 122, 123, 124, 125, 126, 127, 128, 129, 130, 131, 132, 133, 134, 135,
};
static const uint16_t s_ShaderComboMap_refract_ps20b[] = {
	0, 1, 3, 4,
};
static const uint16_t s_ShaderComboMap_skin_ps20b[] = {
	0, 1, 2, 3, 6, 7, 8, 9, 12, 13, 14, 15, 18, 19, 20, 21,
	24, 25, 26, 27, 30, 31, 32, 33, 36, 37, 38, 39, 42, 43, 44, 45,
	48, 49, 50, 51, 54, 55, 56, 57, 60, 61, 62, 63, 66, 67, 68, 69,
	72, 73, 74, 75, 78, 79, 80, 81, 84, 85, 86, 87, 90, 91, 92, 93,
	96, 97, 98, 99, 102, 103, 104, 105, 108, 109, 110, 111, 114, 115, 116, 117,
};
static const uint16_t s_ShaderComboMap_skin_ps30[] = {
	0, 1, 2, 3, 6, 7, 8, 9, 12, 13, 14, 15, 18, 19, 20, 21,
	24, 25, 26, 27, 30, 31, 32, 33, 36, 37, 38, 39, 42, 43, 44, 45,
	48, 49, 50, 51, 54, 55, 56, 57, 60, 61, 62, 63, 66, 67, 68, 69,
	72, 73, 74, 75, 78, 79, 80, 81, 84, 85, 86, 87, 90, 91, 92, 93,
	96, 97, 98, 99, 102, 103, 104, 105, 108, 109, 110, 111, 114, 115, 116, 117,
};
static const uint16_t s_ShaderComboMap_sprite_ps20b[] = {
	0, 1, 2, 3,
};
static const uint16_t s_ShaderComboMap_teeth_bump_ps20b[] = {
	0, 1, 3, 4, 6, 7, 9, 10, 12, 13, 15, 16, 18, 19, 21, 22,
	24, 25, 27, 28, 30, 31, 33, 34, 36, 37, 39, 40, 42, 43, 45, 46,
	48, 49, 51, 52, 54, 55, 57, 58,
};
static const uint16_t s_ShaderComboMap_teeth_bump_ps30[] = {
	0, 1, 3, 4, 6, 7, 9, 10, 12, 13, 15, 16, 18, 19, 21, 22,
	24, 25, 27, 28, 30, 31, 33, 34, 36, 37, 39, 40, 42, 43, 45, 46,
	48, 49, 51, 52, 54, 55, 57, 58,
};
static const uint16_t s_ShaderComboMap_teeth_flashlight_ps20b[] = {
	0, 1, 3, 4,
};
static const uint16_t s_ShaderComboMap_teeth_flashlight_ps30[] = {
	0, 1, 3, 4,
};
static const uint16_t s_ShaderComboMap_teeth_ps20b[] = {
	0, 1, 3, 4,
};
static const uint16_t s_ShaderComboMap_teeth_ps30[] = {
	0, 1, 3, 4,
};
static const uint16_t s_ShaderComboMap_vertexlit_and_unlit_generic_bump_ps20b[] = {
	0, 3, 6, 9, 12, 15, 18, 21, 24, 27, 30, 33, 36, 39, 42, 45,
	48, 51, 54, 57,
};
static const uint16_t s_ShaderComboMap_vertexlit_and_unlit_generic_bump_ps30[] = {
	0, 3, 6, 9, 12, 15, 18, 21, 24, 27, 30, 33, 36, 39, 42, 45,
	48, 51, 54, 57,
};
static const uint16_t s_ShaderComboMap_vertexlit_and_unlit_generic_ps20b[] = {
	0, 3, 6, 9, 12, 15,
};
static const uint16_t s_ShaderComboMap_vertexlit_and_unlit_generic_ps30[] = {
	0, 3, 6, 9, 12, 15,
};
static const uint16_t s_ShaderComboMap_water_ps20b[] = {
	0, 1, 3, 4,
};
static const uint16_t s_ShaderComboMap_waterCheap_ps20b[] = {
	0, 1, 2, 3,
};
static const uint16_t s_ShaderComboMap_windowimposter_ps20b[] = {
	0, 1,
};

static const ShaderDynamicComboCompat_t s_ShaderDynamicComboCompat[] =
{
	{ "cable_ps20b", 4, 6, s_ShaderComboMap_cable_ps20b },
	{ "decalmodulate_ps20b", 2, 3, s_ShaderComboMap_decalmodulate_ps20b },
	{ "decalmodulate_ps30", 2, 3, s_ShaderComboMap_decalmodulate_ps30 },
	{ "eye_refract_ps20b", 10, 30, s_ShaderComboMap_eye_refract_ps20b },
	{ "eye_refract_ps30", 10, 30, s_ShaderComboMap_eye_refract_ps30 },
	{ "eyes_flashlight_ps20b", 4, 6, s_ShaderComboMap_eyes_flashlight_ps20b },
	{ "eyes_flashlight_ps30", 4, 6, s_ShaderComboMap_eyes_flashlight_ps30 },
	{ "eyes_ps20b", 4, 6, s_ShaderComboMap_eyes_ps20b },
	{ "eyes_ps30", 4, 6, s_ShaderComboMap_eyes_ps30 },
	{ "lightmappedgeneric_decal_ps20b", 2, 3, s_ShaderComboMap_lightmappedgeneric_decal_ps20b },
	{ "lightmappedgeneric_ps20b", 96, 288, s_ShaderComboMap_lightmappedgeneric_ps20b },
	{ "refract_ps20b", 4, 6, s_ShaderComboMap_refract_ps20b },
	{ "skin_ps20b", 80, 120, s_ShaderComboMap_skin_ps20b },
	{ "skin_ps30", 80, 120, s_ShaderComboMap_skin_ps30 },
	{ "sprite_ps20b", 4, 6, s_ShaderComboMap_sprite_ps20b },
	{ "teeth_bump_ps20b", 40, 60, s_ShaderComboMap_teeth_bump_ps20b },
	{ "teeth_bump_ps30", 40, 60, s_ShaderComboMap_teeth_bump_ps30 },
	{ "teeth_flashlight_ps20b", 4, 6, s_ShaderComboMap_teeth_flashlight_ps20b },
	{ "teeth_flashlight_ps30", 4, 6, s_ShaderComboMap_teeth_flashlight_ps30 },
	{ "teeth_ps20b", 4, 6, s_ShaderComboMap_teeth_ps20b },
	{ "teeth_ps30", 4, 6, s_ShaderComboMap_teeth_ps30 },
	{ "vertexlit_and_unlit_generic_bump_ps20b", 20, 60, s_ShaderComboMap_vertexlit_and_unlit_generic_bump_ps20b },
	{ "vertexlit_and_unlit_generic_bump_ps30", 20, 60, s_ShaderComboMap_vertexlit_and_unlit_generic_bump_ps30 },
	{ "vertexlit_and_unlit_generic_ps20b", 6, 18, s_ShaderComboMap_vertexlit_and_unlit_generic_ps20b },
	{ "vertexlit_and_unlit_generic_ps30", 6, 18, s_ShaderComboMap_vertexlit_and_unlit_generic_ps30 },
	{ "water_ps20b", 4, 6, s_ShaderComboMap_water_ps20b },
	{ "waterCheap_ps20b", 4, 6, s_ShaderComboMap_waterCheap_ps20b },
	{ "windowimposter_ps20b", 2, 3, s_ShaderComboMap_windowimposter_ps20b },
	{ 0, 0, 0, 0 }
};

inline const ShaderDynamicComboCompat_t *FindShaderDynamicComboCompat( const char *pShaderName )
{
	if ( !pShaderName )
		return 0;
	for ( int i = 0; s_ShaderDynamicComboCompat[i].m_pShaderName; i++ )
	{
		const char *a = s_ShaderDynamicComboCompat[i].m_pShaderName;
		const char *b = pShaderName;
		while ( *a && *b )
		{
			char ca = (*a >= 'A' && *a <= 'Z') ? (*a - 'A' + 'a') : *a;
			char cb = (*b >= 'A' && *b <= 'Z') ? (*b - 'A' + 'a') : *b;
			if ( ca != cb ) break;
			a++; b++;
		}
		if ( *a == 0 && *b == 0 ) return &s_ShaderDynamicComboCompat[i];
	}
	return 0;
}
