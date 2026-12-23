#include "common/engine/manager/e_soundtrackdataman.h"
#include "common/base/core/e_debug.h"
#include "common/engine/resource/e_rsoundtrackdata.h"
#include "common/base/core/e_dataheader.h"
#include "common/engine/resource/e_rsoundevent.h"
#include "common/engine/manager/e_soundeventman.h"
#include "common/engine/resource/e_rsoundtrackdata.h"
#include "common/engine/manager/e_audiosampleman.h"
#include "common/base/core/e_typeinfo.h"
#include "common/base/e_standard_macros.h"

E_IMPLEMENT_TYPE(ERSoundEvent, 1);

void TArrayERSoundEventAllocator::Free(void* p) { g_soundeventman.Free(p); }
void* TArrayERSoundEventAllocator::Alloc(unsigned long n) { return g_soundeventman.Alloc(n, 8); }
void* TArrayERSoundEventAllocator::AllocAligned(unsigned long n, unsigned long a)
{ return g_soundeventman.Alloc(n, a); }

ERSoundEvent::ERSoundEvent()
    : m_volume(0)
    , m_eventType(0)
    , m_argsType(0)
    , m_loop(0)
    , m_duckingPri(0)
    , m_controlGroup(0)
    , m_interrupt(0)
    , m_prob(0)
    , m_duck(0)
    , m_pad(0)
    , m_superduck(false)
    , m_minRange(0)
    , m_maxRange(0)
    , m_trackData(NULL)
{
}

inline void ERSoundEvent::operator delete(void* p) { g_soundeventman.Free(p); }
ERSoundEvent::~ERSoundEvent()
{
    if (m_trackData)
    {
        m_trackData->DelRef();
        m_trackData = NULL;
    }
}

static const int kSoundEventVersion = 1;

void ERSoundEvent::Load(EFile* binaryFile)
{
    if (!binaryFile)
    {
        return;
    }

    EDataHeader resourceHeader;
    if (!resourceHeader.Read(*binaryFile, 'SEVT', kSoundEventVersion, kSoundEventVersion))
    {
        return;
    }

    E_ASSERT(resourceHeader.GetName());
    SetResSize(resourceHeader.m_nSize);

    unsigned char c;
    signed char hasTrack;
    unsigned char spl;
    binaryFile->Read(&c, 1);
    m_eventType = c;
    binaryFile->Read(&hasTrack, 1);
    if (hasTrack)
    {
        binaryFile->Read(&c, 1);
        m_argsType = c;
        binaryFile->Read(&c, 1);
        m_duckingPri = c;
        binaryFile->Read(&c, 1);
        m_controlGroup = c;
        binaryFile->Read(&spl, 1);
        binaryFile->Read(&m_volume, sizeof(m_volume));
        binaryFile->Read(&c, 1);
        m_prob = c;
        binaryFile->Read(&c, 1);
        m_loop = c;
        binaryFile->Read(&c, 1);
        m_duck = c;
        binaryFile->Read(&c, 1);
        m_interrupt = c;
        binaryFile->Read(&m_superduck, 1);
        binaryFile->Read(&m_minRange, 1);
        binaryFile->Read(&m_maxRange, 1);

        unsigned int size;
        binaryFile->Read(&size, sizeof(size));
        m_hitlists.SetSize(size, 0);
        for (unsigned int list = 0; list < size; list++)
        {
            TArray<SndEvtHitPatch, TArrayERSoundEventAllocator>& hitpatchlist = m_hitlists[list];
            unsigned int patches;
            binaryFile->Read(&patches, sizeof(patches));
            hitpatchlist.SetSize(patches, 0);
            for (unsigned int patch = 0; patch < patches; patch++)
            {
                binaryFile->Read(&hitpatchlist[patch], sizeof(hitpatchlist[patch]));
            }
        }

        unsigned int trackDataID;
        binaryFile->Read(&trackDataID, sizeof(trackDataID));
        // POTENTIAL RETAIL BUG: Refresh leaks the old one
        m_trackData = (ERSoundTrackData*)g_soundtrackdataman.AddRef(trackDataID, NULL, 0);
    }
}

void ERSoundEvent::Refresh(EFile* pFile)
{
    if (pFile)
    {
        Load(pFile);
    }
}

void ERSoundEvent::AddRefSoundsEffects()
{
    int j;
    int jmax = m_hitlists.GetSize();
    for (j = 0; j < jmax; j++)
    {
        TArray<SndEvtHitPatch, TArrayERSoundEventAllocator>* t = &m_hitlists[j];
        int k;
        int kmax = t->GetSize();
        for (k = 0; k < kmax; k++)
        {
            if ((*t)[k].m_sampleID)
            {
                _pAudiosampleman->AddRef((*t)[k].m_sampleID, NULL, 0);
            }
        }
    }
}

void ERSoundEvent::DelRefSoundsEffectsAsync()
{
    int j;
    int jmax = m_hitlists.GetSize();
    for (j = 0; j < jmax; j++)
    {
        TArray<SndEvtHitPatch, TArrayERSoundEventAllocator>& list = m_hitlists[j];
        int nPatches = list.GetSize();
        // POTENTIAL RETAIL BUG: leaks the references
        if (nPatches > 3)
        {
            return;
        }

        for (int k = 0; k < nPatches; k++)
        {
            if (list[k].m_sampleID)
            {
                _pAudiosampleman->DelRefAsync(list[k].m_sampleID, EResourceManager::ENABLE_CACHING);
            }
        }
    }
}
