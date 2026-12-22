#ifndef TARGET_EXTERNAL_APT_INCLUDE_APT_APTSTD_APTMATH_H
#define TARGET_EXTERNAL_APT_INCLUDE_APT_APTSTD_APTMATH_H

#include "target/external/apt/source/Apt/aptmatrix.h"

#define APT_DEG2RAD 0.01745329f
#define APT_RAD2DEG 57.29578f

class AptMath
{
public:
    struct ClipTransform_t;
    struct Mat44_t;
    struct Vec4_t;
    struct Mat44_t
    { float m[16]; };
    struct Vec4_t
    {
        float vx;
        float vy;
        float vz;
        float vw;
        Vec4_t& operator=(const Vec4_t& o)
        {
            vx = o.vx;
            vy = o.vy;
            vz = o.vz;
            vw = o.vw;
            return *this;
        }
    };
    struct ClipTransform_t
    {
        AptMath::Mat44_t Pos44;
        AptMath::Vec4_t vColorMul4;
        AptMath::Vec4_t vColorAdd4;
    };

    static AptMath::ClipTransform_t* ClipStackPush() { return &m_pStackBase[++m_nStackCount]; }
    static AptMath::ClipTransform_t* ClipStackPop() { return &m_pStackBase[--m_nStackCount]; }
    static AptMath::ClipTransform_t* ClipStackGetTop() { return &m_pStackBase[m_nStackCount]; }
    static void MatMul2d(AptMath::Mat44_t* pOut, AptMath::Mat44_t* pA, AptMath::Mat44_t* pB)
    {
        AptMath::Mat44_t temp = *pA;
        AptMath::Mat44_t temp2 = *pB;
        pOut->m[0] = temp2.m[0] * temp.m[0] + temp2.m[1] * temp.m[4];
        pOut->m[1] = temp2.m[0] * temp.m[1] + temp2.m[1] * temp.m[5];
        pOut->m[4] = temp2.m[4] * temp.m[0] + temp2.m[5] * temp.m[4];
        pOut->m[5] = temp2.m[4] * temp.m[1] + temp2.m[5] * temp.m[5];
        pOut->m[12] = temp.m[12] + (temp2.m[12] * temp.m[0] + temp2.m[13] * temp.m[4]);
        pOut->m[13] = temp.m[13] + (temp2.m[12] * temp.m[1] + temp2.m[13] * temp.m[5]);
    }
    static void MatConvert(AptMath::Mat44_t* pOut, AptMatrix* pIn)
    {
        pOut->m[0] = pIn->a;
        pOut->m[1] = pIn->b;
        pOut->m[2] = 0.0f;
        pOut->m[3] = 0.0f;

        pOut->m[4] = pIn->c;
        pOut->m[5] = pIn->d;
        pOut->m[6] = 0.0f;
        pOut->m[7] = 0.0f;

        pOut->m[8] = 0.0f;
        pOut->m[9] = 0.0f;
        pOut->m[10] = 1.0f;
        pOut->m[11] = 0.0f;

        pOut->m[12] = pIn->tx;
        pOut->m[13] = pIn->ty;
        pOut->m[14] = 0.0f;
        pOut->m[15] = 1.0f;
    }
    static void ClipStackMakeUnit();
    static void ClipStackPushUnit();
    static void ClipStackInit(unsigned int nMaxTransforms);
    static void ClipStackShutdown();

    static AptMath::ClipTransform_t* m_pStackBase;
    static AptMath::ClipTransform_t* m_pAllocatedBase;
    static unsigned char m_nMinimumAlignment;
    static unsigned short m_nStackCapacity;
    static unsigned short m_nStackCount;
};

#endif
