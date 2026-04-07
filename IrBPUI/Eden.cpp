// Original Author: Shinji Chiba (MSKK)
#include "Eden.h"
#include <assert.h>

EDEN::EDEN()
{
	m_hAzureKinect = nullptr;
	m_hCapture = nullptr;
	m_hImageColor = nullptr;
	m_hImageIR = nullptr;
#if MAX_BODYTRACKING_BODIES
	m_hImageBodyIndex = nullptr;
	m_hTracker = nullptr;
	ZeroMemory( m_BodySkeleton, sizeof(k4abt_skeleton_t) * MAX_BODYTRACKING_BODIES );
	ZeroMemory( m_uBodySkeletonID, sizeof(uint32_t) * MAX_BODYTRACKING_BODIES );
#endif
	ZeroMemory( &m_SensorCalibration, sizeof(k4a_calibration_t) );

	m_DeviceConfig = K4A_DEVICE_CONFIG_INIT_DISABLE_ALL;
	m_DeviceConfig.color_format = K4A_IMAGE_FORMAT_COLOR_MJPG;
	m_DeviceConfig.color_resolution = K4A_COLOR_RESOLUTION_1080P;
	m_DeviceConfig.depth_mode = K4A_DEPTH_MODE_NFOV_UNBINNED;
	m_DeviceConfig.camera_fps = K4A_FRAMES_PER_SECOND_30;
	m_DeviceConfig.synchronized_images_only = false;
	m_DeviceConfig.depth_delay_off_color_usec = 0;
	m_DeviceConfig.subordinate_delay_off_master_usec = 0;
	m_DeviceConfig.disable_streaming_indicator = false;
	m_DeviceConfig.wired_sync_mode = K4A_WIRED_SYNC_MODE_STANDALONE;
}

EDEN::~EDEN()
{
	Destroy();
}

k4a_result_t EDEN::Create( k4a_device_configuration_t* pDeviceConfig )
{
	k4a_result_t hr = k4a_device_open( 0, &m_hAzureKinect );
	if ( hr == K4A_RESULT_SUCCEEDED )
	{
		if ( ! pDeviceConfig )
			pDeviceConfig = &m_DeviceConfig;
		if ( pDeviceConfig->camera_fps == K4A_FRAMES_PER_SECOND_30 )
			if ( pDeviceConfig->color_resolution == K4A_COLOR_RESOLUTION_3072P || pDeviceConfig->depth_mode == K4A_DEPTH_MODE_WFOV_UNBINNED )
				pDeviceConfig->camera_fps = K4A_FRAMES_PER_SECOND_15;

		if ( pDeviceConfig->synchronized_images_only == true && (pDeviceConfig->depth_mode == K4A_DEPTH_MODE_OFF || pDeviceConfig->color_resolution == K4A_COLOR_RESOLUTION_OFF) )
			pDeviceConfig->synchronized_images_only = false;

		hr = k4a_device_start_cameras( m_hAzureKinect, pDeviceConfig );
		if ( hr == K4A_RESULT_SUCCEEDED )
		{
			hr = k4a_device_get_calibration( m_hAzureKinect, pDeviceConfig->depth_mode, pDeviceConfig->color_resolution, &m_SensorCalibration );
			CopyMemory( &m_DeviceConfig, pDeviceConfig, sizeof(k4a_device_configuration_t) );
			int iWidth, iHeight, iStride;
			GetColorImageInfo( &iWidth, &iHeight, &iStride );
			if ( iStride < iWidth * sizeof(DWORD) )
				iStride = iWidth * sizeof(DWORD);
			GetDepthImageInfo( &iWidth, &iHeight, &iStride );
		}
		if ( hr != K4A_RESULT_SUCCEEDED )
		{
			k4a_device_close( m_hAzureKinect );
			m_hAzureKinect = nullptr;
		}
	}
	return hr;
}

void EDEN::Destroy()
{
#if MAX_BODYTRACKING_BODIES
	if ( m_hTracker )
	{
		k4abt_tracker_shutdown( m_hTracker );
		k4abt_tracker_destroy( m_hTracker );
		m_hTracker = nullptr;
	}
#endif
	if ( m_hAzureKinect )
	{
		k4a_device_stop_cameras( m_hAzureKinect );
		k4a_device_close( m_hAzureKinect );
		m_hAzureKinect = nullptr;
	}
}

int EDEN::GetColorImageInfo( int *piWidth, int *piHeight, int *piStride )
{
	int iColorResolution = m_DeviceConfig.color_resolution;
	int iColorFormat = m_DeviceConfig.color_format;
	int iWidth = 0;
	int iHeight = 0;
	int iStride = 0;
	int iMaxSize = 0;
	switch( iColorResolution )
	{
	case K4A_COLOR_RESOLUTION_720P:
		iWidth = 1280;
		iHeight = 720;
		break;
	case K4A_COLOR_RESOLUTION_1080P:
		iWidth = 1920;
		iHeight = 1080;
		break;
	case K4A_COLOR_RESOLUTION_1440P:
		iWidth = 2560;
		iHeight = 1440;
		break;
	case K4A_COLOR_RESOLUTION_1536P:
		iWidth = 2048;
		iHeight = 1536;
		break;
	case K4A_COLOR_RESOLUTION_2160P:
		iWidth = 3840;
		iHeight = 2160;
		break;
	case K4A_COLOR_RESOLUTION_3072P:
		iWidth = 4096;
		iHeight = 3072;
		break;
	}
	switch( iColorFormat )
	{
	case K4A_IMAGE_FORMAT_COLOR_MJPG:
		iStride = 0;
		iMaxSize = iWidth * iHeight;
		break;
	case K4A_IMAGE_FORMAT_COLOR_NV12:
		iStride = iWidth;
		iMaxSize = iWidth * iHeight * 3 / 2;
		break;
	case K4A_IMAGE_FORMAT_COLOR_YUY2:
		iStride = iWidth * 2;
		iMaxSize = iWidth * iHeight * 2;
		break;
	case K4A_IMAGE_FORMAT_COLOR_BGRA32:
		iStride = iWidth * sizeof(DWORD);
		iMaxSize = iWidth * iHeight * sizeof(DWORD);
		break;
	}
	if ( piWidth )
		*piWidth = iWidth;
	if ( piHeight )
		*piHeight = iHeight;
	if ( piStride )
		*piStride = iStride;
	return iMaxSize;
}

int EDEN::GetDepthImageInfo( int *piWidth, int *piHeight, int *piStride )
{
	int iDepthMode = m_DeviceConfig.depth_mode;
	int iWidth = 0;
	int iHeight = 0;
	switch( iDepthMode )
	{
	case K4A_DEPTH_MODE_NFOV_2X2BINNED:
		iWidth = 320;
		iHeight = 288;
		break;
	case K4A_DEPTH_MODE_NFOV_UNBINNED:
		iWidth = 640;
		iHeight = 576;
		break;
	case K4A_DEPTH_MODE_WFOV_2X2BINNED:
		iWidth = 512;
		iHeight = 512;
		break;
	case K4A_DEPTH_MODE_WFOV_UNBINNED:
	case K4A_DEPTH_MODE_PASSIVE_IR:
		iWidth = 1024;
		iHeight = 1024;
		break;
	}
	if ( piWidth )
		*piWidth = iWidth;
	if ( piHeight )
		*piHeight = iHeight;
	if ( piStride )
		*piStride = iWidth * sizeof(UINT16);
	return iHeight * iWidth * sizeof(UINT16);
}

HRESULT EDEN::LockCapture( int iTimeOutMS )
{
	assert( m_hAzureKinect );

	HRESULT hr = k4a_device_get_capture( m_hAzureKinect, &m_hCapture, iTimeOutMS );
	if ( hr == K4A_WAIT_RESULT_FAILED )
		k4a_device_stop_cameras( m_hAzureKinect );

	return hr;
}

void EDEN::UnlockCapture()
{
	k4a_capture_release( m_hCapture );
	m_hCapture = nullptr;
}

k4a_calibration_t* EDEN::GetSensorCalibration()
{
	return &m_SensorCalibration;
}

k4a_capture_t EDEN::GetCapture()
{
	return m_hCapture;
}

size_t EDEN::LockColor( LPVOID pColorBuffer, LPIMAGE_PROPERTY pImageProperty )
{
	assert( pColorBuffer );

	size_t iImageSize = 0;
	m_hImageColor = k4a_capture_get_color_image( m_hCapture );
	if ( m_hImageColor )
	{
		if ( pImageProperty )
		{
			pImageProperty->iWidth = k4a_image_get_width_pixels( m_hImageColor );
			pImageProperty->iHeight = k4a_image_get_height_pixels( m_hImageColor );
			pImageProperty->iStride = k4a_image_get_stride_bytes( m_hImageColor );
			pImageProperty->u64exposure = k4a_image_get_exposure_usec( m_hImageColor );
			pImageProperty->imageformat = k4a_image_get_format( m_hImageColor );
			pImageProperty->uIsoSpeed = k4a_image_get_iso_speed( m_hImageColor );
			pImageProperty->u64ImageSize = k4a_image_get_size( m_hImageColor );
			pImageProperty->u64DeviceTimeStamp = k4a_image_get_device_timestamp_usec( m_hImageColor );
			pImageProperty->u64SystemTimeStamp = k4a_image_get_system_timestamp_nsec( m_hImageColor );
			pImageProperty->uWhiteBallance = k4a_image_get_white_balance( m_hImageColor );
		}
		uint8_t* p = k4a_image_get_buffer( m_hImageColor );
		if ( p )
		{
			iImageSize = k4a_image_get_size( m_hImageColor );

			CopyMemory( pColorBuffer, p, iImageSize );
		}
	}
	return iImageSize;
}

void EDEN::UnlockColor()
{
	k4a_image_release( m_hImageColor );
	m_hImageColor = nullptr;
}

k4a_result_t EDEN::SetDeviceColorControl( k4a_color_control_command_t eCommand, k4a_color_control_mode_t eMode, int32_t iValue )
{
	assert( m_hAzureKinect );
	k4a_result_t hr = k4a_device_set_color_control( m_hAzureKinect, eCommand, eMode, iValue );
	return hr;
}

size_t EDEN::LockIR( LPWORD pIRBuffer, LPIMAGE_PROPERTY pImageProperty )
{
	assert( pIRBuffer );

	size_t iImageSize = 0;
	m_hImageIR = k4a_capture_get_ir_image( m_hCapture );
	if ( m_hImageIR )
	{
		if ( pImageProperty )
		{
			pImageProperty->iWidth = k4a_image_get_width_pixels( m_hImageIR );
			pImageProperty->iHeight = k4a_image_get_height_pixels( m_hImageIR );
			pImageProperty->iStride = k4a_image_get_stride_bytes( m_hImageIR );
			pImageProperty->u64exposure = k4a_image_get_exposure_usec( m_hImageIR );
			pImageProperty->imageformat = k4a_image_get_format( m_hImageIR );
			pImageProperty->uIsoSpeed = k4a_image_get_iso_speed( m_hImageIR );
			pImageProperty->u64ImageSize = k4a_image_get_size( m_hImageIR );
			pImageProperty->u64DeviceTimeStamp = k4a_image_get_device_timestamp_usec( m_hImageIR );
			pImageProperty->u64SystemTimeStamp = k4a_image_get_system_timestamp_nsec( m_hImageIR );
			pImageProperty->uWhiteBallance = k4a_image_get_white_balance( m_hImageIR );
		}
		uint8_t* p = k4a_image_get_buffer( m_hImageIR );
		if ( p )
		{
			iImageSize = k4a_image_get_size( m_hImageIR );
			if ( k4a_image_get_width_pixels( m_hImageIR ) == 0 )
				iImageSize = iImageSize;
			CopyMemory( pIRBuffer, p, iImageSize );
		}
	}
	return iImageSize;
}

void EDEN::UnlockIR()
{
	k4a_image_release( m_hImageIR );
	m_hImageIR = nullptr;
}

#if MAX_BODYTRACKING_BODIES
k4a_result_t EDEN::CreateBodyTracker( k4a_calibration_t* pSensorCalibration, _k4abt_tracker_configuration_t* pTrackerConfig )
{
	assert( pSensorCalibration );

	_k4abt_tracker_configuration_t tracker_config = ::K4ABT_TRACKER_CONFIG_DEFAULT;
	if ( pTrackerConfig )
		CopyMemory( &tracker_config, pTrackerConfig, sizeof(_k4abt_tracker_configuration_t) );
	k4a_result_t hr = k4abt_tracker_create( pSensorCalibration, tracker_config, &m_hTracker );
	return hr;
}

size_t EDEN::LockBody( k4a_capture_t hCapture, size_t* piNumOfBodies, int iTimeOutMS )
{
	size_t iImageSize = 0;
	k4a_wait_result_t iResult = k4abt_tracker_enqueue_capture( m_hTracker, hCapture, iTimeOutMS );

	if ( iResult == K4A_WAIT_RESULT_SUCCEEDED )
	{
		k4abt_frame_t hBodyFrame = nullptr;
		k4a_wait_result_t pop_frame_result = k4abt_tracker_pop_result( m_hTracker, &hBodyFrame, iTimeOutMS );
		if ( pop_frame_result == K4A_WAIT_RESULT_SUCCEEDED )
		{
			if ( piNumOfBodies )
			{
				uint32_t iBodies = k4abt_frame_get_num_bodies( hBodyFrame );
				if ( iBodies >= MAX_BODYTRACKING_BODIES )
					iBodies = MAX_BODYTRACKING_BODIES - 1;
				for( uint32_t i = 0; i < iBodies; i++ )
				{
					if ( k4abt_frame_get_body_skeleton( hBodyFrame, i, &m_BodySkeleton[i] ) != K4A_RESULT_SUCCEEDED )
						m_uBodySkeletonID[i] = 0;
					m_uBodySkeletonID[i] = k4abt_frame_get_body_id( hBodyFrame, i );
				}
				*piNumOfBodies = iBodies;
			}

			m_hImageBodyIndex = k4abt_frame_get_body_index_map( hBodyFrame );
			if ( m_hImageBodyIndex )
				iImageSize = k4a_image_get_size( m_hImageBodyIndex );
			k4abt_frame_release( hBodyFrame );
		}
	}
	return iImageSize;
}

void EDEN::UnlockBody()
{
	k4a_image_release( m_hImageBodyIndex );
	m_hImageBodyIndex = nullptr;
}

k4abt_skeleton_t* EDEN::GetSkeleton( int iBody )
{
	assert( iBody < MAX_BODYTRACKING_BODIES );

	return &m_BodySkeleton[iBody];
}

uint32_t EDEN::GetSkeletonID( int iBody )
{
	assert( iBody < MAX_BODYTRACKING_BODIES );

	return m_uBodySkeletonID[iBody];
}

DWORD EDEN::GetFaceRect( _k4abt_skeleton_t* pSkeleton, k4a_calibration_type_t CalibrationType, LPRECT prc, int iMaxCoordX, int iMaxCoordY )
{
	k4a_float2_t f2head;
	k4a_float3_t f3head = pSkeleton->joints[K4ABT_JOINT_HEAD].position;
	int iValid = 0;
	k4a_calibration_3d_to_2d( &m_SensorCalibration, &f3head, K4A_CALIBRATION_TYPE_DEPTH, CalibrationType, &f2head, &iValid );

	if ( iValid )
	{
		k4a_float2_t f2nose;
		k4a_float3_t f3nose = pSkeleton->joints[K4ABT_JOINT_NOSE].position;
		iValid = 0;
		k4a_calibration_3d_to_2d( &m_SensorCalibration, &f3nose, K4A_CALIBRATION_TYPE_DEPTH, CalibrationType, &f2nose, &iValid );

		if ( iValid )
		{
			const int iHeadY = (int) f2head.xy.y;
			const int iNoseX = (int) f2nose.xy.x;
			const int iNoseY = (int) f2nose.xy.y;

			const int iDiff = abs( iHeadY - iNoseY ) / 2;
			prc->left = iNoseX - iDiff;
			if ( prc->left < 0 )
				prc->left = 0;
			else if ( prc->left > iMaxCoordX )
				prc->left = iMaxCoordX;
			prc->right = iNoseX + iDiff;
			if ( prc->right > iMaxCoordX )
				prc->right = iMaxCoordX;
			else if ( prc->right < 0 )
				prc->right = 0;
			prc->top = iNoseY - iDiff;
			if ( prc->top < 0 )
				prc->top = 0;
			else if ( prc->top > iMaxCoordY )
				prc->top = iMaxCoordY;
			prc->bottom = iNoseY + iDiff;
			if ( prc->bottom > iMaxCoordY )
				prc->bottom = iMaxCoordY;
			else if ( prc->bottom < 0 )
				prc->bottom = 0;
		}
	}
	return (prc->bottom - prc->top) * (prc->right - prc->left);
}
#endif
