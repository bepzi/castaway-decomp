#ifndef COMMON_ENGINE_EFFECTS_NGC_FRAMEEFFECTSNGC_H
#define COMMON_ENGINE_EFFECTS_NGC_FRAMEEFFECTSNGC_H

#include "common/engine/effects/frameeffects.h"

class ERC;

class MotionBlurNGC : public MotionBlur
{
public:
    virtual ~MotionBlurNGC() {}
    virtual void Draw(ERC*);
};

class BloomNGC : public Bloom
{
public:
    virtual ~BloomNGC() {}
    virtual void Draw(ERC*);
};

class DepthOfFieldNGC : public DepthOfField
{
public:
    virtual ~DepthOfFieldNGC() {}
    virtual void Draw(ERC*);
};

void DrawPrevFrameBufferToScreen();

#endif
