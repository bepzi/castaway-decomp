#ifndef COMMON_BASE_CORE_SCALARDECOMP_H
#define COMMON_BASE_CORE_SCALARDECOMP_H
#include <stddef.h>
#include "common/base/core/e_bitarray.h"

class EBitArray;
struct ScalarKeyframe;

class ScalarDecomp
{
public:
    ScalarDecomp() { m_pData = NULL; }
    void Init(EBitArray* pData, int pos);
    float CalcScale(float scale);
    void* operator new(size_t size);
    void operator delete(void* p);
    int GetNumBits() const;
    float GetFrame(float frame);
    void NextSegment(float frame);
    void LastSegment(float frame);
    void Reset();
    void SetCurrentKeyframe(int keyframe, int startFrame, float lastFrame);
    void ResetEnd();
    void ReadAllVs();
    void GetKeyframes(ScalarKeyframe* pKeyframes);
    void GetKeyframe(int keyframe, ScalarKeyframe& out);
    void GetVal(int pos, float& v);
    void GetVPoint(int keyframe, float& v);
    void GetV(int sel, int keyframe, float& vOut);

protected:
    EBitArray* m_pData;
    int m_startDataPos;
    int m_currentKeyframe;
    int m_currentSplineStartFrame;
    int m_currentSplineEndFrame;
    float m_biasScale;
    float m_lastFrame;
    float m_vn;
    float m_bn;
    float m_anp1;
    float m_vnp1;
    float m_scale;
    float m_offset;
    signed short m_nFrames;
    signed short m_nKeyframes;
    signed short m_nBitsKeyframe;
    signed char m_nBitsDeltaTime;
    signed char m_nBitsScalar;
    signed char m_nBitsBias;
    signed char m_fast;
};

#endif
