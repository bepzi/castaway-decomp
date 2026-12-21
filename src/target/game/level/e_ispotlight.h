#ifndef TARGET_GAME_LEVEL_E_ISPOTLIGHT_H
#define TARGET_GAME_LEVEL_E_ISPOTLIGHT_H

#include "target/game/level/e_ilight.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_typeinfo.h"
#include <new>

class EStream;
class ETypeInfo;

class EISpotLight : public EILight
{
public:
    E_DECLARE_TYPE(EISpotLight, EILight);
    virtual void Read(EStream& s);
    virtual void Write(EStream& s);
    virtual void Setup();
    EISpotLight();

    EVec3 m_vPos;
    EVec3 m_vDir;
    float m_falloffStartDistance;
    float m_falloffEndDistance;
    float m_falloffStartAngle;
    float m_falloffEndAngle;
    bool m_distanceFalloffEnabled;

protected:
    float m_cosFalloffStartAngle;
    float m_cosFalloffEndAngle;
};

#endif
