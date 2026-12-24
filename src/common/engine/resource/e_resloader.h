#ifndef COMMON_ENGINE_RESOURCE_E_RESLOADER_H
#define COMMON_ENGINE_RESOURCE_E_RESLOADER_H

typedef unsigned int EResIndexWord;

class EFile;
class EResource;
class EResourceManager;
struct EResLoadCmdResult;

class EResourceLoader
{
public:
    EResourceLoader();
    virtual ~EResourceLoader();
    virtual void Init() = 0;
    virtual void Shutdown() = 0;
    virtual void TerminateThread() = 0;
    virtual bool IsCallingThread() = 0;
    virtual void Update() = 0;
    virtual void FlushCommandQueue() = 0;
    virtual EResIndexWord* AddManager(EResourceManager* pManager) = 0;
    virtual void RemoveManager(EResourceManager* pManager) = 0;
    virtual EResource* Load(EResourceManager* pManager,
                            unsigned int id,
                            EFile* pSourceFile,
                            unsigned int uStartOffset,
                            unsigned int uLength,
                            bool bWait) = 0;
    virtual bool CollapseDelRef(EResourceManager*, unsigned int) = 0;
    virtual void Unload(EResourceManager* pManager, unsigned int id) = 0;
    virtual bool IsInQueue(EResourceManager*, unsigned int) = 0;
    virtual unsigned int ReadData(EFile* pSourceFile,
                                  void* pBuffer,
                                  unsigned int uStartOffset,
                                  unsigned int uLength,
                                  bool bWait,
                                  EResLoadCmdResult* pResult) = 0;
    virtual unsigned int ReadData(EResourceManager* manager,
                                  void* pBuffer,
                                  unsigned int uStartOffset,
                                  unsigned int uLength,
                                  bool bWait,
                                  EResLoadCmdResult* pResult) = 0;
    virtual unsigned int WriteData(EFile* pDestFile,
                                   void* pBuffer,
                                   unsigned int uStartOffset,
                                   unsigned int uLength,
                                   bool bWait,
                                   EResLoadCmdResult* pResult) = 0;
    virtual void GetQueueStats(int&, int&, int&, int&) = 0;
    virtual int GetQueuedCommandCount() = 0;
    virtual bool IsBusy() = 0;
    virtual EResourceManager* FindResourceManager(const char* szDataType) = 0;
    virtual void OpenFiles() = 0;
    virtual void CloseArchiveFile(EResourceManager* manager) = 0;
    virtual void AddRefDelRefAllResources() = 0;
    virtual bool FreeUnreferencedResources() = 0;
    virtual bool FreeOverFlowUnreferencedResources() = 0;
    virtual bool FreeUnreferencedResources(const char* resourceType) = 0;
    virtual int GetUnreferencedResourceCount() = 0;
    virtual int GetUnreferencedResourceCount(const char* resourceType) = 0;
    virtual void EnableReloads(bool) = 0;
    virtual void PauseLoads() = 0;
    virtual void UnPauseLoads() = 0;
    virtual bool AreLoadsPaused() = 0;
};

extern EResourceLoader* _pResLoader;

#endif
