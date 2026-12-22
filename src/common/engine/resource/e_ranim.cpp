#include "common/engine/resource/e_ranim.h"
#include "common/base/core/e_debug.h"
#include "common/base/core/e_dataheader.h"
#include "common/base/core/e_file.h"
#include "common/engine/manager/e_soundeventman.h"
#include "common/engine/resource/e_rsoundevent.h"
#include <stddef.h>
#include <string.h>
#include "common/base/core/e_typeinfo.h"
#include "common/engine/graphics/e_morphweightchannelnodedatapos.h"
#include "common/engine/graphics/e_animnodedatapos.h"
#include "target/game/assets/animations.h"

unsigned long ERAnim::m_allocatedAnims;
E_IMPLEMENT_TYPE(ERAnim, 1);
ERAnim::ERAnim()
{
    m_nFrames = 0;
    m_vTransAccum = m_vRotAccum = EVec3(1.0f);
    m_allocatedAnims++;
}

static const unsigned int exceptionTable[2] = { kAnimation_a2o_flamingo_kick, 109113228 };

static bool IsExceptionAnim(const EResource* pRes)
{
    // RETAIL BUG: sizeof is in bytes, so this reads 6 words past the 2-entry table (retail-bugs.md 14)
    for (unsigned int i = 0; i < sizeof(exceptionTable); i++)
    {
        if (exceptionTable[i] == pRes->GetResId())
        {
            return true;
        }
    }
    return false;
}

static void AddRefNoteSoundEffects(TArray<EAnimNote, TArrayERAnimAllocator>& notes)
{
    int nNotes = notes.GetSize();
    for (int i = 0; i < nNotes; i++)
    {
        EAnimNote& note = notes[i];
        if (note.m_kind != anim::kSound)
        {
            continue;
        }

        unsigned int id = EResourceManager::CalcId(note.m_value, true);
        ERSoundEvent* pSoundEvent = (ERSoundEvent*)g_soundeventman.AddRef(id, NULL, 0);
        if (pSoundEvent)
        {
            pSoundEvent->AddRefSoundsEffects();
            g_soundeventman.DelRef(id, EResourceManager::ENABLE_CACHING);
        }
    }
}

static void DelRefNoteSoundEffects(TArray<EAnimNote, TArrayERAnimAllocator>& notes)
{
    int nNotes = notes.GetSize();
    for (int i = 0; i < nNotes; i++)
    {
        EAnimNote& note = notes[i];
        if (note.m_kind != anim::kSound)
        {
            continue;
        }

        unsigned int id = EResourceManager::CalcId(note.m_value, true);
        ERSoundEvent* pSoundEvent = (ERSoundEvent*)g_soundeventman.AddRef(id, NULL, 0);
        if (pSoundEvent)
        {
            pSoundEvent->DelRefSoundsEffectsAsync();
            g_soundeventman.DelRef(id, EResourceManager::ENABLE_CACHING);
        }
    }
}

ERAnim::~ERAnim()
{
    m_allocatedAnims--;
    if (IsExceptionAnim(this))
    {
        DelRefNoteSoundEffects(m_notes);
    }
}

unsigned int CopyERAnimNodeArray(TArray<EAnimNodeDataPos, TArrayERAnimAllocator>& array, char* buff)
{
    unsigned int size;
    char* start = buff;
    memcpy(&size, buff, sizeof(size));
    buff += sizeof(size);
    array.SetSize(size, 0);

    for (int i = 0; i < (int)size; i++)
    {
        memcpy(&array[i].rot, buff, sizeof(array[i].rot));
        buff += sizeof(array[i].rot);
        memcpy(&array[i].scale, buff, sizeof(array[i].scale));
        buff += sizeof(array[i].scale);
        memcpy(&array[i].trans, buff, sizeof(array[i].trans));
        buff += sizeof(array[i].trans);
        memcpy(&array[i].visibility, buff, sizeof(array[i].visibility));
        buff += sizeof(array[i].visibility);
        memcpy(&array[i].lightColor, buff, sizeof(array[i].lightColor));
        buff += sizeof(array[i].lightColor);
        memcpy(&array[i].lightIntensity, buff, sizeof(array[i].lightIntensity));
        buff += sizeof(array[i].lightIntensity);
        memcpy(&array[i].lightAttenuationStart, buff, sizeof(array[i].lightAttenuationStart));
        buff += sizeof(array[i].lightAttenuationStart);
        memcpy(&array[i].cameraFOV, buff, sizeof(array[i].cameraFOV));
        buff += sizeof(array[i].cameraFOV);
    }

    return buff - start;
}

static inline unsigned int CopyERAnimMorphWeightChannelArray(
    TArray<EMorphWeightChannelNodeDataPos, TArrayERAnimAllocator>& array,
    char* buff)
{
    unsigned int size;
    char* start = buff;
    memcpy(&size, buff, sizeof(size));
    buff += sizeof(size);
    array.SetSize(size, 0);
    for (int i = 0; i < (int)size; i++)
    {
        memcpy(&array[i].m_morphWeightChannelPos, buff, sizeof(array[i].m_morphWeightChannelPos));
        buff += sizeof(array[i].m_morphWeightChannelPos);
    }
    return buff - start;
}

static inline unsigned int CopyERAnimFloatArray(TArray<float, TArrayERAnimAllocator>& array, char* buff)
{
    unsigned int size;
    char* start = buff;
    memcpy(&size, buff, sizeof(size));
    buff += sizeof(size);
    array.SetSize(size, 0);
    for (int i = 0; i < (int)size; i++)
    {
        memcpy(&array[i], buff, sizeof(array[i]));
        buff += sizeof(array[i]);
    }
    return buff - start;
}

inline unsigned int ERAnimBitArray::Copy(char* buff)
{
    unsigned int size;
    char* start = buff;
    memcpy(&size, buff, sizeof(size));
    buff += sizeof(size);
    SetSize(0, 0);
    SetSize(size, 0);
    int count = GetElementCount();
    memcpy(m_p, buff, count * sizeof(*m_p));
    buff += count * sizeof(*m_p);
    return buff - start;
}

static inline unsigned int CopyERAnimDef(EAnimDef& def, char* buff)
{
    char* start = buff;
    memcpy(&def.fps, buff, sizeof(def.fps));
    buff += sizeof(def.fps);
    memcpy(&def.intensity, buff, sizeof(def.intensity));
    buff += sizeof(def.intensity);
    memcpy(&def.flags, buff, sizeof(def.flags));
    buff += sizeof(def.flags);
    memcpy(&def.blendType, buff, sizeof(def.blendType));
    buff += sizeof(def.blendType);
    memcpy(&def.blendM1, buff, sizeof(def.blendM1));
    buff += sizeof(def.blendM1);
    memcpy(&def.blendM2, buff, sizeof(def.blendM2));
    buff += sizeof(def.blendM2);
    memcpy(&def.blendDuration, buff, sizeof(def.blendDuration));
    buff += sizeof(def.blendDuration);
    memcpy(&def.blendSpeed, buff, sizeof(def.blendSpeed));
    buff += sizeof(def.blendSpeed);
    memcpy(&def.rotAccum, buff, sizeof(def.rotAccum));
    buff += sizeof(def.rotAccum);
    memcpy(&def.endAction, buff, sizeof(def.endAction));
    buff += sizeof(def.endAction);
    return buff - start;
}

static inline unsigned int CopyERAnimEventArray(TArray<EAnimEvent, TArrayERAnimAllocator>& array, char* buff)
{
    unsigned int size;
    char* start = buff;
    memcpy(&size, buff, sizeof(size));
    buff += sizeof(size);
    array.SetSize(size, 0);

    for (int i = 0; i < (int)size; i++)
    {
        memcpy(&array[i].mOrient, buff, sizeof(array[i].mOrient));
        memcpy(&array[i].nNode, buff + offsetof(EAnimEvent, nNode), sizeof(array[i].nNode));
        memcpy(&array[i].frame, buff + offsetof(EAnimEvent, frame), sizeof(array[i].frame));
        memcpy(&array[i].data, buff + offsetof(EAnimEvent, data), sizeof(array[i].data));
        memcpy(&array[i].type, buff + offsetof(EAnimEvent, type), sizeof(array[i].type));
        buff += sizeof(EAnimEvent);
    }
    return buff - start;
}

static inline void ReadERAnimNodeArray(EFile* s, TArray<EAnimNodeDataPos, TArrayERAnimAllocator>& array)
{
    int size;
    s->Read(&size, sizeof(size));
    array.SetSize(size, 0);

    for (int i = 0; i < size; i++)
    {
        s->Read(&array[i].rot, sizeof(array[i].rot));
        s->Read(&array[i].scale, sizeof(array[i].scale));
        s->Read(&array[i].trans, sizeof(array[i].trans));
        s->Read(&array[i].visibility, sizeof(array[i].visibility));
        s->Read(&array[i].lightColor, sizeof(array[i].lightColor));
        s->Read(&array[i].lightIntensity, sizeof(array[i].lightIntensity));
        s->Read(&array[i].lightAttenuationStart, sizeof(array[i].lightAttenuationStart));
        s->Read(&array[i].cameraFOV, sizeof(array[i].cameraFOV));
    }
}

static inline void ReadERAnimMorphWeightChannelArray(
    EFile* s,
    TArray<EMorphWeightChannelNodeDataPos, TArrayERAnimAllocator>& array)
{
    int size;
    s->Read(&size, sizeof(size));
    array.SetSize(size, 0);
    for (int i = 0; i < size; i++)
    {
        s->Read(&array[i].m_morphWeightChannelPos, sizeof(array[i].m_morphWeightChannelPos));
    }
}

static inline void ReadERAnimFloatArray(EFile* s, TArray<float, TArrayERAnimAllocator>& array)
{
    int size;
    s->Read(&size, sizeof(size));
    array.SetSize(size, 0);
    for (int i = 0; i < size; i++)
    {
        s->Read(&array[i], sizeof(array[i]));
    }
}

inline void ERAnimBitArray::Read(EFile* s)
{
    int size;
    s->Read(&size, sizeof(size));
    SetSize(0, 0);
    SetSize(size, 0);
    int count = GetElementCount();
    s->Read(m_p, count * sizeof(*m_p));
}

static inline void ReadERAnimNoteArray(EFile* s, TArray<EAnimNote, TArrayERAnimAllocator>& array)
{
    int size;
    s->Read(&size, sizeof(size));
    array.SetSize(size, 0);

    char buffer[512];
    for (int i = 0; i < size; i++)
    {
        s->Read(&array[i].m_time, sizeof(array[i].m_time));
        s->Read(&array[i].m_kind, sizeof(array[i].m_kind));

        int n = 0;
        do
        {
            s->Read(&buffer[n], 1);
        } while (buffer[n++] != 0);
        array[i].m_value = buffer;
    }
}

static inline void ReadERAnimEventArray(EFile* s, TArray<EAnimEvent, TArrayERAnimAllocator>& array)
{
    int size;
    s->Read(&size, sizeof(size));
    array.SetSize(size, 0);
    for (int i = 0; i < size; i++)
    {
        s->Read(&array[i].mOrient, sizeof(array[i].mOrient));
        s->Read(&array[i].nNode, sizeof(array[i].nNode));
        s->Read(&array[i].frame, sizeof(array[i].frame));
        s->Read(&array[i].data, sizeof(array[i].data));
        s->Read(&array[i].type, sizeof(array[i].type));
    }
}

static const unsigned int kAnimVersionMin = 18;
static const unsigned int kAnimVersionMorphWeights = 20;
static const unsigned int kAnimVersionOld = 21;
static const unsigned int kAnimVersionMax = 22;

void ERAnim::LoadFromFile(EFile* s, unsigned int version)
{
    s->Read(&m_nFrames, sizeof(m_nFrames));
    s->Read(&m_vTransAccum, sizeof(m_vTransAccum));
    s->Read(&m_vRotAccum, sizeof(m_vRotAccum));
    ReadERAnimNodeArray(s, m_nodes);
    if (version >= kAnimVersionMorphWeights)
    {
        ReadERAnimMorphWeightChannelArray(s, m_morphWeightChannels);
    }

    s->Read(&m_radius, sizeof(m_radius));
    ReadERAnimFloatArray(s, m_constantData);
    m_streamData.Read(s);

    s->Read(&m_def.fps, sizeof(m_def.fps));
    s->Read(&m_def.intensity, sizeof(m_def.intensity));
    s->Read(&m_def.flags, sizeof(m_def.flags));
    s->Read(&m_def.blendType, 1);
    s->Read(&m_def.blendM1, sizeof(m_def.blendM1));
    s->Read(&m_def.blendM2, sizeof(m_def.blendM2));
    s->Read(&m_def.blendDuration, sizeof(m_def.blendDuration));
    s->Read(&m_def.blendSpeed, sizeof(m_def.blendSpeed));
    s->Read(&m_def.rotAccum, 1);
    s->Read(&m_def.endAction, 1);

    ReadERAnimNoteArray(s, m_notes);
    ReadERAnimEventArray(s, m_events);

    m_duration = 1000.0f * (m_nFrames / m_def.fps);
    if (m_notes.GetSize() && m_notes[m_notes.GetSize() - 1].m_time > m_duration)
    {
        m_duration = m_notes[m_notes.GetSize() - 1].m_time;
    }
}

void ERAnim::Load(EFile* s)
{
    EDataHeader resourceHeader;
    if (resourceHeader.Read(*s, 'ANIM', kAnimVersionMin, kAnimVersionMax))
    {
        E_ASSERT(resourceHeader.GetName());
        SetResSize(resourceHeader.m_nSize);
        LoadFromFile(s, resourceHeader.m_nVersion);
    }
    else
    {
        s->Seek(0, EFile::ST_SET);
        OldLoad(s);
    }

    if (IsExceptionAnim(this))
    {
        AddRefNoteSoundEffects(m_notes);
    }
}

void ERAnim::OldLoad(EFile* s)
{
    EDataHeader resourceHeader;
    if (resourceHeader.Read(*s, 'ANIM', kAnimVersionOld, kAnimVersionOld))
    {
        E_ASSERT(resourceHeader.GetName());
        SetResSize(resourceHeader.m_nSize);
        char* buffer = (char*)MainHeap()->MallocWrapper(resourceHeader.m_nSize, 0);
        s->Read(buffer, resourceHeader.m_nSize);

        char* ptr = buffer;
        memcpy(&m_nFrames, ptr, sizeof(m_nFrames));
        memcpy(&m_vTransAccum, ptr + sizeof(m_nFrames), sizeof(m_vTransAccum));
        memcpy(&m_vRotAccum, ptr + sizeof(m_nFrames) + sizeof(m_vTransAccum), sizeof(m_vRotAccum));
        ptr += sizeof(m_nFrames) + sizeof(m_vTransAccum) + sizeof(m_vRotAccum);
        ptr += CopyERAnimNodeArray(m_nodes, ptr);
        if (resourceHeader.m_nVersion >= kAnimVersionMorphWeights)
        {
            ptr += CopyERAnimMorphWeightChannelArray(m_morphWeightChannels, ptr);
        }

        memcpy(&m_radius, ptr, sizeof(m_radius));
        ptr += sizeof(m_radius);
        ptr += CopyERAnimFloatArray(m_constantData, ptr);
        ptr += m_streamData.Copy(ptr);
        ptr += CopyERAnimDef(m_def, ptr);
        ptr += CopyERAnimEventArray(m_events, ptr);

        m_duration = 1000.0f * (m_nFrames / m_def.fps);
        MainHeap()->Free(buffer);
    }
}

void ERAnim::Refresh(EFile* pFile)
{
    if (pFile)
    {
        Load(pFile);
    }
}
