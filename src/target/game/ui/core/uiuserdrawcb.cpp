#include "target/game/ui/core/uiuserdrawcb.h"
#include "target/game/ui/targets/structdrawcbparams.h"
#include "target/game/ui/core/callback.hpp"
#include <string.h>
#include "common/base/e_standard_macros.h"

structDrawCBparams s_drawCBparams;
UIUserDrawCBTable* UIUserDrawCBTable::s_pInstance;

UIUserDrawCBTable::UIUserDrawCBTable() : m_head(NULL), m_tail(NULL), m_freelist(NULL)
{
    UserDrawCBTableRecord* prev = NULL;
    for (int i = 0; i < 32; i++)
    {
        UserDrawCBTableRecord* pRecord = new UserDrawCBTableRecord;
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

UIUserDrawCBTable::~UIUserDrawCBTable()
{
    UIUserDrawCBTable::UserDrawCBTableRecord* record = m_freelist;
    if (m_head)
    {
        m_tail->next = m_freelist;
        m_freelist->prev = m_tail;
        record = m_head;
    }
    do
    {
        UIUserDrawCBTable::UserDrawCBTableRecord* next = record->next;
        delete record;
        record = next;
    } while (record);
}

void UIUserDrawCBTable::AddRecord(const char* flashName,
                                  CBFunctor2<ERC*, structDrawCBparams*>* ftor,
                                  const char* className)
{
    UserDrawCBTableRecord* newRecord = m_freelist;
    m_freelist = newRecord->next;
    if (m_freelist)
    {
        m_freelist->prev = NULL;
    }
    newRecord->entry.flashName = flashName;
    newRecord->entry.ftor = ftor;
    newRecord->entry.className = className;
    if (!m_head)
    {
        m_head = newRecord;
        newRecord->prev = NULL;
        m_tail = newRecord;
        newRecord->next = NULL;
    }
    else
    {
        m_tail->next = newRecord;
        newRecord->prev = m_tail;
        m_tail = newRecord;
        newRecord->next = NULL;
    }
}

void UIUserDrawCBTable::RemoveRecord(UIUserDrawCBTable::UserDrawCBTableRecord* record)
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
    if (m_freelist->entry.ftor)
    {
        SAFE_DELETE(m_freelist->entry.ftor);
    }
    m_freelist->entry.className = NULL;
}

bool UIUserDrawCBTable::InstallEntry(const char* flashName,
                                     CBFunctor2<ERC*, structDrawCBparams*>* ftor,
                                     const char* name)
{
    if (m_freelist)
    {
        UserDrawCBTableRecord* record = FindEntry(flashName);
        if (record)
        {
            delete ftor;
            return false;
        }
        AddRecord(flashName, ftor, name);
        return true;
    }
    delete ftor;
    return false;
}

bool UIUserDrawCBTable::UnInstallAllName(const char* name)
{
    bool rc = false;
    UserDrawCBTableRecord* record = m_head;
    while (record)
    {
        UserDrawCBTableRecord* next = record->next;
        if (strcmp(record->entry.className, name) == 0)
        {
            RemoveRecord(record);
            rc = true;
        }
        record = next;
    }
    return rc;
}

UIUserDrawCBTable::UserDrawCBTableRecord* UIUserDrawCBTable::FindEntry(const char* flashName)
{
    UserDrawCBTableRecord* record = m_head;
    while (record)
    {
        if (record->entry.flashName == flashName || strcmp(record->entry.flashName, flashName) == 0)
        {
            break;
        }
        record = record->next;
    }
    return record;
}

void UIUserDrawCBTable::ExecuteCallback(ERC* prc, const char* flashName)
{
    UserDrawCBTableRecord* record = FindEntry(flashName);
    if (record)
    {
        if (record && record != m_head)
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
        (*record->entry.ftor)(prc, &s_drawCBparams);
    }
}
