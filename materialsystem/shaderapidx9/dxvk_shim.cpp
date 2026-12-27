//=================================================================================================
//
// DXVK native shim.
//
// When building with --dxvk, the D3D9 implementation comes from libdxvk_d3d9.so
// and togl is not linked. This file provides the few helpers that the shader
// device still expects from the old togl layer.
//
//=================================================================================================

#include "locald3dtypes.h"

#ifdef DXVK_NATIVE

#include "tier0/basetypes.h"

#include <SDL3/SDL.h>

// togl used to hand back the client area of the platform window.
// DXVK's SDL2 WSI treats the HWND as an SDL_Window*, which is exactly what
// CGame::GetMainWindow() returns, so we can query it directly through SDL.
void toglGetClientRect( VD3DHWND hWnd, RECT *destRect )
{
	int width = 0;
	int height = 0;

	SDL_Window *pWindow = reinterpret_cast<SDL_Window *>( hWnd );
	if ( pWindow )
		SDL_GetWindowSize( pWindow, &width, &height );

	if ( destRect )
	{
		destRect->left   = 0;
		destRect->top    = 0;
		destRect->right  = width;
		destRect->bottom = height;
	}
}

#endif // DXVK_NATIVE
