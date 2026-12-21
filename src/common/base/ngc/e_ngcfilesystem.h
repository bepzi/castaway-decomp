#ifndef COMMON_BASE_NGC_E_NGCFILESYSTEM_H
#define COMMON_BASE_NGC_E_NGCFILESYSTEM_H

#include "common/base/core/e_filesystem.h"

class ENgcFileSystem : public EFileSystem
{
public:
    virtual ~ENgcFileSystem();
    virtual bool Init(EFile::DeviceType eDefaultType);
    virtual void InitResetFileList();
    virtual void AddFileToResetList(EFile* pFile);
    virtual void DeleteFileFromResetList(EFile* pFile);
    virtual void ShutdownResetList();
    ENgcFileSystem();
};

extern ENgcFileSystem _eorFileSys;

struct _FILE;
extern "C" int efclose(_FILE* stream);
extern "C" size_t efread(void* ptr, size_t size, size_t count, _FILE* stream);
extern "C" int efseek(_FILE* stream, long offset, int whence);
extern "C" long eftell(_FILE* stream);
extern "C" _FILE* efopen(const char* fileName, const char* mode);

#endif
