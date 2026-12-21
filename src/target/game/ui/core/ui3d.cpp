#include "target/game/ui/core/ui3d.h"
#include "target/game/ui/core/uiupdate.h"
#include "target/game/unlockdisplay.h"
#include "target/game/objectdefinition.h"
#include <string.h>
#include "common/base/e_standard_macros.h"

UI3D* UI3D::s_pInstance;

UI3D::UI3D() : m_head(NULL), m_tail(NULL), m_freelist(NULL)
{
    UI3DRecord* prev = NULL;
    for (int i = 0; i < 16; i++)
    {
        UI3DRecord* pRecord = new UI3DRecord;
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
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &UI3D::Update3D);
    UIUpdateTable::Instance()->InstallEntry(UIUpdateTable::eDefaultPriority, m_updateFtor, "__3D_UPDATE_");
}

UI3D::~UI3D()
{
    UI3D::UI3DRecord* record = m_freelist;
    if (m_head)
    {
        m_tail->next = m_freelist;
        m_freelist->prev = m_tail;
        record = m_head;
    }
    do
    {
        UI3D::UI3DRecord* next = record->next;
        delete record;
        record = next;
    } while (record);
    UIUpdateTable::Instance()->UnInstallEntry(m_updateFtor);
}

void UI3D::AddEntry(const char* flashName,
                    unsigned int characterID,
                    unsigned int modelID,
                    unsigned int animationID,
                    int colorIndex,
                    const char* className)
{
    UI3DRecord* record = m_freelist;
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
    record->entry.characterID = characterID;
    record->entry.modelID = modelID;
    record->entry.animationID = animationID;
    record->entry.colorIndex = colorIndex;
    record->entry.className = className;
    if (!record->entry.pDisplay)
    {
        record->entry.pDisplay = new CUnlockDisplay();
        ObjectDefinition objDef;
        objDef.characterID = characterID;
        objDef.modelID = modelID;
        objDef.animationID = animationID;
        objDef.next = NULL;
        record->entry.pDisplay->SetupForObject(&objDef, EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f),
                                               EVec3(0.0f, 0.0f, -(PI / 60.0f)));
        record->entry.pDisplay->SetDisplayBox(0.4f, 0.4f, 0.6f, 0.6f);
        record->entry.pDisplay->SetDirectLight(0.95f, 0.99f, 0.99f, 0);
        record->entry.pDisplay->SetAmbientLight(0.25f, 0.25f, 0.25f);
        record->entry.pDisplay->SetMultiColorNumber(record->entry.colorIndex);
    }
}

void UI3D::RemoveEntry(UI3D::UI3DRecord* record)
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
    if (m_freelist->entry.pDisplay)
    {
        SAFE_DELETE(m_freelist->entry.pDisplay);
    }
    m_freelist->entry.characterID = 0;
    m_freelist->entry.modelID = 0;
    m_freelist->entry.animationID = 0;
    m_freelist->entry.flashName = NULL;
    m_freelist->entry.className = NULL;
}

bool UI3D::InstallEntry(const char* flashName,
                        unsigned int characterID,
                        unsigned int modelID,
                        unsigned int animationID,
                        const char* className,
                        int colorIndex)
{
    if (m_freelist)
    {
        UI3DRecord* record = FindEntry(flashName);
        if (record)
        {
            if (record->entry.animationID == animationID && record->entry.characterID == characterID &&
                record->entry.modelID == modelID)
            {
                record->entry.pDisplay->SetMultiColorNumber(colorIndex);
                return true;
            }
            RemoveEntry(record);
        }
        AddEntry(flashName, characterID, modelID, animationID, colorIndex, className);
        return true;
    }
    return false;
}

UI3D::UI3DRecord* UI3D::FindEntry(const char* flashName)
{
    UI3DRecord* record;
    for (record = m_head; record; record = record->next)
    {
        if (record->entry.flashName == flashName || !strcmp(record->entry.flashName, flashName))
        {
            break;
        }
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

bool UI3D::UnInstallEntry(const char* flashName)
{
    UI3DRecord* record = FindEntry(flashName);
    if (record)
    {
        RemoveEntry(record);
        return true;
    }
    return false;
}

bool UI3D::UnInstallAllEntries(const char* className)
{
    bool rc = false;
    UI3DRecord* record = m_head;
    while (record)
    {
        UI3DRecord* next = record->next;
        if (record->entry.className == className)
        {
            RemoveEntry(record);
            rc = true;
        }
        record = next;
    }
    return rc;
}

bool UI3D::ContainsEntry(const char* flashName) { return FindEntry(flashName) != NULL; }

void UI3D::Update3D()
{
    for (UI3DRecord* record = m_head; record; record = record->next)
    {
        record->entry.pDisplay->Update();
    }
}

CUnlockDisplay* UI3D::GetDisplayObject(const char* flashName)
{
    UI3DRecord* record = FindEntry(flashName);
    if (record)
    {
        return record->entry.pDisplay;
    }
    return NULL;
}
