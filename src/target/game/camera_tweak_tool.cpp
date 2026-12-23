#include "target/game/camera_tweak_tool.h"
#include "target/game/camera.h"

ESimsCam::CameraParameters TerrainCameraTweakTool::s_defaultCameraParams[ESimsCam::kTotalCameraIdx];
float WaterCameraTweakTool::s_minShallowWaterTilt = 0.0f;
float WaterCameraTweakTool::s_minWaterTilt = 21.0f;
float WaterCameraTweakTool::s_minWaterZoom = 5.0f;
float WaterCameraTweakTool::s_heightWaterOffset = 0.5f;
float TerrainCameraTweakTool::kPetPlazaLotSimCamMinZoom = 5.6f;
float TerrainCameraTweakTool::kPetPlazaLotSimCamMaxZoom = 20.0f;
float TerrainCameraTweakTool::kHomeLotSimCamMinZoomForHeightOffset = 3.0f;
float TerrainCameraTweakTool::kZoomBasedHeightOffset = 0.3f;
float TerrainCameraTweakTool::kHomeLotSimCamMinZoom = 5.0f;
float TerrainCameraTweakTool::kHomeLotSimCamMaxZoom = 20.0f;
float TerrainCameraTweakTool::kPetPlazaLotPetCamMinZoom = 5.6f;
float TerrainCameraTweakTool::kPetPlazaLotPetCamMaxZoom = 21.5f;
float TerrainCameraTweakTool::kHomeLotPetCamMinZoom = 2.64f;
float TerrainCameraTweakTool::kHomeLotPetCamMaxZoom = 15.0f;
float TerrainCameraTweakTool::kPetCamNearPlaneAtMinZoom = 0.1f;
float TerrainCameraTweakTool::kTerrainHeightLevel1 = 1.5f;
float TerrainCameraTweakTool::kTiltForLandStiffness = 6.0f;
float TerrainCameraTweakTool::kMinimumInterpStiffness = 2.0f;
float TerrainCameraTweakTool::kMinimumCameraHeight = 1.25f;
float TerrainCameraTweakTool::kTerrainMulfac = 0.333f;
float TerrainCameraTweakTool::kMinimumTilt = 0.0f;
float TerrainCameraTweakTool::kMaximumTilt = 35.0f;
WaterCameraTweakTool _gWaterCameraTweakTool;
TerrainCameraTweakTool _gTerrainCameraTweakTool;

WaterCameraTweakTool::WaterCameraTweakTool() {}

TerrainCameraTweakTool::TerrainCameraTweakTool()
{
    s_defaultCameraParams[ESimsCam::kRegularCameraMinIdx].m_degTiltAng = kMinimumTilt;
    s_defaultCameraParams[ESimsCam::kRegularCameraMinIdx].m_zoom = kHomeLotSimCamMinZoom;
    s_defaultCameraParams[ESimsCam::kRegularCameraMaxIdx].m_degTiltAng = kMaximumTilt;
    s_defaultCameraParams[ESimsCam::kRegularCameraMaxIdx].m_zoom = kHomeLotSimCamMaxZoom;
    s_defaultCameraParams[ESimsCam::kWaterCameraMinIdx].m_degTiltAng = WaterCameraTweakTool::s_minShallowWaterTilt;
    s_defaultCameraParams[ESimsCam::kWaterCameraMinIdx].m_zoom = WaterCameraTweakTool::s_minWaterZoom;
    s_defaultCameraParams[ESimsCam::kWaterCameraMaxIdx].m_degTiltAng = kMaximumTilt;
    s_defaultCameraParams[ESimsCam::kWaterCameraMaxIdx].m_zoom = kHomeLotSimCamMaxZoom;
    s_defaultCameraParams[ESimsCam::kWaterShallowToDeepCameraMinIdx].m_degTiltAng =
        WaterCameraTweakTool::s_minShallowWaterTilt;
    s_defaultCameraParams[ESimsCam::kWaterShallowToDeepCameraMinIdx].m_zoom = kHomeLotSimCamMinZoom;
    s_defaultCameraParams[ESimsCam::kWaterShallowToDeepCameraMaxIdx].m_degTiltAng = kMaximumTilt;
    s_defaultCameraParams[ESimsCam::kWaterShallowToDeepCameraMaxIdx].m_zoom = kHomeLotSimCamMaxZoom;
    s_defaultCameraParams[ESimsCam::kDeepWaterCameraMinIdx].m_degTiltAng = WaterCameraTweakTool::s_minWaterTilt;
    s_defaultCameraParams[ESimsCam::kDeepWaterCameraMinIdx].m_zoom = WaterCameraTweakTool::s_minWaterZoom;
    s_defaultCameraParams[ESimsCam::kDeepWaterCameraMaxIdx].m_degTiltAng = kMaximumTilt;
    s_defaultCameraParams[ESimsCam::kDeepWaterCameraMaxIdx].m_zoom = kHomeLotSimCamMaxZoom;
    s_defaultCameraParams[ESimsCam::kOutsideCameraMinIdx].m_degTiltAng = kMinimumTilt;
    s_defaultCameraParams[ESimsCam::kOutsideCameraMinIdx].m_zoom = kHomeLotSimCamMinZoom;
    s_defaultCameraParams[ESimsCam::kOutsideCameraMaxIdx].m_degTiltAng = kMaximumTilt;
    s_defaultCameraParams[ESimsCam::kOutsideCameraMaxIdx].m_zoom = kHomeLotSimCamMaxZoom;
    s_defaultCameraParams[ESimsCam::kNearCameraMinIdx].m_degTiltAng = kMinimumTilt;
    s_defaultCameraParams[ESimsCam::kNearCameraMinIdx].m_zoom = kHomeLotSimCamMinZoom;
    s_defaultCameraParams[ESimsCam::kNearCameraMaxIdx].m_degTiltAng = kMaximumTilt;
    s_defaultCameraParams[ESimsCam::kNearCameraMaxIdx].m_zoom = 10.0f;
    s_defaultCameraParams[ESimsCam::kMidCameraMinIdx].m_degTiltAng = 75.0f;
    s_defaultCameraParams[ESimsCam::kMidCameraMinIdx].m_zoom = kHomeLotSimCamMinZoom;
    s_defaultCameraParams[ESimsCam::kMidCameraMaxIdx].m_degTiltAng = 75.0f;
    s_defaultCameraParams[ESimsCam::kMidCameraMaxIdx].m_zoom = kHomeLotSimCamMaxZoom;
    s_defaultCameraParams[ESimsCam::kFarCameraMinIdx].m_degTiltAng = 85.0f;
    s_defaultCameraParams[ESimsCam::kFarCameraMinIdx].m_zoom = kHomeLotSimCamMinZoom;
    s_defaultCameraParams[ESimsCam::kFarCameraMaxIdx].m_degTiltAng = 85.0f;
    s_defaultCameraParams[ESimsCam::kFarCameraMaxIdx].m_zoom = kHomeLotSimCamMaxZoom;
}
