//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Lists custom first-person arms/hands viewmodels (.mdl) found under
//          the game's custom/c_arms directory and applies the selected one to
//          the persistent slot-1 viewmodel via the cl_arms_model convar.
//
//=============================================================================//

#ifndef ARMSMODELSDIALOG_H
#define ARMSMODELSDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/Frame.h>
#include "utlvector.h"

namespace vgui
{
class Button;
class ListPanel;
}

class CArmsModelsDialog : public vgui::Frame
{
	DECLARE_CLASS_SIMPLE( CArmsModelsDialog, vgui::Frame );

public:
	CArmsModelsDialog( vgui::Panel *parent );

	virtual void Activate();

private:
	void RefreshList();
	void ScanDirectory( const char *pDir );
	void ApplySelectedModel();

	virtual void OnCommand( const char *command );
	MESSAGE_FUNC( OnItemSelected, "ItemSelected" );

	vgui::ListPanel *m_pModelList;
	vgui::Button *m_pApplyButton;
};

#endif // ARMSMODELSDIALOG_H
