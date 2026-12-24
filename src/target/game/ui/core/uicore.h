#ifndef TARGET_GAME_UI_CORE_UICORE_H
#define TARGET_GAME_UI_CORE_UICORE_H

#include "target/game/ui/core/callback.hpp"
#include "common/base/e_standard_macros.h"

class GetVariableCommandPair
{
public:
    const char* cmd;
    CBFunctor1wRet<const char*, char*>* ftor;
};

class GetVariableCommandTable
{
public:
    static const int kNumRecords = 200;

public:
    class GetVariableCommandTableRecord;
    class GetVariableCommandTableRecord
    {
    public:
        virtual ~GetVariableCommandTableRecord() {}
        GetVariableCommandTableRecord()
        {
            prev = NULL;
            next = NULL;
            entry.cmd = NULL;
            entry.ftor = NULL;
        }

        GetVariableCommandTable::GetVariableCommandTableRecord* prev;
        GetVariableCommandTable::GetVariableCommandTableRecord* next;
        GetVariableCommandPair entry;
    };

    virtual ~GetVariableCommandTable();
    GetVariableCommandTable();
    void AddRecord(const char* cmd, CBFunctor1wRet<const char*, char*>& ftor);
    void RemoveRecord(GetVariableCommandTable::GetVariableCommandTableRecord* record);
    bool InstallCommand(const char* command, CBFunctor1wRet<const char*, char*>& ftor);
    bool UnInstallAllCommands(CBFunctor1wRet<const char*, char*>& ftor);
    char* ExecuteCommand(const char* command, const char* paramString);
    static GetVariableCommandTable* Instance()
    {
        if (!s_pInstance)
        {
            s_pInstance = new GetVariableCommandTable;
        }
        return s_pInstance;
    }
    static void Shutdown()
    {
        if (s_pInstance)
        {
            SAFE_DELETE(s_pInstance);
        }
    }

    static GetVariableCommandTable* s_pInstance;

private:
    GetVariableCommandTable::GetVariableCommandTableRecord* m_head;
    GetVariableCommandTable::GetVariableCommandTableRecord* m_tail;
    GetVariableCommandTable::GetVariableCommandTableRecord* m_freelist;
};

class SetVariableCommandPair
{
public:
    const char* cmd;
    CBFunctor2<const char*, const char*>* ftor;
};

class SetVariableCommandTable
{
public:
    static const int kNumRecords = 200;

public:
    class SetVariableCommandTableRecord;
    class SetVariableCommandTableRecord
    {
    public:
        virtual ~SetVariableCommandTableRecord() {}
        SetVariableCommandTableRecord()
        {
            prev = NULL;
            next = NULL;
            entry.cmd = NULL;
            entry.ftor = NULL;
        }

        SetVariableCommandTable::SetVariableCommandTableRecord* prev;
        SetVariableCommandTable::SetVariableCommandTableRecord* next;
        SetVariableCommandPair entry;
    };

    virtual ~SetVariableCommandTable();
    SetVariableCommandTable();
    void AddRecord(const char* cmd, CBFunctor2<const char*, const char*>& ftor);
    void RemoveRecord(SetVariableCommandTable::SetVariableCommandTableRecord* record);
    bool InstallCommand(const char* command, CBFunctor2<const char*, const char*>& ftor);
    bool UnInstallCommand(const char* command);
    bool UnInstallAllCommands(CBFunctor2<const char*, const char*>& ftor);
    void ExecuteCommand(const char* command, const char* szCommand, const char* szParams);
    static SetVariableCommandTable* Instance()
    {
        if (!s_pInstance)
        {
            s_pInstance = new SetVariableCommandTable;
        }
        return s_pInstance;
    }
    static void Shutdown()
    {
        if (s_pInstance)
        {
            SAFE_DELETE(s_pInstance);
        }
    }

    static SetVariableCommandTable* s_pInstance;

private:
    SetVariableCommandTable::SetVariableCommandTableRecord* m_head;
    SetVariableCommandTable::SetVariableCommandTableRecord* m_tail;
    SetVariableCommandTable::SetVariableCommandTableRecord* m_freelist;
};

class GetLocalizableCommandPair
{
public:
    const char* cmd;
    CBFunctor1wRet<const char*, unsigned short*>* ftor;
};

class GetLocalizableCommandTable
{
public:
    static const int kNumRecords = 300;

public:
    class GetLocalizableCommandTableRecord;
    class GetLocalizableCommandTableRecord
    {
    public:
        virtual ~GetLocalizableCommandTableRecord() {}
        GetLocalizableCommandTableRecord()
        {
            prev = NULL;
            next = NULL;
            entry.cmd = NULL;
            entry.ftor = NULL;
        }

        GetLocalizableCommandTable::GetLocalizableCommandTableRecord* prev;
        GetLocalizableCommandTable::GetLocalizableCommandTableRecord* next;
        GetLocalizableCommandPair entry;
    };

    virtual ~GetLocalizableCommandTable();
    GetLocalizableCommandTable();
    void AddRecord(const char* cmd, CBFunctor1wRet<const char*, unsigned short*>& ftor);
    void RemoveRecord(GetLocalizableCommandTable::GetLocalizableCommandTableRecord* record);
    bool InstallCommand(const char* command, CBFunctor1wRet<const char*, unsigned short*>& ftor);
    bool UnInstallAllCommands(CBFunctor1wRet<const char*, unsigned short*>& ftor);
    unsigned short* ExecuteCommand(const char* command, const char* paramString);
    static GetLocalizableCommandTable* Instance()
    {
        if (!s_pInstance)
        {
            s_pInstance = new GetLocalizableCommandTable;
        }
        return s_pInstance;
    }
    static void Shutdown()
    {
        if (s_pInstance)
        {
            SAFE_DELETE(s_pInstance);
        }
    }

    static GetLocalizableCommandTable* s_pInstance;

private:
    GetLocalizableCommandTable::GetLocalizableCommandTableRecord* m_head;
    GetLocalizableCommandTable::GetLocalizableCommandTableRecord* m_tail;
    GetLocalizableCommandTable::GetLocalizableCommandTableRecord* m_freelist;
};

#endif
