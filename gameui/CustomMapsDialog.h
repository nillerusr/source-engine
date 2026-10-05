//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Lists loose custom maps (.bsp) found on disk and loads them on
//          request, without needing to type a console "map" command.
//
//=============================================================================//

#ifndef CUSTOMMAPSDIALOG_H
#define CUSTOMMAPSDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/Frame.h>

namespace vgui
{
class Button;
class ListPanel;
}

class CCustomMapsDialog : public vgui::Frame
{
	DECLARE_CLASS_SIMPLE( CCustomMapsDialog, vgui::Frame );

public:
	CCustomMapsDialog( vgui::Panel *parent );

	virtual void Activate();

private:
	void RefreshList();
	void PlaySelectedMap();

	virtual void OnCommand( const char *command );
	MESSAGE_FUNC( OnItemSelected, "ItemSelected" );

	vgui::ListPanel *m_pMapList;
	vgui::Button *m_pPlayButton;
};

#endif // CUSTOMMAPSDIALOG_H
