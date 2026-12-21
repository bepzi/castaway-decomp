#ifndef COMMON_ENGINE_RESOURCE_ERSHADERUPDATE_H
#define COMMON_ENGINE_RESOURCE_ERSHADERUPDATE_H

#include <stddef.h>
class ERShader;

struct ERShaderUpdate
{
    void* operator new(size_t size);
    ERShaderUpdate() {}

    ERShader* pRShader;
    ERShaderUpdate* pLast;
    ERShaderUpdate* pNext;
};

#endif
