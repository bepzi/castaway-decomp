#ifndef COMMON_BASE_CORE_E_ROTDECOMP1DOF_H
#define COMMON_BASE_CORE_E_ROTDECOMP1DOF_H

#include <stddef.h>
#include "common/base/core/e_quat.h"
#include "common/base/core/e_bitarray.h"
#include "common/base/core/e_vec3.h"
#include "common/base/e_standard_heap.h"

class EBitArray;
struct ERotDecomp1DofKeyframe;

class ERotDecomp1Dof
{
public:
    ERotDecomp1Dof() { m_pData = NULL; }
    void Init(EBitArray* pData, int pos);
    float CalcAngleScale(float scale);
    void* operator new(size_t size);
    void operator delete(void* p);
    int GetNumBits() const;
    EQuat GetFrame(float frame);
    void NextSegment(float);
    void LastSegment(float);
    void Reset();
    void SetCurrentKeyframe(int keyframe, int startFrame, float lastFrame);
    void ResetEnd();
    void ReadAllAngles();
    void GetKeyframes(ERotDecomp1DofKeyframe* pKeyframes);
    void GetKeyframe(int keyframe, ERotDecomp1DofKeyframe& out);
    float GetAngle(int sel, int keyframe);
    float ReadAngle(int pos)
    {
        if (m_nBitsAngle == kNumFloatBits)
        {
            return BitsToFloat(m_pData->GetBits(pos, kNumFloatBits));
        }
        return m_angleOffset + m_angleScale * m_pData->GetBits(pos, m_nBitsAngle);
    }
    float GetAngleVal(int keyframe)
    {
        int pos = m_startDataPos + keyframe * m_nBitsKeyframe + m_nBitsDeltaTime + m_nBitsBias;
        return ReadAngle(pos);
    }

protected:
    EBitArray* m_pData;
    int m_startDataPos;
    int m_currentSplineStartFrame;
    int m_currentSplineEndFrame;
    int m_nFrames;
    int m_currentKeyframe;
    int m_nKeyframes;
    signed short m_nBitsKeyframe;
    signed char m_nBitsDeltaTime;
    signed char m_nBitsAngle;
    signed char m_nBitsBias;
    float m_angleScale;
    float m_angleOffset;
    float m_biasScale;
    float m_lastFrame;
    float m_qn;
    float m_bn;
    float m_anp1;
    float m_qnp1;
    EVec3 m_axis;
};

#endif
