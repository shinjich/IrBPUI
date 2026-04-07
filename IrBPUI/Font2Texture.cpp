// Original Author: Shinji Chiba (MSKK)
#include <tchar.h>
#include <assert.h>
#include "font2texture.h"

FONT2TEXTURE::FONT2TEXTURE()
{
	m_hFont = NULL;
	m_hOldFont = NULL;
	m_pFontBuf = NULL;
	m_iFontBufSize = 0;
}

FONT2TEXTURE::~FONT2TEXTURE()
{
	DestroyBitmapFont();
}

LPDWORD FONT2TEXTURE::CreateBitmapFont( HWND hWnd, DWORD dwTextureWidth, DWORD dwTextureHeight, TCHAR* szFontFace, int iFontHeight )
{
	if ( ! m_pFontBuf )
	{
		ZeroMemory( &m_biBMP, sizeof(m_biBMP) );
		m_biBMP.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
		m_biBMP.bmiHeader.biBitCount = 32;
		m_biBMP.bmiHeader.biPlanes = 1;
		m_biBMP.bmiHeader.biWidth = dwTextureWidth;
		m_biBMP.bmiHeader.biHeight = -(int) dwTextureHeight;
		m_hBMP = CreateDIBSection( NULL, &m_biBMP, DIB_RGB_COLORS, (LPVOID*) &m_pFontBuf, NULL, 0 );
		m_iFontBufSize = (int) (dwTextureHeight * dwTextureWidth);
		m_dwTextureWidth = dwTextureWidth;
		m_dwTextureHeight = dwTextureHeight;

		HDC hDC = ::GetDC( hWnd );
		m_hDCBMP = CreateCompatibleDC( hDC );
		::ReleaseDC( hWnd, hDC );

		m_hBMPold = (HBITMAP) SelectObject( m_hDCBMP, m_hBMP );
		::SetTextColor( m_hDCBMP, 0xFFFFFFFF );
		::SetBkColor( m_hDCBMP, 0 );
		::SetBkMode( m_hDCBMP, TRANSPARENT );

		m_hFont = ::CreateFont( iFontHeight, 0, 0, 0, FW_DONTCARE, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, szFontFace );
		m_hOldFont = static_cast<HFONT>( ::SelectObject( m_hDCBMP, m_hFont ) );

		return m_pFontBuf;
	}
	return nullptr;
}

void FONT2TEXTURE::DestroyBitmapFont()
{
	if ( m_hDCBMP || m_hBMP )
	{
		::SelectObject( m_hDCBMP, m_hOldFont );
		::DeleteObject( m_hFont );
		::SelectObject( m_hDCBMP, m_hBMPold );
		::DeleteObject( m_hBMP );
		::DeleteDC( m_hDCBMP );
		m_hBMP = NULL;
		m_hDCBMP = NULL;
	}
}

void FONT2TEXTURE::Draw( TCHAR* szText, int iX, int iY, LPSIZE pSizeWidthHeight )
{
	assert( szText );
	assert( pSizeWidthHeight );

	const int iLen = (int) _tcslen( szText );
	GetTextExtentPoint32( m_hDCBMP, szText, iLen, pSizeWidthHeight );

	const int cx = pSizeWidthHeight->cx;
	const int cy = pSizeWidthHeight->cy;

	DWORD iFromX = iX;
	if ( iFromX < 0 )
		iFromX = 0;
	DWORD iFromY = iY;
	if ( iFromY < 0 )
		iFromY = 0;
	DWORD iToX = cx + iX;
	if ( iToX > m_dwTextureWidth )
		iToX = m_dwTextureWidth;
	DWORD iToY = cy + iY;
	if ( iToY > m_dwTextureHeight )
		iToY = m_dwTextureHeight;

	for( DWORD y = iFromY; y < iToY; y++ )
	{
		const DWORD w = y * m_dwTextureWidth;
		for( DWORD x = iFromX; x < iToX; x++ )
		{
			m_pFontBuf[w + x] = 0xFFFFFFFF;
		}
	}
	TextOut( m_hDCBMP, iX, iY, szText, iLen );
	for( DWORD y = iFromY; y < iToY; y++ )
	{
		const DWORD w = y * m_dwTextureWidth;
		for( DWORD x = iFromX; x < iToX; x++ )
		{
			m_pFontBuf[w + x] ^= 0xFFFFFFFF;
		}
	}
}
