#ifndef TARGET_GAME_LEVEL_E_IAMBLIGHT_H
#define TARGET_GAME_LEVEL_E_IAMBLIGHT_H

#include "target/game/level/e_iportalpointlight_enums.h"
#include "target/game/level/e_ilight.h"
#include "common/base/core/e_typeinfo.h"
#include <new>

class EFile;
class EStream;
class ETypeInfo;
class EVec3;

class EIAmbLight : public EILight
{
public:
    E_DECLARE_INSTANCE_TYPE(EIAmbLight, EILight)
    virtual void LightingParameters(EVec3& vDirectionOut, float& radiusOut, EVec3& vLightPosOut, EVec3& vLightColorOut);
    virtual void Setup();
    virtual LightType GetLightType() { return eAmbientLight; }
    virtual void CalcLightOnPoint(const EVec3&, EVec3& vColorOut);
};

EStream& operator<<(EStream& s, EIAmbLight* pD);
EStream& operator>>(EStream& s, EIAmbLight*& pD);
EFile& operator>>(EFile& s, EIAmbLight*& pD);

#endif
