#ifndef TARGET_GAME_LEVEL_PMATRIX4_H
#define TARGET_GAME_LEVEL_PMATRIX4_H


class PMatrix4
{
public:
    union
    {
        float m[4][4];
        struct
        {
            float m00;
            float m01;
            float m02;
            float m03;
            float m10;
            float m11;
            float m12;
            float m13;
            float m20;
            float m21;
            float m22;
            float m23;
            float m30;
            float m31;
            float m32;
            float m33;
        } mat;
    };
};

#endif
