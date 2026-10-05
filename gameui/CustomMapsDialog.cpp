//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Browse loose custom maps (.bsp) and launch them directly.
//
//===============================================================================//

#include "CustomMapsDialog.h"

#include "EngineInterface.h"
#include "filesystem.h"

#include <vgui_controls/Button.h>
#include <vgui_controls/ListPanel.h>
#include <KeyValues.h>

#include <string.h>

#include "tier0/memdbgon.h"

using namespace vgui;

CCustomMapsDialog::CCustomMapsDialog( Panel *parent ) : BaseClass( parent, "CustomMapsDialog" )
{
	SetDeleteSelfOnClose( true );
	SetTitle( "自定义地图", true );
	SetSize( 460, 420 );
	SetSizeable( false );

	m_pMapList = new ListPanel( this, "CustomMapsList" );
	m_pMapList->AddColumnHeader( 0, "name", "地图", 400 );
	m_pMapList->AddActionSignalTarget( this );
	m_pMapList->SetEmptyListText( "未找到自定义地图" );
	m_pMapList->SetBounds( 12, 35, 436, 335 );

	m_pPlayButton = new Button( this, "PlayButton", "开始" );
	m_pPlayButton->SetCommand( "PlayMap" );
	m_pPlayButton->SetBounds( 348, 380, 100, 28 );

	Button *cancel = new Button( this, "CancelButton", "取消" );
	cancel->SetCommand( "Close" );
	cancel->SetBounds( 12, 380, 100, 28 );
}

void CCustomMapsDialog::Activate()
{
	RefreshList();
	BaseClass::Activate();
}

void CCustomMapsDialog::RefreshList()
{
	m_pMapList->DeleteAllItems();

	static const char *wildcards[] = {
		"maps/*.bsp",
		"download/maps/*.bsp",
		"custom/maps/*.bsp",
	};
	static const char *searchPaths[] = { "GAME", "MOD", "DEFAULT_WRITE_PATH" };

	for( int w = 0; w < ARRAYSIZE( wildcards ); ++w )
	{
		for( int s = 0; s < ARRAYSIZE( searchPaths ); ++s )
		{
			FileFindHandle_t handle;
			const char *fileName = g_pFullFileSystem
				? g_pFullFileSystem->FindFirstEx( wildcards[w], searchPaths[s], &handle ) : NULL;
			while( fileName )
			{
				if( fileName[0] && !g_pFullFileSystem->FindIsDirectory( handle ) )
				{
					char mapName[MAX_PATH];
					Q_strncpy( mapName, fileName, sizeof( mapName ) );
					char *ext = Q_stristr( mapName, ".bsp" );
					if( ext )
						*ext = '\0';

					KeyValues *item = new KeyValues( "CustomMap" );
					item->SetString( "name", mapName );
					m_pMapList->AddItem( item, 0, false, false );
					item->deleteThis();
				}
				fileName = g_pFullFileSystem->FindNext( handle );
			}
			if( handle != FILESYSTEM_INVALID_FIND_HANDLE )
				g_pFullFileSystem->FindClose( handle );
		}
	}

	if( m_pMapList->GetItemCount() > 0 )
		m_pMapList->SetSingleSelectedItem( m_pMapList->GetItemIDFromRow( 0 ) );
}

void CCustomMapsDialog::PlaySelectedMap()
{
	if( m_pMapList->GetSelectedItemsCount() <= 0 )
		return;

	KeyValues *item = m_pMapList->GetItem( m_pMapList->GetSelectedItem( 0 ) );
	if( !item )
		return;

	const char *name = item->GetString( "name" );
	if( name && name[0] )
	{
		char cmd[512];
		Q_snprintf( cmd, sizeof( cmd ), "map %s\n", name );
		engine->ClientCmd_Unrestricted( cmd );
	}

	Close();
}

void CCustomMapsDialog::OnItemSelected()
{
	m_pPlayButton->SetEnabled( m_pMapList->GetSelectedItemsCount() > 0 );
}

void CCustomMapsDialog::OnCommand( const char *command )
{
	if( !Q_stricmp( command, "PlayMap" ) )
		PlaySelectedMap();
	else
		BaseClass::OnCommand( command );
}
