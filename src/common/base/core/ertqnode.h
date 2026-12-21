#ifndef COMMON_BASE_CORE_ERTQNODE_H
#define COMMON_BASE_CORE_ERTQNODE_H

#include "common/base/core/e_vec3.h"

struct ERTQNode
{
    EVec3 vMidColor;
    EVec3 vTotalColor;
    unsigned int number_colors;
    unsigned int number_unique;
    unsigned short parent;
    unsigned short child[8];
    unsigned char children;
    unsigned char level;
    unsigned char color_number;
    unsigned char id;
};

#endif
