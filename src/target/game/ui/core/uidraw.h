#ifndef TARGET_GAME_UI_CORE_UIDRAW_H
#define TARGET_GAME_UI_CORE_UIDRAW_H

#include "target/game/ui/core/callback.hpp"
#include "common/base/e_standard_macros.h"

class ERC;

class UIDrawTable
{
public:
    static const int kNumRecords = 64;

    enum DrawTablePriority
    {
        eHighPriority = 75,
        eFlashPriority_Reserved = 50,
        eLowPriority = 25,
        eDefaultPriority = 75,
        eBeforeFlashPriority = 75,
        eAfterFlashPriority = 25
    };

public:
    class DrawTableEntry
    {
    public:
        DrawTablePriority priority;
        CBFunctor1<ERC*>* ftor;
        const char* name;
    };
    class DrawTableRecord;
    class DrawTableRecord
    {
    public:
        virtual ~DrawTableRecord() {}
        DrawTableRecord()
        {
            prev = NULL;
            next = NULL;
            entry.priority = eDefaultPriority;
            entry.ftor = NULL;
            entry.name = NULL;
        }

        UIDrawTable::DrawTableRecord* prev;
        UIDrawTable::DrawTableRecord* next;
        UIDrawTable::DrawTableEntry entry;
    };

    virtual ~UIDrawTable();
    static UIDrawTable* Instance()
    {
        if (!s_pInstance)
        {
            s_pInstance = new UIDrawTable;
        }
        return s_pInstance;
    }
    UIDrawTable();
    void AddRecord(UIDrawTable::DrawTablePriority priority, CBFunctor1<ERC*>& ftor, const char* name);
    void RemoveRecord(UIDrawTable::DrawTableRecord* record);
    bool InstallEntry(UIDrawTable::DrawTablePriority priority, CBFunctor1<ERC*>& ftor, const char* name);
    bool UnInstallEntry(CBFunctor1<ERC*>& ftor);
    void ExecuteDrawsPreFlash(ERC* prc);
    void ExecuteDrawsPostFlash(ERC* prc);
    static void Shutdown()
    {
        if (s_pInstance)
        {
            SAFE_DELETE(s_pInstance);
        }
    }

    static UIDrawTable* s_pInstance;

private:
    UIDrawTable::DrawTableRecord* m_head;
    UIDrawTable::DrawTableRecord* m_tail;
    UIDrawTable::DrawTableRecord* m_freelist;
};

#endif
