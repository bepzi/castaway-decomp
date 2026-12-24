#ifndef COMMON_BASE_PS2_E_PS2FILESYSTEM_H
#define COMMON_BASE_PS2_E_PS2FILESYSTEM_H

#include "common/base/core/e_filesystem.h"
#include "common/base/core/e_fixedstring.h"

class EPs2FileSystem : public EFileSystem
{
public:
    static const int kMaxPathLength = 512;

public:
    virtual ~EPs2FileSystem();
    virtual bool Init(EFile::DeviceType eDefaultType);
    virtual bool InitHDDFileSystem();
    virtual bool HDDIsUnformatted();
    EPs2FileSystem();

    static void MakeHostPath(EFixedString& path, const char* fileName);
    static void MakePath(EFixedString& path, const char* fileName, EFile::DeviceType device);
};

extern EPs2FileSystem _eorFileSys;

extern "C" char* efgets(char* s, int n, FILE* stream);

#endif
