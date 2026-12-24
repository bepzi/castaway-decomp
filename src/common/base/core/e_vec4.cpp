#include "common/base/core/e_vec4.h"
#include "common/base/core/e_vec3.h"

EVec3 _X_AXIS(1.0f, 0.0f, 0.0f);
EVec3 _Y_AXIS(0.0f, 1.0f, 0.0f);
EVec3 _Z_AXIS(0.0f, 0.0f, 1.0f);
EVec4 EVec4::s_vZero(0.0f, 0.0f, 0.0f, 0.0f);
EVec4 EVec4::s_vX(1.0f, 0.0f, 0.0f, 0.0f);
EVec4 EVec4::s_vY(0.0f, 1.0f, 0.0f, 0.0f);
EVec4 EVec4::s_vZ(0.0f, 0.0f, 1.0f, 0.0f);
EVec4 EVec4::s_vW(0.0f, 0.0f, 0.0f, 1.0f);

void EVec4::ToU8s(unsigned char* out) const
{
    for (int i = 0; i < 4; i++)
    {
        float fv = 255.0f * d[i];
        out[i] = ECLAMP(fv, 0.0f, 255.0f);
    }
}

void EVec4::FromU8s(const unsigned char* in)
{
    for (int i = 0; i < 4; i++)
    {
        d[i] = in[i] / 255.0f;
    }
}
