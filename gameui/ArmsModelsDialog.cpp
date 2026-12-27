//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Browse custom first-person arms/hands viewmodels and apply the
//          selected one to the persistent slot-1 viewmodel.
//
//===============================================================================//

#include "ArmsModelsDialog.h"

#include "EngineInterface.h"
#include "BasePanel.h"
#include "filesystem.h"
#include "tier1/convar.h"

#include <vgui_controls/Button.h>
#include <vgui_controls/ListPanel.h>
#include <KeyValues.h>

#include "tier0/memdbgon.h"

using namespace vgui;

CArmsModelsDialog::CArmsModelsDialog( Panel *parent ) : BaseClass( parent, "ArmsModelsDialog" )
{
	SetDeleteSelfOnClose( true );
	SetTitle( "选择手臂模型", true );
	SetSize( 460, 420 );
	SetSizeable( false );

	m_pModelList = new ListPanel( this, "ArmsModelsList" );
	m_pModelList->AddColumnHeader( 0, "name", "模型", 400 );
	m_pModelList->AddActionSignalTarget( this );
	m_pModelList->SetEmptyListText( "未找到手臂模型" );
	m_pModelList->SetBounds( 12, 35, 436, 335 );

	m_pApplyButton = new Button( this, "ApplyButton", "应用" );
	m_pApplyButton->SetCommand( "ApplyModel" );
	m_pApplyButton->SetBounds( 348, 380, 100, 28 );

	Button *cancel = new Button( this, "CancelButton", "取消" );
	cancel->SetCommand( "Close" );
	cancel->SetBounds( 12, 380, 100, 28 );
}

void CArmsModelsDialog::Activate()
{
	RefreshList();
	BaseClass::Activate();
}

void CArmsModelsDialog::RefreshList()
{
	m_pModelList->DeleteAllItems();

	// Enumerate every GAME search path and recursively scan the
	// "models/" folder of each custom/<name> mount for .mdl files.
	// This reliably finds arms viewmodels shipped as loose folders
	// under hl2/custom/c_arms without depending on wildcard recursion.
	char searchPaths[ 4096 ];
	if( !g_pFullFileSystem || !g_pFullFileSystem->GetSearchPath_safe( "GAME", false, searchPaths ) )
		return;

	char *pPath = searchPaths;
	while( pPath && *pPath )
	{
		char *next = strchr( pPath, ';' );
		if( next )
			*next = '\0';

		if( Q_stristr( pPath, "custom/" ) )
		{
			// Scan this custom folder's models/ tree recursively.
			char scanRoot[ MAX_PATH ];
			Q_snprintf( scanRoot, sizeof( scanRoot ), "%s/models", pPath );
			ScanDirectory( scanRoot );
		}

		if( !next )
			break;
		pPath = next + 1;
	}

	if( m_pModelList->GetItemCount() > 0 )
		m_pModelList->SetSingleSelectedItem( m_pModelList->GetItemIDFromRow( 0 ) );
}

void CArmsModelsDialog::ScanDirectory( const char *pDir )
{
	if( !g_pFullFileSystem )
		return;

	// Collect subdirectories first so we recurse without holding a find handle.
	CUtlVector< char * > subDirs;

	char pattern[ MAX_PATH ];
	Q_snprintf( pattern, sizeof( pattern ), "%s/*", pDir );

	FileFindHandle_t handle;
	const char *fileName = g_pFullFileSystem->FindFirst( pattern, &handle );
	while( fileName )
	{
		if( fileName[ 0 ] == '.' )
		{
			fileName = g_pFullFileSystem->FindNext( handle );
			continue;
		}

		if( g_pFullFileSystem->FindIsDirectory( handle ) )
		{
			char sub[ MAX_PATH ];
			Q_snprintf( sub, sizeof( sub ), "%s/%s", pDir, fileName );
			subDirs.AddToTail( strdup( sub ) );
		}
		else if( Q_stristr( fileName, ".mdl" ) )
		{
			// Build the game-relative model path from the mount root.
			const char *pModels = Q_stristr( pDir, "models" );
			char relPath[ MAX_PATH ];
			if( pModels )
			{
				// Everything after "models/" inside pDir, if any.
				const char *pSub = pModels + strlen( "models" );
				while( *pSub == '/' )
					++pSub;
				if( *pSub )
				{
					Q_snprintf( relPath, sizeof( relPath ), "models/%s/%s", pSub, fileName );
				}
				else
				{
					Q_snprintf( relPath, sizeof( relPath ), "models/%s", fileName );
				}
				Q_FixSlashes( relPath );

				// Collapse any accidental duplicate slashes.
				char *pDst = relPath;
				for( const char *pSrc = relPath; *pSrc; ++pSrc )
				{
					*pDst = *pSrc;
					if( *pSrc == '/' && pSrc[1] == '/' )
						continue;
					++pDst;
				}
				*pDst = '\0';
			}
			else
			{
				Q_snprintf( relPath, sizeof( relPath ), "models/%s", fileName );
			}

			// Classify the model: first-person arms viewmodels usually live under a
			// weapons/viewmodels folder or have a "vm"/"hands" hint in their name.
			const char *szType = "模型";
			if( Q_stristr( relPath, "viewmodels" ) || Q_stristr( relPath, "/vm" )
				|| Q_stristr( fileName, "vm." ) || Q_stristr( fileName, "vm_" )
				|| Q_stristr( fileName, "hands" ) || Q_stristr( fileName, "hand." )
				|| Q_stristr( fileName, "arms" ) || Q_stristr( fileName, "c_arms" )
				|| Q_stristr( relPath, "/animations/" ) )
			{
				szType = "手模";
			}
			else if( Q_stristr( relPath, "/characters/" ) || Q_stristr( relPath, "npc/" ) )
			{
				szType = "身体";
			}

			KeyValues *item = new KeyValues( "ArmsModel" );
			char displayName[ MAX_PATH ];
			Q_snprintf( displayName, sizeof( displayName ), "[%s] %s", szType, fileName );
			item->SetString( "name", displayName );
			item->SetString( "path", relPath );
			m_pModelList->AddItem( item, 0, false, false );
			item->deleteThis();
		}
		fileName = g_pFullFileSystem->FindNext( handle );
	}
	if( handle != FILESYSTEM_INVALID_FIND_HANDLE )
		g_pFullFileSystem->FindClose( handle );

	// Recurse into subdirectories.
	FOR_EACH_VEC( subDirs, i )
	{
		ScanDirectory( subDirs[ i ] );
		free( subDirs[ i ] );
	}
}

void CArmsModelsDialog::ApplySelectedModel()
{
	if( m_pModelList->GetSelectedItemsCount() <= 0 )
		return;

	KeyValues *item = m_pModelList->GetItem( m_pModelList->GetSelectedItem( 0 ) );
	if( !item )
		return;

	const char *path = item->GetString( "path" );
	if( path && path[0] )
	{
		ConVarRef cl_arms_model( "cl_arms_model" );
		if( cl_arms_model.IsValid() )
		{
			cl_arms_model.SetValue( path );
			engine->ClientCmd_Unrestricted( "cl_arms_model" );
		}
	}

	Close();
}

void CArmsModelsDialog::OnItemSelected()
{
	m_pApplyButton->SetEnabled( m_pModelList->GetSelectedItemsCount() > 0 );
}

void CArmsModelsDialog::OnCommand( const char *command )
{
	if( !Q_stricmp( command, "ApplyModel" ) )
		ApplySelectedModel();
	else
		BaseClass::OnCommand( command );
}

//-----------------------------------------------------------------------------
// Purpose: Console command to open the arms model selection dialog.
//-----------------------------------------------------------------------------
static void CC_OpenArmsModelsDialog( const CCommand &args )
{
	// Create a fresh dialog each time. The dialog deletes itself on close
	// (SetDeleteSelfOnClose), so we must not keep a stale pointer around.
	CArmsModelsDialog *pDialog = new CArmsModelsDialog( BasePanel() );
	pDialog->Activate();
}

static ConCommand arms_models( "arms_models", CC_OpenArmsModelsDialog, "Open the custom arms/hands model selection dialog." );

