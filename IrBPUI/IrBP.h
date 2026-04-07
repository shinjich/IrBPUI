#define EXPORT extern "C" __declspec(dllexport)

enum {
	IRBP_ESTIMATE_INDEX_RESULT = 0,
	IRBP_ESTIMATE_INDEX_CANDIDATE_1,
	IRBP_ESTIMATE_INDEX_CANDIDATE_2,
	IRBP_ESTIMATE_INDEX_CANDIDATE_3,
};

EXPORT int IrBpCreate( unsigned int uInfraredImageWidth, unsigned int uInfraredImageHeight, unsigned int uColorImageWidth, unsigned int uColorImageHeight );
EXPORT void IrBpProcess( LPWORD pIRImage, RECT& rcIR, DWORD dwIRTimeStamp, LPDWORD pColorImage, RECT& rcColor, DWORD dwColorTimeStamp );
EXPORT FLOAT IrBpGetEstimate( int iEstimateBaseIndex );
EXPORT FLOAT IrBpGetHistory( int iEstimateBaseIndex, int iHistory512 );
EXPORT FLOAT IrBpGetSpO2();
EXPORT void IrBpDestroy();
