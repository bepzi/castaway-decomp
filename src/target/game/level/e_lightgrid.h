#ifndef TARGET_GAME_LEVEL_E_LIGHTGRID_H
#define TARGET_GAME_LEVEL_E_LIGHTGRID_H

#include "common/base/core/e_vec3.h"
#include "common/base/core/e_nodelist.h"
#include "common/engine/graphics/e_lights.h"

struct EDirLight;
class EILight;
class EInstance;
struct ELights;
class EVec3;

class ELightGrid
{
public:
    static const int kMaxLightWeights = 12;

    static const int kMaxRooms = 40;
    static const int kGridSize = 63;

    static const int kMaxPortalLights = 256;
    static const int kFirstPointLight = kMaxPortalLights;
    static const int kMaxLights = 512;

public:
    struct LightData;
    struct LightWeight;
    struct PortalData;
    class RoomData;
    struct VertexData;
    struct LightData
    {
        LightData() : m_radius(0.0f), m_light(NULL) {}
        void Clear();
        void Evaluate();

        EVec3 m_position;
        float m_radius;
        EVec3 m_color;
        EILight* m_light;
    };
    struct LightWeight
    {
        LightWeight()
        {
            m_lightId = -1;
            m_weight = -1.0f;
        }

        signed short m_lightId;
        float m_weight;
    };
    struct PortalData
    {
        static const int kMaxLights = 8;

        LightData* m_lights[kMaxLights];
    };
    class RoomData
    {
    public:
        static const int kNumDirectionalLights = 4;

    public:
        RoomData()
        {
            m_nNumDirectional = 0;
            m_diffuseIntensity = 0.0f;
            m_portalLightsBegin = 0;
            m_portalLightsEnd = 0;
            m_pointLightsBegin = 0;
            m_pointLightsEnd = 0;
        }
        void FindClosestPointLights(const EVec3& pos,
                                    ELightGrid::LightData* in,
                                    ELightGrid::LightWeight* weights,
                                    int n)
        { FindClosestLights(pos, m_pointLightsBegin, m_pointLightsEnd, in, weights, n); }
        void FindClosestPortalLights(const EVec3& pos,
                                     ELightGrid::LightData* in,
                                     ELightGrid::LightWeight* weights,
                                     int n)
        { FindClosestLights(pos, m_portalLightsBegin, m_portalLightsEnd, in, weights, n); }
        void Flush();
        void FindClosestLights(const EVec3& pos,
                               int start,
                               int end,
                               ELightGrid::LightData* lights,
                               ELightGrid::LightWeight* inOut,
                               int numOut);
        int GetStrongestDirectionalLightIndex() const;
        void EvaluateAmbientAndDirectionalLights();

        ELightGrid::LightData m_ambient;
        ELightGrid::LightData m_directional[kNumDirectionalLights];
        int m_nNumDirectional;
        float m_diffuseIntensity;
        int m_portalLightsBegin;
        int m_portalLightsEnd;
        int m_pointLightsBegin;
        int m_pointLightsEnd;
    };
    struct VertexData
    {
        static const int kNumRooms = 4;
        static const int kMaxLightsPerRoom = 4;

        void AddRoom(int roomId);

        char m_roomIds[kNumRooms];
        signed short m_lightIds[kNumRooms][kMaxLightsPerRoom];
    };

    const ELightGrid::RoomData* GetRoomData(int roomId) const { return &m_roomData[roomId]; }
    void GetAmbient(EVec3& out, int roomId) { out = m_roomData[roomId].m_ambient.m_color; }
    const ELightGrid::LightData* GetLights() const { return m_lights; }
    void SetOutdated(bool outdated) { m_isOutdated = outdated; }
    ELights* GetOuterLotLights() { return &m_outerLotLights; }
    bool IsSetupCompleted() const { return m_isSetupCompleted; }
    void EvaluatePointLights() { EvaluatePointLights(m_pointLightsBegin, m_pointLightsEnd); }
    void EvaluatePortalLights() { EvaluatePortalLights(m_portalLightsBegin, m_portalLightsEnd); }
    ELightGrid();
    void Flush();
    void Update(const TNodeList<EILight*>& lights, EInstance**, int, int numRooms);
    float ConnectPortalLights(ELightGrid::RoomData* rd);
    void EvaluatePointLights(int begin, int end);
    void EvaluateFullIntensityLights();
    void AddLightsToVertices();
    void EvaluateLights();
    void EvaluateOuterLotLights();
    void EvaluateAmbientAndDirectionalLights();
    void EvaluatePortalLights(int begin, int end);
    void EvaluatePortalLight(ELightGrid::LightData* ld, ELightGrid::PortalData* pd);
    void GetLightWeightsAtLocation(const EVec3& pos, int roomId, ELightGrid::LightWeight* lightWeights);
    void GetDirectional(EDirLight& DirLight, int roomId);
    const signed short* GetLightsAtLocation(const EVec3& pos, int roomId) const;
    const ELightGrid::LightData* FindLightData(const EILight* light) const;

private:
    int m_initStage;
    int m_numStableFrames;
    int m_portalLightsBegin;
    int m_portalLightsEnd;
    int m_pointLightsBegin;
    int m_pointLightsEnd;
    LightData m_lights[kMaxLights];
    PortalData m_portalData[kMaxPortalLights];
    int m_roomDataCount;
    RoomData m_roomData[kMaxRooms];
    VertexData m_vertices[kGridSize][kGridSize];
    ELights m_outerLotLights;
    bool m_isOutdated;
    bool m_isSetupCompleted;
};

void MergeLightWeights(int roomId,
                       const ELightGrid::VertexData* vd,
                       float w,
                       ELightGrid::LightWeight* lw,
                       int& numAssigned);

#endif
