// Original Author: Shinji Chiba (MSKK)
#include <windows.h>

#define N_IR_BUFFER		(1 << 1)

class THERMALGRAPHY
{
private:
	LPDWORD m_pRGB[N_IR_BUFFER + 1];
	LONG m_lSize;
	LONG m_lWidth;
	LONG m_lHeight;
	int m_iSwitch;

public:
	THERMALGRAPHY( LONG lWidth, LONG lHeight );
	~THERMALGRAPHY();

	LPDWORD GetLuminanceImageWithPowerMapping( UINT16* pIR, float fPow = (65535.0f / 4.0f) );
};
