#ifndef TARGET_GAME_LEVEL_SHADOWPLANE_H
#define TARGET_GAME_LEVEL_SHADOWPLANE_H

#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec3.h"

struct ShadowPlane
{
    EVec3 centre;
    EVec3 equation;
    EVec3 normal;
    EVec3 upVector;
    EMat4 dropShadow;
};

#endif
