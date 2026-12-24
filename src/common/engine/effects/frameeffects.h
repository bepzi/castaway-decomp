#ifndef COMMON_ENGINE_EFFECTS_FRAMEEFFECTS_H
#define COMMON_ENGINE_EFFECTS_FRAMEEFFECTS_H

#include "common/base/core/e_vec3.h"

class ERC;

class FrameEffect
{
public:
    enum EffectState
    {
        kNotRunning = 1,
        kFadingIn = 2,
        kRunning = 4,
        kFadingOut = 8
    };

public:
    FrameEffect() : m_fadeInTime(0.0f), m_fadeOutTime(0.0f), m_elapsedTime(-1.0f), m_effectState(kNotRunning) {}
    virtual ~FrameEffect() {}
    virtual void UpdateTargetParameters(float) = 0;
    virtual void Draw(ERC*) = 0;
    virtual void EffectStateChanged(FrameEffect::EffectState) = 0;
    virtual bool EffectIsFinishedFadingIn(float) const = 0;
    virtual bool EffectIsFinishedFadingOut(float) const = 0;
    void SetFadeInTime(float t) { m_fadeInTime = t; }
    void SetFadeOutTime(float t) { m_fadeOutTime = t; }
    FrameEffect::EffectState GetEffectState() const { return m_effectState; }
    void Enable(bool enable);
    void Update(float elapsedTime, ERC* rc);
    bool IsEffectRamping() const;
    bool IsEffectRunning() const;
    void UpdateEffectState();

protected:
    float m_fadeInTime;
    float m_fadeOutTime;

private:
    float m_elapsedTime;
    FrameEffect::EffectState m_effectState;
};

struct MotionBlurSettings
{
    MotionBlurSettings() : m_colorOffset(0.12f), m_previousFrameBlendAmount(0.7f), m_downSampleLevel(0) {}

    float m_colorOffset;
    float m_previousFrameBlendAmount;
    int m_downSampleLevel;
};

class MotionBlur : public FrameEffect
{
public:
    virtual ~MotionBlur() {}
    void SetTargetSettings(const MotionBlurSettings& settings) { m_targetSettings = settings; }
    virtual void UpdateTargetParameters(float elapsedTime);
    virtual void EffectStateChanged(FrameEffect::EffectState state);
    virtual bool EffectIsFinishedFadingIn(float elapsedTime) const;
    virtual bool EffectIsFinishedFadingOut(float elapsedTime) const;

protected:
    MotionBlurSettings m_targetSettings;
    MotionBlurSettings m_currentSettings;
    MotionBlurSettings m_interpolationStartSettings;
};

struct BloomSettings
{
    static const int kNumBloomFrames = 4;
    static const int kNumBlendsPerFrame = 2;

    BloomSettings()
    {
        for (int i = 0; i < kNumBloomFrames; i++)
        {
            m_bloomFrameBlends[i][0] = 0.5f;
            m_bloomFrameBlends[i][1] = 1.0f;
        }
        m_frameAmp = 1.0f;
        m_bloomThreshold = 0.9f;
        m_bloomAmp = 0.7f;
    }

    float m_frameAmp;
    float m_bloomThreshold;
    float m_bloomAmp;
    float m_bloomFrameBlends[kNumBloomFrames][kNumBlendsPerFrame];
};

class Bloom : public FrameEffect
{
public:
    virtual ~Bloom() {}
    void SetTargetSettings(const BloomSettings& settings) { m_targetSettings = settings; }
    virtual void UpdateTargetParameters(float elapsedTime);
    virtual void EffectStateChanged(FrameEffect::EffectState state);
    virtual bool EffectIsFinishedFadingIn(float elapsedTime) const;
    virtual bool EffectIsFinishedFadingOut(float elapsedTime) const;

protected:
    BloomSettings m_targetSettings;
    BloomSettings m_currentSettings;
    BloomSettings m_interpolationStartSettings;
};

struct DepthOfFieldSettings
{
    DepthOfFieldSettings() : m_downSampleLevel(0), m_tint(0.7f, 0.7f, 0.7f), m_blurFactor(1.0f) {}

    int m_downSampleLevel;
    EVec3 m_tint;
    float m_blurFactor;
};

class DepthOfField : public FrameEffect
{
public:
    virtual ~DepthOfField() {}
    void SetTargetSettings(const DepthOfFieldSettings& settings) { m_targetSettings = settings; }
    virtual void UpdateTargetParameters(float elapsedTime);
    virtual void EffectStateChanged(FrameEffect::EffectState state);
    virtual bool EffectIsFinishedFadingIn(float elapsedTime) const;
    virtual bool EffectIsFinishedFadingOut(float elapsedTime) const;

protected:
    DepthOfFieldSettings m_targetSettings;
    DepthOfFieldSettings m_currentSettings;
    DepthOfFieldSettings m_interpolationStartSettings;
};

#endif
