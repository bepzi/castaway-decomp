#ifndef TARGET_GAME_E_SIMSDATAMAN_H
#define TARGET_GAME_E_SIMSDATAMAN_H

#include "target/game/e_simsdataman_enums.h"
#include "common/base/core/e_file.h"
#include "common/engine/manager/e_resourceman.h"
#include <EASTL/allocator.h>
#include <EASTL/vector.h>

class CasSimRenderer;
class EEvent;
class EFile;
class EResource;
class EResourceManager;
class EDummyFile;
class ESim;
class ObjSelector;
class ObjectSaveTypeTable2;
class ReconBuffer;

enum ESimsPreloadMode
{
    kPreloadModeNone = 0,
    kPreloadModeSavegame = 1,
    KPreloadModeSelector = 2
};

class ESimsDataManager : public EResourceManager
{
public:
    virtual ~ESimsDataManager();
    virtual EFile* GetArchiveFile() { return NULL; }
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int);
    static bool compareID(const unsigned int& id1, const unsigned int& id2);
    ESimsDataManager();
    float GetLoadProgress();
    void preloadResources(EEvent& event);
    void incWorkQueued();
    void decWorkQueued();
    void LoadSelectorData(ObjSelector* sel, bool bWait);
    void UnloadSelectorData(ObjSelector* sel, bool);
    void undoPreload(ObjSelector* sel);
    void preload(ObjSelector* sel);
    void QueueCommand(ESim* pSim, unsigned int command);
    void QueueCASCommand(CasSimRenderer* pSimRenderer, unsigned int command);
    void FlushCommands();

private:
    ESimsPreloadMode m_mode;
    unsigned int m_uTotalCompleted;
    unsigned int m_uTotalListSize;
    int m_iWorkQueued;
    ObjSelector* volatile m_pCurrentSelector;
    ObjectSaveTypeTable2* m_pSaveTable;

    static EResourceManager* _pCurrentManager;
};

class ObjectSaveTypeTable2
{
public:
    void DoStream(ReconBuffer* r, int version);

    eastl::vector<unsigned int, eastl::allocator> datasetList;
};
void collectResInfoForSel(ObjSelector* pSel, eastl::vector<unsigned int, eastl::allocator>& resList);

#endif
