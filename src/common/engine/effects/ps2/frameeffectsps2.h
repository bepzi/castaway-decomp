#ifndef COMMON_ENGINE_EFFECTS_PS2_FRAMEEFFECTSPS2_H
#define COMMON_ENGINE_EFFECTS_PS2_FRAMEEFFECTSPS2_H

#include "common/engine/effects/frameeffects.h"

class ERC;

class MotionBlurPS2 : public MotionBlur
{
public:
    virtual ~MotionBlurPS2() {}
    virtual void Draw(ERC*);
};

class BloomPS2 : public Bloom
{
public:
    virtual ~BloomPS2() {}
    virtual void Draw(ERC*);
};

class DepthOfFieldPS2 : public DepthOfField
{
public:
    virtual ~DepthOfFieldPS2() {}
    virtual void Draw(ERC*);
};

#endif
