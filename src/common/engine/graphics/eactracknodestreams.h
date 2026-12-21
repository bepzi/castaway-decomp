#ifndef COMMON_ENGINE_GRAPHICS_EACTRACKNODESTREAMS_H
#define COMMON_ENGINE_GRAPHICS_EACTRACKNODESTREAMS_H

class ERotDecomp;
class ERotDecomp1Dof;
class EVec3Decomp;
class EVisInfoDecomp;
class ScalarDecomp;

struct EACTrackNodeStreams
{
    ERotDecomp* pRotDecomp;
    ERotDecomp1Dof* pRotDecomp1Dof;
    EVec3Decomp* pTransDecomp;
    EVec3Decomp* pScaleDecomp;
    EVisInfoDecomp* pVisInfoDecomp;
    EVec3Decomp* pLightColorDecomp;
    ScalarDecomp* pLightIntensityDecomp;
    ScalarDecomp* pLightAttenuationStartDecomp;
    ScalarDecomp* pCameraFOVDecomp;
};

#endif
