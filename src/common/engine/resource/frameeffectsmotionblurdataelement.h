#ifndef COMMON_ENGINE_RESOURCE_FRAMEEFFECTSMOTIONBLURDATAELEMENT_H
#define COMMON_ENGINE_RESOURCE_FRAMEEFFECTSMOTIONBLURDATAELEMENT_H

struct FrameEffectsMotionBlurDataElement
{
    float colorOffset;
    float previousFrameBlendAmount;
    int downSampleLevel;
    float fadeInTime;
    float fadeOutTime;
};

#endif
