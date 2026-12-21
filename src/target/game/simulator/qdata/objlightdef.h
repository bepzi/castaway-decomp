#ifndef TARGET_GAME_SIMULATOR_QDATA_OBJLIGHTDEF_H
#define TARGET_GAME_SIMULATOR_QDATA_OBJLIGHTDEF_H

enum EObjLightType
{
    E_OBJ_POINT_LIGHT = 0,
    E_OBJ_SPOT_LIGHT = 1
};

struct ObjLightDef
{
    EObjLightType m_lightType;
    unsigned char m_red;
    unsigned char m_green;
    unsigned char m_blue;
    float m_intensity;
    float m_vOffx;
    float m_vOffy;
    float m_vOffz;
    float m_vDirSpotx;
    float m_vDirSpoty;
    float m_vDirSpotz;
    float m_falloffStartAngle;
    float m_falloffEndAngle;
    float m_falloffStartDistance;
    float m_falloffEndDistance;
};

#endif
