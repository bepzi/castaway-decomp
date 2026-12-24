#include "common/engine/resource/e_ranim.h"
#include "common/base/core/e_buffercopy.h"
#include "common/base/core/e_debug.h"
#include "common/base/core/e_dataheader.h"
#include "common/base/core/e_file.h"
#include "common/engine/manager/e_soundeventman.h"
#include "common/engine/resource/e_rsoundevent.h"
#include <string.h>
#include "common/base/core/e_typeinfo.h"
#include "target/game/assets/animations.h"

unsigned long ERAnim::m_allocatedAnims = 0;
E_IMPLEMENT_TYPE(ERAnim, 1);
E_IMPLEMENT_TYPE_STREAMING(ERAnim)
ERAnim::ERAnim()
{
    m_nFrames = 0;
    m_vTransAccum = m_vRotAccum = EVec3(1.0f);
    m_allocatedAnims++;
}

const EAnimEvent* ERAnim::FindEvent(EAnimEventType type, int frame) const
{
    for (int i = 0; i < m_events.GetSize(); i++)
    {
        if (m_events[i].type == type && m_events[i].frame == frame)
        {
            return &m_events[i];
        }
    }
    return NULL;
}

#if defined(EA_PLATFORM_PS2)
static const unsigned int exceptionTable[] = { kAnimation_a2o_flamingo_kick };
#else
static const unsigned int exceptionTable[] = { kAnimation_a2o_flamingo_kick, 109113228 };
#endif

inline bool ERAnim::IsExceptionAnim() const
{
    // RETAIL BUG: sizeof is in bytes, so this reads past the end of the table (retail-bugs.md 14)
    for (unsigned int i = 0; i < sizeof(exceptionTable); i++)
    {
        if (GetResId() == exceptionTable[i])
        {
            return true;
        }
    }
    return false;
}

inline void ERAnim::AddRefNoteSoundEffects()
{
    int nNotes = m_notes.GetSize();
    for (int i = 0; i < nNotes; i++)
    {
        EAnimNote& note = m_notes[i];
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

inline void ERAnim::DelRefNoteSoundEffects()
{
    int nNotes = m_notes.GetSize();
    for (int i = 0; i < nNotes; i++)
    {
        EAnimNote& note = m_notes[i];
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
    if (IsExceptionAnim())
    {
        DelRefNoteSoundEffects();
    }
}

unsigned int CopyERAnimNodeArray(TArray<EAnimNodeDataPos, TArrayERAnimAllocator>& array, char* buff)
{
    unsigned int size;
    char* start = buff;
    buff += CopyFromBuffer(size, buff);
    array.SetSize(size, 0);

    for (int i = 0; i < (int)size; i++)
    {
        buff += CopyFromBuffer(array[i].rot, buff);
        buff += CopyFromBuffer(array[i].scale, buff);
        buff += CopyFromBuffer(array[i].trans, buff);
        buff += CopyFromBuffer(array[i].visibility, buff);
        buff += CopyFromBuffer(array[i].lightColor, buff);
        buff += CopyFromBuffer(array[i].lightIntensity, buff);
        buff += CopyFromBuffer(array[i].lightAttenuationStart, buff);
        buff += CopyFromBuffer(array[i].cameraFOV, buff);
    }

    return buff - start;
}

unsigned int CopyERAnimMorphWeightChannelArray(TArray<EMorphWeightChannelNodeDataPos, TArrayERAnimAllocator>& array,
                                               char* buff)
{
    unsigned int size;
    char* start = buff;
    buff += CopyFromBuffer(size, buff);
    array.SetSize(size, 0);
    for (int i = 0; i < (int)size; i++)
    {
        buff += CopyFromBuffer(array[i].m_morphWeightChannelPos, buff);
    }
    return buff - start;
}

unsigned int CopyERAnimFloatArray(TArray<float, TArrayERAnimAllocator>& array, char* buff)
{
    unsigned int size;
    char* start = buff;
    buff += CopyFromBuffer(size, buff);
    array.SetSize(size, 0);
    for (int i = 0; i < (int)size; i++)
    {
        buff += CopyFromBuffer(array[i], buff);
    }
    return buff - start;
}

inline unsigned int ERAnimBitArray::Copy(char* buff)
{
    unsigned int size;
    char* start = buff;
    buff += CopyFromBuffer(size, buff);
    SetSize(0, 0);
    SetSize(size, 0);
    int count = GetElementCount();
    memcpy(m_p, buff, count * sizeof(*m_p));
    buff += count * sizeof(*m_p);
    return buff - start;
}

unsigned int CopyERAnimEventArray(TArray<EAnimEvent, TArrayERAnimAllocator>& array, char* buff)
{
    unsigned int size;
    char* start = buff;
    buff += CopyFromBuffer(size, buff);
    array.SetSize(size, 0);

    for (int i = 0; i < (int)size; i++)
    {
        buff += CopyFromBuffer(array[i].mOrient, buff);
        buff += CopyFromBuffer(array[i].nNode, buff);
        buff += CopyFromBuffer(array[i].frame, buff);
        buff += CopyFromBuffer(array[i].data, buff);
        buff += CopyFromBuffer(array[i].type, buff);
    }
    return buff - start;
}

void ReadERAnimNoteArray(TArray<EAnimNote, TArrayERAnimAllocator>& array, EFile* s)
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

void ReadERAnimNodeArray(TArray<EAnimNodeDataPos, TArrayERAnimAllocator>& array, EFile* s)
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

void ReadERAnimMorphWeightChannelArray(TArray<EMorphWeightChannelNodeDataPos, TArrayERAnimAllocator>& array, EFile* s)
{
    int size;
    s->Read(&size, sizeof(size));
    array.SetSize(size, 0);
    for (int i = 0; i < size; i++)
    {
        s->Read(&array[i].m_morphWeightChannelPos, sizeof(array[i].m_morphWeightChannelPos));
    }
}

void ReadERAnimFloatArray(TArray<float, TArrayERAnimAllocator>& array, EFile* s)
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

void ReadERAnimEventArray(TArray<EAnimEvent, TArrayERAnimAllocator>& array, EFile* s)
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
    ReadERAnimNodeArray(m_nodes, s);
    if (version >= kAnimVersionMorphWeights)
    {
        ReadERAnimMorphWeightChannelArray(m_morphWeightChannels, s);
    }

    s->Read(&m_radius, sizeof(m_radius));
    ReadERAnimFloatArray(m_constantData, s);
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

    ReadERAnimNoteArray(m_notes, s);
    ReadERAnimEventArray(m_events, s);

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

    if (IsExceptionAnim())
    {
        AddRefNoteSoundEffects();
    }
}

void ERAnim::OldLoadFromFile(EFile* s, unsigned int version)
{
    s->Read(&m_nFrames, sizeof(m_nFrames));
    s->Read(&m_vTransAccum, sizeof(m_vTransAccum));
    s->Read(&m_vRotAccum, sizeof(m_vRotAccum));
    ReadERAnimNodeArray(m_nodes, s);
    if (version >= kAnimVersionMorphWeights)
    {
        ReadERAnimMorphWeightChannelArray(m_morphWeightChannels, s);
    }

    s->Read(&m_radius, sizeof(m_radius));
    ReadERAnimFloatArray(m_constantData, s);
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

    ReadERAnimEventArray(m_events, s);

    m_duration = 1000.0f * (m_nFrames / m_def.fps);
}

void ERAnim::OldLoad(EFile* s)
{
    EDataHeader resourceHeader;
    if (resourceHeader.Read(*s, 'ANIM', kAnimVersionOld, kAnimVersionOld))
    {
        E_ASSERT(resourceHeader.GetName());
        SetResSize(resourceHeader.m_nSize);
#if defined(EA_PLATFORM_PS2)
        OldLoadFromFile(s, resourceHeader.m_nVersion);
        return;
#endif

        char* buffer = (char*)MainHeap()->MallocWrapper(resourceHeader.m_nSize, 0);
        s->Read(buffer, resourceHeader.m_nSize);

        char* ptr = buffer;
        ptr += CopyFromBuffer(m_nFrames, ptr);
        ptr += CopyFromBuffer(m_vTransAccum, ptr);
        ptr += CopyFromBuffer(m_vRotAccum, ptr);

        ptr += CopyERAnimNodeArray(m_nodes, ptr);
        if (resourceHeader.m_nVersion >= kAnimVersionMorphWeights)
        {
            ptr += CopyERAnimMorphWeightChannelArray(m_morphWeightChannels, ptr);
        }

        ptr += CopyFromBuffer(m_radius, ptr);
        ptr += CopyERAnimFloatArray(m_constantData, ptr);
        ptr += m_streamData.Copy(ptr);

        ptr += CopyFromBuffer(m_def.fps, ptr);
        ptr += CopyFromBuffer(m_def.intensity, ptr);
        ptr += CopyFromBuffer(m_def.flags, ptr);
        ptr += CopyFromBuffer(m_def.blendType, ptr);
        ptr += CopyFromBuffer(m_def.blendM1, ptr);
        ptr += CopyFromBuffer(m_def.blendM2, ptr);
        ptr += CopyFromBuffer(m_def.blendDuration, ptr);
        ptr += CopyFromBuffer(m_def.blendSpeed, ptr);
        ptr += CopyFromBuffer(m_def.rotAccum, ptr);
        ptr += CopyFromBuffer(m_def.endAction, ptr);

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
