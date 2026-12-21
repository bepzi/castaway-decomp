#ifndef COMMON_ENGINE_RESOURCE_ERESLOADCMD_H
#define COMMON_ENGINE_RESOURCE_ERESLOADCMD_H

class EEvent;
class EFile;
struct EResLoadCmdResult;
class EResourceManager;

enum EResCommands
{
    kResLoadCmdNone = 0,
    kResLoadCmdFlush = 1,
    kResLoadCmdTerminate = 2,
    kResLoadCmdLoadResource = 3,
    kResLoadCmdUnloadResource = 4,
    kResLoadCmdReadData = 5,
    kResLoadCmdWriteData = 6,
    kResLoadCmdCloseArchiveFile = 7,
    kResLoadCmdReloadResources = 8
};

struct EResLoadCmd
{
    EResLoadCmd()
    {
        cmd = kResLoadCmdNone;
        pManager = NULL;
        id = 0;
        pSourceFile = NULL;
        uStartOffset = 0;
        uLength = 0;
        pResult = NULL;
        bWait = true;
        nInitialCount = 1;
        LSN = -1;
    }

    EResCommands cmd;
    EResourceManager* pManager;
    unsigned int id;
    EFile* pSourceFile;
    unsigned int uStartOffset;
    unsigned int uLength;
    EResLoadCmdResult* pResult;

    union
    {
        void* pBuffer;
        EEvent* pFlushEvent;
    };

    bool bWait;
    int nInitialCount;
    unsigned int LSN;
};

#endif
