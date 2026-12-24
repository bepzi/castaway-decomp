#include "common/base/core/e_vec3.h"

void EVec3::ToU8s(unsigned char* pOut) const
{
    for (int i = 0; i < 3; i++)
    {
        float fv = 255.0f * d[i];
        pOut[i] = ECLAMP(fv, 0.0f, 255.0f);
    }
}

void EVec3::FromU8s(const unsigned char* pIn)
{
    for (int i = 0; i < 3; i++)
    {
        d[i] = pIn[i] / 255.0f;
    }
}

void EVec3::ToS8s(signed char* p) const
{
    for (int i = 0; i < 3; i++)
    {
        float fv = 127.0f * d[i];
        p[i] = (int)ECLAMP(fv, -127.0f, 127.0f);
    }
}

void EVec3::FromS8s(signed char* p)
{
    for (int i = 0; i < 3; i++)
    {
        d[i] = (1.0f / 127.0f) * p[i];
    }
}
