//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//
#include "OptionsSubTouch.h"
//#include "CommandCheckButton.h"
#include "KeyToggleCheckButton.h"
#include "CvarNegateCheckButton.h"
#include "CvarToggleCheckButton.h"
#include "cvarslider.h"

#include "EngineInterface.h"

#include <KeyValues.h>
#include <vgui/IScheme.h>
#include "tier1/convar.h"
#include <stdio.h>
#include <vgui_controls/TextEntry.h>
#include <vgui_controls/Button.h>
#include <vgui_controls/Label.h>
#include <vgui_controls/Frame.h>
// memdbgon must be the last include file in a .cpp file!!!
#include <tier0/memdbgon.h>

using namespace vgui;

class CTouchKeyButtonDialog : public vgui::Frame
{
	DECLARE_CLASS_SIMPLE( CTouchKeyButtonDialog, vgui::Frame );
public:
	CTouchKeyButtonDialog() : BaseClass( NULL, "TouchKeyButtonDialog" )
	{
		SetTitle( "Custom touch key", true );
		SetSize( 430, 244 );
		SetSizeable( false );
		SetDeleteSelfOnClose( true );

		Label *nameLabel = new Label( this, "NameLabel", "Button name" );
		Label *keyLabel = new Label( this, "KeyLabel", "Keyboard output (SPACE, E, MOUSE1...)" );
		Label *textureLabel = new Label( this, "TextureLabel", "Texture" );
		m_pName = new TextEntry( this, "Name" );
		m_pKey = new TextEntry( this, "Key" );
		m_pTexture = new TextEntry( this, "Texture" );
		m_pTexture->SetText( "vgui/touch/use" );
		m_pName->SetMaximumCharCount( 31 );
		m_pKey->SetMaximumCharCount( 63 );
		m_pTexture->SetMaximumCharCount( 255 );

		nameLabel->SetBounds( 12, 32, 120, 18 );
		m_pName->SetBounds( 12, 50, 406, 24 );
		keyLabel->SetBounds( 12, 78, 406, 18 );
		m_pKey->SetBounds( 12, 96, 406, 24 );
		textureLabel->SetBounds( 12, 124, 120, 18 );
		m_pTexture->SetBounds( 12, 142, 406, 24 );

		Button *add = new Button( this, "Add", "Add / replace" );
		Button *remove = new Button( this, "Remove", "Delete" );
		Button *layout = new Button( this, "Layout", "Edit layout" );
		Button *close = new Button( this, "Close", "Close" );
		add->SetCommand( "Add" );
		remove->SetCommand( "Remove" );
		layout->SetCommand( "Layout" );
		close->SetCommand( "Close" );
		add->AddActionSignalTarget( this );
		remove->AddActionSignalTarget( this );
		layout->AddActionSignalTarget( this );
		close->AddActionSignalTarget( this );
		add->SetBounds( 12, 190, 108, 28 );
		remove->SetBounds( 126, 190, 82, 28 );
		layout->SetBounds( 214, 190, 100, 28 );
		close->SetBounds( 320, 190, 98, 28 );
		MoveToCenterOfScreen();
	}

	virtual void OnCommand( const char *command )
	{
		if ( !stricmp( command, "Close" ) )
		{
			Close();
			return;
		}
		if ( !stricmp( command, "Layout" ) )
		{
			engine->ClientCmd_Unrestricted( "gameui_hide\ntouch_enableedit\n" );
			Close();
			return;
		}

		char name[64], key[64], texture[256];
		m_pName->GetText( name, sizeof( name ) );
		m_pKey->GetText( key, sizeof( key ) );
		m_pTexture->GetText( texture, sizeof( texture ) );
		if ( !IsSafe( name ) )
			return;

		char buffer[512];
		if ( !stricmp( command, "Add" ) )
		{
			if ( !IsSafe( key ) || !IsSafe( texture, true ) )
				return;
			Q_snprintf( buffer, sizeof( buffer ), "touch_addkey \"%s\" \"%s\" \"%s\"\n", name, key, texture );
			engine->ClientCmd_Unrestricted( buffer );
		}
		else if ( !stricmp( command, "Remove" ) )
		{
			Q_snprintf( buffer, sizeof( buffer ), "touch_removebutton \"%s\"\ntouch_writeconfig\n", name );
			engine->ClientCmd_Unrestricted( buffer );
		}
	}

private:
	static bool IsSafe( const char *text, bool allowEmpty = false )
	{
		if ( !text || ( !allowEmpty && !text[0] ) )
			return false;
		return !Q_strstr( text, "\"" ) && !Q_strstr( text, "\n" ) && !Q_strstr( text, "\r" ) && !Q_strstr( text, ";" );
	}

	TextEntry *m_pName;
	TextEntry *m_pKey;
	TextEntry *m_pTexture;
};

COptionsSubTouch::COptionsSubTouch(vgui::Panel *parent) : PropertyPage(parent, NULL)
{
	m_pManageTouchButtons = new Button( this, "ManageTouchButtons", "Custom touch keys..." );
	m_pManageTouchButtons->SetCommand( "ManageTouchButtons" );
	m_pManageTouchButtons->AddActionSignalTarget( this );
	m_pTouchEnableCheckBox = new CCvarToggleCheckButton(this,
		"EnableTouch",
		"Enable touch",
		"touch_enable");

	m_pTouchDrawCheckBox = new CCvarToggleCheckButton(this,
		"DrawTouch",
		"Draw touch",
		"touch_draw");

	m_pReverseTouchCheckBox = new CCvarToggleCheckButton(
		this,
		"ReverseTouch",
		"Reverse touch",
		"touch_reverse" );

	m_pTouchFilterCheckBox = new CCvarToggleCheckButton(
		this,
		"TouchFilter",
		"Touch filter",
		"touch_filter" );

	m_pTouchAccelerationCheckBox = new CCvarToggleCheckButton(
		this,
		"TouchAccelerationCheckbox",
		"Touch acceleration",
		"touch_enable_accel" );

	m_pTouchSensitivitySlider = new CCvarSlider( this, "Slider", "Touch sensitivity",
		0.1f, 6.0f, "touch_sensitivity", true );

	m_pTouchSensitivityLabel = new TextEntry(this, "SensitivityLabel");
	m_pTouchSensitivityLabel->AddActionSignalTarget(this);

	m_pTouchAccelExponentSlider = new CCvarSlider( this, "TouchAccelerationSlider", "Touch acceleration",
		1.0f, 1.5f, "touch_accel", true );

	m_pTouchAccelExponentLabel = new TextEntry(this, "TouchAccelerationLabel");
	m_pTouchAccelExponentLabel->AddActionSignalTarget(this);

	m_pTouchYawSensitivitySlider = new CCvarSlider( this, "TouchYawSlider", "#GameUI_JoystickYawSensitivity",
		50.f, 300.f, "touch_yaw", true );
	m_pTouchYawSensitivityPreLabel = new Label(this, "TouchYawSensitivityPreLabel", "#GameUI_JoystickLookSpeedYaw" );
	m_pTouchYawSensitivityLabel = new TextEntry(this, "TouchYawSensitivityLabel");
	m_pTouchYawSensitivityLabel->AddActionSignalTarget(this);

	m_pTouchPitchSensitivitySlider = new CCvarSlider( this, "TouchPitchSlider", "#GameUI_JoystickPitchSensitivity",
		50.f, 300.f, "touch_pitch", true );
	m_pTouchPitchSensitivityPreLabel = new Label(this, "TouchPitchSensitivityPreLabel", "#GameUI_JoystickLookSpeedPitch" );
	m_pTouchPitchSensitivityLabel = new TextEntry(this, "TouchPitchSensitivityLabel");
	m_pTouchPitchSensitivityLabel->AddActionSignalTarget(this);

	LoadControlSettings("Resource\\OptionsSubTouch.res");

	UpdateLabel(m_pTouchSensitivitySlider, m_pTouchSensitivityLabel);
	UpdateLabel(m_pTouchAccelExponentSlider, m_pTouchAccelExponentLabel);
	UpdateLabel(m_pTouchYawSensitivitySlider, m_pTouchYawSensitivityLabel);
	UpdateLabel(m_pTouchPitchSensitivitySlider, m_pTouchPitchSensitivityLabel);
}

void COptionsSubTouch::PerformLayout()
{
	BaseClass::PerformLayout();
	int wide, tall;
	GetSize( wide, tall );
	m_pManageTouchButtons->SetBounds( MAX( 8, wide - 190 ), MAX( 0, tall - 32 ), 182, 26 );
}

void COptionsSubTouch::OnCommand( const char *command )
{
	if ( !stricmp( command, "ManageTouchButtons" ) )
	{
		CTouchKeyButtonDialog *dialog = new CTouchKeyButtonDialog();
		dialog->DoModal();
		return;
	}
	BaseClass::OnCommand( command );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
COptionsSubTouch::~COptionsSubTouch()
{
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void COptionsSubTouch::OnResetData()
{
	m_pReverseTouchCheckBox->Reset();
	m_pTouchFilterCheckBox->Reset();
	m_pTouchSensitivitySlider->Reset();
	m_pTouchAccelExponentSlider->Reset();
	m_pTouchYawSensitivitySlider->Reset();
	m_pTouchPitchSensitivitySlider->Reset();
	m_pTouchAccelerationCheckBox->Reset();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void COptionsSubTouch::OnApplyChanges()
{
	m_pReverseTouchCheckBox->ApplyChanges();
	m_pTouchFilterCheckBox->ApplyChanges();
	m_pTouchSensitivitySlider->ApplyChanges();
	m_pTouchAccelExponentSlider->ApplyChanges();
	m_pTouchYawSensitivitySlider->ApplyChanges();
	m_pTouchPitchSensitivitySlider->ApplyChanges();
	m_pTouchEnableCheckBox->ApplyChanges();
	m_pTouchDrawCheckBox->ApplyChanges();
	m_pTouchAccelerationCheckBox->ApplyChanges();
}

//-----------------------------------------------------------------------------
// Purpose: sets background color & border
//-----------------------------------------------------------------------------
void COptionsSubTouch::ApplySchemeSettings(IScheme *pScheme)
{
	BaseClass::ApplySchemeSettings(pScheme);
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void COptionsSubTouch::OnControlModified(Panel *panel)
{
	PostActionSignal(new KeyValues("ApplyButtonEnable"));

	// the HasBeenModified() check is so that if the value is outside of the range of the
	// slider, it won't use the slider to determine the display value but leave the
	// real value that we determined in the constructor
	if (panel == m_pTouchSensitivitySlider && m_pTouchSensitivitySlider->HasBeenModified())
		UpdateLabel( m_pTouchSensitivitySlider, m_pTouchSensitivityLabel );
	else if (panel == m_pTouchAccelExponentSlider && m_pTouchAccelExponentSlider->HasBeenModified())
		UpdateLabel( m_pTouchAccelExponentSlider, m_pTouchAccelExponentLabel );
	else if (panel == m_pTouchYawSensitivitySlider && m_pTouchYawSensitivitySlider->HasBeenModified())
		UpdateLabel( m_pTouchYawSensitivitySlider, m_pTouchYawSensitivityLabel );
	else if (panel == m_pTouchPitchSensitivitySlider && m_pTouchPitchSensitivitySlider->HasBeenModified())
		UpdateLabel( m_pTouchPitchSensitivitySlider, m_pTouchPitchSensitivityLabel );
	else if (panel == m_pTouchAccelerationCheckBox)
	{
		m_pTouchAccelExponentSlider->SetEnabled(m_pTouchAccelerationCheckBox->IsSelected());
		m_pTouchAccelExponentLabel->SetEnabled(m_pTouchAccelerationCheckBox->IsSelected());
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void COptionsSubTouch::OnTextChanged(Panel *panel)
{
	if ( panel == m_pTouchSensitivityLabel )
	{
		char buf[64];
		m_pTouchSensitivityLabel->GetText(buf, 64);

		float fValue;
		int numParsed = sscanf(buf, "%f", &fValue);
		if ( ( numParsed == 1 ) && ( fValue >= 0.0f ) )
		{
			m_pTouchSensitivitySlider->SetSliderValue(fValue);
			PostActionSignal(new KeyValues("ApplyButtonEnable"));
		}
	}
	else if ( panel == m_pTouchAccelExponentLabel )
	{
		char buf[64];
		m_pTouchAccelExponentLabel->GetText(buf, 64);

		float fValue = (float) atof(buf);
		if (fValue >= 1.0)
		{
			m_pTouchAccelExponentSlider->SetSliderValue(fValue);
			PostActionSignal(new KeyValues("ApplyButtonEnable"));
		}
	}
	else if( panel == m_pTouchPitchSensitivityLabel )
	{
		char buf[64];
		m_pTouchPitchSensitivityLabel->GetText(buf, 64);

		float fValue = (float) atof(buf);
		if (fValue >= 1.0)
		{
			m_pTouchPitchSensitivitySlider->SetSliderValue(fValue);
			PostActionSignal(new KeyValues("ApplyButtonEnable"));
		}
	}
	else if( panel == m_pTouchYawSensitivityLabel )
	{
		char buf[64];
		m_pTouchYawSensitivityLabel->GetText(buf, 64);

		float fValue = (float) atof(buf);
		if (fValue >= 1.0)
		{
			m_pTouchYawSensitivitySlider->SetSliderValue(fValue);
			PostActionSignal(new KeyValues("ApplyButtonEnable"));
		}
	}
}

void COptionsSubTouch::UpdateLabel(CCvarSlider *slider, vgui::TextEntry *label)
{
	char buf[64];
	Q_snprintf(buf, sizeof( buf ), " %.2f", slider->GetSliderValue());
	label->SetText(buf);
}
