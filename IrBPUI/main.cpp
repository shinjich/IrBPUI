#include <windows.h>
#include <tchar.h>
#include "X3D11.h"
#include "Eden.h"
#include "IrBP.h"
#include "ThermalGraphy.h"
#include "Font2Texture.h"

#define APP_NAME				TEXT("IRBP")
#define _WINDOW_WIDTH			(1920)
#define _WINDOW_HEIGHT			(1080)
#define _FONT_STRING_MAX		(32)
#define _FONT_POINTS			(32)
#define HR_COLOR_FACE_ROI		(32)
#define HR_DEPTH_FACE_ROI		(12)

enum {
	_TEXTURE_COLOR = 0,
	_TEXTURE_DEPTH,
	_TEXTURE_FONT,
	_TEXTURE_MAX
};
enum {
	_IMAGE_PROPERTY_COLOR = 0,
	_IMAGE_PROPERTY_IR,
	_IMAGE_PROPERTY_MAX
};
enum {
	_VERTEX_BUFFER_COLOR = 0,
	_VERTEX_BUFFER_DEPTH,
	_VERTEX_BUFFER_FONT,
	_VERTEX_BUFFER_WAVE,
	_VERTEX_BUFFER_MAX
};

const SimpleVertex g_csVertices[4] = {
	{ XMFLOAT3( -1.0f, 1.0f, 0 ), XMFLOAT3( 0.0f, 0.0f, 0 ) },
	{ XMFLOAT3( 1.0f, 1.0f, 0 ), XMFLOAT3( 1.0f, 0.0f, 0 ) },
	{ XMFLOAT3( -1.0f, -1.0f, 0 ), XMFLOAT3( 0.0f, 1.0f, 0 ) },
	{ XMFLOAT3( 1.0f, -1.0f, 0 ), XMFLOAT3( 1.0f, 1.0f, 0 ) },
};

SimpleVertex* g_pVertexWave = NULL;
ID3D11Buffer* g_pVertexBuffer[_VERTEX_BUFFER_MAX] = { NULL, };
IMAGE_PROPERTY g_image_property[_IMAGE_PROPERTY_MAX] = { 0, };

LPDWORD g_pColorBits = NULL;
UINT16* g_pIRBits = NULL;

FONT2TEXTURE g_Font2Texture;
LPDWORD g_pFontBits = NULL;

#if MAX_BODYTRACKING_BODIES
size_t g_iNumOfBodies = 0;
k4abt_skeleton_t* g_pSkeleton[MAX_BODYTRACKING_BODIES] = { NULL, };
#endif

SimpleVertex g_verticesHistories[512];

int g_iColorImageWidth = 0;
int g_iColorImageHeight = 0;
int g_iDepthImageWidth = 0;
int g_iDepthImageHeight = 0;

bool g_bRoiFace = true;

THERMALGRAPHY* g_pThermalGraphy = NULL;

HWND g_hWnd = NULL;
X3D11* g_pX3d11 = NULL;
EDEN* g_pEden = NULL;

FLOAT g_fScreenWidth = 0.0f;
FLOAT g_fScreenHeight = 0.0f;
FLOAT g_fAspectRatio = 1.0f;

RECT g_rcFace = { 0 };
int g_iFacePixels = 0;
RECT g_rcFaceIR = { 0 };
int g_iFacePixelsIR = 0;

HRESULT Init( HWND hWnd, k4a_image_format_t color_format, k4a_color_resolution_t color_resolution, k4a_depth_mode_t depth_mode )
{
	HRESULT hr;

	g_pEden = new EDEN;
	if ( g_pEden == NULL )
		return E_FAIL;
	k4a_device_configuration_t DeviceConfig = K4A_DEVICE_CONFIG_INIT_DISABLE_ALL;
	DeviceConfig.color_format = color_format;
	DeviceConfig.color_resolution = color_resolution;
	DeviceConfig.depth_mode = depth_mode;
	DeviceConfig.camera_fps = K4A_FRAMES_PER_SECOND_30;
	DeviceConfig.synchronized_images_only = false;
	DeviceConfig.depth_delay_off_color_usec = 0;
	DeviceConfig.wired_sync_mode = K4A_WIRED_SYNC_MODE_STANDALONE;
	DeviceConfig.subordinate_delay_off_master_usec = 0;
	DeviceConfig.disable_streaming_indicator = false;

	hr = g_pEden->Create( &DeviceConfig );
	if ( hr != K4A_RESULT_SUCCEEDED )
		return hr;

#if MAX_BODYTRACKING_BODIES
	_k4abt_tracker_configuration_t tracker_config = ::K4ABT_TRACKER_CONFIG_DEFAULT;
	tracker_config.sensor_orientation = K4ABT_SENSOR_ORIENTATION_DEFAULT;
	tracker_config.processing_mode = K4ABT_TRACKER_PROCESSING_MODE_GPU;
	tracker_config.gpu_device_id = 0;
	tracker_config.model_path = "dnn_model_2_0_lite_op11.onnx";
	_k4a_calibration_t* pCalibration = g_pEden->GetSensorCalibration();
	hr = g_pEden->CreateBodyTracker( pCalibration, &tracker_config );
	if ( hr != K4A_RESULT_SUCCEEDED )
		return hr;
#endif

	g_pEden->GetColorImageInfo( &g_iColorImageWidth, &g_iColorImageHeight );
	g_pEden->GetDepthImageInfo( &g_iDepthImageWidth, &g_iDepthImageHeight );

	// !!! ŠÂ‹«‚É‰ž‚¶‚ÄÝ’è‚ð•ÏX‚·‚é
	if ( 0 )
	{
		g_pEden->SetDeviceColorControl( K4A_COLOR_CONTROL_EXPOSURE_TIME_ABSOLUTE, K4A_COLOR_CONTROL_MODE_AUTO, 0 );
		g_pEden->SetDeviceColorControl( K4A_COLOR_CONTROL_WHITEBALANCE, K4A_COLOR_CONTROL_MODE_AUTO, 0 );
		g_pEden->SetDeviceColorControl( K4A_COLOR_CONTROL_BRIGHTNESS, K4A_COLOR_CONTROL_MODE_MANUAL, 128 );
		g_pEden->SetDeviceColorControl( K4A_COLOR_CONTROL_CONTRAST, K4A_COLOR_CONTROL_MODE_MANUAL, 5 );
		g_pEden->SetDeviceColorControl( K4A_COLOR_CONTROL_SATURATION, K4A_COLOR_CONTROL_MODE_MANUAL, 32 );
		g_pEden->SetDeviceColorControl( K4A_COLOR_CONTROL_SHARPNESS, K4A_COLOR_CONTROL_MODE_MANUAL, 2 );
		g_pEden->SetDeviceColorControl( K4A_COLOR_CONTROL_BACKLIGHT_COMPENSATION, K4A_COLOR_CONTROL_MODE_MANUAL, 0 );
		g_pEden->SetDeviceColorControl( K4A_COLOR_CONTROL_GAIN, K4A_COLOR_CONTROL_MODE_MANUAL, 128 );
		g_pEden->SetDeviceColorControl( K4A_COLOR_CONTROL_POWERLINE_FREQUENCY, K4A_COLOR_CONTROL_MODE_MANUAL, 2 );
	}

	IrBpCreate( g_iDepthImageWidth, g_iDepthImageHeight, g_iColorImageWidth, g_iColorImageHeight );

	g_rcFace.left = g_iColorImageWidth / 2 - HR_COLOR_FACE_ROI;
	g_rcFace.right = g_iColorImageWidth / 2 + HR_COLOR_FACE_ROI;
	g_rcFace.top = g_iColorImageHeight / 2 - HR_COLOR_FACE_ROI;
	g_rcFace.bottom = g_iColorImageHeight / 2 + HR_COLOR_FACE_ROI;
	g_rcFaceIR.left = g_iDepthImageWidth / 2 - HR_DEPTH_FACE_ROI;
	g_rcFaceIR.right = g_iDepthImageWidth / 2 + HR_DEPTH_FACE_ROI;
	g_rcFaceIR.top = g_iDepthImageHeight / 2 - HR_DEPTH_FACE_ROI;
	g_rcFaceIR.bottom = g_iDepthImageHeight / 2 + HR_DEPTH_FACE_ROI;

	g_pThermalGraphy = new THERMALGRAPHY( g_iDepthImageWidth, g_iDepthImageHeight );
	{
		g_pIRBits = (UINT16*) VirtualAlloc( NULL, g_iDepthImageWidth * g_iDepthImageHeight * sizeof(UINT16), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE );
		g_pColorBits = (LPDWORD) VirtualAlloc( NULL, g_iColorImageWidth * g_iColorImageHeight * sizeof(DWORD), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE );
		const size_t iColorSize = g_iColorImageWidth * g_iColorImageHeight;
		const size_t iDepthSize = g_iDepthImageWidth * g_iDepthImageHeight;
		const size_t iLargerSize = ((iColorSize >= iDepthSize) ? iColorSize : iDepthSize);
		g_pVertexWave = (SimpleVertex*) VirtualAlloc( NULL, iLargerSize * sizeof(SimpleVertex), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE );
	}

	for( UINT i = 0; i < 512; i++ )
	{
		g_verticesHistories[i].Pos.x = (FLOAT) i * (1.0f / 512.0f) + 0.7f;
		g_verticesHistories[i].Pos.y = 0.4f;
		g_verticesHistories[i].Pos.z = 0.0f;
		g_verticesHistories[i].Tex.x = 1.0f;
		g_verticesHistories[i].Tex.y = 1.0f;
		g_verticesHistories[i].Tex.z = 1.0f;
	}

	g_pX3d11 = new X3D11;

	if ( FAILED( g_pX3d11->Create( hWnd, _TEXTURE_MAX, _WINDOW_WIDTH, _WINDOW_HEIGHT ) ) )
	{
		g_pX3d11->Destroy();
		return E_FAIL;
	}

	g_pX3d11->EnableAlpha( FALSE );
	g_pX3d11->EnableDepth( TRUE );

	SimpleVertex vertices[4];
	float fAspectRate;

	CopyMemory( vertices, g_csVertices, sizeof(SimpleVertex) * 4 );
	fAspectRate = (float) g_iColorImageWidth / (float) g_iColorImageHeight;
	vertices[0].Pos.x *= fAspectRate;
	vertices[1].Pos.x *= fAspectRate;
	vertices[2].Pos.x *= fAspectRate;
	vertices[3].Pos.x *= fAspectRate;
	hr = g_pX3d11->CreateDynamicBuffer( &g_pVertexBuffer[_VERTEX_BUFFER_COLOR], (LPVOID) vertices, sizeof(SimpleVertex) * 4 );
	if ( FAILED( hr ) )
		return E_FAIL;

	CopyMemory( vertices, g_csVertices, sizeof(SimpleVertex) * 4 );
	fAspectRate = (float) g_iDepthImageWidth / (float) g_iDepthImageHeight;
	vertices[0].Pos.x *= fAspectRate;
	vertices[1].Pos.x *= fAspectRate;
	vertices[2].Pos.x *= fAspectRate;
	vertices[3].Pos.x *= fAspectRate;
	hr = g_pX3d11->CreateDynamicBuffer( &g_pVertexBuffer[_VERTEX_BUFFER_DEPTH], (LPVOID) vertices, sizeof(SimpleVertex) * 4 );
	if ( FAILED( hr ) )
		return E_FAIL;

	CopyMemory( vertices, g_csVertices, sizeof(SimpleVertex) * 4 );
	fAspectRate = (float) (_FONT_STRING_MAX / 1) * 0.125f;
	vertices[0].Pos.x *= fAspectRate;
	vertices[1].Pos.x *= fAspectRate;
	vertices[2].Pos.x *= fAspectRate;
	vertices[3].Pos.x *= fAspectRate;
	hr = g_pX3d11->CreateDynamicBuffer( &g_pVertexBuffer[_VERTEX_BUFFER_FONT], (LPVOID) vertices, sizeof(SimpleVertex) * 4 );
	if ( FAILED( hr ) )
		return E_FAIL;

	hr = g_pX3d11->CreateDynamicBuffer( &g_pVertexBuffer[_VERTEX_BUFFER_WAVE], (LPVOID) g_pVertexWave, sizeof(SimpleVertex) * g_iColorImageWidth * g_iColorImageHeight );
	if ( FAILED( hr ) )
		return E_FAIL;

	hr = g_pX3d11->CreateTexture( _TEXTURE_COLOR, g_iColorImageWidth, g_iColorImageHeight );
	if ( FAILED( hr ) )
		return E_FAIL;
	hr = g_pX3d11->CreateTexture( _TEXTURE_DEPTH, g_iDepthImageWidth, g_iDepthImageHeight );
	if ( FAILED( hr ) )
		return E_FAIL;
	hr = g_pX3d11->CreateTexture( _TEXTURE_FONT, _FONT_STRING_MAX * _FONT_POINTS, _FONT_POINTS );
	if ( FAILED( hr ) )
		return E_FAIL;

	g_pFontBits = g_Font2Texture.CreateBitmapFont( g_hWnd, _FONT_STRING_MAX * _FONT_POINTS, _FONT_POINTS, (TCHAR*) TEXT("Yu Gothic"), _FONT_POINTS );
	if ( ! g_pFontBits )
		return E_FAIL;

	return S_OK;
}

void Cleanup()
{
	if ( g_pVertexWave )
	{
		VirtualFree( g_pVertexWave, 0, MEM_RELEASE );
		g_pVertexWave = NULL;
	}
	if ( g_pColorBits )
	{
		VirtualFree( g_pColorBits, 0, MEM_RELEASE );
		g_pColorBits = NULL;
	}
	if ( g_pIRBits )
	{
		VirtualFree( g_pIRBits, 0, MEM_RELEASE );
		g_pIRBits = NULL;
	}
	if ( g_pThermalGraphy )
	{
		delete g_pThermalGraphy;
		g_pThermalGraphy = NULL;
	}

	IrBpDestroy();

	if ( g_pEden )
	{
		g_pEden->Destroy();
		delete g_pEden;
		g_pEden = NULL;
	}

	if ( g_pX3d11 )
	{
		for( size_t i = 0; i < _VERTEX_BUFFER_MAX; i++ )
		{
			g_pX3d11->ReleaseBuffer( g_pVertexBuffer[i] );
			g_pVertexBuffer[i] = NULL;
		}
		g_pX3d11->Destroy();
		delete g_pX3d11;
		g_pX3d11 = NULL;
	}
}

void Update()
{
	if ( g_pEden->LockCapture( 0 ) == K4A_WAIT_RESULT_SUCCEEDED )
	{
		size_t iRet = g_pEden->LockColor( g_pColorBits, &g_image_property[_IMAGE_PROPERTY_COLOR] );
		if ( iRet )
			g_pEden->UnlockColor();
		iRet = g_pEden->LockIR( g_pIRBits, &g_image_property[_IMAGE_PROPERTY_IR] );
		if ( iRet )
			g_pEden->UnlockIR();

#if MAX_BODYTRACKING_BODIES
		const k4a_capture_t hCapture = g_pEden->GetCapture();
		iRet = g_pEden->LockBody( hCapture, &g_iNumOfBodies );
		g_pEden->UnlockBody();

		if ( iRet )
		{
			int i;
			for( i = 0; i < g_iNumOfBodies; i++ )
				g_pSkeleton[i] = g_pEden->GetSkeleton( i );
			for( ; i < MAX_BODYTRACKING_BODIES; i++ )
				g_pSkeleton[i] = NULL;
		}
		g_pEden->UnlockCapture();
#endif
		RECT rcFace = { 0, };
		LONG lFaceWidth = 0;
		LONG lFaceHeight = 0;
		RECT rcFaceIR = { 0, };
		LONG lFaceWidthIR = 0;
		LONG lFaceHeightIR = 0;
		if ( ! g_bRoiFace )
		{
			rcFace.left = g_rcFace.left;
			rcFace.right = g_rcFace.right;
			rcFace.top = g_rcFace.top;
			rcFace.bottom = g_rcFace.bottom;
			lFaceWidth = 0;
			lFaceHeight = 0;
			g_iFacePixels = (HR_COLOR_FACE_ROI * HR_COLOR_FACE_ROI) * 4;

			rcFaceIR.left = g_rcFaceIR.left;
			rcFaceIR.right = g_rcFaceIR.right;
			rcFaceIR.top = g_rcFaceIR.top;
			rcFaceIR.bottom = g_rcFaceIR.bottom;
			lFaceWidthIR = 0;
			lFaceHeightIR = 0;
			g_iFacePixelsIR = (HR_DEPTH_FACE_ROI * HR_DEPTH_FACE_ROI) * 4;
		}
		else
		{
#if MAX_BODYTRACKING_BODIES
			if ( g_iNumOfBodies )
			{
				g_iFacePixels = g_pEden->GetFaceRect( g_pSkeleton[0], K4A_CALIBRATION_TYPE_COLOR, &rcFace, g_iColorImageWidth, g_iColorImageHeight );
				g_iFacePixelsIR = g_pEden->GetFaceRect( g_pSkeleton[0], K4A_CALIBRATION_TYPE_DEPTH, &rcFaceIR, g_iDepthImageWidth, g_iDepthImageHeight );
			}
			else
#endif
			{
				g_iFacePixels = 0;
				g_iFacePixelsIR = 0;
			}
		}

		if ( g_iFacePixels && g_iFacePixelsIR )
		{
			g_rcFace.left = rcFace.left + lFaceWidth;
			g_rcFace.right = rcFace.right - lFaceWidth;
			g_rcFace.top = rcFace.top + lFaceHeight;
			g_rcFace.bottom = rcFace.bottom - lFaceHeight;

			g_rcFaceIR.left = rcFaceIR.left + lFaceWidthIR;
			g_rcFaceIR.right = rcFaceIR.right - lFaceWidthIR;
			g_rcFaceIR.top = rcFaceIR.top + lFaceHeightIR;
			g_rcFaceIR.bottom = rcFaceIR.bottom - lFaceHeightIR;

			IrBpProcess( g_pIRBits, g_rcFaceIR, (DWORD) g_image_property[_IMAGE_PROPERTY_IR].u64DeviceTimeStamp, g_pColorBits, g_rcFace, (DWORD) g_image_property[_IMAGE_PROPERTY_COLOR].u64DeviceTimeStamp );
		}
	}
}

void DrawFont( TCHAR* pszText, float fX, float fY, float fScale )
{
	SIZE size;
	g_Font2Texture.Draw( pszText, 0, 0, &size );
	const float fHalfScale = fScale * 0.5f;
	const float fU = (float) size.cx / (float) (_FONT_STRING_MAX * _FONT_POINTS);
	SimpleVertex vertices[4];
	CopyMemory( vertices, g_csVertices, sizeof(SimpleVertex) * 4 );
	vertices[0].Pos.x *= fScale - fX;
	vertices[1].Pos.x *= fScale + fX;
	vertices[2].Pos.x *= fScale - fX;
	vertices[3].Pos.x *= fScale + fX;
	vertices[1].Tex.x = fU;
	vertices[3].Tex.x = fU;
	vertices[0].Pos.y *= fHalfScale + fY;
	vertices[1].Pos.y *= fHalfScale + fY;
	vertices[2].Pos.y *= fHalfScale - fY;
	vertices[3].Pos.y *= fHalfScale - fY;

	g_pX3d11->SetDynamicBuffer( g_pVertexBuffer[_VERTEX_BUFFER_FONT], vertices, sizeof(SimpleVertex) * 4 );
	g_pX3d11->SetTexture( _TEXTURE_FONT, g_pFontBits );
	g_pX3d11->DrawStrip( g_pVertexBuffer[_VERTEX_BUFFER_FONT], 4, 0, _TEXTURE_FONT );
}

void Render()
{
	g_pX3d11->Begin();

	LPDWORD pThermalRGB = g_pThermalGraphy->GetLuminanceImageWithPowerMapping( g_pIRBits, (65535.0f / 20.0f) );

	const DWORD dwFacerectColor = 0xFF000000 | (g_bRoiFace ? 0xFF0000 : 0x00FF00);
	if ( g_rcFaceIR.left != g_rcFaceIR.right )
	{
		const int yy1 = g_rcFaceIR.top * g_iDepthImageWidth;
		const int yy2 = (g_rcFaceIR.bottom - 1) * g_iDepthImageWidth;
		for( int x = g_rcFaceIR.left; x < g_rcFaceIR.right; x++ )
		{
			pThermalRGB[yy1 + x] = dwFacerectColor;
			pThermalRGB[yy2 + x] = dwFacerectColor;
		}
		for( int y = g_rcFaceIR.top + 1; y < g_rcFaceIR.bottom - 1; y++ )
		{
			const int yy = y * g_iDepthImageWidth;
			pThermalRGB[yy + g_rcFaceIR.left] = dwFacerectColor;
			pThermalRGB[yy + g_rcFaceIR.right - 1] = dwFacerectColor;
		}
	}

	g_pX3d11->EnableDepth( false );
	g_pX3d11->SetTexture( _TEXTURE_DEPTH, pThermalRGB );
	g_pX3d11->DrawStrip( g_pVertexBuffer[_VERTEX_BUFFER_DEPTH], 4, 0, _TEXTURE_DEPTH );

	for( UINT i = 0; i < 512; i++ )
		g_verticesHistories[i].Pos.y = IrBpGetHistory( IRBP_ESTIMATE_INDEX_RESULT, i ) + 0.4f;
	g_pX3d11->SetDynamicBuffer( g_pVertexBuffer[_VERTEX_BUFFER_WAVE], g_verticesHistories, sizeof(SimpleVertex) * 512 );
	g_pX3d11->DrawLineStrip( g_pVertexBuffer[_VERTEX_BUFFER_WAVE], 512 );

	g_pX3d11->EnableAlpha( true );
	TCHAR szText[32] = TEXT("---");
	FLOAT fFinalHeartRateValue = IrBpGetEstimate( IRBP_ESTIMATE_INDEX_RESULT );
	if ( fFinalHeartRateValue > 0.0f )
		_stprintf_s( szText, 32, TEXT("%d"), (int) fFinalHeartRateValue );
	DrawFont( szText, 1.25f, 1.4f * (FLOAT) _WINDOW_HEIGHT / (FLOAT) _WINDOW_WIDTH, 0.3f );
	_stprintf_s( szText, 32, TEXT("%d"), (int) IrBpGetEstimate( IRBP_ESTIMATE_INDEX_CANDIDATE_1 ) );
	DrawFont( szText, 1.65f, 1.62f * (FLOAT) _WINDOW_HEIGHT / (FLOAT) _WINDOW_WIDTH, 0.075f );
	_stprintf_s( szText, 32, TEXT("%d"), (int) IrBpGetEstimate( IRBP_ESTIMATE_INDEX_CANDIDATE_2 ) );
	DrawFont( szText, 1.65f, 1.42f * (FLOAT) _WINDOW_HEIGHT / (FLOAT) _WINDOW_WIDTH, 0.075f );
	_stprintf_s( szText, 32, TEXT("%d"), (int) IrBpGetEstimate( IRBP_ESTIMATE_INDEX_CANDIDATE_3 ) );
	DrawFont( szText, 1.65f, 1.22f * (FLOAT) _WINDOW_HEIGHT / (FLOAT) _WINDOW_WIDTH, 0.075f );
	g_pX3d11->EnableAlpha( false );
	g_pX3d11->EnableDepth( true );

	g_pX3d11->End( 0 );
}

POINT g_posMouse = { 0, 0 };
BOOL g_bMouseCaptureLeft = FALSE;

void VirtualScreenPointToClientPointDepth( LPPOINT plVirtualScreenPoint, LPPOINT plClientWindowPoint )
{
	int iWidth, iHeight;
	g_pEden->GetDepthImageInfo( &iWidth, &iHeight );
	const FLOAT fAspectWidth = (FLOAT) iWidth / g_fScreenWidth;
	const FLOAT fAspectHeight = (FLOAT) iHeight / g_fScreenHeight;
	const FLOAT fScreenWidthHalf = (g_fScreenWidth - 1.0f) / 2.0f;

	const FLOAT fRatio = (plVirtualScreenPoint->x / fScreenWidthHalf - 1.0f) * ((float) (_WINDOW_HEIGHT + 67) / (float) _WINDOW_WIDTH);
	const FLOAT fScaledX = (FLOAT) plVirtualScreenPoint->x + fScreenWidthHalf * fRatio;
	plClientWindowPoint->x = (int) (fScaledX * fAspectWidth);
	plClientWindowPoint->y = (int) ((FLOAT) plVirtualScreenPoint->y * fAspectHeight);
}

LRESULT CALLBACK MainWndProc( HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam )
{
	switch( msg )
	{
	case WM_SIZE:
		{
			RECT rcClientRect;
			GetClientRect( hWnd, &rcClientRect );
			g_fScreenWidth = (float) rcClientRect.right;
			g_fScreenHeight = (float) rcClientRect.bottom;
			g_fAspectRatio = ((float) _WINDOW_WIDTH / (float) _WINDOW_HEIGHT) * ((float) rcClientRect.bottom / (float) rcClientRect.right );
		}
		break;
	case WM_MOUSEMOVE:
		{
			const WORD wMouseX = LOWORD( lParam );
			const WORD wMouseY = HIWORD( lParam );
			g_posMouse.x = wMouseX;
			g_posMouse.y = wMouseY;
			if ( g_bMouseCaptureLeft )
			{
				if ( ! g_bRoiFace )
				{
					RECT rcFace;
					POINT posScreenD;

					VirtualScreenPointToClientPointDepth( &g_posMouse, &posScreenD );
					rcFace.left = posScreenD.x - HR_DEPTH_FACE_ROI;
					rcFace.right = posScreenD.x + HR_DEPTH_FACE_ROI;
					rcFace.top = posScreenD.y - HR_DEPTH_FACE_ROI;
					rcFace.bottom = posScreenD.y + HR_DEPTH_FACE_ROI;
					if ( rcFace.left < 0 )
					{
						rcFace.left = 0;
						rcFace.right = HR_DEPTH_FACE_ROI * 2;
					}
					else if ( rcFace.right >= g_iDepthImageWidth )
					{
						rcFace.left = g_iDepthImageWidth - HR_DEPTH_FACE_ROI * 2;
						rcFace.right = g_iDepthImageWidth;
					}
					if ( rcFace.top < 0 )
					{
						rcFace.top = 0;
						rcFace.bottom = HR_DEPTH_FACE_ROI * 2;
					}
					else if ( rcFace.bottom >= g_iDepthImageHeight )
					{
						rcFace.top = g_iDepthImageHeight - HR_DEPTH_FACE_ROI * 2;
						rcFace.bottom = g_iDepthImageHeight;
					}
					g_rcFaceIR.left = rcFace.left;
					g_rcFaceIR.right = rcFace.right;
					g_rcFaceIR.top = rcFace.top;
					g_rcFaceIR.bottom = rcFace.bottom;
				}
			}

			POINT pos;
			VirtualScreenPointToClientPointDepth( &g_posMouse, &pos );
			if ( pos.x < 0 )
				pos.x = 0;
			else if ( pos.x >= g_iDepthImageWidth )
				pos.x = g_iDepthImageWidth - 1;
			if ( pos.y < 0 )
				pos.y = 0;
			else if ( pos.y >= g_iDepthImageHeight )
				pos.y = g_iDepthImageHeight - 1;
		}
		break;
	case WM_LBUTTONDOWN:
		if ( ! g_bRoiFace )
		{
			RECT rcFace;
			POINT posMouse;
			POINT posScreen;
			posMouse.x = LOWORD( lParam );
			posMouse.y = HIWORD( lParam );

			VirtualScreenPointToClientPointDepth( &posMouse, &posScreen );
			CopyMemory( &rcFace, &g_rcFaceIR, sizeof(RECT) );

			if ( posScreen.x >= rcFace.left && posScreen.x <= rcFace.right && posScreen.y >= rcFace.top && posScreen.y <= rcFace.bottom )
			{
				g_posMouse.x = LOWORD( lParam );
				g_posMouse.y = HIWORD( lParam );
				g_bMouseCaptureLeft = TRUE;
			}
			else
				g_bRoiFace = true;
		}
		else
			g_bRoiFace = false;
		break;
	case WM_LBUTTONUP:
		g_posMouse.x = LOWORD( lParam );
		g_posMouse.y = HIWORD( lParam );
		g_bMouseCaptureLeft = FALSE;
		break;
	case WM_KEYDOWN:
		switch( wParam )
		{
		case VK_ESCAPE:
			PostMessage( hWnd, WM_CLOSE, 0, 0 );
			return 0L;
		}
		break;
	case WM_DESTROY:
		PostQuitMessage( 0 );
		return 0L;
	}
	return DefWindowProc( hWnd, msg, wParam, lParam );
}

int WINAPI _tWinMain( HINSTANCE hInst, HINSTANCE, LPTSTR, int )
{
	int iRet = -1;
	CoInitializeEx( NULL, COINIT_MULTITHREADED );

	WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_CLASSDC, MainWndProc, 0L, 0L, hInst, NULL, NULL, NULL, NULL, APP_NAME, NULL };
	if ( RegisterClassEx( &wc ) )
	{
		RECT rc = { 0, 0, _WINDOW_WIDTH, _WINDOW_HEIGHT };
		AdjustWindowRect( &rc, WS_OVERLAPPEDWINDOW, FALSE );
		g_hWnd = CreateWindowEx( 0, APP_NAME, APP_NAME, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top, NULL, NULL, hInst, NULL );
		if ( Init( g_hWnd, K4A_IMAGE_FORMAT_COLOR_BGRA32, K4A_COLOR_RESOLUTION_1080P, K4A_DEPTH_MODE_NFOV_UNBINNED ) == S_OK )
		{
			ShowWindow( g_hWnd, SW_SHOWDEFAULT );
			MSG msg = { 0, };
			while( msg.message != WM_QUIT )
			{
				if ( PeekMessage( &msg, NULL, 0U, 0U, PM_REMOVE ) )
				{
					TranslateMessage( &msg );
					DispatchMessage( &msg );
				}
				Update();
				Render();
			}
			iRet = 0;
		}
		else
			MessageBox( NULL, TEXT("‰Šú‰»‚ÉŽ¸”s"), APP_NAME, MB_OK );
		Cleanup();
		UnregisterClass( APP_NAME, wc.hInstance );
	}
	CoUninitialize();
	return iRet;
}
