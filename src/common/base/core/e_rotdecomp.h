#ifndef COMMON_BASE_CORE_E_ROTDECOMP_H
#define COMMON_BASE_CORE_E_ROTDECOMP_H

#include <stddef.h>
#include "common/base/core/fastallocpool.h"
#include "common/base/core/e_bitarray.h"

#include "common/base/core/e_quat.h"

class EBitArray;
class EQuat;
struct ERotKeyframe;

struct ERotKeyframe
{
    EQuat q;
    int time;
    float bias;
    bool c1continuous;
};

struct CachedKeyFrame
{
    CachedKeyFrame() { m_Index = -1; }

    ERotKeyframe m_KeyFrame;
    int m_Index;
};

class ERotDecomp
{
public:
    static const int kNumCachedKeyFrames = 4;

public:
    ERotDecomp() { m_pData = NULL; }
    void Init(EBitArray* pData, int pos);
    void* operator new(size_t size);
    void operator delete(void* p);
    int GetNumBits() const;
    EQuat GetFrame(float frame);
    void NextSegment(float);
    void LastSegment(float);
    void Reset();
    void ResetEnd();
    void ReadAllQs();
    void GetKeyframes(ERotKeyframe* pKeyframes);
    void GetKeyframe(int keyframe, ERotKeyframe& out);
    void GetQuatVal(int dataPos, EQuat& q);
    void GetQ(int sel, int keyframe, EQuat& qOut);
    ERotKeyframe* GetCachedKeyFrame(int index);
    EQuat ReadQ(int keyframe, bool& continuous)
    {
        ERotKeyframe* pKF = GetCachedKeyFrame(keyframe);
        if (!pKF)
        {
            int pos = m_startDataPos + keyframe * m_nBitsKeyframe + m_nBitsDeltaTime + m_nBitsBias;
            continuous = m_pData->GetBit(pos);
            EQuat q;
            GetQuatVal(pos + 1, q);
            return q;
        }
        continuous = pKF->c1continuous;
        return pKF->q;
    }
    void CacheKeyFrame(const ERotKeyframe& keyFrame, int index);

protected:
    EQuat m_qn;
    EQuat m_bn;
    EQuat m_anp1;
    EQuat m_qnp1;
    EBitArray* m_pData;
    int m_startDataPos;
    int m_currentSplineStartFrame;
    int m_currentSplineEndFrame;
    int m_nFrames;
    int m_currentKeyframe;
    int m_nKeyframes;
    signed short m_nBitsKeyframe;
    signed char m_nBitsDeltaTime;
    signed char m_nBitsQuat;
    signed char m_nBitsBias;
    float m_quatScale;
    float m_biasScale;
    float m_lastFrame;
    bool m_qnContinuous;
    bool m_qnp1Continuous;
    ERotKeyframe m_lastKeyFrame;
    int m_indexLastKeyFrame;
    CachedKeyFrame m_CachedKeyFrames[kNumCachedKeyFrames];
    int m_LastCacheInsertPosition;
    unsigned int pad;
};

#endif
