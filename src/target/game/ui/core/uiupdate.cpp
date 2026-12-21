#include "target/game/ui/core/uiupdate.h"

UIUpdateTable* UIUpdateTable::s_pInstance;

UIUpdateTable::UIUpdateTable() : m_head(NULL), m_tail(NULL), m_freelist(NULL)
{
    UpdateTableRecord* prev = NULL;
    for (int i = 0; i < 64; i++)
    {
        UpdateTableRecord* pRecord = new UpdateTableRecord;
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

UIUpdateTable::~UIUpdateTable()
{
    UIUpdateTable::UpdateTableRecord* record = m_freelist;
    if (m_head)
    {
        m_tail->next = m_freelist;
        m_freelist->prev = m_tail;
        record = m_head;
    }
    do
    {
        UIUpdateTable::UpdateTableRecord* next = record->next;
        delete record;
        record = next;
    } while (record);
}

void UIUpdateTable::AddRecord(UIUpdateTable::UpdateTablePriority priority, CBFunctor0& ftor, const char* name)
{
    UpdateTableRecord* newRecord = m_freelist;
    m_freelist = newRecord->next;
    if (m_freelist)
    {
        m_freelist->prev = NULL;
    }
    newRecord->entry.priority = priority;
    newRecord->entry.ftor = &ftor;
    newRecord->entry.name = name;
    UpdateTableRecord* record = m_head;
    if (!record)
    {
        m_head = newRecord;
        newRecord->prev = NULL;
        m_tail = newRecord;
        newRecord->next = NULL;
        return;
    }
    bool done = false;
    do
    {
        if (record->entry.priority > priority)
        {
            newRecord->prev = record->prev;
            if (record->prev)
            {
                record->prev->next = newRecord;
            }
            else
            {
                m_head = newRecord;
                newRecord->prev = NULL;
            }
            newRecord->next = record;
            record->prev = newRecord;
            done = true;
        }
        else if (!record->next)
        {
            record->next = newRecord;
            newRecord->prev = record;
            m_tail = newRecord;
            newRecord->next = NULL;
            done = true;
        }
        record = record->next;
    } while (!done && record);
}

void UIUpdateTable::RemoveRecord(UIUpdateTable::UpdateTableRecord* record)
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
    m_freelist->entry.priority = eDefaultPriority;
    m_freelist->entry.ftor = NULL;
    m_freelist->entry.name = NULL;
}

bool UIUpdateTable::InstallEntry(UIUpdateTable::UpdateTablePriority priority, CBFunctor0& ftor, const char* name)
{
    if (m_freelist)
    {
        for (UpdateTableRecord* record = m_head; record; record = record->next)
        {
            if (record->entry.ftor == &ftor)
            {
                return false;
            }
        }
        AddRecord(priority, ftor, name);
        return true;
    }
    return false;
}

bool UIUpdateTable::UnInstallEntry(CBFunctor0& ftor)
{
    UpdateTableRecord* record = m_head;
    while (record)
    {
        UpdateTableRecord* next = record->next;
        if (record->entry.ftor == &ftor)
        {
            RemoveRecord(record);
            return true;
        }
        record = next;
    }
    return false;
}

void UIUpdateTable::ExecuteUpdatesPreFlash()
{
    UpdateTableRecord* record = m_head;
    while (record)
    {
        UpdateTableRecord* next = record->next;
        if (record->entry.priority > eFlashPriority_Reserved)
        {
            if (record->entry.ftor)
            {
                (*record->entry.ftor)();
            }
        }
        record = next;
    }
}

void UIUpdateTable::ExecuteUpdatesPostFlash()
{
    UpdateTableRecord* record = m_head;
    while (record)
    {
        UpdateTableRecord* next = record->next;
        if (record->entry.priority <= eFlashPriority_Reserved)
        {
            (*record->entry.ftor)();
        }
        record = next;
    }
}
