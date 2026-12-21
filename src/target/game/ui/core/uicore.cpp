#include "target/game/ui/core/uicore.h"
#include <string.h>

GetVariableCommandTable* GetVariableCommandTable::s_pInstance;
SetVariableCommandTable* SetVariableCommandTable::s_pInstance;
GetLocalizableCommandTable* GetLocalizableCommandTable::s_pInstance;

GetVariableCommandTable::GetVariableCommandTable() : m_head(NULL), m_tail(NULL), m_freelist(NULL)
{
    GetVariableCommandTableRecord* prev = NULL;
    for (int i = 0; i < 200; i++)
    {
        GetVariableCommandTableRecord* pRecord = new GetVariableCommandTableRecord;
        if (!m_freelist)
        {
            m_freelist = pRecord;
        }
        else
        {
            prev->next = pRecord;
            pRecord->prev = prev;
        }
        prev = pRecord;
    }
}

GetVariableCommandTable::~GetVariableCommandTable()
{
    GetVariableCommandTable::GetVariableCommandTableRecord* record = m_freelist;
    if (m_head)
    {
        m_tail->next = m_freelist;
        m_freelist->prev = m_tail;
        record = m_head;
    }
    do
    {
        GetVariableCommandTable::GetVariableCommandTableRecord* next = record->next;
        delete record;
        record = next;
    } while (record);
}

void GetVariableCommandTable::AddRecord(const char* cmd, CBFunctor1wRet<const char*, char*>& ftor)
{
    GetVariableCommandTableRecord* record = m_freelist;
    m_freelist = record->next;
    if (m_freelist)
    {
        m_freelist->prev = NULL;
    }
    if (!m_head)
    {
        m_head = record;
        record->prev = NULL;
        m_tail = record;
        record->next = NULL;
    }
    else
    {
        m_tail->next = record;
        record->prev = m_tail;
        m_tail = record;
        record->next = NULL;
    }
    record->entry.cmd = cmd;
    record->entry.ftor = &ftor;
}

void GetVariableCommandTable::RemoveRecord(GetVariableCommandTable::GetVariableCommandTableRecord* record)
{
    if (record->prev)
    {
        record->prev->next = record->next;
    }
    if (record->next)
    {
        record->next->prev = record->prev;
    }
    if (m_head == record)
    {
        m_head = record->next;
    }
    if (m_tail == record)
    {
        m_tail = record->prev;
    }
    record->next = record->prev = NULL;
    if (!m_freelist)
    {
        m_freelist = record;
    }
    else
    {
        record->next = m_freelist;
        m_freelist->prev = record;
        m_freelist = record;
    }
    m_freelist->entry.cmd = NULL;
    m_freelist->entry.ftor = NULL;
}

bool GetVariableCommandTable::InstallCommand(const char* command, CBFunctor1wRet<const char*, char*>& ftor)
{
    if (m_freelist)
    {
        for (GetVariableCommandTableRecord* record = m_head; record; record = record->next)
        {
            if (strcmp(record->entry.cmd, command) == 0)
            {
                return false;
            }
        }
        AddRecord(command, ftor);
        return true;
    }
    return false;
}
bool GetVariableCommandTable::UnInstallAllCommands(CBFunctor1wRet<const char*, char*>& ftor)
{
    bool rc = false;
    GetVariableCommandTable::GetVariableCommandTableRecord* record = m_head;
    while (record)
    {
        GetVariableCommandTable::GetVariableCommandTableRecord* next = record->next;
        if (record->entry.ftor == &ftor)
        {
            RemoveRecord(record);
            rc = true;
        }
        record = next;
    }
    return rc;
}

char* GetVariableCommandTable::ExecuteCommand(const char* command, const char* paramString)
{
    GetVariableCommandTableRecord* record = m_head;
    while (record)
    {
        if (strcmp(record->entry.cmd, command) == 0)
        {
            if (record != m_head)
            {
                if (record == m_tail)
                {
                    m_tail = record->prev;
                }
                else
                {
                    record->next->prev = record->prev;
                }
                record->prev->next = record->next;
                record->prev = NULL;
                record->next = m_head;
                m_head->prev = record;
                m_head = record;
            }
            return (*record->entry.ftor)(paramString);
        }
        record = record->next;
    }
    if (strstr(command, "_exists")) {}
    return NULL;
}

SetVariableCommandTable::SetVariableCommandTable() : m_head(NULL), m_tail(NULL), m_freelist(NULL)
{
    SetVariableCommandTableRecord* prev = NULL;
    for (int i = 0; i < 200; i++)
    {
        SetVariableCommandTableRecord* pRecord = new SetVariableCommandTableRecord;
        if (!m_freelist)
        {
            m_freelist = pRecord;
        }
        else
        {
            prev->next = pRecord;
            pRecord->prev = prev;
        }
        prev = pRecord;
    }
}

SetVariableCommandTable::~SetVariableCommandTable()
{
    SetVariableCommandTable::SetVariableCommandTableRecord* record = m_freelist;
    if (m_head)
    {
        m_tail->next = m_freelist;
        m_freelist->prev = m_tail;
        record = m_head;
    }
    do
    {
        SetVariableCommandTable::SetVariableCommandTableRecord* next = record->next;
        delete record;
        record = next;
    } while (record);
}

void SetVariableCommandTable::AddRecord(const char* cmd, CBFunctor2<const char*, const char*>& ftor)
{
    SetVariableCommandTableRecord* record = m_freelist;
    m_freelist = record->next;
    if (m_freelist)
    {
        m_freelist->prev = NULL;
    }
    if (!m_head)
    {
        m_head = record;
        record->prev = NULL;
        m_tail = record;
        record->next = NULL;
    }
    else
    {
        m_tail->next = record;
        record->prev = m_tail;
        m_tail = record;
        record->next = NULL;
    }
    record->entry.cmd = cmd;
    record->entry.ftor = &ftor;
}

void SetVariableCommandTable::RemoveRecord(SetVariableCommandTable::SetVariableCommandTableRecord* record)
{
    if (record->prev)
    {
        record->prev->next = record->next;
    }
    if (record->next)
    {
        record->next->prev = record->prev;
    }
    if (m_head == record)
    {
        m_head = record->next;
    }
    if (m_tail == record)
    {
        m_tail = record->prev;
    }
    record->next = record->prev = NULL;
    if (!m_freelist)
    {
        m_freelist = record;
    }
    else
    {
        record->next = m_freelist;
        m_freelist->prev = record;
        m_freelist = record;
    }
    m_freelist->entry.cmd = NULL;
    m_freelist->entry.ftor = NULL;
}

bool SetVariableCommandTable::InstallCommand(const char* command, CBFunctor2<const char*, const char*>& ftor)
{
    if (m_freelist)
    {
        for (SetVariableCommandTableRecord* record = m_head; record; record = record->next)
        {
            if (strcmp(record->entry.cmd, command) == 0)
            {
                return false;
            }
        }
        AddRecord(command, ftor);
        return true;
    }
    return false;
}

bool SetVariableCommandTable::UnInstallCommand(const char* command)
{
    SetVariableCommandTableRecord* record = m_head;
    while (record)
    {
        if (record->entry.cmd == command || strcmp(record->entry.cmd, command) == 0)
        {
            RemoveRecord(record);
            return true;
        }
        record = record->next;
    }
    return false;
}

bool SetVariableCommandTable::UnInstallAllCommands(CBFunctor2<const char*, const char*>& ftor)
{
    bool rc = false;
    SetVariableCommandTable::SetVariableCommandTableRecord* record = m_head;
    while (record)
    {
        SetVariableCommandTable::SetVariableCommandTableRecord* next = record->next;
        if (record->entry.ftor == &ftor)
        {
            RemoveRecord(record);
            rc = true;
        }
        record = next;
    }
    return rc;
}

void SetVariableCommandTable::ExecuteCommand(const char* command, const char* szCommand, const char* szParams)
{
    SetVariableCommandTableRecord* record = m_head;
    while (record)
    {
        if (strcmp(record->entry.cmd, command) == 0)
        {
            if (record != m_head)
            {
                if (record == m_tail)
                {
                    m_tail = record->prev;
                }
                else
                {
                    record->next->prev = record->prev;
                }
                record->prev->next = record->next;
                record->prev = NULL;
                record->next = m_head;
                m_head->prev = record;
                m_head = record;
            }
            (*record->entry.ftor)(szCommand, szParams);
            return;
        }
        record = record->next;
    }
}

GetLocalizableCommandTable::GetLocalizableCommandTable() : m_head(NULL), m_tail(NULL), m_freelist(NULL)
{
    GetLocalizableCommandTableRecord* prev = NULL;
    for (int i = 0; i < 300; i++)
    {
        GetLocalizableCommandTableRecord* pRecord = new GetLocalizableCommandTableRecord;
        if (!m_freelist)
        {
            m_freelist = pRecord;
        }
        else
        {
            prev->next = pRecord;
            pRecord->prev = prev;
        }
        prev = pRecord;
    }
}

GetLocalizableCommandTable::~GetLocalizableCommandTable()
{
    GetLocalizableCommandTable::GetLocalizableCommandTableRecord* record = m_freelist;
    if (m_head)
    {
        m_tail->next = m_freelist;
        m_freelist->prev = m_tail;
        record = m_head;
    }
    do
    {
        GetLocalizableCommandTable::GetLocalizableCommandTableRecord* next = record->next;
        delete record;
        record = next;
    } while (record);
}

void GetLocalizableCommandTable::AddRecord(const char* cmd, CBFunctor1wRet<const char*, unsigned short*>& ftor)
{
    GetLocalizableCommandTableRecord* record = m_freelist;
    m_freelist = record->next;
    if (m_freelist)
    {
        m_freelist->prev = NULL;
    }
    if (!m_head)
    {
        m_head = record;
        record->prev = NULL;
        m_tail = record;
        record->next = NULL;
    }
    else
    {
        m_tail->next = record;
        record->prev = m_tail;
        m_tail = record;
        record->next = NULL;
    }
    record->entry.cmd = cmd;
    record->entry.ftor = &ftor;
}

void GetLocalizableCommandTable::RemoveRecord(GetLocalizableCommandTable::GetLocalizableCommandTableRecord* record)
{
    if (record->prev)
    {
        record->prev->next = record->next;
    }
    if (record->next)
    {
        record->next->prev = record->prev;
    }
    if (m_head == record)
    {
        m_head = record->next;
    }
    if (m_tail == record)
    {
        m_tail = record->prev;
    }
    record->next = record->prev = NULL;
    if (!m_freelist)
    {
        m_freelist = record;
    }
    else
    {
        record->next = m_freelist;
        m_freelist->prev = record;
        m_freelist = record;
    }
    m_freelist->entry.cmd = NULL;
    m_freelist->entry.ftor = NULL;
}

bool GetLocalizableCommandTable::InstallCommand(const char* command, CBFunctor1wRet<const char*, unsigned short*>& ftor)
{
    if (m_freelist)
    {
        for (GetLocalizableCommandTableRecord* record = m_head; record; record = record->next)
        {
            if (strcmp(record->entry.cmd, command) == 0)
            {
                return false;
            }
        }
        AddRecord(command, ftor);
        return true;
    }
    return false;
}
bool GetLocalizableCommandTable::UnInstallAllCommands(CBFunctor1wRet<const char*, unsigned short*>& ftor)
{
    bool rc = false;
    GetLocalizableCommandTable::GetLocalizableCommandTableRecord* record = m_head;
    while (record)
    {
        GetLocalizableCommandTable::GetLocalizableCommandTableRecord* next = record->next;
        if (record->entry.ftor == &ftor)
        {
            RemoveRecord(record);
            rc = true;
        }
        record = next;
    }
    return rc;
}

unsigned short* GetLocalizableCommandTable::ExecuteCommand(const char* command, const char* paramString)
{
    GetLocalizableCommandTableRecord* record = m_head;
    while (record)
    {
        if (strcmp(record->entry.cmd, command) == 0)
        {
            if (record != m_head)
            {
                if (record == m_tail)
                {
                    m_tail = record->prev;
                }
                else
                {
                    record->next->prev = record->prev;
                }
                record->prev->next = record->next;
                record->prev = NULL;
                record->next = m_head;
                m_head->prev = record;
                m_head = record;
            }
            return (*record->entry.ftor)(paramString);
        }
        record = record->next;
    }
    if (strstr(command, "_exists")) {}
    return NULL;
}
