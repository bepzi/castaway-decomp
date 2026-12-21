#ifndef COMMON_ENGINE_RESOURCE_FRAMEEFFECTSBLOOMDATAELEMENT_H
#define COMMON_ENGINE_RESOURCE_FRAMEEFFECTSBLOOMDATAELEMENT_H

struct FrameEffectsBloomDataElement
{
    float frameAmp;
    float bloomThreshold;
    float bloomAmp;
    float bloomFrameBlends00;
    float bloomFrameBlends01;
    float bloomFrameBlends10;
    float bloomFrameBlends11;
    float bloomFrameBlends20;
    float bloomFrameBlends21;
    float bloomFrameBlends30;
    float bloomFrameBlends31;
    float fadeInTime;
    float fadeOutTime;
};

#endif
