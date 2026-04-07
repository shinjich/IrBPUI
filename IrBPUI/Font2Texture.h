// Original Author: Shinji Chiba (MSKK)
#ifndef __FONT2TEXTURE_H__
#define __FONT2TEXTURE_H__

#include <windows.h>

class FONT2TEXTURE
{
private:
	HFONT m_hFont;
	HFONT m_hOldFont;
	LPDWORD m_pFontBuf;
	int m_iFontBufSize;

	HBITMAP m_hBMP;
	HBITMAP m_hBMPold;
	HDC m_hDCBMP;
	BITMAPINFO m_biBMP;
	DWORD m_dwTextureWidth;
	DWORD m_dwTextureHeight;

public:
	FONT2TEXTURE();
	~FONT2TEXTURE();
	LPDWORD CreateBitmapFont( HWND hWnd, DWORD dwTextureWidth, DWORD dwTextureHeight, TCHAR* szFontFace = (TCHAR*) TEXT("‚l‚r –¾’©"), int iFontSize = 24 );
	void DestroyBitmapFont();
	void Draw( TCHAR* szText, int iX = 0, int iY = 0, LPSIZE lpSize = NULL );
};

#endif
