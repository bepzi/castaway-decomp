#include <stddef.h>
#include "common/base/core/e_vec3decomp.h"
#include "common/base/core/evec3keyframe.h"
#include <float.h>

void EVec3Decomp::Init(EBitArray* pData, int pos)
{
    m_pData = pData;
    int currentDataPos = pos;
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

    m_nBitsVec = m_pData->GetBits(currentDataPos, kNumBitCountBits);
    if (m_nBitsVec == 0)
    {
        m_nBitsVec = kNumFloatBits;
    }
    currentDataPos += kNumBitCountBits;

    float vecScale;
    if (!(m_nBitsVec == kNumFloatBits))
    {
        vecScale = 1.0f / ((1 << m_nBitsVec) - 1);
    }
    else
    {
        vecScale = 1.0f;
    }

    for (int i = 0; i < 3; i++)
    {
        float& s = m_vScale[i];
        s = vecScale * BitsToFloat(m_pData->GetBits(currentDataPos, kNumFloatBits));
        currentDataPos += kNumFloatBits;
        m_vOffset[i] = BitsToFloat(m_pData->GetBits(currentDataPos, kNumFloatBits));
        currentDataPos += kNumFloatBits;
    }

    m_startDataPos = currentDataPos;
    m_nBitsKeyframe = m_nBitsDeltaTime + m_nBitsBias + 1 + m_nBitsVec * 3;

    m_nFrames = 0;
    for (int k = 0; k < m_nKeyframes; k++)
    {
        int delta = m_pData->GetBits(m_startDataPos + k * m_nBitsKeyframe, m_nBitsDeltaTime) + 1;
        m_nFrames += delta;
    }

    Reset();
}

void* EVec3Decomp::operator new(size_t size) { return MainHeap()->MallocWrapper(size, 0); }

void EVec3Decomp::operator delete(void* p) { MainHeap()->Free(p); }

int EVec3Decomp::GetNumBits() const
{
    static const int kNumHeaderBits = kNumKeyframeCountBits + 3 * kNumBitCountBits + 6 * kNumFloatBits;
    return kNumHeaderBits + m_nKeyframes * m_nBitsKeyframe;
}

EVec3 EVec3Decomp::GetFrame(float frame)
{
    if (!(frame >= 0.0f && frame <= (m_nFrames - 1)))
    {
        return EVec3(0.0f, 0.0f, 0.0f);
    }

    if (!m_pData)
    {
        return EVec3(0.0f, 0.0f, 0.0f);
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

    float u = (frame - fCurrentSplineStartFrame) / (fCurrentSplineEndFrame - fCurrentSplineStartFrame);
    m_lastFrame = frame;

    EVec3 vOut;
    if (!m_vnContinuous && !m_vnp1Continuous)
    {
        vOut.Lerp(u, m_vn, m_vnp1);
    }
    else
    {
        float u2 = u * u;
        float u3 = u2 * u;
        vOut = m_vn * (1.0f + (2.0f * u3 - 3.0f * u2)) + m_bn * (u3 - 2.0f * u2 + u) +
               m_vnp1 * (-2.0f * u3 + 3.0f * u2) + m_anp1 * (u3 - u2);
    }

    return vOut;
}

void EVec3Decomp::NextSegment(float)
{
    m_currentKeyframe++;
    m_currentSplineStartFrame = m_currentSplineEndFrame;
    int nextTimePos = m_startDataPos + (m_currentKeyframe + 1) * m_nBitsKeyframe;
    m_currentSplineEndFrame += m_pData->GetBits(nextTimePos, m_nBitsDeltaTime) + 1;
    int nextFrame = m_currentKeyframe + 1;
    GetV(E_SPLINE_CONTROL_B, m_currentKeyframe, m_bn);
    GetV(E_SPLINE_CONTROL_A, nextFrame, m_anp1);
    m_vn = m_vnp1;
    m_vnContinuous = m_vnp1Continuous;
    GetVPoint(nextFrame, m_vnp1, m_vnp1Continuous);
}

void EVec3Decomp::LastSegment(float)
{
    m_currentKeyframe--;
    m_currentSplineEndFrame = m_currentSplineStartFrame;
    int lastTimePos = m_startDataPos + (m_currentKeyframe + 1) * m_nBitsKeyframe;
    m_currentSplineStartFrame -= m_pData->GetBits(lastTimePos, m_nBitsDeltaTime) + 1;
    int nextFrame = m_currentKeyframe + 1;
    GetV(E_SPLINE_CONTROL_B, m_currentKeyframe, m_bn);
    GetV(E_SPLINE_CONTROL_A, nextFrame, m_anp1);
    m_vnp1 = m_vn;
    m_vnp1Continuous = m_vnContinuous;
    GetVPoint(m_currentKeyframe, m_vn, m_vnContinuous);
}

inline void EVec3Decomp::SetCurrentKeyframe(int keyframe, int startFrame, float lastFrame)
{
    m_currentKeyframe = keyframe;
    m_currentSplineStartFrame = startFrame;
    m_lastFrame = lastFrame;
    int nextTimePos = m_startDataPos + (keyframe + 1) * m_nBitsKeyframe;
    m_currentSplineEndFrame = startFrame + m_pData->GetBits(nextTimePos, m_nBitsDeltaTime) + 1;
    ReadAllVs();
}

void EVec3Decomp::Reset() { SetCurrentKeyframe(0, 0, FLT_MAX); }

void EVec3Decomp::ResetEnd()
{
    m_currentKeyframe = m_nKeyframes - 2;
    m_currentSplineEndFrame = m_nFrames - 1;
    int timePos = m_startDataPos + (m_currentKeyframe + 1) * m_nBitsKeyframe;
    m_lastFrame = -FLT_MAX;
    m_currentSplineStartFrame = m_currentSplineEndFrame - (m_pData->GetBits(timePos, m_nBitsDeltaTime) + 1);
    ReadAllVs();
}

void EVec3Decomp::ReadAllVs()
{
    GetVPoint(m_currentKeyframe, m_vn, m_vnContinuous);
    GetV(E_SPLINE_CONTROL_B, m_currentKeyframe, m_bn);
    int nextFrame = m_currentKeyframe + 1;
    GetV(E_SPLINE_CONTROL_A, nextFrame, m_anp1);
    GetVPoint(nextFrame, m_vnp1, m_vnp1Continuous);
}

void EVec3Decomp::GetKeyframes(EVec3Keyframe* pKeyframes)
{
    int startPos = m_startDataPos;
    int currentTime = -1;
    for (int i = 0; i < m_nKeyframes; i++)
    {
        EVec3Keyframe& out = pKeyframes[i];
        int currentPos = startPos;
        currentTime += m_pData->GetBits(currentPos, m_nBitsDeltaTime) + 1;
        out.time = currentTime;
        currentPos += m_nBitsDeltaTime;
        out.bias = m_biasScale * m_pData->GetSignedBits(currentPos, m_nBitsBias);
        currentPos += m_nBitsBias;
        out.c1continuous = m_pData->GetBit(currentPos);
        GetVecVal(currentPos + 1, out.v);
        startPos += m_nBitsKeyframe;
    }
}

void EVec3Decomp::GetKeyframe(int keyframe, EVec3Keyframe& out)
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
    out.c1continuous = m_pData->GetBits(currentPos, 1) == 1;
    GetVecVal(currentPos + 1, out.v);
}

void EVec3Decomp::GetVecVal(int pos, EVec3& v)
{
    float streamTrans;
    for (int i = 0; i < 3; i++)
    {
        if (m_nBitsVec < kNumFloatBits)
        {
            streamTrans = m_pData->GetBits(pos, m_nBitsVec);
        }
        else
        {
            streamTrans = BitsToFloat(m_pData->GetBits(pos, kNumFloatBits));
        }
        pos += m_nBitsVec;
        v[i] = streamTrans * m_vScale[i] + m_vOffset[i];
    }
}

void EVec3Decomp::GetVPoint(int keyframe, EVec3& v, bool& continuous)
{
    int pos = m_startDataPos + keyframe * m_nBitsKeyframe + m_nBitsDeltaTime + m_nBitsBias;
    continuous = m_pData->GetBit(pos);
    GetVecVal(pos + 1, v);
}

void EVec3Decomp::GetV(int sel, int keyframe, EVec3& vOut)
{
    EVec3Keyframe kn_1;
    EVec3Keyframe kn;
    EVec3Keyframe kn1;
    GetKeyframe(keyframe, kn);
    EVec3& vn = kn.v;

    if (keyframe == 0)
    {
        GetKeyframe(keyframe + 1, kn1);
        EVec3& vn1 = kn1.v;
        if (m_nKeyframes == 2)
        {
            vOut = vn1 - vn;
        }
        else
        {
            EVec3 vNextAn;
            GetV(E_SPLINE_CONTROL_A, keyframe + 1, vNextAn);
            vOut = (vn1 - vn) * 1.5f - vNextAn * 0.5f;
        }
        return;
    }

    if (keyframe == m_nKeyframes - 1)
    {
        GetKeyframe(keyframe - 1, kn_1);
        EVec3& vn_1 = kn_1.v;
        if (m_nKeyframes == 2)
        {
            vOut = vn - vn_1;
        }
        else
        {
            EVec3 vLastBn;
            GetV(E_SPLINE_CONTROL_B, keyframe - 1, vLastBn);
            vOut = (vn - vn_1) * 1.5f - vLastBn * 0.5f;
        }
        return;
    }

    GetKeyframe(keyframe - 1, kn_1);
    GetKeyframe(keyframe + 1, kn1);
    EVec3& vn_1 = kn_1.v;
    EVec3& vn1 = kn1.v;
    int d1 = kn.time - kn_1.time;
    int d2 = kn1.time - kn.time;

    float adjust;
    if (sel == E_SPLINE_CONTROL_A)
    {
        adjust = d1;
    }
    else
    {
        adjust = d2;
    }
    adjust /= d1 + d2;

    vOut = ((vn - vn_1) * (1.0f + kn.bias) + (vn1 - vn) * (1.0f - kn.bias)) * adjust;
}
