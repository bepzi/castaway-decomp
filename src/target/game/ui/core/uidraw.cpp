#include "target/game/ui/core/uidraw.h"

UIDrawTable* UIDrawTable::s_pInstance = NULL;

UIDrawTable::UIDrawTable() : m_head(NULL), m_tail(NULL), m_freelist(NULL)
{
    DrawTableRecord* prev = NULL;
    for (int i = 0; i < kNumRecords; i++)
    {
        DrawTableRecord* pRecord = new DrawTableRecord;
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

UIDrawTable::~UIDrawTable()
{
    UIDrawTable::DrawTableRecord* record = m_freelist;
    if (m_head)
    {
        m_tail->next = m_freelist;
        m_freelist->prev = m_tail;
        record = m_head;
    }

    do
    {
        UIDrawTable::DrawTableRecord* next = record->next;
        delete record;
        record = next;
    } while (record);
}

void UIDrawTable::AddRecord(UIDrawTable::DrawTablePriority priority, CBFunctor1<ERC*>& ftor, const char* name)
{
    DrawTableRecord* newRecord = m_freelist;
    m_freelist = newRecord->next;
    if (m_freelist)
    {
        m_freelist->prev = NULL;
    }

    newRecord->entry.priority = priority;
    newRecord->entry.ftor = &ftor;
    newRecord->entry.name = name;

    if (!m_head)
    {
        m_head = newRecord;
        newRecord->prev = NULL;
        m_tail = newRecord;
        newRecord->next = NULL;
        return;
    }

    DrawTableRecord* record = m_head;
    bool done = false;
    do
    {
        if (record->entry.priority < priority)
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

void UIDrawTable::RemoveRecord(UIDrawTable::DrawTableRecord* record)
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

bool UIDrawTable::InstallEntry(UIDrawTable::DrawTablePriority priority, CBFunctor1<ERC*>& ftor, const char* name)
{
    if (m_freelist)
    {
        for (DrawTableRecord* record = m_head; record; record = record->next)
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

bool UIDrawTable::UnInstallEntry(CBFunctor1<ERC*>& ftor)
{
    DrawTableRecord* record = m_head;
    while (record)
    {
        DrawTableRecord* next = record->next;
        if (record->entry.ftor == &ftor)
        {
            RemoveRecord(record);
            return true;
        }
        record = next;
    }
    return false;
}

void UIDrawTable::ExecuteDrawsPreFlash(ERC* prc)
{
    DrawTableRecord* record = m_head;
    while (record)
    {
        DrawTableRecord* next = record->next;
        if (record->entry.priority > eFlashPriority_Reserved)
        {
            (*record->entry.ftor)(prc);
        }
        record = next;
    }
}

void UIDrawTable::ExecuteDrawsPostFlash(ERC* prc)
{
    DrawTableRecord* record = m_head;
    while (record)
    {
        DrawTableRecord* next = record->next;
        if (record->entry.priority <= eFlashPriority_Reserved)
        {
            (*record->entry.ftor)(prc);
        }
        record = next;
    }
}
