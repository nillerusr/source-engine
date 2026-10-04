//=================================================================================================
//
// Minimal D3DX implementation for the DXVK native build.
//
// Ported from togl's dxabstract.cpp (Valve's D3DX to GL compat layer). Only the
// pieces shaderapidx9 actually needs are provided.
//
//=================================================================================================

#include "locald3dtypes.h"

#ifdef DXVK_NATIVE

#include "mathlib/mathlib.h"
#include "mathlib/vmatrix.h"
#include "mathlib/vector4d.h"
#include <math.h>

#include <string.h>

//-----------------------------------------------------------------------------
// D3DXMATRIX methods
//-----------------------------------------------------------------------------

D3DXMATRIX D3DXMATRIX::operator*( const D3DXMATRIX &o ) const
{
	D3DXMATRIX result;
	D3DXMatrixMultiply( &result, this, &o );
	return result;
}

D3DXMATRIX::operator FLOAT*()
{
	return (FLOAT*)this;
}

D3DXMATRIX::operator const FLOAT*() const
{
	return (const FLOAT*)this;
}

float& D3DXMATRIX::operator()( int row, int column )
{
	return m[row][column];
}

const float& D3DXMATRIX::operator()( int row, int column ) const
{
	return m[row][column];
}

bool D3DXMATRIX::operator != ( CONST D3DXMATRIX& src ) const
{
	return memcmp( (const void*)this, (const void*)&src, sizeof( *this ) ) != 0;
}

//-----------------------------------------------------------------------------
// D3DXPLANE methods
//-----------------------------------------------------------------------------

float& D3DXPLANE::operator[]( int i )
{
	return ((float*)this)[i];
}

bool D3DXPLANE::operator==( const D3DXPLANE &o )
{
	return a == o.a && b == o.b && c == o.c && d == o.d;
}

bool D3DXPLANE::operator!=( const D3DXPLANE &o )
{
	return !( *this == o );
}

D3DXPLANE::operator float*()
{
	return (float*)this;
}

D3DXPLANE::operator const float*() const
{
	return (const float*)this;
}

//-----------------------------------------------------------------------------
// D3DXVECTOR methods
//-----------------------------------------------------------------------------

D3DXVECTOR2::operator FLOAT*()
{
	return (float*)this;
}

D3DXVECTOR2::operator CONST FLOAT*() const
{
	return (const float*)this;
}

D3DXVECTOR3::D3DXVECTOR3( float a, float b, float c )
{
	x = a;
	y = b;
	z = c;
}

D3DXVECTOR3::operator FLOAT*()
{
	return (float*)this;
}

D3DXVECTOR3::operator CONST FLOAT*() const
{
	return (const float*)this;
}

D3DXVECTOR4::D3DXVECTOR4( float a, float b, float c, float d )
{
	x = a;
	y = b;
	z = c;
	w = d;
}

//-----------------------------------------------------------------------------
// ID3DXBuffer
//-----------------------------------------------------------------------------

void* ID3DXBuffer::GetBufferPointer()
{
	return NULL;
}

DWORD ID3DXBuffer::GetBufferSize()
{
	return 0;
}

//-----------------------------------------------------------------------------
// D3DX matrix stack
//-----------------------------------------------------------------------------

HRESULT D3DXCreateMatrixStack( DWORD Flags, LPD3DXMATRIXSTACK* ppStack )
{
	*ppStack = new ID3DXMatrixStack;
	(*ppStack)->Create();
	return S_OK;
}

ID3DXMatrixStack::ID3DXMatrixStack( void )
{
	m_refcount = 1;
	m_stackTop = 0;
}

void ID3DXMatrixStack::AddRef()
{
	m_refcount++;
}

ULONG ID3DXMatrixStack::Release()
{
	m_refcount--;
	if ( m_refcount == 0 )
	{
		delete this;
		return 0;
	}
	return (ULONG)m_refcount;
}

HRESULT ID3DXMatrixStack::Create()
{
	m_stack.EnsureCapacity( 16 );
	m_stack.AddToTail();
	m_stackTop = 0;
	LoadIdentity();
	return S_OK;
}

D3DXMATRIX* ID3DXMatrixStack::GetTop()
{
	return &m_stack[ m_stackTop ];
}

void ID3DXMatrixStack::Push()
{
	D3DXMATRIX temp = m_stack[ m_stackTop ];
	m_stack.AddToTail( temp );
	m_stackTop++;
}

void ID3DXMatrixStack::Pop()
{
	int elem = m_stackTop--;
	m_stack.Remove( elem );
}

void ID3DXMatrixStack::LoadIdentity()
{
	D3DXMatrixIdentity( GetTop() );
}

void ID3DXMatrixStack::LoadMatrix( const D3DXMATRIX *pMat )
{
	*( GetTop() ) = *pMat;
}

void ID3DXMatrixStack::MultMatrix( const D3DXMATRIX *pMat )
{
	D3DXMATRIX tmp;
	D3DXMatrixMultiply( &tmp, GetTop(), pMat );
	*( GetTop() ) = tmp;
}

void ID3DXMatrixStack::MultMatrixLocal( const D3DXMATRIX *pMat )
{
	D3DXMATRIX tmp;
	D3DXMatrixMultiply( &tmp, pMat, GetTop() );
	*( GetTop() ) = tmp;
}

HRESULT ID3DXMatrixStack::ScaleLocal( FLOAT x, FLOAT y, FLOAT z )
{
	D3DXMATRIX tmp;
	D3DXMatrixIdentity( &tmp );
	tmp.m[0][0] = x;
	tmp.m[1][1] = y;
	tmp.m[2][2] = z;
	MultMatrixLocal( &tmp );
	return S_OK;
}

HRESULT ID3DXMatrixStack::RotateAxisLocal( CONST D3DXVECTOR3* pV, FLOAT Angle )
{
	if ( !pV )
		return E_INVALIDARG;

	const float x = pV->x;
	const float y = pV->y;
	const float z = pV->z;

	// D3DX expects a normalized axis; normalize defensively.
	float lenSq = ( x * x ) + ( y * y ) + ( z * z );
	if ( lenSq < 1e-12f )
		return S_OK;

	const float invLen = 1.0f / sqrtf( lenSq );
	const float nx = x * invLen;
	const float ny = y * invLen;
	const float nz = z * invLen;

	const float s = sinf( Angle );
	const float c = cosf( Angle );
	const float t = 1.0f - c;

	D3DXMATRIX tmp;
	D3DXMatrixIdentity( &tmp );

	tmp.m[0][0] = t * nx * nx + c;
	tmp.m[0][1] = t * nx * ny - s * nz;
	tmp.m[0][2] = t * nx * nz + s * ny;

	tmp.m[1][0] = t * nx * ny + s * nz;
	tmp.m[1][1] = t * ny * ny + c;
	tmp.m[1][2] = t * ny * nz - s * nx;

	tmp.m[2][0] = t * nx * nz - s * ny;
	tmp.m[2][1] = t * ny * nz + s * nx;
	tmp.m[2][2] = t * nz * nz + c;

	MultMatrixLocal( &tmp );
	return S_OK;
}

HRESULT ID3DXMatrixStack::TranslateLocal( FLOAT x, FLOAT y, FLOAT z )
{
	D3DXMATRIX tmp;
	D3DXMatrixTranslation( &tmp, x, y, z );
	MultMatrixLocal( &tmp );
	return S_OK;
}

//-----------------------------------------------------------------------------
// D3DX math
//-----------------------------------------------------------------------------

const char* D3DXGetPixelShaderProfile( IDirect3DDevice9 *pDevice )
{
	(void)pDevice;
	return "";
}

DWORD D3DXGetShaderVersion( const void *pShaderBytecode )
{
	// D3D9 shader version token is the first DWORD of the bytecode.
	return pShaderBytecode ? *reinterpret_cast<const DWORD*>( pShaderBytecode ) : 0;
}

D3DXMATRIX* D3DXMatrixMultiply( D3DXMATRIX *pOut, CONST D3DXMATRIX *pM1, CONST D3DXMATRIX *pM2 )
{
	D3DXMATRIX temp;

	for ( int i = 0; i < 4; i++ )
	{
		for ( int j = 0; j < 4; j++ )
		{
			temp.m[i][j] = (pM1->m[i][0] * pM2->m[0][j])
						 + (pM1->m[i][1] * pM2->m[1][j])
						 + (pM1->m[i][2] * pM2->m[2][j])
						 + (pM1->m[i][3] * pM2->m[3][j]);
		}
	}

	*pOut = temp;
	return pOut;
}

D3DXVECTOR3* D3DXVec3TransformCoord( D3DXVECTOR3 *pOut, CONST D3DXVECTOR3 *pV, CONST D3DXMATRIX *pM )
{
	D3DXVECTOR3 vOut;

	float norm = (pM->m[0][3] * pV->x) + (pM->m[1][3] * pV->y) + (pM->m[2][3] * pV->z) + pM->m[3][3];
	if ( norm )
	{
		float norm_inv = 1.0f / norm;
		vOut.x = (pM->m[0][0] * pV->x + pM->m[1][0] * pV->y + pM->m[2][0] * pV->z + pM->m[3][0]) * norm_inv;
		vOut.y = (pM->m[0][1] * pV->x + pM->m[1][1] * pV->y + pM->m[2][1] * pV->z + pM->m[3][1]) * norm_inv;
		vOut.z = (pM->m[0][2] * pV->x + pM->m[1][2] * pV->y + pM->m[2][2] * pV->z + pM->m[3][2]) * norm_inv;
	}
	else
	{
		vOut.x = vOut.y = vOut.z = 0.0f;
	}

	*pOut = vOut;
	return pOut;
}

void D3DXMatrixIdentity( D3DXMATRIX *mat )
{
	for ( int i = 0; i < 4; i++ )
		for ( int j = 0; j < 4; j++ )
			mat->m[i][j] = ( i == j ) ? 1.0f : 0.0f;
}

D3DXMATRIX* D3DXMatrixTranslation( D3DXMATRIX *pOut, FLOAT x, FLOAT y, FLOAT z )
{
	D3DXMatrixIdentity( pOut );
	pOut->m[3][0] = x;
	pOut->m[3][1] = y;
	pOut->m[3][2] = z;
	return pOut;
}

D3DXMATRIX* D3DXMatrixInverse( D3DXMATRIX *pOut, FLOAT *pDeterminant, CONST D3DXMATRIX *pM )
{
	(void)pDeterminant;
	VMatrix *origM = (VMatrix*)pM;
	VMatrix *destM = (VMatrix*)pOut;
	MatrixInverseGeneral( *origM, *destM );
	return pOut;
}

D3DXMATRIX* D3DXMatrixTranspose( D3DXMATRIX *pOut, CONST D3DXMATRIX *pM )
{
	if ( pOut != pM )
	{
		for ( int i = 0; i < 4; i++ )
			for ( int j = 0; j < 4; j++ )
				pOut->m[i][j] = pM->m[j][i];
	}
	else
	{
		D3DXMATRIX temp = *pM;
		D3DXMatrixTranspose( pOut, &temp );
	}
	return pOut;
}

D3DXPLANE* D3DXPlaneNormalize( D3DXPLANE *pOut, CONST D3DXPLANE *pP )
{
	float len = sqrtf( (pP->a * pP->a) + (pP->b * pP->b) + (pP->c * pP->c) );
	if ( len > 1e-10f )
	{
		pOut->a = pP->a / len;
		pOut->b = pP->b / len;
		pOut->c = pP->c / len;
		pOut->d = pP->d / len;
	}
	else
	{
		pOut->a = 0.0f;
		pOut->b = 0.0f;
		pOut->c = 1.0f;
		pOut->d = 0.0f;
	}
	return pOut;
}

D3DXVECTOR4* D3DXVec4Transform( D3DXVECTOR4 *pOut, CONST D3DXVECTOR4 *pV, CONST D3DXMATRIX *pM )
{
	VMatrix *mat = (VMatrix*)pM;
	Vector4D *vIn = (Vector4D*)pV;
	Vector4D *vOut = (Vector4D*)pOut;
	Vector4DMultiplyTranspose( *mat, *vIn, *vOut );
	return pOut;
}

D3DXVECTOR4* D3DXVec4Normalize( D3DXVECTOR4 *pOut, CONST D3DXVECTOR4 *pV )
{
	Vector4D *vIn = (Vector4D*)pV;
	Vector4D *vOut = (Vector4D*)pOut;
	*vOut = *vIn;
	Vector4DNormalize( *vOut );
	return pOut;
}

D3DXMATRIX* D3DXMatrixOrthoOffCenterRH( D3DXMATRIX *pOut, FLOAT l, FLOAT r, FLOAT b, FLOAT t, FLOAT zn, FLOAT zf )
{
	D3DXMatrixIdentity( pOut );

	pOut->m[0][0] = 2.0f / ( r - l );
	pOut->m[1][1] = 2.0f / ( t - b );
	pOut->m[2][2] = 1.0f / ( zn - zf );
	pOut->m[3][0] = ( l + r ) / ( l - r );
	pOut->m[3][1] = ( t + b ) / ( b - t );
	pOut->m[3][2] = zn / ( zn - zf );
	return pOut;
}

D3DXMATRIX* D3DXMatrixPerspectiveRH( D3DXMATRIX *pOut, FLOAT w, FLOAT h, FLOAT zn, FLOAT zf )
{
	D3DXMatrixIdentity( pOut );

	pOut->m[0][0] = 2.0f * zn / w;
	pOut->m[1][1] = 2.0f * zn / h;
	pOut->m[2][2] = zf / ( zn - zf );
	pOut->m[2][3] = -1.0f;
	pOut->m[3][2] = ( zn * zf ) / ( zn - zf );
	pOut->m[3][3] = 0.0f;
	return pOut;
}

D3DXMATRIX* D3DXMatrixPerspectiveOffCenterRH( D3DXMATRIX *pOut, FLOAT l, FLOAT r, FLOAT b, FLOAT t, FLOAT zn, FLOAT zf )
{
	D3DXMatrixIdentity( pOut );

	pOut->m[0][0] = 2.0f * zn / ( r - l );
	pOut->m[1][1] = 2.0f * zn / ( t - b );
	pOut->m[2][0] = ( l + r ) / ( r - l );
	pOut->m[2][1] = ( t + b ) / ( t - b );
	pOut->m[2][2] = zf / ( zn - zf );
	pOut->m[2][3] = -1.0f;
	pOut->m[3][2] = ( zn * zf ) / ( zn - zf );
	pOut->m[3][3] = 0.0f;
	return pOut;
}

D3DXPLANE* D3DXPlaneTransform( D3DXPLANE *pOut, CONST D3DXPLANE *pP, CONST D3DXMATRIX *pM )
{
	float *out = &pOut->a;
	for ( int x = 0; x < 4; x++ )
	{
		out[x] = (pM->m[0][x] * pP->a)
			   + (pM->m[1][x] * pP->b)
			   + (pM->m[2][x] * pP->c)
			   + (pM->m[3][x] * pP->d);
	}
	return pOut;
}

//-----------------------------------------------------------------------------
// D3DX shader compile (stub, same as togl: the engine uses precompiled shaders)
//-----------------------------------------------------------------------------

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
	LPD3DXCONSTANTTABLE*            ppConstantTable )
{
	(void)pSrcData; (void)SrcDataLen; (void)pDefines; (void)pInclude;
	(void)pFunctionName; (void)pProfile; (void)Flags;
	if ( ppShader ) *ppShader = NULL;
	if ( ppErrorMsgs ) *ppErrorMsgs = NULL;
	if ( ppConstantTable ) *ppConstantTable = NULL;
	return S_OK;
}

#endif // DXVK_NATIVE
