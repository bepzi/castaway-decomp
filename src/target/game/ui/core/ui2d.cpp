#include "target/game/ui/core/ui2d.h"
#include <string.h>
#include "common/engine/manager/e_shaderman.h"
#include "common/engine/resource/e_rshader.h"
#include "target/game/assets/shaders.h"

UI2D* UI2D::s_pInstance;

UI2D::UI2D() : m_head(NULL), m_tail(NULL), m_freelist(NULL)
{
    UI2DRecord* prev = NULL;
    for (int i = 0; i < 400; i++)
    {
        UI2DRecord* pRecord = new UI2DRecord;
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
    m_placeHolderShader = _shaderman.AddRef(kShader_empty, NULL, 0);
}

UI2D::~UI2D()
{
    if (m_placeHolderShader)
    {
        _shaderman.DelRef(m_placeHolderShader, EResourceManager::ENABLE_CACHING);
    }
    UI2D::UI2DRecord* record = m_freelist;
    if (m_head)
    {
        m_tail->next = m_freelist;
        m_freelist->prev = m_tail;
        record = m_head;
    }
    do
    {
        UI2D::UI2DRecord* next = record->next;
        delete record;
        record = next;
    } while (record);
}

void UI2D::AddEntry(const char* flashName,
                    unsigned int shaderId,
                    ERShader* pShader,
                    const char* className,
                    int colorIndex)
{
    UI2D::UI2DRecord* record = m_freelist;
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
    record->entry.flashName = flashName;
    record->entry.shaderId = shaderId;
    record->entry.colorIndex = colorIndex;
    record->entry.className = className;
    if (pShader)
    {
        pShader->AddRef();
        record->entry.shader = pShader;
        record->entry.asyncLoadPending = false;
    }
    else
    {
        record->entry.shader = (ERShader*)_shaderman.AddRefAsync(shaderId);
        if (record->entry.shader)
        {
            record->entry.asyncLoadPending = false;
        }
        else
        {
            record->entry.asyncLoadPending = true;
        }
    }
    if (record->entry.shader)
    {
        if (record->entry.shader->SupportsMultiShaderStates())
        {
            record->entry.asyncStateChangePending = true;
            record->entry.stateRequestSuccess = record->entry.shader->SetShaderASyncForState((unsigned char)colorIndex);
            if (record->entry.stateRequestSuccess)
            {
                record->entry.asyncStateChangePending = record->entry.shader->IsStateChangePending();
                if (!record->entry.asyncStateChangePending)
                {
                    record->entry.extraAddRefedID =
                        record->entry.shader->GetMultiShaderStateID((unsigned char)colorIndex);
                    if (record->entry.extraAddRefedID)
                    {
                        _shaderman.AddRef(record->entry.extraAddRefedID, NULL, 0);
                    }
                }
            }
        }
        else
        {
            record->entry.asyncStateChangePending = false;
        }
    }
}

void UI2D::RemoveEntry(UI2D::UI2DRecord* record)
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
    if (record->entry.extraAddRefedID)
    {
        _shaderman.DelRef(record->entry.extraAddRefedID, EResourceManager::ENABLE_CACHING);
    }
    if (record->entry.asyncLoadPending)
    {
        _shaderman.DelRefAsync(m_freelist->entry.shaderId, EResourceManager::ENABLE_CACHING);
    }
    else if (m_freelist->entry.shader)
    {
        m_freelist->entry.shader->DelRef();
    }
    m_freelist->entry.flashName = NULL;
    m_freelist->entry.shaderId = 0;
    m_freelist->entry.colorIndex = 0;
    m_freelist->entry.className = NULL;
    m_freelist->entry.shader = NULL;
    m_freelist->entry.asyncLoadPending = false;
    m_freelist->entry.asyncStateChangePending = false;
    m_freelist->entry.extraAddRefedID = 0;
    m_freelist->entry.stateRequestSuccess = 0;
}

bool UI2D::InstallEntry(const char* flashName, unsigned int shaderId, const char* className, int colorIndex)
{
    if (m_freelist)
    {
        UI2DRecord* record = FindEntry(flashName);
        if (record)
        {
            RemoveEntry(record);
        }
        AddEntry(flashName, shaderId, NULL, className, colorIndex);
        return true;
    }
    return false;
}

bool UI2D::InstallEntry(const char* flashName, ERShader* pShader, const char* className, int colorIndex)
{
    if (!pShader)
    {
        return false;
    }
    if (m_freelist)
    {
        UI2DRecord* record = FindEntry(flashName);
        if (record)
        {
            RemoveEntry(record);
        }
        AddEntry(flashName, 0, pShader, className, colorIndex);
        return true;
    }
    return false;
}

UI2D::UI2DRecord* UI2D::FindEntry(const char* flashName)
{
    UI2DRecord* record = m_head;
    while (record)
    {
        if (record->entry.flashName == flashName || strcmp(record->entry.flashName, flashName) == 0)
        {
            break;
        }
        record = record->next;
    }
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
    return record;
}

bool UI2D::UnInstallEntry(const char* flashName)
{
    UI2DRecord* record = FindEntry(flashName);
    if (record)
    {
        RemoveEntry(record);
        return true;
    }
    return false;
}

bool UI2D::UnInstallAllEntries(const char* className)
{
    bool rc = false;
    UI2DRecord* record = m_head;
    while (record)
    {
        UI2DRecord* next = record->next;
        if (record->entry.className == className)
        {
            RemoveEntry(record);
            rc = true;
        }
        record = next;
    }
    return rc;
}

bool UI2D::ContainsEntry(const char* flashName) { return FindEntry(flashName) != NULL; }

ERShader* UI2D::GetShader(const char* flashName)
{
    UI2DRecord* record = FindEntry(flashName);
    if (record)
    {
        if (record->entry.asyncLoadPending || !record->entry.shader)
        {
            record->entry.shader = (ERShader*)_shaderman.GetRef(record->entry.shaderId);
            if (record->entry.shader)
            {
                if (record->entry.shader->SupportsMultiShaderStates())
                {
                    record->entry.stateRequestSuccess =
                        record->entry.shader->SetShaderASyncForState((unsigned char)record->entry.colorIndex);
                    record->entry.asyncStateChangePending = true;
                }
                record->entry.asyncLoadPending = false;
            }
            else
            {
                return m_placeHolderShader;
            }
        }
        if (record->entry.asyncStateChangePending)
        {
            if (record->entry.stateRequestSuccess)
            {
                record->entry.shader->Update(0.0f, 0, 0, 0);
                record->entry.asyncStateChangePending = record->entry.shader->IsStateChangePending();
                if (!record->entry.asyncStateChangePending)
                {
                    record->entry.extraAddRefedID =
                        record->entry.shader->GetMultiShaderStateID((unsigned char)record->entry.colorIndex);
                    if (record->entry.extraAddRefedID)
                    {
                        _shaderman.AddRef(record->entry.extraAddRefedID, NULL, 0);
                    }
                }
                else
                {
                    return m_placeHolderShader;
                }
            }
            else
            {
                record->entry.stateRequestSuccess =
                    record->entry.shader->SetShaderASyncForState((unsigned char)record->entry.colorIndex);
                return m_placeHolderShader;
            }
        }
        if (record->entry.shader->SupportsMultiShaderStates())
        {
            if (!record->entry.shader->SetShaderASyncForState((unsigned char)record->entry.colorIndex))
            {
                return m_placeHolderShader;
            }
            record->entry.shader->Update(0.0f, 0, 0, 0);
            if (record->entry.colorIndex != record->entry.shader->GetCurrentGraphicsState())
            {
                return m_placeHolderShader;
            }
        }
        return record->entry.shader;
    }
    return NULL;
}
