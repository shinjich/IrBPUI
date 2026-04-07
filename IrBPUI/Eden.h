// Original Author: Shinji Chiba (MSKK)
#ifndef _EDEN_H_
#define _EDEN_H_

#include <windows.h>
#include <k4a/k4a.h>

#define MAX_KINECT_INDEX			1
#define MAX_BODYTRACKING_BODIES		8

#if MAX_BODYTRACKING_BODIES
#include <k4abt.h>
#endif

enum {
	CAPTURE_COLOR = 0,
	CAPTURE_IR,
	MAX_CAPTURE_INDEX,
};

typedef struct {
	size_t u64ImageSize;
	uint64_t u64DeviceTimeStamp;
	uint64_t u64SystemTimeStamp;
	uint64_t u64exposure;
	uint32_t uIsoSpeed;
	uint32_t uWhiteBallance;
	int iWidth;
	int iHeight;
	int iStride;
	k4a_image_format_t imageformat;
} IMAGE_PROPERTY, *LPIMAGE_PROPERTY;

class EDEN
{
private:
	k4a_device_t m_hAzureKinect;
	k4a_device_configuration_t m_DeviceConfig;
	k4a_capture_t m_hCapture;
	k4a_image_t m_hImageColor;
	k4a_image_t m_hImageIR;
#if MAX_BODYTRACKING_BODIES
	k4a_image_t m_hImageBodyIndex;
	k4abt_tracker_t m_hTracker;
	k4abt_skeleton_t m_BodySkeleton[MAX_BODYTRACKING_BODIES];
	uint32_t m_uBodySkeletonID[MAX_BODYTRACKING_BODIES];
#endif
	k4a_calibration_t m_SensorCalibration;

private:

public:
	EDEN();
	~EDEN();

	k4a_result_t Create( k4a_device_configuration_t* pDeviceConfig = nullptr );
	void Destroy();
	int GetColorImageInfo( int *piWidth, int *piHeight, int *piStride = nullptr );
	int GetDepthImageInfo( int *piWidth, int *piHeight, int *piStride = nullptr );

	k4a_calibration_t* GetSensorCalibration();
	k4a_capture_t GetCapture();

	HRESULT LockCapture( int iTimeOutMS = 0 );
	void UnlockCapture();

	size_t LockColor( LPVOID pColorBuffer, LPIMAGE_PROPERTY pImageProperty = nullptr );
	void UnlockColor();
	k4a_result_t SetDeviceColorControl( k4a_color_control_command_t eCommand, k4a_color_control_mode_t eMode, int32_t iValue );
	size_t LockIR( LPWORD pIRBuffer, LPIMAGE_PROPERTY pImageProperty = nullptr );
	void UnlockIR();
#if MAX_BODYTRACKING_BODIES
	k4a_result_t CreateBodyTracker( k4a_calibration_t* pSensorCalibration, _k4abt_tracker_configuration_t* pTrackerConfig );
	size_t LockBody( k4a_capture_t hCapture, size_t* piNumOfBodies, int iTimeOutMS = 0 );
	void UnlockBody();
	k4abt_skeleton_t* GetSkeleton( int iBody );
	uint32_t GetSkeletonID( int iBody );
	DWORD GetFaceRect( _k4abt_skeleton_t* pSkeleton, k4a_calibration_type_t CalibrationType, LPRECT prc, int iMaxCoordX, int iMaxCoordY );
#endif
};

#endif
