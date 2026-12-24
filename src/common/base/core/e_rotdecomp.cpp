#include <stddef.h>
#include "common/base/core/e_rotdecomp.h"
#include "common/base/core/e_math.h"
#if defined(EA_PLATFORM_PS2)
#include "common/base/ps2/e_ps2quat.h"
#endif
#include <float.h>

static const int kNumPoolRotDecomps = 1050;

unsigned char g_rbDecompPoolRotBuffer[kNumPoolRotDecomps * sizeof(ERotDecomp) + kPoolBufferAlign];
ProtectedAllocPool g_poolRotAnimDecompObjects("RotAnimDeComp",
                                              (void*)(((unsigned int)g_rbDecompPoolRotBuffer + kPoolBufferAlign - 1) &
                                                      ~(kPoolBufferAlign - 1)),
                                              sizeof(ERotDecomp),
                                              kNumPoolRotDecomps);

void ERotDecomp::Init(EBitArray* pData, int pos)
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

    m_nBitsQuat = m_pData->GetBits(currentDataPos, kNumBitCountBits);
    if (m_nBitsQuat == 0)
    {
        m_nBitsQuat = kNumFloatBits;
    }
    currentDataPos += kNumBitCountBits;
    m_quatScale = 1.0f / ((1 << (m_nBitsQuat - 1)) - 1);

    m_startDataPos = currentDataPos;
    m_nBitsKeyframe = m_nBitsDeltaTime + 1 + m_nBitsBias + m_nBitsQuat * 3 + 1;

    m_nFrames = 0;
    for (int k = 0; k < m_nKeyframes; k++)
    {
        int delta = m_pData->GetBits(m_startDataPos + k * m_nBitsKeyframe, m_nBitsDeltaTime) + 1;
        m_nFrames += delta;
    }

    Reset();
}

void* ERotDecomp::operator new(size_t size)
{
    if (size == sizeof(ERotDecomp))
    {
        void* p = g_poolRotAnimDecompObjects.Alloc();
        if (p)
        {
            return p;
        }
    }
    return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
}

void ERotDecomp::operator delete(void* p)
{
    if (g_poolRotAnimDecompObjects.BlockIsInPool(p))
    {
        g_poolRotAnimDecompObjects.Free(p);
    }
    else
    {
        MainHeap()->Free(p);
    }
}

EQuat ERotDecomp::GetFrame(float frame)
{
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
    float u = (frame - fCurrentSplineStartFrame) / (fCurrentSplineEndFrame - fCurrentSplineStartFrame);

    EQuat qOut;

    if (!m_qnContinuous && !m_qnp1Continuous)
    {
        qOut.Lerp(u, m_qn, m_qnp1).Normalize();
    }
    else
    {
#if defined(EA_PLATFORM_PS2)
        VU0CubicNlerp(qOut, m_qn, m_bn, m_anp1, m_qnp1, u);
#else
        EQuat q0;
        EQuat q1;
        EQuat q2;
        q0.Lerp(u, m_bn, m_anp1);
        q1.Lerp(u, m_qn, q0);
        q2.Lerp(u, q0, m_qnp1);
        qOut.Lerp(u, q1, q2).Normalize();
#endif
    }

    return qOut;
}

void ERotDecomp::NextSegment(float)
{
    m_currentKeyframe++;
    m_currentSplineStartFrame = m_currentSplineEndFrame;
    int nextTimePos = m_startDataPos + (m_currentKeyframe + 1) * m_nBitsKeyframe;
    m_currentSplineEndFrame += m_pData->GetBits(nextTimePos, m_nBitsDeltaTime) + 1;
    int nextKeyframe = (m_nKeyframes - 1 < m_currentKeyframe + 1) ? m_nKeyframes - 1 : m_currentKeyframe + 1;
    GetQ(E_SPLINE_CONTROL_B, m_currentKeyframe, m_bn);
    GetQ(E_SPLINE_CONTROL_A, nextKeyframe, m_anp1);
    m_qn = m_qnp1;
    m_qnContinuous = m_qnp1Continuous;
    m_qnp1 = ReadQ(nextKeyframe, m_qnp1Continuous);
}

void ERotDecomp::LastSegment(float)
{
    m_currentKeyframe--;
    m_currentSplineEndFrame = m_currentSplineStartFrame;
    int lastTimePos = m_startDataPos + (m_currentKeyframe + 1) * m_nBitsKeyframe;
    m_currentSplineStartFrame -= m_pData->GetBits(lastTimePos, m_nBitsDeltaTime) + 1;
    int nextKeyframe = m_currentKeyframe + 1;
    GetQ(E_SPLINE_CONTROL_B, m_currentKeyframe, m_bn);
    GetQ(E_SPLINE_CONTROL_A, nextKeyframe, m_anp1);
    m_qnp1 = m_qn;
    m_qnp1Continuous = m_qnContinuous;
    m_qn = ReadQ(m_currentKeyframe, m_qnContinuous);
}

void ERotDecomp::Reset()
{
    m_currentKeyframe = 0;
    m_currentSplineStartFrame = 0;
    m_lastFrame = FLT_MAX;
    m_indexLastKeyFrame = -1;

    int nextTimePos = m_startDataPos + m_nBitsKeyframe;
    m_currentSplineEndFrame = m_pData->GetBits(nextTimePos, m_nBitsDeltaTime) + 1;

    for (int i = 0; i < kNumCachedKeyFrames; i++)
    {
        m_CachedKeyFrames[i].m_Index = -1;
    }
    m_LastCacheInsertPosition = -1;

    ReadAllQs();
}

void ERotDecomp::ResetEnd()
{
    m_currentKeyframe = m_nKeyframes - 2;
    m_currentSplineEndFrame = m_nFrames - 1;
    int timePos = m_startDataPos + (m_currentKeyframe + 1) * m_nBitsKeyframe;
    m_lastFrame = -FLT_MAX;
    m_currentSplineStartFrame = m_currentSplineEndFrame - (m_pData->GetBits(timePos, m_nBitsDeltaTime) + 1);
    ReadAllQs();
}

void ERotDecomp::ReadAllQs()
{
    m_qn = ReadQ(m_currentKeyframe, m_qnContinuous);
    GetQ(E_SPLINE_CONTROL_B, m_currentKeyframe, m_bn);
    int nextKeyframe;
    if (m_currentKeyframe + 1 < m_nKeyframes - 1)
    {
        nextKeyframe = m_currentKeyframe + 1;
    }
    else
    {
        nextKeyframe = m_nKeyframes - 1;
    }
    m_qnp1 = ReadQ(nextKeyframe, m_qnp1Continuous);
    GetQ(E_SPLINE_CONTROL_A, nextKeyframe, m_anp1);
}

void ERotDecomp::GetKeyframes(ERotKeyframe* pKeyframes)
{
    int startPos = m_startDataPos;
    int currentTime = -1;
    for (int i = 0; i < m_nKeyframes; i++)
    {
        ERotKeyframe& out = pKeyframes[i];
        int currentPos = startPos;
        currentTime += m_pData->GetBits(currentPos, m_nBitsDeltaTime) + 1;
        out.time = currentTime;
        currentPos += m_nBitsDeltaTime;
        out.bias = m_biasScale * m_pData->GetSignedBits(currentPos, m_nBitsBias);
        currentPos += m_nBitsBias;
        out.c1continuous = m_pData->GetBit(currentPos);
        GetQuatVal(currentPos + 1, out.q);
        startPos += m_nBitsKeyframe;
    }
}

void ERotDecomp::GetKeyframe(int keyframe, ERotKeyframe& out)
{
    ERotKeyframe* pKeyFrame = GetCachedKeyFrame(keyframe);
    if (!pKeyFrame)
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
        GetQuatVal(currentPos + 1, out.q);
        CacheKeyFrame(out, currentKeyframe);
    }
    else
    {
        out = *pKeyFrame;
    }
}

void ERotDecomp::GetQuatVal(int dataPos, EQuat& q)
{
    if (m_nBitsQuat != kNumFloatBits)
    {
        q[0] = m_quatScale * m_pData->GetSignedBits(dataPos, m_nBitsQuat);
        q[1] = m_quatScale * m_pData->GetSignedBits(dataPos + m_nBitsQuat, m_nBitsQuat);
        q[2] = m_quatScale * m_pData->GetSignedBits(m_nBitsQuat * 2 + dataPos, m_nBitsQuat);
    }
    else
    {
        q[0] = BitsToFloat(m_pData->GetBits(dataPos, kNumFloatBits));
        q[1] = BitsToFloat(m_pData->GetBits(dataPos + m_nBitsQuat, kNumFloatBits));
        q[2] = BitsToFloat(m_pData->GetBits(m_nBitsQuat * 2 + dataPos, kNumFloatBits));
    }

    float w = 1.0f - (q.x * q.x + q.y * q.y + q.z * q.z);
    dataPos += m_nBitsQuat * 3;
    bool bNegative = m_pData->GetBit(dataPos);

    if (w > 0.0f)
    {
        q.w = fastsqrtf(w);
        if (bNegative)
        {
            q.w = -q.w;
        }
    }
    else
    {
        q.w = 0.0f;
    }
}

void ERotDecomp::GetQ(int sel, int keyframe, EQuat& qOut)
{
    ERotKeyframe kn_1;
    ERotKeyframe kn;
    ERotKeyframe kn1;
    EQuat* qn_1;
    EQuat* qn1;

    GetKeyframe(keyframe, kn);
    EQuat* qn = &kn.q;

    if (keyframe == 0)
    {
        GetKeyframe(keyframe + 1, kn1);
        qn1 = &kn1.q;
        qOut.Lerp(0.5f * (1.0f + kn.bias), *qn, *qn1).Normalize();
        return;
    }

    if (keyframe == m_nKeyframes - 1)
    {
        GetKeyframe(keyframe - 1, kn_1);
        qn_1 = &kn_1.q;
        qOut.Lerp(0.5f * (1.0f - kn.bias), *qn, *qn_1).Normalize();
        return;
    }

    GetKeyframe(keyframe - 1, kn_1);
    GetKeyframe(keyframe + 1, kn1);
    qn_1 = &kn_1.q;
    qn1 = &kn1.q;

    int d1 = kn.time - kn_1.time;
    int d2 = kn1.time - kn.time;

    float f;
    float adjust;
    if (sel == E_SPLINE_CONTROL_A)
    {
        f = 1.0f;
        adjust = d1;
    }
    else
    {
        f = -1.0f;
        adjust = d2;
    }
    adjust /= d1 + d2;

#if defined(EA_PLATFORM_PS2)
    VU0DoubleNlerp(qOut, *qn, *qn_1, *qn1, 0.5f * -(1.0f + kn.bias), 0.5f * (1.0f - kn.bias), 0.5f,
                   -2.0f * (f * adjust));
#else
    EQuat g1;
    EQuat g2;
    EQuat t;

    g1.Lerp(0.5f * -(1.0f + kn.bias), *qn, *qn_1).Normalize();
    g2.Lerp(0.5f * (1.0f - kn.bias), *qn, *qn1).Normalize();
    t.Lerp(0.5f, g1, g2).Normalize();
    qOut.Lerp(-2.0f * (f * adjust), *qn, t).Normalize();
#endif
}

int ERotDecomp::GetNumBits() const
{
    static const int kNumHeaderBits = kNumKeyframeCountBits + 3 * kNumBitCountBits;
    return kNumHeaderBits + m_nKeyframes * m_nBitsKeyframe;
}

ERotKeyframe* ERotDecomp::GetCachedKeyFrame(int index)
{
    for (int i = 0; i < kNumCachedKeyFrames; i++)
    {
        if (m_CachedKeyFrames[i].m_Index == index)
        {
            return &m_CachedKeyFrames[i].m_KeyFrame;
        }
    }
    return NULL;
}

void ERotDecomp::CacheKeyFrame(const ERotKeyframe& keyFrame, int index)
{
    if (!GetCachedKeyFrame(index))
    {
        m_LastCacheInsertPosition = (m_LastCacheInsertPosition + 1) % kNumCachedKeyFrames;
        m_CachedKeyFrames[m_LastCacheInsertPosition].m_Index = index;
        m_CachedKeyFrames[m_LastCacheInsertPosition].m_KeyFrame = keyFrame;
    }
}
