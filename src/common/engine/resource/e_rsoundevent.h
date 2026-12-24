#ifndef COMMON_ENGINE_RESOURCE_E_RSOUNDEVENT_H
#define COMMON_ENGINE_RESOURCE_E_RSOUNDEVENT_H

#include <new>
#include "common/base/core/e_typeinfo.h"

#include "common/engine/resource/e_resource.h"
#include "common/engine/manager/e_soundeventman.h"
#include "common/base/core/e_array.h"
#include "target/game/simulator/core/sndevthitpatch.h"

class EFile;
class ERSoundTrackData;
class ETypeInfo;

class TArrayERSoundEventAllocator
{
public:
    static void Free(void* p) { g_soundeventman.Free(p); }
    static void* Alloc(unsigned long n) { return g_soundeventman.Alloc(n, 8); }
    static void* AllocAligned(unsigned long n, unsigned long a) { return g_soundeventman.Alloc(n, a); }
};

class ERSoundEvent : public EResource
{
public:
    E_DECLARE_INSTANCE_TYPE(ERSoundEvent, EResource);
    virtual ~ERSoundEvent();
    void* operator new(size_t size) { return g_soundeventman.Alloc(size, 8); }
    void* operator new(size_t, void* p) { return p; }
    void operator delete(void* p) { g_soundeventman.Free(p); }
    virtual void Refresh(EFile* pFile);
    int GetEventType() { return m_eventType; }
    int GetProbability() { return m_prob; }
    void SetProbability(int probability) { m_prob = probability; }
    ERSoundEvent();
    void Load(EFile* binaryFile);
    void AddRefSoundsEffects();
    void DelRefSoundsEffectsAsync();

    friend class cTrack;
    friend class cSoundCache;

private:
    unsigned short m_volume;
    unsigned int m_eventType : 5;
    unsigned int m_argsType : 2;
    unsigned int m_loop : 1;
    unsigned int m_duckingPri : 5;
    unsigned int m_controlGroup : 2;
    unsigned int m_interrupt : 1;
    unsigned int m_prob : 7;
    unsigned int m_duck : 2;
    unsigned int m_pad : 1;
    unsigned char m_superduck;
    unsigned char m_minRange;
    unsigned char m_maxRange;
    TArray<TArray<SndEvtHitPatch, TArrayERSoundEventAllocator>, TArrayERSoundEventAllocator> m_hitlists;
    ERSoundTrackData* m_trackData;
};

#endif
