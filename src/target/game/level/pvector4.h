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

    PVector4& operator=(const PVector4& o)
    {
        vec.x = o.vec.x;
        vec.y = o.vec.y;
        vec.z = o.vec.z;
        return *this;
    }

    PVector4 operator*(float f) const
    {
        PVector4 r;
        r.vec.x = vec.x * f;
        r.vec.y = vec.y * f;
        r.vec.z = vec.z * f;
        return r;
    }

    PVector4& operator+=(const PVector4& o)
    {
        vec.x += o.vec.x;
        vec.y += o.vec.y;
        vec.z += o.vec.z;
        return *this;
    }
};

#endif
