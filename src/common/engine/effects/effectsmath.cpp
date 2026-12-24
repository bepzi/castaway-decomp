#include "common/engine/effects/effectsmath.h"

namespace Effects
{
    EA_ALIGNED(unsigned int, gRandTable2[kRandTable2Size], EFFECTS_TABLE_ALIGNMENT);
    EA_ALIGNED(unsigned int, gPrecomputedRand32Table[PRECOMPUTED_TABLE_SIZE], EFFECTS_TABLE_ALIGNMENT);
    const EMat4* gpCurrentMatrix1Ptr;
    int gRandIndexk2;
    unsigned int gRand = 0;
    int gPrecomputedTableIndex = 0;

    extern const int kPreComputedTableSize = PRECOMPUTED_TABLE_SIZE;

    void InitEffectsMath() {}

    static const int kSinCosStepsPerQuarter = 18;

    static const EA_ALIGNED(float, kSinCosTable[kSinCosStepsPerQuarter + 2][4], EFFECTS_TABLE_ALIGNMENT) = {
        { 0.0f, 0.087155744f, 1.0f, -0.0038053019f },
        { 0.087155744f, 0.086492434f, 0.9961947f, -0.011386945f },
        { 0.17364818f, 0.085170865f, 0.9848077f, -0.018881926f },
        { 0.25881904f, 0.083201095f, 0.9659258f, -0.026233206f },
        { 0.34202015f, 0.080598116f, 0.9396926f, -0.033384833f },
        { 0.42261827f, 0.07738174f, 0.9063078f, -0.040282384f },
        { 0.5f, 0.073576435f, 0.8660254f, -0.04687336f },
        { 0.57357645f, 0.06921117f, 0.81915206f, -0.0531076f },
        { 0.64278764f, 0.06431917f, 0.76604444f, -0.05893766f },
        { 0.70710677f, 0.05893766f, 0.70710677f, -0.06431917f },
        { 0.76604444f, 0.0531076f, 0.64278764f, -0.06921117f },
        { 0.81915206f, 0.04687336f, 0.57357645f, -0.073576435f },
        { 0.8660254f, 0.040282384f, 0.5f, -0.07738174f },
        { 0.9063078f, 0.033384833f, 0.42261827f, -0.080598116f },
        { 0.9396926f, 0.026233206f, 0.34202015f, -0.083201095f },
        { 0.9659258f, 0.018881926f, 0.25881904f, -0.085170865f },
        { 0.9848077f, 0.011386945f, 0.17364818f, -0.086492434f },
        { 0.9961947f, 0.0038053019f, 0.087155744f, -0.087155744f },
        { 1.0f, 0.0f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 0.0f, 0.0f },
    };
    static const float (*s_pSinCosTable)[4] = kSinCosTable;

    void SinCosf(float x, float& sinOut, float& cosOut)
    {
        if (x == 0.0f)
        {
            sinOut = 0.0f;
            cosOut = 1.0f;
            return;
        }

        float xf = 0.63661975f * x;
        int xi = xf;
        float frac = xf - xi;
        xi &= 3;
        if (frac < 0.0f)
        {
            frac = 1.0f + frac;
            xi--;
        }

        float y = kSinCosStepsPerQuarter * frac;
        int yi = y;
        float delta = y - yi;
        const float* entry = s_pSinCosTable[yi];
        float s = entry[0] + delta * entry[1];
        float c = entry[2] + delta * entry[3];

        switch (xi)
        {
            case 0:
                sinOut = s;
                cosOut = c;
                break;
            case 1:
                sinOut = c;
                cosOut = -s;
                break;
            case 2:
                sinOut = -s;
                cosOut = -c;
                break;
            default:
                sinOut = -c;
                cosOut = s;
                break;
        }
    }

    void Mat4GetColumn(const EMat4& mat, int column, EVec4& dest)
    {
        dest[0] = mat[0][column];
        dest[1] = mat[1][column];
        dest[2] = mat[2][column];
        dest[3] = mat[3][column];
    }

    bool Mat4IsIdentity34(const EMat4& mat)
    {
        for (int i = 0; i < 4; i++)
        {
            for (int j = 0; j < 3; j++)
            {
                if (mat[i][j] != (i == j ? 1.0f : 0.0f))
                {
                    return false;
                }
            }
        }
        return true;
    }

    void Mat4SetEulerAngles34(float y, float p, float r, EMat4& dest)
    {
        float cosy;
        float siny;
        float cosp;
        float sinp;
        float cosr;
        float sinr;

        if (r == 0.0f)
        {
            if (p == 0.0f)
            {
                dest[2][1] = 0.0f;
                dest[1][1] = 1.0f;
                dest[1][2] = 0.0f;
                dest[1][0] = 0.0f;
                dest[0][1] = 0.0f;
                if (y != 0.0f)
                {
                    SinCosf(y, siny, cosy);
                    dest[0][0] = dest[2][2] = cosy;
                    dest[0][2] = -(dest[2][0] = siny);
                }
                else
                {
                    dest[2][2] = 1.0f;
                    dest[0][0] = 1.0f;
                    dest[2][0] = 0.0f;
                    dest[0][2] = 0.0f;
                }
            }
            else
            {
                SinCosf(p, sinp, cosp);
                if (y == 0.0f)
                {
                    dest[2][0] = 0.0f;
                    dest[0][0] = 1.0f;
                    dest[1][0] = 0.0f;
                    dest[0][2] = 0.0f;
                    dest[0][1] = 0.0f;
                    dest[1][1] = dest[2][2] = cosp;
                    dest[2][1] = -(dest[1][2] = sinp);
                }
                else
                {
                    SinCosf(y, siny, cosy);
                    dest[0][0] = cosy;
                    dest[0][1] = 0.0f;
                    dest[0][2] = -siny;
                    dest[1][1] = cosp;
                    dest[2][1] = -sinp;
                    dest[1][0] = (sinp * siny);
                    dest[1][2] = (sinp * cosy);
                    dest[2][0] = (cosp * siny);
                    dest[2][2] = (cosp * cosy);
                }
            }
        }
        else
        {
            SinCosf(r, sinr, cosr);
            if (p == 0.0f)
            {
                if (y == 0.0f)
                {
                    dest[2][1] = 0.0f;
                    dest[2][2] = 1.0f;
                    dest[2][0] = 0.0f;
                    dest[1][2] = 0.0f;
                    dest[0][2] = 0.0f;
                    dest[1][1] = dest[0][0] = cosr;
                    dest[1][0] = -(dest[0][1] = sinr);
                }
                else
                {
                    SinCosf(y, siny, cosy);
                    dest[2][0] = siny;
                    dest[2][1] = 0.0f;
                    dest[2][2] = cosy;
                    dest[0][1] = sinr;
                    dest[1][1] = cosr;
                    dest[0][0] = (cosr * cosy);
                    dest[0][2] = -(cosr * siny);
                    dest[1][0] = -(sinr * cosy);
                    dest[1][2] = (sinr * siny);
                }
            }
            else
            {
                SinCosf(p, sinp, cosp);
                if (y == 0.0f)
                {
                    dest[2][0] = 0.0f;
                    dest[2][1] = -sinp;
                    dest[2][2] = cosp;
                    dest[0][0] = cosr;
                    dest[1][0] = -sinr;
                    dest[0][1] = (sinr * cosp);
                    dest[0][2] = (sinr * sinp);
                    dest[1][1] = (cosr * cosp);
                    dest[1][2] = (cosr * sinp);
                }
                else
                {
                    SinCosf(y, siny, cosy);
                    dest[2][1] = -sinp;
                    float sinr_sinp = sinr * sinp;
                    dest[0][0] = ((cosr * cosy) + (sinr_sinp * siny));
                    dest[0][1] = (sinr * cosp);
                    dest[0][2] = ((sinr_sinp * cosy) - (cosr * siny));
                    float cosr_sinp = sinp * cosr;
                    dest[1][0] = ((cosr_sinp * siny) - (sinr * cosy));
                    dest[1][1] = (cosr * cosp);
                    dest[1][2] = ((sinr * siny) + (cosr_sinp * cosy));
                    dest[2][0] = (cosp * siny);
                    dest[2][2] = (cosp * cosy);
                }
            }
        }

        dest[0][3] = dest[1][3] = dest[2][3] = 0.0f;
    }

    void Mat4Multiply34(const EMat4& A, const EMat4& B, EMat4& dest)
    {
        EMat4 result;
        for (int i = 0; i < 4; i++)
        {
            result[i][0] = A[i][0] * B[0][0] + A[i][1] * B[1][0] + A[i][2] * B[2][0];
            result[i][1] = A[i][0] * B[0][1] + A[i][1] * B[1][1] + A[i][2] * B[2][1];
            result[i][2] = A[i][0] * B[0][2] + A[i][1] * B[1][2] + A[i][2] * B[2][2];
            result[i][3] = A[i][3];
        }
        result[3][0] += B[3][0];
        result[3][1] += B[3][1];
        result[3][2] += B[3][2];
        dest = result;
    }
} // namespace Effects
