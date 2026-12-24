#ifndef TARGET_GAME_LEVEL_E_IPORTALPOINTLIGHT_H
#define TARGET_GAME_LEVEL_E_IPORTALPOINTLIGHT_H

#include "target/game/level/e_iportalpointlight_enums.h"
#include "target/game/level/e_ipointlight.h"
#include "common/base/core/e_typeinfo.h"
#include <new>

class EInstance;
class EFile;
class EStream;
class ETypeInfo;
class EVec3;

class EIPortalPointLight : public EIPointLight
{
public:
    E_DECLARE_INSTANCE_TYPE(EIPortalPointLight, EILight)
    virtual void Read(EStream& s);
    virtual void Write(EStream& s);
    virtual void Update();
    virtual void LightingParameters(EVec3& vDirectionOut, float& r, EVec3& vPos, EVec3& vLightColorOut);
    virtual void Setup();
    virtual LightType GetLightType() { return ePortalLight; }
    virtual bool IsEnabled();
    virtual bool IsPointLight() { return true; }
    float GetLumina() const;
    EIPortalPointLight();
    void SetPortal(EInstance* p, bool flip);
    int GetRoomId() { return EIPointLight::GetRoomId(); }

    bool m_isFlip;

protected:
    EInstance* m_pPortalObject;
};

extern float _portalOffset;

EStream& operator<<(EStream& s, EIPortalPointLight* pD);
EStream& operator>>(EStream& s, EIPortalPointLight*& pD);
EFile& operator>>(EFile& s, EIPortalPointLight*& pD);

#endif
