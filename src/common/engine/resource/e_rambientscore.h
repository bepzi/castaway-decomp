#ifndef COMMON_ENGINE_RESOURCE_E_RAMBIENTSCORE_H
#define COMMON_ENGINE_RESOURCE_E_RAMBIENTSCORE_H

#include <new>
#include "common/base/core/e_typeinfo.h"

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/engine/resource/e_resource.h"
#include "common/engine/manager/e_ambientscoreman.h"

class EFile;
class ETypeInfo;

struct ER_Point3d
{
    float x;
    float y;
    float z;
};

class ERAmbientSound
{
public:
    enum Flag
    {
        kFlagLooping = 1 << 0,
        kFlagMuffledOutsideRoom = 1 << 1,
        kFlagOutsideBox = 1 << 2,
        kFlagNoTimeFade = 1 << 3,
        kFlagNotInRain = 1 << 4,
        kFlagNotInHeavyWind = 1 << 5,
    };

    enum PositionType
    {
        kPositionPoint = 0,
        kPositionNearListener = 1,
        kPositionInBox = 2,
        kPositionNearListenerOutside = 3,
        kPositionInBoxOutside = 4,
        kPositionNearestAmbientObject = 5,
        kPositionInBoxLightWind = 6,
        kPositionInBoxModerateWind = 7,
        kPositionInBoxHeavyWind = 8,
        kPositionInBoxVeryHeavyWind = 9,
        kPositionInBoxLightRain = 10,
        kPositionInBoxModerateRain = 11,
        kPositionInBoxHeavyRain = 12,
        kPositionInBoxVeryHeavyRain = 13,
    };

public:
    ERAmbientSound();
    void Load(EFile* pFile);

    ER_Point3d m_point1;
    ER_Point3d m_point2;
    unsigned char m_volume;
    unsigned char m_looping;
    unsigned char m_positionType;
    unsigned char m_probability;
    unsigned char m_radius;
    unsigned char m_startTime;
    unsigned char m_endTime;
    unsigned char m_angle;
    unsigned char m_angleVariation;
    unsigned char m_velocity;
    eastl::vector<unsigned int, eastl::allocator> m_samples;
};

class ERAmbientScore : public EResource
{
public:
    E_DECLARE_TYPE(ERAmbientScore, EResource);
    virtual ~ERAmbientScore();
    virtual void Refresh(EFile* pFile);
    ERAmbientScore();
    void Load(EFile* pFile, unsigned int);

    int m_version;
    int m_sign;
    int m_reserved;
    char* m_name;
    int m_size;
    unsigned char m_minSounds;
    unsigned char m_maxSounds;
    unsigned char m_volume;
    eastl::vector<ERAmbientSound, eastl::allocator> m_sounds;
};

extern ETypeInfo* gpTypeInfo_ERAmbientScore;
extern ETypeInfo* gpTypeInfo_ERAnim;
extern ETypeInfo* gpTypeInfo_ERBinary;
extern ETypeInfo* gpTypeInfo_ERCharacter;
extern ETypeInfo* gpTypeInfo_ERDataset;
extern ETypeInfo* gpTypeInfo_EREdithTreeSet;
extern ETypeInfo* gpTypeInfo_EResource;
extern ETypeInfo* gpTypeInfo_ERFlash;
extern ETypeInfo* gpTypeInfo_ERFont;
extern ETypeInfo* gpTypeInfo_ERModel;
extern ETypeInfo* gpTypeInfo_ERShader;
extern ETypeInfo* gpTypeInfo_ERSocialAnimationSet;
extern ETypeInfo* gpTypeInfo_ERSoundEvent;
extern ETypeInfo* gpTypeInfo_ERSoundTrackData;
extern ETypeInfo* gpTypeInfo_ERTexture;
extern ETypeInfo* gpTypeInfo_REffectsAttachment;
extern ETypeInfo* gpTypeInfo_REffectsEmitter;
extern ETypeInfo* gpTypeInfo_REffectsSequencer;
extern ETypeInfo* gpTypeInfo_RParticle;

#endif
