#include <stddef.h>
#include "common/base/core/e_rotdecomp1dof.h"
#include "common/base/core/erotdecomp1dofkeyframe.h"
#include "common/base/e_standard_macros.h"
#include <float.h>

inline float ERotDecomp1Dof::CalcAngleScale(float scale) { return scale * (1.0f / (float)((1 << m_nBitsAngle) - 1)); }

void ERotDecomp1Dof::Init(EBitArray* pData, int pos)
{
    m_pData = pData;
    int currentDataPos = pos;
    m_axis[0] = BitsToFloat(pData->GetBits(currentDataPos, kNumFloatBits));
    currentDataPos += kNumFloatBits;
    m_axis[1] = BitsToFloat(m_pData->GetBits(currentDataPos, kNumFloatBits));
    currentDataPos += kNumFloatBits;
    m_axis[2] = BitsToFloat(m_pData->GetBits(currentDataPos, kNumFloatBits));
    currentDataPos += kNumFloatBits;

    m_nKeyframes = m_pData->GetBits(currentDataPos, kNumKeyframeCountBits);
    currentDataPos += kNumKeyframeCountBits;
    m_nBitsDeltaTime = m_pData->GetBits(currentDataPos, kNumBitCountBits);
    currentDataPos += kNumBitCountBits;

    m_nBitsBias = m_pData->GetBits(currentDataPos, kNumBitCountBits);
    currentDataPos += kNumBitCountBits;
    if (m_nBitsBias)
    {
        m_biasScale = 1.0f / ((1 << (m_nBitsBias - 1)) - 1);
    }
    else
    {
        m_biasScale = 0.0f;
    }

    m_nBitsAngle = m_pData->GetBits(currentDataPos, kNumBitCountBits);
    if (m_nBitsAngle == 0)
    {
        m_nBitsAngle = kNumFloatBits;
    }
    currentDataPos += kNumBitCountBits;

    if (m_nBitsAngle != kNumFloatBits)
    {
        m_angleScale = CalcAngleScale(BitsToFloat(m_pData->GetBits(currentDataPos, kNumFloatBits)));
        currentDataPos += kNumFloatBits;
        m_angleOffset = BitsToFloat(m_pData->GetBits(currentDataPos, kNumFloatBits));
        currentDataPos += kNumFloatBits;
    }
    else
    {
        m_angleScale = 1.0f;
        m_angleOffset = 0.0f;
        currentDataPos += 2 * kNumFloatBits;
    }

    m_startDataPos = currentDataPos;
    m_nBitsKeyframe = m_nBitsDeltaTime + m_nBitsBias + m_nBitsAngle;

    m_nFrames = 0;
    for (int k = 0; k < m_nKeyframes; k++)
    {
        int delta = m_pData->GetBits(m_startDataPos + k * m_nBitsKeyframe, m_nBitsDeltaTime) + 1;
        m_nFrames += delta;
    }

    Reset();
}

void* ERotDecomp1Dof::operator new(size_t size) { return MainHeap()->MallocWrapper(size, 0); }

void ERotDecomp1Dof::operator delete(void* p) { MainHeap()->Free(p); }

int ERotDecomp1Dof::GetNumBits() const
{
    static const int kNumHeaderBits = kNumKeyframeCountBits + 3 * kNumBitCountBits + 5 * kNumFloatBits;
    return kNumHeaderBits + m_nKeyframes * m_nBitsKeyframe;
}

static inline void WrapAngle(float& a, float ref)
{
    while (a - ref > PI)
    {
        a -= TWO_PI;
    }
    while (a - ref < -PI)
    {
        a += TWO_PI;
    }
}

EQuat ERotDecomp1Dof::GetFrame(float frame)
{
    float u;
    float qn;
    float qnp1;
    float angle = 0.0f;

    if (!(frame >= 0.0f && frame <= (m_nFrames - 1)))
    {
        return EQuat(0.0f, 0.0f, 0.0f, 1.0f);
    }

    if (m_pData == NULL)
    {
        return EQuat(0.0f, 0.0f, 0.0f, 1.0f);
    }

    float fCurrentSplineStartFrame = m_currentSplineStartFrame;
    float fCurrentSplineEndFrame = m_currentSplineEndFrame;

    if (frame > fCurrentSplineEndFrame)
    {
        if (frame - fCurrentSplineEndFrame <= (m_nFrames - 1) - frame)
        {
            do
            {
                NextSegment(frame);
                fCurrentSplineEndFrame = m_currentSplineEndFrame;
            } while (frame > fCurrentSplineEndFrame);
            fCurrentSplineStartFrame = m_currentSplineStartFrame;
        }
        else
        {
            ResetEnd();
            fCurrentSplineStartFrame = m_currentSplineStartFrame;
            while (frame < fCurrentSplineStartFrame)
            {
                LastSegment(frame);
                fCurrentSplineStartFrame = m_currentSplineStartFrame;
            }
            fCurrentSplineEndFrame = m_currentSplineEndFrame;
        }
    }
    else if (frame < fCurrentSplineStartFrame)
    {
        if (fCurrentSplineStartFrame - frame <= frame)
        {
            do
            {
                LastSegment(frame);
                fCurrentSplineStartFrame = m_currentSplineStartFrame;
            } while (frame < fCurrentSplineStartFrame);
            fCurrentSplineEndFrame = m_currentSplineEndFrame;
        }
        else
        {
            Reset();
            fCurrentSplineEndFrame = m_currentSplineEndFrame;
            while (frame > fCurrentSplineEndFrame)
            {
                NextSegment(frame);
                fCurrentSplineEndFrame = m_currentSplineEndFrame;
            }
            fCurrentSplineStartFrame = m_currentSplineStartFrame;
        }
    }

    m_lastFrame = frame;
    u = (frame - fCurrentSplineStartFrame) / (fCurrentSplineEndFrame - fCurrentSplineStartFrame);

    qn = m_qn;
    qnp1 = m_qnp1;
    WrapAngle(qn, 0.0f);
    WrapAngle(qnp1, 0.0f);
    WrapAngle(qnp1, qn);

    float ref = qn;
    float bn = m_bn;
    float anp1 = m_anp1;
    if (EABS(bn - anp1) == PI)
    {
        bn = anp1;
    }
    WrapAngle(bn, ref);
    WrapAngle(anp1, qn);

    float u2 = u * u;
    float u3 = u2 * u;
    angle = qn * (2.0f * u3 - 3.0f * u2 + 1.0f) + bn * (u3 - 2.0f * u2 + u) + qnp1 * (-2.0f * u3 + 3.0f * u2) +
            anp1 * (u3 - u2);
    return EQuat(m_axis, angle);
}

void ERotDecomp1Dof::NextSegment(float)
{
    m_currentKeyframe++;
    m_currentSplineStartFrame = m_currentSplineEndFrame;
    int nextTimePos = m_startDataPos + (m_currentKeyframe + 1) * m_nBitsKeyframe;
    m_currentSplineEndFrame += m_pData->GetBits(nextTimePos, m_nBitsDeltaTime) + 1;
    int nextFrame = m_currentKeyframe + 1;
    m_bn = GetAngle(E_SPLINE_CONTROL_B, m_currentKeyframe);
    m_anp1 = GetAngle(E_SPLINE_CONTROL_A, nextFrame);
    m_qn = m_qnp1;
    m_qnp1 = GetAngleVal(nextFrame);
}

void ERotDecomp1Dof::LastSegment(float)
{
    m_currentKeyframe--;
    m_currentSplineEndFrame = m_currentSplineStartFrame;
    int lastTimePos = m_startDataPos + (m_currentKeyframe + 1) * m_nBitsKeyframe;
    m_currentSplineStartFrame -= m_pData->GetBits(lastTimePos, m_nBitsDeltaTime) + 1;
    int nextFrame = m_currentKeyframe + 1;
    m_bn = GetAngle(E_SPLINE_CONTROL_B, m_currentKeyframe);
    m_anp1 = GetAngle(E_SPLINE_CONTROL_A, nextFrame);
    m_qnp1 = m_qn;
    m_qn = GetAngleVal(m_currentKeyframe);
}

inline void ERotDecomp1Dof::SetCurrentKeyframe(int keyframe, int startFrame, float lastFrame)
{
    m_currentKeyframe = keyframe;
    m_currentSplineStartFrame = startFrame;
    m_lastFrame = lastFrame;
    int nextTimePos = m_startDataPos + (keyframe + 1) * m_nBitsKeyframe;
    m_currentSplineEndFrame = startFrame + m_pData->GetBits(nextTimePos, m_nBitsDeltaTime) + 1;
    ReadAllAngles();
}

void ERotDecomp1Dof::Reset() { SetCurrentKeyframe(0, 0, FLT_MAX); }

void ERotDecomp1Dof::ResetEnd()
{
    m_currentKeyframe = m_nKeyframes - 2;
    m_currentSplineEndFrame = m_nFrames - 1;
    int timePos = m_startDataPos + (m_currentKeyframe + 1) * m_nBitsKeyframe;
    m_lastFrame = -FLT_MAX;
    m_currentSplineStartFrame = m_currentSplineEndFrame - (m_pData->GetBits(timePos, m_nBitsDeltaTime) + 1);
    ReadAllAngles();
}

void ERotDecomp1Dof::ReadAllAngles()
{
    m_qn = GetAngleVal(m_currentKeyframe);
    m_bn = GetAngle(E_SPLINE_CONTROL_B, m_currentKeyframe);
    int nextFrame = m_currentKeyframe + 1;
    m_qnp1 = GetAngleVal(nextFrame);
    m_anp1 = GetAngle(E_SPLINE_CONTROL_A, nextFrame);
}

void ERotDecomp1Dof::GetKeyframes(ERotDecomp1DofKeyframe* pKeyframes)
{
    int startPos = m_startDataPos;
    int currentTime = -1;
    for (int i = 0; i < m_nKeyframes; i++)
    {
        ERotDecomp1DofKeyframe& out = pKeyframes[i];
        int currentPos = startPos;
        currentTime += m_pData->GetBits(currentPos, m_nBitsDeltaTime) + 1;
        out.time = currentTime;
        currentPos += m_nBitsDeltaTime;
        out.bias = m_biasScale * m_pData->GetSignedBits(currentPos, m_nBitsBias);
        currentPos += m_nBitsBias;
        out.angle = ReadAngle(currentPos);
        startPos += m_nBitsKeyframe;
    }
}

void ERotDecomp1Dof::GetKeyframe(int keyframe, ERotDecomp1DofKeyframe& out)
{
    int currentKeyframe = m_currentKeyframe;
    int currentTime = m_currentSplineStartFrame;
    int currentPos = m_startDataPos + currentKeyframe * m_nBitsKeyframe;

    while (currentKeyframe > keyframe)
    {
        int delta = m_pData->GetBits(currentPos, m_nBitsDeltaTime) + 1;
        currentTime -= delta;
        currentPos -= m_nBitsKeyframe;
        currentKeyframe--;
    }

    while (currentKeyframe < keyframe)
    {
        currentPos += m_nBitsKeyframe;
        int delta = m_pData->GetBits(currentPos, m_nBitsDeltaTime) + 1;
        currentTime += delta;
        currentKeyframe++;
    }

    out.time = currentTime;
    currentPos += m_nBitsDeltaTime;
    out.bias = m_biasScale * m_pData->GetSignedBits(currentPos, m_nBitsBias);
    currentPos += m_nBitsBias;
    out.angle = ReadAngle(currentPos);
}

static inline float ToFloat(int i) { return i; }

float ERotDecomp1Dof::GetAngle(int sel, int keyframe)
{
    ERotDecomp1DofKeyframe kn_1;
    ERotDecomp1DofKeyframe kn;
    ERotDecomp1DofKeyframe kn1;
    float qn_1;
    float qn1;
    float ret;

    GetKeyframe(keyframe, kn);
    float qn = kn.angle;

    if (keyframe == 0)
    {
        GetKeyframe(keyframe + 1, kn1);
        qn1 = kn1.angle;
        WrapAngle(qn1, qn);
        if (m_nKeyframes == 2)
        {
            ret = qn1 - qn;
        }
        else
        {
            float qNextAn = GetAngle(E_SPLINE_CONTROL_A, keyframe + 1);
            WrapAngle(qNextAn, qn);
            ret = 1.5f * (qn1 - qn) - 0.5f * qNextAn;
        }
    }
    else if (keyframe == m_nKeyframes - 1)
    {
        GetKeyframe(keyframe - 1, kn_1);
        qn_1 = kn_1.angle;
        WrapAngle(qn, qn_1);
        if (m_nKeyframes == 2)
        {
            ret = qn - qn_1;
        }
        else
        {
            float qLastBn = GetAngle(E_SPLINE_CONTROL_B, keyframe - 1);
            WrapAngle(qLastBn, qn_1);
            ret = 1.5f * (qn - qn_1) - 0.5f * qLastBn;
        }
    }
    else
    {
        GetKeyframe(keyframe - 1, kn_1);
        GetKeyframe(keyframe + 1, kn1);
        int d1 = kn.time - kn_1.time;
        int d2 = kn1.time - kn.time;

        qn_1 = kn_1.angle;
        qn1 = kn1.angle;
        WrapAngle(qn, qn_1);
        WrapAngle(qn1, qn_1);

        float adjust;
        if (sel == E_SPLINE_CONTROL_A)
        {
            adjust = ToFloat(d1);
        }
        else
        {
            adjust = ToFloat(d2);
        }
        adjust /= d1 + d2;
        ret = ((qn - qn_1) * (1.0f + kn.bias) + (qn1 - qn) * (1.0f - kn.bias)) * adjust;
    }
    return ret;
}
