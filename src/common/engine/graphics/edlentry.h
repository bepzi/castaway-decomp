#ifndef COMMON_ENGINE_GRAPHICS_EDLENTRY_H
#define COMMON_ENGINE_GRAPHICS_EDLENTRY_H

#include <EABase/eabase.h>

enum EDLVertexFlag
{
    E_DL_DUAL_TEXCOORDS = 1 << 0,
    E_DL_SKINNED = 1 << 1,
    E_DL_VERTEX_INTENSITY = 1 << 1
};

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
{ uint64_t align_data; };

static const int kDLSegmentEntries = 512;
static const int kDLSegmentSize = kDLSegmentEntries * sizeof(EDLEntry);

#endif
