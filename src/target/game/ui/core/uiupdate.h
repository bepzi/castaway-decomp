#ifndef TARGET_GAME_UI_CORE_UIUPDATE_H
#define TARGET_GAME_UI_CORE_UIUPDATE_H

#include "common/base/e_standard_macros.h"

class CBFunctor0;

class UIUpdateTable
{
public:
    static const int kNumRecords = 64;

    enum UpdateTablePriority
    {
        eHighPriority = 75,
        eFlashPriority_Reserved = 50,
        eLowPriority = 25,
        eDefaultPriority = 75,
        eBeforeFlashPriority = 75,
        eAfterFlashPriority = 25
    };

public:
    class UpdateTableEntry
    {
    public:
        UpdateTablePriority priority;
        CBFunctor0* ftor;
        const char* name;
    };
    class UpdateTableRecord;
    class UpdateTableRecord
    {
    public:
        virtual ~UpdateTableRecord() {}
        UpdateTableRecord()
        {
            prev = NULL;
            next = NULL;
            entry.priority = eDefaultPriority;
            entry.ftor = NULL;
            entry.name = NULL;
        }

        UIUpdateTable::UpdateTableRecord* prev;
        UIUpdateTable::UpdateTableRecord* next;
        UIUpdateTable::UpdateTableEntry entry;
    };

    virtual ~UIUpdateTable();
    static UIUpdateTable* Instance()
    {
        if (!s_pInstance)
        {
            s_pInstance = new UIUpdateTable;
        }
        return s_pInstance;
    }
    UIUpdateTable();
    void AddRecord(UIUpdateTable::UpdateTablePriority priority, CBFunctor0& ftor, const char* name);
    void RemoveRecord(UIUpdateTable::UpdateTableRecord* record);
    bool InstallEntry(UIUpdateTable::UpdateTablePriority priority, CBFunctor0& ftor, const char* name);
    bool UnInstallEntry(CBFunctor0& ftor);
    void ExecuteUpdatesPreFlash();
    void ExecuteUpdatesPostFlash();
    static void Shutdown()
    {
        if (s_pInstance)
        {
            SAFE_DELETE(s_pInstance);
        }
    }

    static UIUpdateTable* s_pInstance;

private:
    UIUpdateTable::UpdateTableRecord* m_head;
    UIUpdateTable::UpdateTableRecord* m_tail;
    UIUpdateTable::UpdateTableRecord* m_freelist;
};

#endif
