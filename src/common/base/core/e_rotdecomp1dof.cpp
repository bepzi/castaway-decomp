#include <stddef.h>
#include "common/base/core/e_rotdecomp1dof.h"
#include "common/base/core/erotdecomp1dofkeyframe.h"
#include "common/base/e_standard_macros.h"
#include <float.h>

inline float ERotDecomp1Dof::CalcAngleScale(float scale) { return scale * (1.0f / (float)((1 << m_nBitsAngle) - 1)); }

void ERotDecomp1Dof::Init(EBitArray* pData, int pos)
{
    m_pData = pData;
    m_axis.x = BitsToFloat(pData->GetBits(pos, kNumFloatBits));
    m_axis.y = BitsToFloat(m_pData->GetBits(pos + 32, kNumFloatBits));
    m_axis.z = BitsToFloat(m_pData->GetBits(pos + 64, kNumFloatBits));

    m_nKeyframes = m_pData->GetBits(pos + 96, 20);
    m_nBitsDeltaTime = m_pData->GetBits(pos + 116, 5);

    m_nBitsBias = m_pData->GetBits(pos + 121, 5);
    if (m_nBitsBias)
    {
        m_biasScale = 1.0f / ((1 << (m_nBitsBias - 1)) - 1);
    }
    else
    {
        m_biasScale = 0.0f;
    }

    int currentDataPos;
    int k = m_pData->GetBits(pos + 126, 5);
    m_nBitsAngle = k;
    if (m_nBitsAngle == 0)
    {
        m_nBitsAngle = kNumFloatBits;
    }

    if (m_nBitsAngle != kNumFloatBits)
    {
        m_angleScale = CalcAngleScale(BitsToFloat(m_pData->GetBits(pos + 131, kNumFloatBits)));
        m_angleOffset = BitsToFloat(m_pData->GetBits(pos + 163, kNumFloatBits));
        currentDataPos = pos + 195;
    }
    else
    {
        m_angleScale = 1.0f;
        m_angleOffset = 0.0f;
        currentDataPos = pos + 195;
    }

    m_startDataPos = currentDataPos;
    m_nBitsKeyframe = m_nBitsDeltaTime + m_nBitsBias + m_nBitsAngle;

    m_nFrames = 0;
    for (k = 0; k < m_nKeyframes; k++)
    {
        m_nFrames += m_pData->GetBits(m_startDataPos + k * m_nBitsKeyframe, m_nBitsDeltaTime) + 1;
    }

    Reset();
}

void* ERotDecomp1Dof::operator new(size_t size) { return MainHeap()->MallocWrapper(size, 0); }

void ERotDecomp1Dof::operator delete(void* p) { MainHeap()->Free(p); }

static inline void WrapAngle(float& a, float ref)
{
    while (a - ref > PI)
        a -= TWO_PI;
    while (a - ref < -PI)
        a += TWO_PI;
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

    float bn = m_bn;
    float anp1 = m_anp1;
    if (EABS(bn - anp1) == PI)
    {
        bn = anp1;
    }
    WrapAngle(bn, qn);
    WrapAngle(anp1, qn);

    float u2 = u * u;
    float u3 = u2 * u;
    angle = anp1 * (u3 - u2) +
            (qnp1 * (-2.0f * u3 + 3.0f * u2) + (qn * (1.0f + (2.0f * u3 - 3.0f * u2)) + bn * (u + (u3 - 2.0f * u2))));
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
    int kf = m_currentKeyframe;
    m_bn = GetAngle(E_SPLINE_CONTROL_B, kf);
    m_anp1 = GetAngle(E_SPLINE_CONTROL_A, kf + 1);
    m_qnp1 = m_qn;
    m_qn = GetAngleVal(m_currentKeyframe);
}

void ERotDecomp1Dof::Reset()
{
    m_currentKeyframe = 0;
    m_currentSplineStartFrame = 0;
    m_lastFrame = FLT_MAX;
    m_currentSplineEndFrame = m_pData->GetBits(m_startDataPos + m_nBitsKeyframe, m_nBitsDeltaTime) + 1;
    ReadAllAngles();
}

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

void ERotDecomp1Dof::GetKeyframe(int keyframe, ERotDecomp1DofKeyframe& out)
{
    int currentKeyframe = m_currentKeyframe;
    int currentTime = m_currentSplineStartFrame;
    int currentPos = m_startDataPos + currentKeyframe * m_nBitsKeyframe;

    while (currentKeyframe > keyframe)
    {
        currentTime -= m_pData->GetBits(currentPos, m_nBitsDeltaTime) + 1;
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
    float adjust;

    GetKeyframe(keyframe, kn);
    float qn = kn.angle;

    if (keyframe == 0)
    {
        GetKeyframe(keyframe + 1, kn1);
        qn1 = kn1.angle;
        WrapAngle(qn1, qn);
        ret = qn1 - qn;
        if (m_nKeyframes == 2)
        {
            return ret;
        }

        float qNextAn = GetAngle(E_SPLINE_CONTROL_A, keyframe + 1);
        WrapAngle(qNextAn, qn);
        return 1.5f * (qn1 - qn) - 0.5f * qNextAn;
    }

    if (keyframe == m_nKeyframes - 1)
    {
        GetKeyframe(keyframe - 1, kn_1);
        qn_1 = kn_1.angle;
        WrapAngle(qn, qn_1);
        ret = qn - qn_1;
        if (m_nKeyframes == 2)
        {
            return ret;
        }

        float qLastBn = GetAngle(E_SPLINE_CONTROL_B, keyframe - 1);
        WrapAngle(qLastBn, qn_1);
        return 1.5f * (qn - qn_1) - 0.5f * qLastBn;
    }

    GetKeyframe(keyframe - 1, kn_1);
    GetKeyframe(keyframe + 1, kn1);
    int d1 = kn.time - kn_1.time;
    int d2 = kn1.time - kn.time;

    qn_1 = kn_1.angle;
    qn1 = kn1.angle;
    WrapAngle(qn, qn_1);
    WrapAngle(qn1, qn_1);

    if (sel == E_SPLINE_CONTROL_A)
    {
        adjust = ToFloat(d1);
    }
    else
    {
        adjust = ToFloat(d2);
    }

    float f = d1 + d2;
    adjust /= f;
    return adjust * ((1.0f + kn.bias) * (qn - qn_1) + (1.0f - kn.bias) * (qn1 - qn));
}
