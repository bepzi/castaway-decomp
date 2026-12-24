#ifndef COMMON_BASE_CORE_E_VEC3DECOMP_H
#define COMMON_BASE_CORE_E_VEC3DECOMP_H

#include <stddef.h>
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_bitarray.h"
#include "common/base/e_standard_heap.h"

class EBitArray;
class EVec3;
struct EVec3Keyframe;

class EVec3Decomp
{
public:
    EVec3Decomp() { m_pData = NULL; }
    void Init(EBitArray* pData, int pos);
    void* operator new(size_t size);
    void operator delete(void* p);
    int GetNumBits() const;
    EVec3 GetFrame(float frame);
    void NextSegment(float);
    void LastSegment(float);
    void Reset();
    void SetCurrentKeyframe(int keyframe, int startFrame, float lastFrame);
    void ResetEnd();
    void ReadAllVs();
    void GetKeyframes(EVec3Keyframe* pKeyframes);
    void GetKeyframe(int keyframe, EVec3Keyframe& out);
    void GetVecVal(int pos, EVec3& v);
    void GetVPoint(int keyframe, EVec3& v, bool& continuous);
    void GetV(int sel, int keyframe, EVec3& vOut);

protected:
    EBitArray* m_pData;
    int m_startDataPos;
    int m_currentKeyframe;
    int m_currentSplineStartFrame;
    int m_currentSplineEndFrame;
    int m_nFrames;
    int m_nKeyframes;
    signed short m_nBitsKeyframe;
    signed char m_nBitsDeltaTime;
    signed char m_nBitsVec;
    signed char m_nBitsBias;
    float m_biasScale;
    float m_lastFrame;
    EVec3 m_vn;
    bool m_vnContinuous;
    EVec3 m_bn;
    EVec3 m_anp1;
    EVec3 m_vnp1;
    bool m_vnp1Continuous;
    EVec3 m_vScale;
    EVec3 m_vOffset;
};

#endif
