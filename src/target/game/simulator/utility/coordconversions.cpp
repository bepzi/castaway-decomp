#include "target/game/simulator/utility/coordconversions.h"
#include "common/base/core/e_mat4.h"
#include "common/base/e_standard_macros.h"
#include "common/base/core/e_vec3.h"
#include "target/game/simulator/core/tiles.h"

enum RotationAxis
{
    kXAxis = 0,
    kYAxis = 1,
    kZAxis = 2
};

EMat4 RotationTf(RotationAxis inAxis, const float& inAngle);

float AltToIso(const float& inAlt)
{
    static float k1Over2Root6 = 1.0 / (2.0f * fastsqrtf(6.0f));
    return inAlt * k1Over2Root6;
}

float AltToWorld(const float& inAlt) { return 3.0f * AltToIso(inAlt); }

EVec3 IsoFracsToWorld(const float& x, const float& y, const float& z)
{ return EVec3(0.1875f * y, AltToWorld(z), 0.1875f * x); }

EVec3 IsoToWorld(const FTilePt& inLoc, const float& inAlt)
{ return EVec3(0.1875f * inLoc.y.whole, AltToWorld(inAlt), 0.1875f * inLoc.x.whole); }

FTilePt WorldToIso(const EVec3& inLoc)
{
    FTilePt aPt;
    float x = 5.3333335f * inLoc.z;
    if (x < 0.0)
        x = ceilf(x - 0.5f);
    else
        x = floorf(0.5f + x);
    float y = 5.3333335f * inLoc.x;
    if (y < 0.0)
        y = ceilf(y - 0.5f);
    else
        y = floorf(0.5f + y);
    aPt.x.whole = x;
    aPt.y.whole = y;
    return aPt;
}

EMat4 ObjectRotationTf(int dir) { return RotationTf(kYAxis, PI * (2.0f * ((float)dir / 8.0f))); }

EMat4 RotationTf(RotationAxis inAxis, const float& inAngle)
{
    float c = cosf(inAngle);
    float s = sinf(inAngle);
    EMat4 result;
    switch (inAxis)
    {
        case kXAxis:
            result[0] = EVec4(1.0f, 0.0f, 0.0f, 0.0f);
            result[1] = EVec4(0.0f, c, s, 0.0f);
            result[2] = EVec4(0.0f, -s, c, 0.0f);
            result[3] = EVec4(0.0f, 0.0f, 0.0f, 1.0f);
            break;
        case kYAxis:
            result[0] = EVec4(c, 0.0f, -s, 0.0f);
            result[1] = EVec4(0.0f, 1.0f, 0.0f, 0.0f);
            result[2] = EVec4(s, 0.0f, c, 0.0f);
            result[3] = EVec4(0.0f, 0.0f, 0.0f, 1.0f);
            break;
        case kZAxis:
            result[0] = EVec4(c, s, 0.0f, 0.0f);
            result[1] = EVec4(-s, c, 0.0f, 0.0f);
            result[2] = EVec4(0.0f, 0.0f, 1.0f, 0.0f);
            result[3] = EVec4(0.0f, 0.0f, 0.0f, 1.0f);
            break;
        default:
            result.Id();
            break;
    }
    return result;
}

signed short GetObjectDirectionFromWorldDirectionVector(const EVec3& v3Direction)
{
    float fX = ANGLE_RTOD(acosf(v3Direction.x));
    float fY = ANGLE_RTOD(asinf(v3Direction.y));
    if (fX < 22.5f)
        return 6;
    if (fX < 67.5f)
    {
        if (fY < -22.5)
            return 5;
        return 7;
    }
    if (fX < 112.5f)
    {
        if (fY < 0.0f)
            return 4;
        return 0;
    }
    if (fX < 157.5f)
    {
        if (fY < -22.5)
            return 3;
        return 1;
    }
    return 2;
}

EVec3 GetWorldDirectionVectorFromObjectDirection(short dir)
{
    switch (dir)
    {
        case 0:
            return EVec3(0.0f, 1.0f, 0.0f);
        case 1:
            return EVec3(-0.7071f, 0.7071f, 0.0f);
        case 2:
            return EVec3(-1.0f, 0.0f, 0.0f);
        case 3:
            return EVec3(-0.7071f, -0.7071f, 0.0f);
        case 4:
            return EVec3(0.0f, -1.0f, 0.0f);
        case 5:
            return EVec3(0.7071f, -0.7071f, 0.0f);
        case 6:
            return EVec3(1.0f, 0.0f, 0.0f);
        case 7:
            return EVec3(0.7071f, 0.7071f, 0.0f);
    }
    return EVec3(0.0f, 0.0f, 0.0f);
}
