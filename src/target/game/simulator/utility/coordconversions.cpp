#include "target/game/simulator/utility/coordconversions.h"
#include "common/base/core/e_mat4.h"
#include "common/base/e_standard_macros.h"
#include "common/base/core/e_vec3.h"
#include "target/game/simulator/core/tiles.h"
#include "target/game/simulator/utility/stringbuffer.h"
#include "common/base/stdio/ea_printf.h"

static const float kWorldUnitsPerTile = 3.0f;
static const float kWorldUnitsPerSubtile = 0.1875f;
static const float kSubtilesPerWorldUnit = 5.3333335f;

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

float IsoToAlt(const float& inIso)
{
    static float k2Root6 = 2.0 * fastsqrtf(6.0f);
    return inIso * k2Root6;
}

float AltToWorld(const float& inAlt) { return kWorldUnitsPerTile * AltToIso(inAlt); }

float WorldToAlt(const float& inWorld) { return IsoToAlt(inWorld / kWorldUnitsPerTile); }

EVec3 IsoToWorld(const EVec3& inLoc)
{
    float x = kWorldUnitsPerTile * inLoc.y;
    float z = kWorldUnitsPerTile * inLoc.x;
    return EVec3(x, AltToWorld(inLoc.z), z);
}

EVec3 IsoFracsToWorld(const float& x, const float& y, const float& z)
{ return EVec3(kWorldUnitsPerSubtile * y, AltToWorld(z), kWorldUnitsPerSubtile * x); }

EVec3 IsoToWorld(const FTilePt& inLoc, const float& inAlt)
{ return EVec3(kWorldUnitsPerSubtile * inLoc.y.whole, AltToWorld(inAlt), kWorldUnitsPerSubtile * inLoc.x.whole); }

FTilePt WorldToIso(const EVec3& inLoc)
{
    FTilePt aPt;
    float x = kSubtilesPerWorldUnit * inLoc.z;
    if (x < 0.0)
        x = ceilf(x - 0.5f);
    else
        x = floorf(0.5f + x);

    float y = kSubtilesPerWorldUnit * inLoc.x;
    if (y < 0.0)
        y = ceilf(y - 0.5f);
    else
        y = floorf(0.5f + y);

    aPt.x.whole = x;
    aPt.y.whole = y;
    return aPt;
}

EMat4 ObjectRotationTf(int dir) { return RotationTf(kYAxis, PI * (2.0f * ((float)dir / (float)kTileDirectionCount))); }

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
    float fX = acosf(v3Direction.x);
    fX = ANGLE_RTOD(fX);
    float fY = asinf(v3Direction.y);
    fY = ANGLE_RTOD(fY);

    if (fX < 22.5f)
    {
        return kTileDirectionWest;
    }
    else if (fX < 67.5f)
    {
        if (fY < -22.5)
        {
            return kTileDirectionSouthWest;
        }
        else
        {
            return kTileDirectionNorthWest;
        }
    }
    else if (fX < 112.5f)
    {
        if (fY < 0.0f)
        {
            return kTileDirectionSouth;
        }
        else
        {
            return kTileDirectionNorth;
        }
    }
    else if (fX < 157.5f)
    {
        if (fY < -22.5)
        {
            return kTileDirectionSouthEast;
        }
        else
        {
            return kTileDirectionNorthEast;
        }
    }
    else
    {
        return kTileDirectionEast;
    }
}

EVec3 GetWorldDirectionVectorFromObjectDirection(short dir)
{
    switch (dir)
    {
        case kTileDirectionNorth:
            return EVec3(0.0f, 1.0f, 0.0f);
        case kTileDirectionNorthEast:
            return EVec3(-0.7071f, 0.7071f, 0.0f);
        case kTileDirectionEast:
            return EVec3(-1.0f, 0.0f, 0.0f);
        case kTileDirectionSouthEast:
            return EVec3(-0.7071f, -0.7071f, 0.0f);
        case kTileDirectionSouth:
            return EVec3(0.0f, -1.0f, 0.0f);
        case kTileDirectionSouthWest:
            return EVec3(0.7071f, -0.7071f, 0.0f);
        case kTileDirectionWest:
            return EVec3(1.0f, 0.0f, 0.0f);
        case kTileDirectionNorthWest:
            return EVec3(0.7071f, 0.7071f, 0.0f);
    }
    return EVec3(0.0f, 0.0f, 0.0f);
}

float IsoDistance(const FTilePt& inPt1, const FTilePt& inPt2)
{
    float dx = inPt1.x.whole - inPt2.x.whole;
    float dy = inPt1.y.whole - inPt2.y.whole;
    return sqrtf(dx * dx + dy * dy);
}

void AltToString(const float& inAlt, StringBuffer& outString)
{
    char numStr[64];
    Sprintf(numStr, "%f", inAlt);
    outString.append(numStr, -1);
}

void IsoToString(const FTilePt& inLoc, StringBuffer& outString)
{
    char numStr[64];
    Sprintf(numStr, "%d", inLoc.x.whole);
    outString.append(numStr, -1);
    outString.appendChar(',');
    Sprintf(numStr, "%d", inLoc.y.whole);
    outString.append(numStr, -1);
}
