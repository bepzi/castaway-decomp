#ifndef TARGET_GAME_LEVEL_E_IDIRLIGHT_H
#define TARGET_GAME_LEVEL_E_IDIRLIGHT_H

#include "target/game/level/e_iportalpointlight_enums.h"
#include "target/game/level/e_ilight.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_typeinfo.h"
#include <new>

class EFile;
class EStream;
class ETypeInfo;
class EVec3;

class EIDirLight : public EILight
{
public:
    E_DECLARE_INSTANCE_TYPE(EIDirLight, EILight)
    virtual void Read(EStream& s);
    virtual void Write(EStream& s);
    virtual void LightingParameters(EVec3& vLightDirOut, float& radiusOut, EVec3& vLightPosOut, EVec3& vLightColorOut);
    virtual void Setup();
    virtual LightType GetLightType() { return eDirectionalLight; }
    EIDirLight();
    void SetDir(const EVec3& v) { m_vDir = v; }
    const EVec3& GetDir() const { return m_vDir; }

private:
    EVec3 m_vDir;
};

EStream& operator<<(EStream& s, EIDirLight* pD);
EStream& operator>>(EStream& s, EIDirLight*& pD);
EFile& operator>>(EFile& s, EIDirLight*& pD);

#endif
