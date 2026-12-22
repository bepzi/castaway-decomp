#ifndef COMMON_ENGINE_RESOURCE_IFFMAP_H
#define COMMON_ENGINE_RESOURCE_IFFMAP_H

static const int kUniqueHeaderSize = 64;

struct IffMap
{
    int id;
    char* name;
    void* data;
};

#endif
