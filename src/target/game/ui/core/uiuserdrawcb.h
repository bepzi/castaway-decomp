#ifndef TARGET_GAME_UI_CORE_UIUSERDRAWCB_H
#define TARGET_GAME_UI_CORE_UIUSERDRAWCB_H

#include "common/base/e_standard_macros.h"
#include "target/game/ui/targets/structdrawcbparams.h"

class ERC;
template <class P1, class P2>
class CBFunctor2;

class UserDrawCBTableEntry
{
public:
    const char* flashName;
    CBFunctor2<ERC*, structDrawCBparams*>* ftor;
    const char* className;
};

class UIUserDrawCBTable
{
public:
    static const int kNumRecords = 32;

public:
    class UserDrawCBTableRecord;
    class UserDrawCBTableRecord
    {
    public:
        virtual ~UserDrawCBTableRecord() {}
        UserDrawCBTableRecord()
        {
            prev = NULL;
            next = NULL;
            entry.flashName = NULL;
            entry.ftor = NULL;
            entry.className = NULL;
        }

        UIUserDrawCBTable::UserDrawCBTableRecord* prev;
        UIUserDrawCBTable::UserDrawCBTableRecord* next;
        UserDrawCBTableEntry entry;
    };

    virtual ~UIUserDrawCBTable();
    static UIUserDrawCBTable* Instance()
    {
        if (!s_pInstance)
        {
            s_pInstance = new UIUserDrawCBTable;
        }
        return s_pInstance;
    }
    UIUserDrawCBTable();
    void AddRecord(const char* flashName, CBFunctor2<ERC*, structDrawCBparams*>* ftor, const char* className);
    void RemoveRecord(UIUserDrawCBTable::UserDrawCBTableRecord* record);
    bool InstallEntry(const char* flashName, CBFunctor2<ERC*, structDrawCBparams*>* ftor, const char* name);
    bool UnInstallAllName(const char* name);
    UIUserDrawCBTable::UserDrawCBTableRecord* FindEntry(const char* flashName);
    void ExecuteCallback(ERC* prc, const char* flashName);
    static void Shutdown()
    {
        if (s_pInstance)
        {
            SAFE_DELETE(s_pInstance);
        }
    }

    static UIUserDrawCBTable* s_pInstance;

private:
    UIUserDrawCBTable::UserDrawCBTableRecord* m_head;
    UIUserDrawCBTable::UserDrawCBTableRecord* m_tail;
    UIUserDrawCBTable::UserDrawCBTableRecord* m_freelist;
};

extern structDrawCBparams s_drawCBparams;

#endif
