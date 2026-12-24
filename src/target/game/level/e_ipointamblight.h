#ifndef TARGET_GAME_LEVEL_E_IPOINTAMBLIGHT_H
#define TARGET_GAME_LEVEL_E_IPOINTAMBLIGHT_H

#include "target/game/level/e_ilight.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_typeinfo.h"
#include <new>

class EFile;
class EStream;
class ETypeInfo;

class EIPointAmbLight : public EILight
{
public:
    E_DECLARE_INSTANCE_TYPE(EIPointAmbLight, EILight)
    virtual void Read(EStream& s);
    virtual void Write(EStream& s);
    virtual void Setup();
    EIPointAmbLight();

    EVec3 m_vPos;
    float m_falloffStartDistance;
    float m_falloffEndDistance;
    bool m_distanceFalloffEnabled;
};

EStream& operator<<(EStream& s, EIPointAmbLight* pD);
EStream& operator>>(EStream& s, EIPointAmbLight*& pD);
EFile& operator>>(EFile& s, EIPointAmbLight*& pD);

#endif
