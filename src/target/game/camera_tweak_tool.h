#ifndef TARGET_GAME_CAMERA_TWEAK_TOOL_H
#define TARGET_GAME_CAMERA_TWEAK_TOOL_H

#include "target/game/camera.h"

class WaterCameraTweakTool
{
public:
    WaterCameraTweakTool();

    static float s_minShallowWaterTilt;
    static float s_minWaterTilt;
    static float s_minWaterZoom;
    static float s_heightWaterOffset;
};

class TerrainCameraTweakTool
{
public:
    TerrainCameraTweakTool();

    static ESimsCam::CameraParameters s_defaultCameraParams[ESimsCam::kTotalCameraIdx];
    static float kMinimumTilt;
    static float kMaximumTilt;
    static float kPetPlazaLotSimCamMinZoom;
    static float kPetPlazaLotSimCamMaxZoom;
    static float kZoomBasedHeightOffset;
    static float kHomeLotSimCamMinZoomForHeightOffset;
    static float kHomeLotSimCamMinZoom;
    static float kHomeLotSimCamMaxZoom;
    static float kPetPlazaLotPetCamMinZoom;
    static float kPetPlazaLotPetCamMaxZoom;
    static float kHomeLotPetCamMinZoom;
    static float kHomeLotPetCamMaxZoom;
    static float kPetCamNearPlaneAtMinZoom;
    static float kTerrainHeightLevel1;
    static float kTiltForLandStiffness;
    static float kMinimumInterpStiffness;
    static float kMinimumCameraHeight;
    static float kTerrainMulfac;
};

#endif
