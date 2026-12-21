#ifndef COMMON_ENGINE_GRAPHICS_EDLENTRY_H
#define COMMON_ENGINE_GRAPHICS_EDLENTRY_H

struct EDLEntryCommandU32
{
    unsigned char command;
    unsigned char db[3];
    unsigned int dw[1];
};

struct EDLEntryCommandU16andU32
{
    unsigned char command;
    unsigned char db[1];
    unsigned short dn[1];
    unsigned int dw[1];
};

struct EDLEntryCommandU8
{
    unsigned char command;
    unsigned char db[3];
    unsigned char db2[4];
};

struct EDLEntryCommandU8andU32
{
    unsigned char command;
    unsigned char db[3];
    unsigned int dw[1];
};

struct EDLEntryCommandF32
{
    unsigned char command;
    unsigned char db[3];
    float df[1];
};

struct EDLEntry
{ unsigned long long align_data; };

#endif
