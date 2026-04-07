// Original Author: Shinji Chiba (MSKK)
#include <assert.h>
#include "ThermalGraphy.h"

THERMALGRAPHY::THERMALGRAPHY( LONG lWidth, LONG lHeight )
{
	m_lSize = lWidth * lHeight * sizeof(DWORD);
	m_lWidth = lWidth;
	m_lHeight = lHeight;
	m_iSwitch = 0;

	m_pRGB[0] = (LPDWORD) VirtualAlloc( NULL, m_lSize * (N_IR_BUFFER + 1), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE );
	for( int i = 1; i <= N_IR_BUFFER; i++ )
		m_pRGB[i] = m_pRGB[i - 1] + (m_lSize / sizeof(DWORD));
}

THERMALGRAPHY::~THERMALGRAPHY()
{
	if ( m_pRGB )
	{
		VirtualFree( m_pRGB[0], 0, MEM_RELEASE );
		m_pRGB[0] = NULL;
		m_lSize = 0;
		m_lWidth = 0;
		m_lHeight = 0;
	}
}

LPDWORD THERMALGRAPHY::GetLuminanceImageWithPowerMapping( UINT16* pIR, const float fPow )
{
	assert( pIR );

	const float fPowRecip = 1.0f / fPow;
	m_iSwitch = (m_iSwitch + 1) & (N_IR_BUFFER - 1);
	for( LONG y = 0; y < m_lHeight; y++ )
	{
		LONG lPosition = y * m_lWidth;
		for( LONG x = 0; x < m_lWidth; x++ )
		{
			float fIR = (fPow - (float) pIR[lPosition + x]) * fPowRecip;
			fIR = fIR * fIR;
			fIR = fIR * fIR;
			fIR = fIR * fIR;
			DWORD dwIR = (DWORD) ((1.0f - fIR) * 255.0f);
			m_pRGB[m_iSwitch][lPosition + x] = 0xFF000000 | (dwIR << 16) | (dwIR << 8) | dwIR;
		}
	}
	return m_pRGB[m_iSwitch];
}
