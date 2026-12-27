//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Arms/hands viewmodel rendered persistently in slot 1. The player
//          always carries this in first person (GMod-style arms); the weapon
//          viewmodel in slot 0 renders on top of it.
//
//=============================================================================//

#include "cbase.h"
#include "baseviewmodel_shared.h"
#include "studio.h"
#include "model_types.h"

#ifdef CLIENT_DLL
#include "c_baseplayer.h"
#include "materialsystem/imaterialsystem.h"
#endif

#include "tier0/memdbgon.h"

LINK_ENTITY_TO_CLASS( armsviewmodel, CArms );

IMPLEMENT_NETWORKCLASS_ALIASED( Arms, DT_Arms )

BEGIN_NETWORK_TABLE( CArms, DT_Arms )
END_NETWORK_TABLE()

CArms::CArms()
{
}

CArms::~CArms()
{
}

// Fixed hold sequence played by the arms (never switches on weapon actions).
ConVar cl_arms_seqname( "cl_arms_seqname", "idle", FCVAR_ARCHIVE, "Sequence the custom arms viewmodel always plays (e.g. idle)." );

//-----------------------------------------------------------------------------
// Purpose: Returns the sequence this arms model should always play. The arms
//			are a persistent "replacement" for the weapon viewmodel's hands, so
//			we NEVER map the weapon's draw/fire/reload activities onto melee
//			fist animations. cl_arms_seqname picks a fixed hold pose (default
//			"idle" for the breadarms pack); falls back to any idle-ish sequence
//			so the model always shows something.
//-----------------------------------------------------------------------------
int CArms::FindWeaponSequence( CBaseViewModel *pWeaponVM )
{
	if ( !GetModelPtr() )
		return -1;

	const char *pszSeqName = cl_arms_seqname.GetString();
	if ( pszSeqName && pszSeqName[0] )
	{
		int nSeq = LookupSequence( pszSeqName );
		if ( nSeq >= 0 )
			return nSeq;
	}

	int nIdle = LookupSequence( "idle" );
	if ( nIdle == -1 )
		nIdle = LookupSequence( "fists_idle_01" );
	if ( nIdle == -1 )
		nIdle = LookupSequence( "reference" );
	return nIdle;
}

#if defined( CLIENT_DLL )

bool CArms::ShouldDraw()
{
	C_BasePlayer *pLocal = C_BasePlayer::GetLocalPlayer();
	if ( pLocal && !pLocal->IsAlive() )
		return false;

	bool bRet = BaseClass::ShouldDraw();

	return bRet;
}

int CArms::DrawModel( int flags )
{
	// Draw the arms closer to the camera than the weapon viewmodel so the
	// weapon never occludes the persistent hands. Weapons draw in the
	// 0.0-0.1 depth range; we carve out the front 0.0-0.01 slice.
	if ( flags & STUDIO_RENDER )
	{
		// Bone-merge the arms onto the weapon viewmodel (slot 0). This is the
		// GMod-style replacement: the arms mesh is rendered with the weapon
		// viewmodel's OWN bones, so the hands follow the weapon's animation
		// (draw/fire/reload idle) and stay glued to the grip exactly like the
		// stock v_hand mesh did.
		C_BasePlayer *pLp = C_BasePlayer::GetLocalPlayer();
		if ( pLp )
		{
			C_BaseViewModel *pWeaponVM = pLp->GetViewModel( 0 );
			if ( pWeaponVM && GetMoveParent() != pWeaponVM )
			{
				SetParent( pWeaponVM );
				SetLocalOrigin( vec3_origin );
				SetLocalAngles( vec3_angle );
				AddEffects( EF_BONEMERGE );
				// Force the merge cache to rebuild for this model.
				InvalidateBoneCache();
			}
		}
		CMatRenderContextPtr pRenderContext( materials );
		pRenderContext->DepthRange( 0.0f, 0.01f );
		int ret = BaseClass::DrawModel( flags );
		pRenderContext->DepthRange( 0.0f, 0.1f );
		return ret;
	}

	return BaseClass::DrawModel( flags );
}

void CArms::CalcViewModelView( C_BasePlayer *owner, const Vector& eyePosition, const QAngle& eyeAngles )
{
	// Placement is handled by bone-merging onto the weapon viewmodel in
	// DrawModel; the arms ride the weapon VM's transform exactly. Keep the
	// base path for interpolation/timing but do not add extra offsets.
	BaseClass::CalcViewModelView( owner, eyePosition, eyeAngles );
}

#endif