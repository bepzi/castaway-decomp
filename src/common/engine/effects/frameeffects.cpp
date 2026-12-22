#include "common/engine/effects/frameeffects.h"
#include <math.h>

void FrameEffect::Enable(bool enable)
{
    if (enable || m_effectState != kNotRunning)
    {
        m_effectState = enable ? kFadingIn : kFadingOut;
        EffectStateChanged(m_effectState);
        m_elapsedTime = 0.0f;
    }
}

void FrameEffect::Update(float elapsedTime, ERC* rc)
{
    m_elapsedTime += elapsedTime;
    if (IsEffectRamping())
    {
        UpdateTargetParameters(m_elapsedTime);
    }
    if (IsEffectRunning())
    {
        Draw(rc);
    }
    UpdateEffectState();
}

bool FrameEffect::IsEffectRamping() const { return m_effectState == kFadingIn || m_effectState == kFadingOut; }

bool FrameEffect::IsEffectRunning() const { return m_effectState != kNotRunning; }

void FrameEffect::UpdateEffectState()
{
    if (m_effectState == kFadingIn && EffectIsFinishedFadingIn(m_elapsedTime))
    {
        m_effectState = kRunning;
        EffectStateChanged(kRunning);
    }
    else if (m_effectState == kFadingOut && EffectIsFinishedFadingOut(m_elapsedTime))
    {
        m_effectState = kNotRunning;
        EffectStateChanged(kNotRunning);
    }
}

static const float kInterpolationEpsilon = 0.001f;

namespace
{
    template <class T>
    T InterpolateLinear(const T& a, const T& b, float lo, float hi, float x);
    template <>
    float InterpolateLinear<float>(const float& a, const float& b, float lo, float hi, float x);
    template <>
    EVec3 InterpolateLinear<EVec3>(const EVec3& a, const EVec3& b, float lo, float hi, float x);
} // namespace

void MotionBlur::UpdateTargetParameters(float elapsedTime)
{
    if (GetEffectState() == kFadingIn)
    {
        m_currentSettings.m_colorOffset =
            InterpolateLinear(m_interpolationStartSettings.m_colorOffset, m_targetSettings.m_colorOffset, 0.0f,
                              m_fadeInTime, elapsedTime);
        m_currentSettings.m_previousFrameBlendAmount =
            InterpolateLinear(m_interpolationStartSettings.m_previousFrameBlendAmount,
                              m_targetSettings.m_previousFrameBlendAmount, 0.0f, m_fadeInTime, elapsedTime);
        m_currentSettings.m_downSampleLevel = m_targetSettings.m_downSampleLevel;
    }
    else if (GetEffectState() == kFadingOut)
    {
        m_currentSettings.m_colorOffset =
            InterpolateLinear(m_interpolationStartSettings.m_colorOffset, 0.0f, 0.0f, m_fadeOutTime, elapsedTime);
        m_currentSettings.m_previousFrameBlendAmount = InterpolateLinear(
            m_interpolationStartSettings.m_previousFrameBlendAmount, 0.0f, 0.0f, m_fadeOutTime, elapsedTime);
        m_currentSettings.m_downSampleLevel = 0;
    }
}

namespace
{
    template <>
    float InterpolateLinear<float>(const float& a, const float& b, float lo, float hi, float x)
    {
        if (fabsf(hi - lo) < kInterpolationEpsilon)
        {
            return b;
        }
        if (x > hi - kInterpolationEpsilon)
        {
            return b;
        }
        if (x < lo + kInterpolationEpsilon)
        {
            return a;
        }
        return a + (b - a) * (x - lo) / (hi - lo);
    }
} // namespace

void MotionBlur::EffectStateChanged(FrameEffect::EffectState state)
{
    if (state == kFadingIn || state == kFadingOut)
    {
        m_interpolationStartSettings = m_currentSettings;
    }
}

bool MotionBlur::EffectIsFinishedFadingIn(float elapsedTime) const { return elapsedTime >= m_fadeInTime; }

bool MotionBlur::EffectIsFinishedFadingOut(float elapsedTime) const { return elapsedTime >= m_fadeOutTime; }

static inline void CopyFrameBlend(float* pDst, const float* pSrc)
{
    for (int j = 0; j < BloomSettings::kNumBlendsPerFrame; j++)
    {
        pDst[j] = pSrc[j];
    }
}

void Bloom::UpdateTargetParameters(float elapsedTime)
{
    if (GetEffectState() == kFadingIn)
    {
        m_currentSettings.m_frameAmp = m_targetSettings.m_frameAmp;
        m_currentSettings.m_bloomThreshold =
            InterpolateLinear(m_interpolationStartSettings.m_bloomThreshold, m_targetSettings.m_bloomThreshold, 0.0f,
                              m_fadeInTime, elapsedTime);
        m_currentSettings.m_bloomAmp = m_targetSettings.m_bloomAmp;
        for (int i = 0; i < BloomSettings::kNumBloomFrames; i++)
        {
            CopyFrameBlend(m_currentSettings.m_bloomFrameBlends[i], m_targetSettings.m_bloomFrameBlends[i]);
        }
    }
    else if (GetEffectState() == kFadingOut)
    {
        m_currentSettings.m_bloomThreshold =
            InterpolateLinear(m_interpolationStartSettings.m_bloomThreshold, 1.0f, 0.0f, m_fadeOutTime, elapsedTime);
    }
}

void Bloom::EffectStateChanged(FrameEffect::EffectState state)
{
    if (state == kFadingIn || state == kFadingOut)
    {
        m_interpolationStartSettings = m_currentSettings;
    }
}

bool Bloom::EffectIsFinishedFadingIn(float elapsedTime) const { return elapsedTime >= m_fadeInTime; }

bool Bloom::EffectIsFinishedFadingOut(float elapsedTime) const { return elapsedTime >= m_fadeOutTime; }

void DepthOfField::UpdateTargetParameters(float elapsedTime)
{
    if (GetEffectState() == kFadingIn)
    {
        m_currentSettings.m_downSampleLevel = m_targetSettings.m_downSampleLevel;
        m_currentSettings.m_tint = InterpolateLinear(m_interpolationStartSettings.m_tint, m_targetSettings.m_tint, 0.0f,
                                                     m_fadeInTime, elapsedTime);
        m_currentSettings.m_blurFactor = InterpolateLinear(
            m_interpolationStartSettings.m_blurFactor, m_targetSettings.m_blurFactor, 0.0f, m_fadeInTime, elapsedTime);
    }
    else if (GetEffectState() == kFadingOut)
    {
        m_currentSettings.m_tint = InterpolateLinear(m_interpolationStartSettings.m_tint, EVec3(1.0f, 1.0f, 1.0f), 0.0f,
                                                     m_fadeOutTime, elapsedTime);
        m_currentSettings.m_blurFactor =
            InterpolateLinear(m_interpolationStartSettings.m_blurFactor, 0.0f, 0.0f, m_fadeOutTime, elapsedTime);
    }
}

namespace
{
    template <>
    EVec3 InterpolateLinear<EVec3>(const EVec3& a, const EVec3& b, float lo, float hi, float x)
    {
        if (fabsf(hi - lo) < kInterpolationEpsilon)
        {
            return b;
        }
        if (x > hi - kInterpolationEpsilon)
        {
            return b;
        }
        if (x < lo + kInterpolationEpsilon)
        {
            return a;
        }
        return a + (b - a) * (x - lo) / (hi - lo);
    }
} // namespace

void DepthOfField::EffectStateChanged(FrameEffect::EffectState state)
{
    if (state == kFadingIn || state == kFadingOut)
    {
        m_interpolationStartSettings = m_currentSettings;
    }
}

bool DepthOfField::EffectIsFinishedFadingIn(float elapsedTime) const { return elapsedTime >= m_fadeInTime; }

bool DepthOfField::EffectIsFinishedFadingOut(float elapsedTime) const { return elapsedTime >= m_fadeOutTime; }
