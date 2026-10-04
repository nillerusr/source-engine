//=================================================================================================
//
// Minimal D3DX compatibility layer for the DXVK native build.
//
// The engine's shaderapidx9 originally got its D3DX types/helpers from togl's
// dxabstract_types.h. DXVK does not provide D3DX, so this header declares the
// small subset the engine actually uses and dxvk_d3dx.cpp implements it.
//
//=================================================================================================

#ifndef DXVK_D3DX_H
#define DXVK_D3DX_H

#if defined( DXVK_NATIVE )

#include <d3d9.h>
#include <d3d9types.h>

#include "tier1/utlvector.h"

#ifndef LPDWORD
typedef DWORD* LPDWORD;
#endif

typedef LPCSTR D3DXINLINE_UNUSED;

#define D3DXINLINE inline

#define D3DXSHADER_DEBUG                (1 << 0)
#define D3DXSHADER_AVOID_FLOW_CONTROL   (1 << 9)

#define D3DXSHADEREX_OPTIMIZE_UCODE     (1 << 0)
#define D3DXSHADEREX_GENERATE_UPDB      (1 << 1)

typedef enum _D3DXINCLUDE_TYPE
{
	D3DXINC_LOCAL,
	D3DXINC_SYSTEM,
	D3DXINC_FORCE_DWORD = 0x7fffffff
} D3DXINCLUDE_TYPE;

typedef struct _D3DXMACRO
{
	LPCSTR Name;
	LPCSTR Definition;
} D3DXMACRO, *LPD3DXMACRO;

//-----------------------------------------------------------------------------
// D3DX matrix / plane / vector types
//-----------------------------------------------------------------------------

class D3DXMATRIX : public D3DMATRIX
{
public:
	D3DXMATRIX operator*( const D3DXMATRIX &o ) const;
	operator FLOAT*();
	operator const FLOAT*() const;
	float& operator()( int row, int column );
	const float& operator()( int row, int column ) const;
	bool operator != ( CONST D3DXMATRIX& src ) const;
};

typedef struct D3DXPLANE
{
	float& operator[]( int i );
	bool operator==( const D3DXPLANE &o );
	bool operator!=( const D3DXPLANE &o );
	operator float*();
	operator const float*() const;

	float a, b, c, d;
} D3DXPLANE;

class D3DXVECTOR2
{
public:
	operator FLOAT*();
	operator CONST FLOAT*() const;

	float x, y;
};

class D3DXVECTOR3 : public D3DVECTOR
{
public:
	D3DXVECTOR3() {}
	D3DXVECTOR3( float a, float b, float c );
	operator FLOAT*();
	operator CONST FLOAT*() const;
};

class D3DXVECTOR4
{
public:
	D3DXVECTOR4() {}
	D3DXVECTOR4( float a, float b, float c, float d );

	float x, y, z, w;
};

//-----------------------------------------------------------------------------
// D3DX interfaces
//-----------------------------------------------------------------------------

class ID3DXInclude
{
public:
	virtual HRESULT Open( D3DXINCLUDE_TYPE IncludeType, LPCSTR pFileName, LPCVOID pParentData, LPCVOID *ppData, UINT *pBytes ) = 0;
	virtual HRESULT Close( LPCVOID pData ) = 0;
};
typedef ID3DXInclude* LPD3DXINCLUDE;

class ID3DXBuffer
{
public:
	virtual ~ID3DXBuffer() {}
	virtual ULONG AddRef() { return 1; }
	virtual ULONG Release() { return 0; }
	virtual void* GetBufferPointer();
	virtual DWORD GetBufferSize();
};
typedef ID3DXBuffer* LPD3DXBUFFER;

class ID3DXConstantTable
{
public:
	virtual ~ID3DXConstantTable() {}
};
typedef ID3DXConstantTable* LPD3DXCONSTANTTABLE;

struct ID3DXMatrixStack
{
	int                 m_refcount;
	CUtlVector<D3DXMATRIX> m_stack;
	int                 m_stackTop;

	ID3DXMatrixStack();
	void  AddRef();
	ULONG Release();

	HRESULT Create( void );

	D3DXMATRIX* GetTop();
	void Push();
	void Pop();
	void LoadIdentity();
	void LoadMatrix( const D3DXMATRIX *pMat );
	void MultMatrix( const D3DXMATRIX *pMat );
	void MultMatrixLocal( const D3DXMATRIX *pMat );
	HRESULT ScaleLocal( FLOAT x, FLOAT y, FLOAT z );
	HRESULT RotateAxisLocal( CONST D3DXVECTOR3* pV, FLOAT Angle );
	HRESULT TranslateLocal( FLOAT x, FLOAT y, FLOAT z );
};
typedef ID3DXMatrixStack* LPD3DXMATRIXSTACK;

//-----------------------------------------------------------------------------
// D3DX function prototypes
//-----------------------------------------------------------------------------

HRESULT D3DXCreateMatrixStack( DWORD Flags, LPD3DXMATRIXSTACK* ppStack );

const char* D3DXGetPixelShaderProfile( IDirect3DDevice9 *pDevice );

DWORD D3DXGetShaderVersion( const void *pShaderBytecode );

D3DXMATRIX* D3DXMatrixMultiply( D3DXMATRIX *pOut, CONST D3DXMATRIX *pM1, CONST D3DXMATRIX *pM2 );
void D3DXMatrixIdentity( D3DXMATRIX *pOut );
D3DXMATRIX* D3DXMatrixTranspose( D3DXMATRIX *pOut, CONST D3DXMATRIX *pM );
D3DXMATRIX* D3DXMatrixInverse( D3DXMATRIX *pOut, FLOAT *pDeterminant, CONST D3DXMATRIX *pM );
D3DXMATRIX* D3DXMatrixTranslation( D3DXMATRIX *pOut, FLOAT x, FLOAT y, FLOAT z );
D3DXMATRIX* D3DXMatrixOrthoOffCenterRH( D3DXMATRIX *pOut, FLOAT l, FLOAT r, FLOAT b, FLOAT t, FLOAT zn, FLOAT zf );
D3DXMATRIX* D3DXMatrixPerspectiveRH( D3DXMATRIX *pOut, FLOAT w, FLOAT h, FLOAT zn, FLOAT zf );
D3DXMATRIX* D3DXMatrixPerspectiveOffCenterRH( D3DXMATRIX *pOut, FLOAT l, FLOAT r, FLOAT b, FLOAT t, FLOAT zn, FLOAT zf );

D3DXVECTOR3* D3DXVec3TransformCoord( D3DXVECTOR3 *pOut, CONST D3DXVECTOR3 *pV, CONST D3DXMATRIX *pM );
D3DXVECTOR4* D3DXVec4Transform( D3DXVECTOR4 *pOut, CONST D3DXVECTOR4 *pV, CONST D3DXMATRIX *pM );
D3DXVECTOR4* D3DXVec4Normalize( D3DXVECTOR4 *pOut, CONST D3DXVECTOR4 *pV );
D3DXPLANE* D3DXPlaneNormalize( D3DXPLANE *pOut, CONST D3DXPLANE *pP );
D3DXPLANE* D3DXPlaneTransform( D3DXPLANE *pOut, CONST D3DXPLANE *pP, CONST D3DXMATRIX *pM );

D3DXINLINE D3DXVECTOR3* D3DXVec3Subtract( D3DXVECTOR3 *pOut, CONST D3DXVECTOR3 *pV1, CONST D3DXVECTOR3 *pV2 )
{
	pOut->x = pV1->x - pV2->x;
	pOut->y = pV1->y - pV2->y;
	pOut->z = pV1->z - pV2->z;
	return pOut;
}

D3DXINLINE D3DXVECTOR3* D3DXVec3Cross( D3DXVECTOR3 *pOut, CONST D3DXVECTOR3 *pV1, CONST D3DXVECTOR3 *pV2 )
{
	D3DXVECTOR3 v;
	v.x = pV1->y * pV2->z - pV1->z * pV2->y;
	v.y = pV1->z * pV2->x - pV1->x * pV2->z;
	v.z = pV1->x * pV2->y - pV1->y * pV2->x;
	*pOut = v;
	return pOut;
}

D3DXINLINE FLOAT D3DXVec3Dot( CONST D3DXVECTOR3 *pV1, CONST D3DXVECTOR3 *pV2 )
{
	return pV1->x * pV2->x + pV1->y * pV2->y + pV1->z * pV2->z;
}

HRESULT D3DXCompileShader(
	LPCSTR                          pSrcData,
	UINT                            SrcDataLen,
	CONST D3DXMACRO*                pDefines,
	LPD3DXINCLUDE                   pInclude,
	LPCSTR                          pFunctionName,
	LPCSTR                          pProfile,
	DWORD                           Flags,
	LPD3DXBUFFER*                   ppShader,
	LPD3DXBUFFER*                   ppErrorMsgs,
	LPD3DXCONSTANTTABLE*            ppConstantTable );

// fake D3D usage constant for SRGB tex creation (kept from togl)
#ifndef D3DUSAGE_TEXTURE_SRGB
#define D3DUSAGE_TEXTURE_SRGB (0x80000000L)
#endif

#endif // DXVK_NATIVE

#endif // DXVK_D3DX_H
