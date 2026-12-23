#ifndef COMMON_ENGINE_RESOURCE_E_RANIM_H
#define COMMON_ENGINE_RESOURCE_E_RANIM_H

#include <new>
#include "common/base/core/e_typeinfo.h"

#include "common/base/core/e_mat4.h"
#include "common/base/core/e_string.h"
#include "common/base/core/e_bitarray.h"
#include "common/base/core/e_array.h"
#include "common/engine/graphics/e_animnodedatapos.h"
#include "common/engine/graphics/e_morphweightchannelnodedatapos.h"
#include "common/engine/manager/e_animman.h"
#include "common/engine/resource/eanimdef.h"
#include "common/engine/resource/e_resource.h"
#include "common/base/core/e_vec3.h"

struct EAnimEvent;
struct EAnimNote;
class EFile;
class ETypeInfo;
class TArrayERAnimAllocator;

enum EAnimEventType
{
    E_ANIMEVENT_TYPE_SCRIPT = 0,
    E_ANIMEVENT_TYPE_SOUND = 1,

    E_ANIMEVENT_TYPES_COUNT
};

struct EAnimEvent
{
    EMat4 mOrient;
    int nNode;
    int frame;
    unsigned int data;
    EAnimEventType type;
};

namespace anim
{
    enum PropKind
    {
        kAnchor = 0,
        kFootstep = 1,
        kInterruptable = 2,
        kLeftHand = 3,
        kRightHand = 4,
        kSound = 5,
        kXEvt = 6,
        kRumble = 7,
        kShadowEvt = 8,
        kSplash = 9,
        kParticle = 10,
        kCameraBloom = 11,
        kCameraBlur = 12,
        kFrameEffectsBloom = 13,
        kFrameEffectsMotionBlur = 14,
        kFrameEffectsDepthOfField = 15,
        kParticleContinual = 16,
        kParticleContinualOn = 17,
        kParticleContinualOff = 18,
        kIKLeftHand = 19,
        kIKRightHand = 20,
        kIKLeftFoot = 21,
        kIKRightFoot = 22
    };
} // namespace anim

struct EAnimNote
{
    int m_time;
    int m_kind;
    EString m_value;
};

class ERAnimBitArray : public EBitArray
{
public:
    virtual ~ERAnimBitArray() { Deallocate(); }
    virtual void* AllocateMemory(unsigned long size) { return _animman.Alloc(size, 8); }
    virtual void FreeMemory(void* p)
    {
        if (p)
        {
            _animman.Free(p);
        }
    }
    void Read(EFile* s);
    unsigned int Copy(char* buff);
};

class ERAnim : public EResource
{
public:
    E_DECLARE_TYPE(ERAnim, EResource);
    virtual ~ERAnim();
    void* operator new(size_t size) { return _animman.Alloc(size, 8); }
    void* operator new(size_t, void* p) { return p; }
    void operator delete(void* p) { _animman.Free(p); }
    virtual void Refresh(EFile* pFile);
    ERAnim();
    void LoadFromFile(EFile* s, unsigned int version);
    void Load(EFile* s);
    void OldLoadFromFile(EFile* s, unsigned int version);
    void OldLoad(EFile* s);

    int m_duration;
    int m_nFrames;
    EVec3 m_vTransAccum;
    EVec3 m_vRotAccum;
    TArray<EAnimNodeDataPos, TArrayERAnimAllocator> m_nodes;
    TArray<EMorphWeightChannelNodeDataPos, TArrayERAnimAllocator> m_morphWeightChannels;
    float m_radius;
    TArray<float, TArrayERAnimAllocator> m_constantData;
    ERAnimBitArray m_streamData;
    EAnimDef m_def;
    TArray<EAnimNote, TArrayERAnimAllocator> m_notes;

    friend class EAnimController;

    static unsigned long m_allocatedAnims;

private:
    bool IsExceptionAnim() const;
    void AddRefNoteSoundEffects();
    void DelRefNoteSoundEffects();

    TArray<EAnimEvent, TArrayERAnimAllocator> m_events;
};

class TArrayERAnimAllocator
{
public:
    static void* Alloc(unsigned long n) { return _animman.Alloc(n, 8); }
    static void* AllocAligned(unsigned long n, unsigned long a) { return _animman.Alloc(n, a); }
    static void Free(void* p) { _animman.Free(p); }
};

#endif
