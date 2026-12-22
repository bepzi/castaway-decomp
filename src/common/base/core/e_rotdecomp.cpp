#include <stddef.h>
#include "common/base/core/e_rotdecomp.h"
#include "common/base/core/e_math.h"
#include <float.h>

static const int kNumPoolRotDecomps = 1050;

unsigned char g_rbDecompPoolRotBuffer[kNumPoolRotDecomps * sizeof(ERotDecomp) + kPoolBufferAlign];
ProtectedAllocPool g_poolRotAnimDecompObjects(NULL,
                                              (void*)(((unsigned int)g_rbDecompPoolRotBuffer + kPoolBufferAlign - 1) &
                                                      ~(kPoolBufferAlign - 1)),
                                              sizeof(ERotDecomp),
                                              kNumPoolRotDecomps);

void ERotDecomp::Init(EBitArray* pData, int pos)
{
    m_pData = pData;
    m_nKeyframes = pData->GetBits(pos, 20);
    m_nBitsDeltaTime = m_pData->GetBits(pos + 20, 5);

    m_nBitsBias = m_pData->GetBits(pos + 25, 5);
    if (m_nBitsBias)
    {
        m_biasScale = 1.0f / ((1 << (m_nBitsBias - 1)) - 1);
    }
    else
    {
        m_biasScale = 0.0f;
    }

    int k = m_pData->GetBits(pos + 30, 5);
    m_nBitsQuat = k;
    if (m_nBitsQuat == 0)
    {
        m_nBitsQuat = kNumFloatBits;
    }
    m_quatScale = 1.0f / ((1 << (m_nBitsQuat - 1)) - 1);

    m_startDataPos = pos + 35;
    m_nBitsKeyframe = m_nBitsDeltaTime + m_nBitsBias + 2 + m_nBitsQuat * 3;

    m_nFrames = 0;
    for (k = 0; k < m_nKeyframes; k++)
    {
        m_nFrames += m_pData->GetBits(m_startDataPos + k * m_nBitsKeyframe, m_nBitsDeltaTime) + 1;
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
    EQuat q0;
    EQuat q1;
    EQuat q2;

    if (!m_qnContinuous && !m_qnp1Continuous)
    {
        qOut.Lerp(u, m_qn, m_qnp1).Normalize();
    }
    else
    {
        q0.Lerp(u, m_bn, m_anp1);
        q1.Lerp(u, m_qn, q0);
        q2.Lerp(u, q0, m_qnp1);
        qOut.Lerp(u, q1, q2).Normalize();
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
    int kf = m_currentKeyframe;
    GetQ(E_SPLINE_CONTROL_B, kf, m_bn);
    GetQ(E_SPLINE_CONTROL_A, kf + 1, m_anp1);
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
    int nextKeyframe = (m_currentKeyframe + 1 < m_nKeyframes - 1) ? m_currentKeyframe + 1 : m_nKeyframes - 1;
    m_qnp1 = ReadQ(nextKeyframe, m_qnp1Continuous);
    GetQ(E_SPLINE_CONTROL_A, nextKeyframe, m_anp1);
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
        q.x = m_quatScale * m_pData->GetSignedBits(dataPos, m_nBitsQuat);
        q.y = m_quatScale * m_pData->GetSignedBits(dataPos + m_nBitsQuat, m_nBitsQuat);
        q.z = m_quatScale * m_pData->GetSignedBits(dataPos + m_nBitsQuat * 2, m_nBitsQuat);
    }
    else
    {
        q.x = BitsToFloat(m_pData->GetBits(dataPos, kNumFloatBits));
        q.y = BitsToFloat(m_pData->GetBits(dataPos + m_nBitsQuat, kNumFloatBits));
        q.z = BitsToFloat(m_pData->GetBits(dataPos + m_nBitsQuat * 2, kNumFloatBits));
    }

    float w = 1.0f - (q.z * q.z + (q.x * q.x + q.y * q.y));
    bool bNegative = m_pData->GetBit(dataPos + m_nBitsQuat * 3);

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

    EQuat g1;
    EQuat g2;
    EQuat t;

    g1.Lerp(0.5f * -(1.0f + kn.bias), *qn, *qn_1).Normalize();
    g2.Lerp(0.5f * (1.0f - kn.bias), *qn, *qn1).Normalize();
    t.Lerp(0.5f, g1, g2).Normalize();
    qOut.Lerp(-2.0f * (f * adjust), *qn, t).Normalize();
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
