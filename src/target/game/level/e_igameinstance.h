#ifndef TARGET_GAME_LEVEL_E_IGAMEINSTANCE_H
#define TARGET_GAME_LEVEL_E_IGAMEINSTANCE_H

#include "common/engine/graphics/e_rc_enums.h"
#include "common/base/core/e_boundsphere.h"
#include "common/engine/graphics/e_lights.h"
#include "common/base/core/e_vec3.h"
#include "target/game/level/e_instance.h"
#include "common/base/core/e_typeinfo.h"
#include <new>

class DigestGeomShaderPtr;
class EDL;
class ERModel;
class ERShader;
class ETypeInfo;

class InstanceData
{
public:
    InstanceData()
        : m_modelId(0), m_materialColorOverride(0), m_pDigest(NULL), m_nDigest(0), m_pModel(NULL), m_fadeAsWall(false)
    {
    }

    EBoundSphere m_boundSphere;
    EVec3 m_sortPos;
    unsigned int m_modelId;
    unsigned int m_materialColorOverride;
    DigestGeomShaderPtr* m_pDigest;
    int m_nDigest;
    ERModel* m_pModel;
    bool m_fadeAsWall;
    ELights m_lights;
    ELights m_lights2;
};

class DigestGeomShaderPtr
{
public:
    void UpdateShaderFlags(bool&);

    signed short m_nNode;
    signed short m_nNodeStateFlags;
    ERShader* m_pShader;
    unsigned int m_nShaderFlags;
    EDL* m_pDL;
};

class EFile;
class EStream;

class EIGameInstance : public EInstance
{
public:
    E_DECLARE_INSTANCE_TYPE(EIGameInstance, EInstance)
    virtual ~EIGameInstance();
    EIGameInstance();
};

EStream& operator<<(EStream& s, EIGameInstance* pD);
EStream& operator>>(EStream& s, EIGameInstance*& pD);
EFile& operator>>(EFile& s, EIGameInstance*& pD);

#endif
