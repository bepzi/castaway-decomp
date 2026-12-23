#ifndef COMMON_BASE_PS2_E_PS2FILESYSTEM_H
#define COMMON_BASE_PS2_E_PS2FILESYSTEM_H

#include "common/base/core/e_filesystem.h"

class EPs2FileSystem : public EFileSystem
{
public:
    virtual ~EPs2FileSystem();
    virtual bool Init(EFile::DeviceType eDefaultType);
    EPs2FileSystem();
};

extern EPs2FileSystem _eorFileSys;

#endif
