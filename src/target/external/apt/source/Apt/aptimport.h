#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTIMPORT_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTIMPORT_H


#include "target/external/apt/include/apt/AptSharedPtr.h"

struct AptFile;

struct AptImport
{
    char* szFile;
    char* szName;
    int nID;
    AptSharedPtr<AptFile> file;
};

#endif
