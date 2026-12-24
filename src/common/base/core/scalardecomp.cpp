#include <stddef.h>
#include "common/base/core/scalardecomp.h"
#include "common/base/core/scalarkeyframe.h"
#include <float.h>

inline float ScalarDecomp::CalcScale(float scale)
{ return (m_nBitsScalar == kNumFloatBits ? 1.0f : 1.0f / (float)((1 << m_nBitsScalar) - 1)) * scale; }

void ScalarDecomp::Init(EBitArray* pData, int pos)
{
    m_pData = pData;
    int currentDataPos = pos;
    m_fast = 0;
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

    m_nBitsScalar = m_pData->GetBits(currentDataPos, kNumBitCountBits);
    currentDataPos += kNumBitCountBits;
    if (m_nBitsScalar == 0)
    {
        m_nBitsScalar = kNumFloatBits;
    }
    m_scale = CalcScale(BitsToFloat(m_pData->GetBits(currentDataPos, kNumFloatBits)));
    currentDataPos += kNumFloatBits;
    m_offset = BitsToFloat(m_pData->GetBits(currentDataPos, kNumFloatBits));
    currentDataPos += kNumFloatBits;

    m_startDataPos = currentDataPos;
    m_nBitsKeyframe = m_nBitsDeltaTime + m_nBitsBias + m_nBitsScalar;

    m_nFrames = 0;
    for (int k = 0; k < m_nKeyframes; k++)
    {
        signed short delta = m_pData->GetBits(m_startDataPos + k * m_nBitsKeyframe, m_nBitsDeltaTime) + 1;
        m_nFrames += delta;
    }

    Reset();
}

void* ScalarDecomp::operator new(size_t size) { return MainHeap()->MallocWrapper(size, 0); }

void ScalarDecomp::operator delete(void* p) { MainHeap()->Free(p); }

int ScalarDecomp::GetNumBits() const
{
    static const int kNumHeaderBits = kNumKeyframeCountBits + 3 * kNumBitCountBits + 2 * kNumFloatBits;
    return kNumHeaderBits + m_nKeyframes * m_nBitsKeyframe;
}

float ScalarDecomp::GetFrame(float frame)
{
    if (!(frame >= 0.0f && frame <= (m_nFrames - 1)))
    {
        return 0.0f;
    }

    if (!m_pData)
    {
        return 0.0f;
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

    float vOut;
    if (m_fast)
    {
        // POTENTIAL RETAIL BUG: the weights are swapped
        vOut = u * m_vn + (1.0f - u) * m_vnp1;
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

void ScalarDecomp::NextSegment(float frame)
{
    m_currentKeyframe++;
    m_currentSplineStartFrame = m_currentSplineEndFrame;
    int nextTimePos = m_startDataPos + (m_currentKeyframe + 1) * m_nBitsKeyframe;
    m_currentSplineEndFrame += m_pData->GetBits(nextTimePos, m_nBitsDeltaTime) + 1;

    m_fast = frame - m_lastFrame >= (1.0f / 3.0f) * (m_currentSplineEndFrame - m_currentSplineStartFrame);
    int nextFrame = m_currentKeyframe + 1;
    if (!m_fast)
    {
        GetV(E_SPLINE_CONTROL_B, m_currentKeyframe, m_bn);
        GetV(E_SPLINE_CONTROL_A, nextFrame, m_anp1);
    }

    m_vn = m_vnp1;
    GetVPoint(nextFrame, m_vnp1);
}

void ScalarDecomp::LastSegment(float frame)
{
    m_currentKeyframe--;
    m_currentSplineEndFrame = m_currentSplineStartFrame;
    int lastTimePos = m_startDataPos + (m_currentKeyframe + 1) * m_nBitsKeyframe;
    m_currentSplineStartFrame -= m_pData->GetBits(lastTimePos, m_nBitsDeltaTime) + 1;

    m_fast = m_lastFrame - frame >= (1.0f / 3.0f) * (m_currentSplineEndFrame - m_currentSplineStartFrame);
    int nextFrame = m_currentKeyframe + 1;
    if (!m_fast)
    {
        GetV(E_SPLINE_CONTROL_B, m_currentKeyframe, m_bn);
        GetV(E_SPLINE_CONTROL_A, nextFrame, m_anp1);
    }

    m_vnp1 = m_vn;
    GetVPoint(m_currentKeyframe, m_vn);
}

inline void ScalarDecomp::SetCurrentKeyframe(int keyframe, int startFrame, float lastFrame)
{
    m_currentKeyframe = keyframe;
    m_currentSplineStartFrame = startFrame;
    m_lastFrame = lastFrame;
    int nextTimePos = m_startDataPos + (keyframe + 1) * m_nBitsKeyframe;
    m_currentSplineEndFrame = startFrame + m_pData->GetBits(nextTimePos, m_nBitsDeltaTime) + 1;
    ReadAllVs();
}

void ScalarDecomp::Reset() { SetCurrentKeyframe(0, 0, FLT_MAX); }

void ScalarDecomp::ResetEnd()
{
    m_currentKeyframe = m_nKeyframes - 2;
    m_currentSplineEndFrame = m_nFrames - 1;
    int timePos = m_startDataPos + (m_currentKeyframe + 1) * m_nBitsKeyframe;
    m_lastFrame = -FLT_MAX;
    m_currentSplineStartFrame = m_currentSplineEndFrame - (m_pData->GetBits(timePos, m_nBitsDeltaTime) + 1);
    ReadAllVs();
}

void ScalarDecomp::ReadAllVs()
{
    GetVPoint(m_currentKeyframe, m_vn);
    GetV(E_SPLINE_CONTROL_B, m_currentKeyframe, m_bn);
    int nextFrame = m_currentKeyframe + 1;
    GetV(E_SPLINE_CONTROL_A, nextFrame, m_anp1);
    GetVPoint(nextFrame, m_vnp1);
}

void ScalarDecomp::GetKeyframes(ScalarKeyframe* pKeyframes)
{
    int startPos = m_startDataPos;
    int currentTime = -1;
    for (int i = 0; i < m_nKeyframes; i++)
    {
        ScalarKeyframe& out = pKeyframes[i];
        int currentPos = startPos;
        currentTime += m_pData->GetBits(currentPos, m_nBitsDeltaTime) + 1;
        out.time = currentTime;
        currentPos += m_nBitsDeltaTime;
        out.bias = m_biasScale * m_pData->GetSignedBits(currentPos, m_nBitsBias);
        GetVal(currentPos + m_nBitsBias, out.v);
        startPos += m_nBitsKeyframe;
    }
}

void ScalarDecomp::GetKeyframe(int keyframe, ScalarKeyframe& out)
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
    GetVal(currentPos + m_nBitsBias, out.v);
}

void ScalarDecomp::GetVal(int pos, float& v)
{
    v = (m_nBitsScalar < kNumFloatBits ? (float)m_pData->GetBits(pos, m_nBitsScalar) :
                                         BitsToFloat(m_pData->GetBits(pos, kNumFloatBits))) *
            m_scale +
        m_offset;
}

void ScalarDecomp::GetVPoint(int keyframe, float& v)
{
    int pos = m_startDataPos + keyframe * m_nBitsKeyframe + m_nBitsDeltaTime + m_nBitsBias;
    GetVal(pos, v);
}

void ScalarDecomp::GetV(int sel, int keyframe, float& vOut)
{
    ScalarKeyframe kn_1;
    ScalarKeyframe kn;
    ScalarKeyframe kn1;
    GetKeyframe(keyframe, kn);
    float& vn = kn.v;

    if (keyframe == 0)
    {
        GetKeyframe(keyframe + 1, kn1);
        float& vn1 = kn1.v;
        if (m_nKeyframes == 2)
        {
            vOut = vn1 - vn;
        }
        else
        {
            float vNextAn;
            GetV(E_SPLINE_CONTROL_A, keyframe + 1, vNextAn);
            vOut = 1.5f * (vn1 - vn) - 0.5f * vNextAn;
        }
        return;
    }

    if (keyframe == m_nKeyframes - 1)
    {
        GetKeyframe(keyframe - 1, kn_1);
        float& vn_1 = kn_1.v;
        if (m_nKeyframes == 2)
        {
            vOut = vn - vn_1;
        }
        else
        {
            float vLastBn;
            GetV(E_SPLINE_CONTROL_B, keyframe - 1, vLastBn);
            vOut = 1.5f * (vn - vn_1) - 0.5f * vLastBn;
        }
        return;
    }

    GetKeyframe(keyframe - 1, kn_1);
    GetKeyframe(keyframe + 1, kn1);
    float& vn_1 = kn_1.v;
    float& vn1 = kn1.v;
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
#include "common/base/e_standard_heap.h"
#include "common/base/core/e_bitarray.h"
