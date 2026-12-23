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

#endif
