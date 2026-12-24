#ifndef COMMON_ENGINE_RESOURCE_E_RTEXTURE_H
#define COMMON_ENGINE_RESOURCE_E_RTEXTURE_H

#include <stddef.h>
#include <new>
#include "common/base/core/e_typeinfo.h"

#include "common/engine/resource/e_resource.h"
#include "common/engine/manager/e_textureman.h"
#include "common/engine/graphics/e_texture.h"

class EFile;
class ETexture;
class ETypeInfo;

class ERTexture : public EResource
{
public:
    E_DECLARE_INSTANCE_TYPE(ERTexture, EResource);
    virtual ~ERTexture();
    virtual void Load(EFile& s);
    virtual bool IsSafeToDelete();
    virtual void Refresh(EFile* pFile);
    void* operator new(size_t size) { return _textureman.Alloc(size, 8); }
    void* operator new(size_t, void* p) { return p; }
    void operator delete(void* p) { _textureman.Free(p); }
    ERTexture();
    void Attach(ETexture* pTexture);
    void Deallocate();
    void LoadFromFile(EFile* s);
    void Load(unsigned char* pData);
    void LoadFromMemory(unsigned char* pData);

    ETexture* m_pTexture;
};

#endif
