#ifndef TARGET_GAME_LEVEL_E_IPOINTLIGHT_H
#define TARGET_GAME_LEVEL_E_IPOINTLIGHT_H

#include "target/game/level/e_iportalpointlight_enums.h"
#include "target/game/level/e_ilight.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_typeinfo.h"
#include <new>

class EFile;
class EStream;
class ETypeInfo;
class EVec3;

class EIPointLight : public EILight
{
public:
    E_DECLARE_INSTANCE_TYPE(EIPointLight, EILight)
    virtual void Read(EStream& s);
    virtual void Write(EStream& s);
    virtual void LightingParameters(EVec3& vDirectionOut, float& radiusOut, EVec3& vLightPosOut, EVec3& vLightColorOut);
    virtual void CalcFullIntensityLightOnPoint(const EVec3& vPoint, float& intensity);
    virtual void Setup();
    virtual LightType GetLightType() { return ePointLight; }
    virtual void GetPosition(EVec3& vPos) { vPos = m_vPos; }
    virtual float GetFalloffEnd() { return m_falloffEndDistance; }
    EIPointLight();
    void SetPosition(const EVec3& vPos);
    int GetRoomId() { return m_roomId; }

private:
    EVec3 m_vPos;
    int m_xLoc;
    int m_yLoc;
    int m_roomId;

public:
    float m_falloffStartDistance;
    float m_falloffEndDistance;
    bool m_distanceFalloffEnabled;
};

EStream& operator<<(EStream& s, EIPointLight* pD);
EStream& operator>>(EStream& s, EIPointLight*& pD);
EFile& operator>>(EFile& s, EIPointLight*& pD);

#endif
