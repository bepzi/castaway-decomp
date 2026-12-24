#include "common/engine/effects/effectsmanager.h"
#include "common/base/core/e_nodelist.h"
#include "common/engine/effects/effect.h"
#include "common/engine/effects/effectsfunctions.h"
#include "common/engine/core/e_engine.h"
#include "common/engine/effects/fastparticleemitter.h"
#include "common/engine/resource/reffects_emitter.h"
#include "common/engine/resource/reffects_sequencer.h"

Effects::EffectsManager* Effects::EffectsManager::s_pSingleton = NULL;

Effects::EffectsManager* Effects::EffectsManager::GetSingleton()
{
    if (!s_pSingleton)
    {
        s_pSingleton = new EffectsManager;
    }
    return s_pSingleton;
}

bool Effects::EffectsManager::Initialize()
{
    if (m_bIsInitialized)
    {
        return false;
    }
    m_bIsInitialized = true;
    return true;
}

bool Effects::EffectsManager::Shutdown() { return true; }

static const int kFramesBeforeDeletion = 3;

void Effects::EffectsManager::Update(float delta)
{
    static int last_frame = -1;
    if (_framecount == last_frame)
    {
        delta = 0.0f;
    }
    last_frame = _framecount;

    if (!m_bIsInitialized)
    {
        return;
    }

    Effects::PreComputeRand32Table();
    NLIteratorPtrType* i = m_activeEffectList.Head();
    while (m_activeEffectList.IsValid(i))
    {
        EffectEntry* pEntry = m_activeEffectList.GetData(i);
        NLIteratorPtrType* next = m_activeEffectList.Next(i);
        if (pEntry->m_pEffect->GetEffectFlag(Effects::kEffectFlagUpdate))
        {
            if (pEntry->m_pEffect->GetEffectFlag(Effects::kEffectFlagFinished))
            {
                RemoveEntryFromList(pEntry, m_activeEffectList, &i);
                ScheduleEffectForDeletion(pEntry);
                i = next;
                continue;
            }

            pEntry->m_pEffect->Update(delta, m_ambientColor);
        }
        i = next;
    }

    NLIteratorPtrType* j = m_deleteEffectList.Head();
    while (j != NULL)
    {
        EffectEntry* pEntry = m_deleteEffectList.GetData(j);
        pEntry->m_framesScheduledForDeletion++;
        if (pEntry->m_framesScheduledForDeletion == kFramesBeforeDeletion)
        {
            delete pEntry->m_pEffect;
            delete pEntry;
            NLIteratorPtrType* next = m_deleteEffectList.Next(j);
            m_deleteEffectList.Remove(j);
            j = next;
        }
        else
        {
            j = m_deleteEffectList.Next(j);
        }
    }
}

bool Effects::EffectsManager::DeleteAll()
{
    NLIteratorPtrType* i = m_activeEffectList.Head();
    while (i != NULL)
    {
        EffectEntry* pEntry = m_activeEffectList.GetData(i);
        NLIteratorPtrType* next = m_activeEffectList.Next(i);
        RemoveEntryFromList(pEntry, m_activeEffectList, &i);
        ScheduleEffectForDeletion(pEntry);
        i = next;
    }
    return true;
}

Effects::FastParticleEmitter* Effects::EffectsManager::CreateEffect(REffectsEmitter& resource,
                                                                    Effects::Effect::ClientParams* pParams)
{
    if (!m_bIsInitialized)
    {
        return NULL;
    }

    Effects::FastParticleEmitter* pEmitter;
    if (pParams)
    {
        pEmitter = new Effects::FastParticleEmitter(*pParams);
    }
    else
    {
        pEmitter = new Effects::FastParticleEmitter();
    }

    if (!pEmitter->Init(resource))
    {
        delete pEmitter;
        return NULL;
    }

    AddEffect(pEmitter);
    return pEmitter;
}

bool Effects::EffectsManager::DeleteEffect(Effects::Effect& effect)
{
    if (!m_bIsInitialized)
    {
        return false;
    }

    NLIteratorPtrType* iter;
    EffectEntry* pEffectEntry = FindEffectInList(&effect, m_activeEffectList, &iter);
    if (pEffectEntry)
    {
        RemoveEntryFromList(pEffectEntry, m_activeEffectList, &iter);
        ScheduleEffectForDeletion(pEffectEntry);
    }
    return true;
}

void Effects::EffectsManager::ScheduleEffectForDeletion(EffectEntry* pEntry)
{
    if (!pEntry->m_bIsScheduledForDeletion)
    {
        pEntry->m_bIsScheduledForDeletion = true;
        AddEntryToList(pEntry, m_deleteEffectList);
    }
}

bool Effects::EffectsManager::AddEffect(Effects::Effect* pEffect)
{
    EffectEntry* pEntry = new EffectEntry(pEffect);
    bool result = AddEntryToList(pEntry, m_activeEffectList);
    if (!result)
    {
        delete pEffect;
        delete pEntry;
    }
    return result;
}

bool Effects::EffectsManager::AddEntryToList(Effects::EffectsManager::EffectEntry* pEntry,
                                             TNodeList<Effects::EffectsManager::EffectEntry*>& list)
{
    if (!pEntry)
    {
        return false;
    }
    list.AddTail(pEntry);
    return true;
}

bool Effects::EffectsManager::RemoveEntryFromList(Effects::EffectsManager::EffectEntry* pEntry,
                                                  TNodeList<Effects::EffectsManager::EffectEntry*>& list,
                                                  NLIteratorPtrType** ppIter)
{
    if (!pEntry)
    {
        return false;
    }

    NLIteratorPtrType* i;
    if (ppIter)
    {
        i = *ppIter;
    }
    else
    {
        i = list.Search(pEntry);
    }

    if (i)
    {
        list.Remove(i);
        return true;
    }
    return false;
}

Effects::EffectsManager::EffectEntry* Effects::EffectsManager::FindEffectInList(
    Effects::Effect* pEffect,
    TNodeList<Effects::EffectsManager::EffectEntry*>& list,
    NLIteratorPtrType** ppIter)
{
    for (NLIteratorPtrType* i = list.Head(); i; i = list.Next(i))
    {
        EffectEntry* pEntry = list.GetData(i);
        if (pEntry->m_pEffect == pEffect)
        {
            if (ppIter)
            {
                *ppIter = i;
            }
            return pEntry;
        }
    }
    return NULL;
}

bool Effects::EffectsManager::ForEachActiveEffect(Effects::EffectsVisitor& visitor)
{ return ForEachEffectInList(visitor, m_activeEffectList); }

bool Effects::EffectsManager::ForEachDeletedEffect(Effects::EffectsVisitor& visitor)
{ return ForEachEffectInList(visitor, m_deleteEffectList); }

bool Effects::EffectsManager::ForEachEffectInList(Effects::EffectsVisitor& visitor,
                                                  TNodeList<Effects::EffectsManager::EffectEntry*>& list)
{
    for (NLIteratorPtrType* i = list.Head(); i; i = list.Next(i))
    {
        bool result = list.GetData(i)->m_pEffect->Accept(visitor);
        if (!result)
        {
            return result;
        }
    }
    return true;
}
