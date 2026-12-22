#ifndef COMMON_BASE_CORE_ERTQ4NODE_H
#define COMMON_BASE_CORE_ERTQ4NODE_H

struct ERTQ4Node
{
    static const int kNumChildren = 16;

    float vTotalColor[4];
    unsigned int number_colors;
    unsigned int number_unique;
    unsigned short parent;
    unsigned short child[kNumChildren];
    unsigned short children;
    unsigned short vMidColor[4];
    unsigned char level;
    unsigned char color_number;
    unsigned char id;
};

#endif
