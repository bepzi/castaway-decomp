#ifndef COMMON_ENGINE_RESOURCE_EANIMDEF_H
#define COMMON_ENGINE_RESOURCE_EANIMDEF_H

enum EAnimDefFlags
{
    E_ANIMDEF_ACCUM_TRANS_X = 1 << 0,
    E_ANIMDEF_ACCUM_TRANS_Y = 1 << 1,
    E_ANIMDEF_ACCUM_TRANS_Z = 1 << 2,
    E_ANIMDEF_ACCUM_TRANS_MASK = E_ANIMDEF_ACCUM_TRANS_X | E_ANIMDEF_ACCUM_TRANS_Y | E_ANIMDEF_ACCUM_TRANS_Z,
    E_ANIMDEF_UNKNOWN3 = 1 << 3,
    E_ANIMDEF_UNKNOWN4 = 1 << 4,
    E_ANIMDEF_UNKNOWN5 = 1 << 5,
    E_ANIMDEF_UNKNOWN6 = 1 << 6,
    E_ANIMDEF_UNKNOWN7 = 1 << 7,
    E_ANIMDEF_LAYER = 1 << 8,
    E_ANIMDEF_NO_AWARENESS = 1 << 9,
    E_ANIMDEF_SNAP_BLEND = 1 << 10
};

enum EAnimDefEndAction
{
    E_ANIMDEF_END_LOOP = 0,
    E_ANIMDEF_END_HOLD = 1,
    E_ANIMDEF_END_DESTROY = 2
};

enum EAnimDefBlendType
{
    E_ANIMDEF_BLEND_NONE = 0,
    E_ANIMDEF_BLEND_HERMITE = 1,
    E_ANIMDEF_BLEND_SMOOTH = 2
};

struct EAnimDef
{
    EAnimDef()
    {
        fps = 60.0f;
        intensity = 1.0f;
        flags = E_ANIMDEF_ACCUM_TRANS_X | E_ANIMDEF_ACCUM_TRANS_Y | E_ANIMDEF_UNKNOWN3 | E_ANIMDEF_UNKNOWN4 |
                E_ANIMDEF_UNKNOWN5 | E_ANIMDEF_UNKNOWN6 | E_ANIMDEF_UNKNOWN7;
        rotAccum = 3;
        endAction = E_ANIMDEF_END_LOOP;
        blendType = E_ANIMDEF_BLEND_HERMITE;
        blendM1 = 0.0f;
        blendM2 = 0.0f;
        blendSpeed = 0.08f;
        blendThreshold = 0.01f;
        blendDuration = 0.5f;
        bitdepth = 14;
    }

    float fps;
    float intensity;
    unsigned int flags;
    unsigned int bitdepth;
    unsigned char rotAccum;
    unsigned char endAction;
    unsigned char blendType;
    float blendM1;
    float blendM2;
    float blendDuration;
    float blendSpeed;
    float blendThreshold;
};

#endif
