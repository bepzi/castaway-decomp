#ifndef TARGET_GAME_LEVEL_PVECTOR4_H
#define TARGET_GAME_LEVEL_PVECTOR4_H

class PVector4
{
public:
    union
    {
        float v[4];
        struct
        {
            float x;
            float y;
            float z;
            float w;
        } vec;
    };

#if defined(EA_PLATFORM_PS2)
    PVector4() {}
    PVector4(float x, float y, float z, float w)
    {
        vec.x = x;
        vec.y = y;
        vec.z = z;
        vec.w = w;
    }
#endif

    void Copy3(const PVector4& v)
    {
        vec.x = v.vec.x;
        vec.y = v.vec.y;
        vec.z = v.vec.z;
    }

    void Add3(const PVector4& v)
    {
        vec.x += v.vec.x;
        vec.y += v.vec.y;
        vec.z += v.vec.z;
    }

    void Mult3(const PVector4& a, const PVector4& b)
    {
        vec.x = a.vec.x * b.vec.x;
        vec.y = a.vec.y * b.vec.y;
        vec.z = a.vec.z * b.vec.z;
    }

    void Scale3(const PVector4& v, float scale)
    {
        vec.x = v.vec.x * scale;
        vec.y = v.vec.y * scale;
        vec.z = v.vec.z * scale;
    }
};

#endif
