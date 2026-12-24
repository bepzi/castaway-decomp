#ifndef COMMON_ENGINE_RESOURCE_E_RFLASH_H
#define COMMON_ENGINE_RESOURCE_E_RFLASH_H

#include <new>
#include "common/base/core/e_typeinfo.h"

#include "common/engine/resource/e_resource.h"
#include "common/engine/manager/e_flashman.h"

struct AptAuxGeoInfo;
class EFile;
class ERTexture;
class ETypeInfo;
class FlashBigFile;
class FlashTexture;

class ERFlash : public EResource
{
public:
    E_DECLARE_INSTANCE_TYPE(ERFlash, EResource);
    virtual ~ERFlash();
    void* operator new(size_t size) { return _flashman.Alloc(size, 8); }
    void* operator new(size_t, void* p) { return p; }
    void operator delete(void* p) { _flashman.Free(p); }
    ERFlash();
    void Deallocate();
    void Load(EFile* pFile, unsigned int);
    FlashBigFile* GetFlashBigData();

protected:
    FlashBigFile* m_bigFileData;
};

class FlashBigFile
{
public:
    FlashBigFile();
    ~FlashBigFile();
    bool IsTexture(int index);
    const char* GetFirstEntryName() const;
    void LoadFiles(EFile* file);
    void* GetDataSection(const char* name);
    AptAuxGeoInfo* GetGeometry(const char* name);
    ERTexture* GetTexture(const char* name, int& width, int& height);
    FlashTexture* CreateTexture(int index);

private:
    unsigned char* m_header;
    unsigned char** m_files;
};

#endif
