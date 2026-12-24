#include "target/game/level/e_lightgrid.h"
#include "target/game/level/e_ilight.h"
#include "target/game/level/e_iportalpointlight.h"
#include "target/game/esim.h"
#include "common/engine/core/e_app.h"
#include "target/game/global.h"
#include "target/game/simulator/core/treesim.h"
#include "target/game/simulator/core/person.h"
#include <string.h>
#include "target/game/simulator/core/rooms.h"
#include "common/base/core/e_nodelist.h"
#include "target/game/level/e_rleveltuning.h"

static float k_maxPortalColor = 1.0f;
static float sAmbientPortalScaler = 1.0f;
static short m_lightVertexDummy[ELightGrid::VertexData::kMaxLightsPerRoom];

ELightGrid::ELightGrid()
    : m_initStage(0)
    , m_numStableFrames(0)
    , m_portalLightsBegin(0)
    , m_portalLightsEnd(0)
    , m_pointLightsBegin(0)
    , m_pointLightsEnd(0)
    , m_roomDataCount(0)
{
    m_isOutdated = false;
    m_isSetupCompleted = false;

    memset(m_vertices, 0, sizeof(m_vertices));
    memset(m_portalData, 0, sizeof(m_portalData));

    for (int i = 0; i < VertexData::kMaxLightsPerRoom; i++)
    {
        m_lightVertexDummy[i] = -1;
    }

    m_initStage = 0;
    Flush();
}

void ELightGrid::Flush()
{
    int num = kGridSize * kGridSize;
    VertexData* curr = &m_vertices[0][0];
    while (num--)
    {
        for (int i = 0; i < VertexData::kNumRooms; i++)
        {
            curr->m_roomIds[i] = 0;
            for (int j = 0; j < VertexData::kMaxLightsPerRoom; j++)
            {
                curr->m_lightIds[i][j] = -1;
            }
        }
        curr++;
    }

    for (int i = 0; i < kMaxRooms; i++)
    {
        m_roomData[i].Flush();
    }

    m_roomDataCount = 0;
    m_portalLightsBegin = m_portalLightsEnd = 0;
    m_pointLightsBegin = m_pointLightsEnd = kFirstPointLight;
    m_isOutdated = true;
    m_isSetupCompleted = false;
    m_numStableFrames = 0;
}

void ELightGrid::RoomData::Flush()
{
    m_ambient.Clear();
    for (int i = 0; i < kNumDirectionalLights; i++)
    {
        m_directional[i].Clear();
    }
    m_nNumDirectional = 0;
    m_portalLightsBegin = m_portalLightsEnd = 0;
    m_pointLightsBegin = m_pointLightsEnd = kFirstPointLight;
}

void ELightGrid::VertexData::AddRoom(int roomId)
{
    for (int i = 0; i < kNumRooms; i++)
    {
        if (m_roomIds[i] == roomId)
        {
            return;
        }
        if (m_roomIds[i] == -1)
        {
            m_roomIds[i] = roomId;
            return;
        }
    }
}

void ELightGrid::Update(const TNodeList<EILight*>& lights, EInstance**, int, int numRooms)
{
    if (m_isOutdated || EILight::HaveLightsChanged())
    {
        m_isOutdated = false;
        EILight::SetHaveLightsChanged(false);
        m_numStableFrames = 0;
        m_initStage++;

        int numLights = lights.GetSize();
        if (numLights == 0 || numRooms == 0)
        {
            return;
        }

        m_portalLightsEnd = 0;
        m_portalLightsBegin = 0;
        m_pointLightsEnd = kFirstPointLight;
        m_pointLightsBegin = kFirstPointLight;
        m_roomDataCount = numRooms;

        for (int roomId = 0; roomId < numRooms; roomId++)
        {
            RoomData* rd = &m_roomData[roomId];
            rd->m_portalLightsBegin = m_portalLightsEnd;
            rd->m_pointLightsBegin = m_pointLightsEnd;
            rd->m_nNumDirectional = 0;

            for (NLIteratorPtrType* i = lights.Head(); i != NULL; i = ENodeList::Next(i))
            {
                EILight* l = TNodeList<EILight*>::GetData(i);
                short id;
                short loc;
                l->GetLocationId(loc, id);
                if (id != roomId)
                {
                    continue;
                }

                LightType type = l->GetLightType();
                if (type == ePortalLight)
                {
                    short portalToId;
                    l->GetOtherSide(loc, portalToId);
                    if (id != portalToId && portalToId >= 0 && portalToId < numRooms &&
                        m_portalLightsEnd < kMaxPortalLights)
                    {
                        LightData* ld = &m_lights[m_portalLightsEnd++];
                        ld->m_light = l;
                    }
                }
                else if (type == eAmbientLight)
                {
                    rd->m_ambient.m_light = l;
                }
                else if (type == eDirectionalLight)
                {
                    if (rd->m_nNumDirectional >= 0 && rd->m_nNumDirectional < RoomData::kNumDirectionalLights)
                    {
                        rd->m_directional[rd->m_nNumDirectional].m_light = l;
                        rd->m_nNumDirectional++;
                    }
                }
                else if (type == ePointLight && m_pointLightsEnd < kMaxLights)
                {
                    LightData* ld = &m_lights[m_pointLightsEnd++];
                    ld->m_light = l;
                }
            }

            rd->m_portalLightsEnd = m_portalLightsEnd;
            rd->m_pointLightsEnd = m_pointLightsEnd;
            EvaluatePointLights(rd->m_pointLightsBegin, rd->m_pointLightsEnd);
            rd->EvaluateAmbientAndDirectionalLights();
        }

        for (int roomId = 0; roomId < numRooms; roomId++)
        {
            RoomData* rd = &m_roomData[roomId];
            float lumina = ConnectPortalLights(rd);

            if (roomId == Room::kOutsideRoomID)
            {
                rd->m_diffuseIntensity = 1.0f;
            }
            else
            {
                float x = lumina;
                x /= RoomManager::GetRoomManager()->GetRoom(roomId)->GetArea();
                if (x > 1.0f)
                {
                    x = 1.0f;
                }
                x *= g_levelLightingTuning.m_roomDiffuseRange;
                rd->m_diffuseIntensity = x;
            }

            EvaluatePortalLights(rd->m_portalLightsBegin, rd->m_portalLightsEnd);
        }

        AddLightsToVertices();
        EvaluateOuterLotLights();
    }
    else
    {
        EvaluateLights();
        if (m_initStage > 1)
        {
            if (m_numStableFrames >= 2)
            {
                m_isSetupCompleted = true;
            }
            else
            {
                m_numStableFrames++;
            }
        }
    }
}

float ELightGrid::ConnectPortalLights(ELightGrid::RoomData* rd)
{
    float lum = 0.0f;
    for (int j = rd->m_portalLightsBegin; j < rd->m_portalLightsEnd; j++)
    {
        EILight* l = m_lights[j].m_light;
        PortalData& pd = m_portalData[j];
        EVec3 pos;
        l->GetPosition(pos);

        LightWeight lw[PortalData::kMaxLights];
        short portalToRoomId;
        short unused;
        short myRoomId;
        l->GetOtherSide(unused, portalToRoomId);
        if (portalToRoomId == Room::kOutsideRoomID)
        {
            l->GetLocationId(unused, myRoomId);
            if (myRoomId != portalToRoomId)
            {
                lum += ((EIPortalPointLight*)l)->GetLumina();
            }
        }

        m_roomData[portalToRoomId].FindClosestPointLights(pos, m_lights, lw, PortalData::kMaxLights);
        for (int i = 0; i < PortalData::kMaxLights; i++)
        {
            int ix = lw[i].m_lightId;
            if (ix != -1)
            {
                pd.m_lights[i] = &m_lights[ix];
            }
            else
            {
                pd.m_lights[i] = NULL;
            }
        }
    }

    return lum;
}

void ELightGrid::RoomData::FindClosestLights(const EVec3& pos,
                                             int start,
                                             int end,
                                             ELightGrid::LightData* lights,
                                             ELightGrid::LightWeight* inOut,
                                             int numOut)
{
    int ix = start;
    for (; ix < end; ix++)
    {
        LightData& ld = lights[ix];
        EVec3 v2l;
        v2l.x = pos.x - ld.m_position.x;
        v2l.y = pos.y - ld.m_position.y;
        float dot = v2l.x * v2l.x + v2l.y * v2l.y;
        if (dot == 0.0f)
        {
            dot = 0.0001f;
        }

        float w = ld.m_radius * ld.m_radius / dot;
        for (int i = 0; i < numOut; i++)
        {
            if (w > inOut[i].m_weight)
            {
                for (int j = numOut - 1; j > i; j--)
                {
                    inOut[j] = inOut[j - 1];
                }
                inOut[i].m_lightId = ix;
                inOut[i].m_weight = w;
                break;
            }
        }
    }
}

int ELightGrid::RoomData::GetStrongestDirectionalLightIndex() const
{
    float fMaxIntensity = -10.0f;
    int nIndexOfStrongestDirectional = -1;
    for (int i = 0; i < m_nNumDirectional; i++)
    {
        if (m_directional[i].m_light && m_directional[i].m_light->GetIntensity() > fMaxIntensity)
        {
            fMaxIntensity = m_directional[i].m_light->GetIntensity();
            nIndexOfStrongestDirectional = i;
        }
    }

    return nIndexOfStrongestDirectional;
}

void ELightGrid::EvaluatePointLights(int begin, int end)
{
    EVec3 crap;
    for (int i = begin; i < end; i++)
    {
        LightData& ld = m_lights[i];
        ld.m_light->LightingParameters(crap, ld.m_radius, ld.m_position, ld.m_color);
        ld.m_color.x = ECLAMP(ld.m_color.x, 0.0f, 2.0f);
        ld.m_color.y = ECLAMP(ld.m_color.y, 0.0f, 2.0f);
        ld.m_color.z = ECLAMP(ld.m_color.z, 0.0f, 2.0f);
    }
}

void ELightGrid::EvaluateFullIntensityLights()
{
    for (int i = m_pointLightsBegin; i < m_pointLightsEnd; i++)
    {
        LightData& ld = m_lights[i];
        const EVec3& color = ld.m_light->GetColor();
        ld.m_color.x = ECLAMP(color.x, 0.0f, 2.0f);
        ld.m_color.y = ECLAMP(color.y, 0.0f, 2.0f);
        ld.m_color.z = ECLAMP(color.z, 0.0f, 2.0f);
    }
    EvaluatePortalLights(m_portalLightsBegin, m_portalLightsEnd);
}

static const int kReservedPointLights = 2;

void ELightGrid::AddLightsToVertices()
{
    EVec3 pos;
    pos.z = 0.0f;

    for (int i = 2; i < kGridSize - 1; i++)
    {
        for (int j = 2; j < kGridSize - 1; j++)
        {
            pos.x = i;
            pos.y = j;
            VertexData& vd = m_vertices[i][j];

            for (int k = 0; k < VertexData::kNumRooms; k++)
            {
                int roomId = vd.m_roomIds[k];
                if (roomId != -1)
                {
                    LightWeight points[VertexData::kMaxLightsPerRoom];
                    m_roomData[roomId].FindClosestPointLights(pos, m_lights, points, VertexData::kMaxLightsPerRoom);

                    int n;
                    for (n = 0; n < VertexData::kMaxLightsPerRoom; n++)
                    {
                        if (points[n].m_lightId == -1)
                        {
                            break;
                        }
                    }
                    if (n > kReservedPointLights)
                    {
                        n = kReservedPointLights;
                    }
                    m_roomData[roomId].FindClosestPortalLights(pos, m_lights, points + n,
                                                               VertexData::kMaxLightsPerRoom - n);

                    for (int l = 0; l < VertexData::kMaxLightsPerRoom; l++)
                    {
                        int m = 0;
                        float w = -2.0f;
                        for (int p = 0; p < VertexData::kMaxLightsPerRoom; p++)
                        {
                            if (points[p].m_weight > w)
                            {
                                m = p;
                                w = points[p].m_weight;
                            }
                        }

                        points[m].m_weight = -2.0f;
                        vd.m_lightIds[k][l] = points[m].m_lightId;
                    }
                }
                else
                {
                    break;
                }
            }
        }
    }
}

void ELightGrid::EvaluateLights()
{
    EvaluatePointLights();
    EvaluateAmbientAndDirectionalLights();
    EvaluatePortalLights();
    EvaluateOuterLotLights();
}

void ELightGrid::EvaluateOuterLotLights()
{
    if (m_roomDataCount == 0)
    {
        return;
    }

    const RoomData& rd = m_roomData[Room::kOutsideRoomID];
    m_outerLotLights.amb.vColor = rd.m_ambient.m_color;

    m_outerLotLights.numDir = 0;
    for (int i = 0; i < rd.m_nNumDirectional; i++)
    {
        m_outerLotLights.dir[i].vColor = rd.m_directional[i].m_color;
        m_outerLotLights.dir[i].vDir = rd.m_directional[i].m_position;
        m_outerLotLights.numDir++;
    }

    m_outerLotLights.numPoint = 0;

#if defined(EA_PLATFORM_REVOLUTION)
    ESim* pSelectedSim = NULL;
    if (_globals._pSelectedSim && _globals._pSelectedSim->GetPerson())
    {
        pSelectedSim = _globals._pSelectedSim->GetPerson()->GetESimPerson();
    }
    if (!pSelectedSim)
    {
        return;
    }

    EVec3 vTargetPos = pSelectedSim->GetInstanceData()->m_boundSphere.vCenter;
    const short* ids = GetLightsAtLocation(vTargetPos, Room::kOutsideRoomID);
    for (int i = 0; i < VertexData::kMaxLightsPerRoom; i++)
    {
        int ix = ids[i];
        if (ix == -1)
        {
            break;
        }

        EPointLight& p = m_outerLotLights.point[m_outerLotLights.numPoint];
        p.pLight = m_lights[ix].m_light;
        p.radius = m_lights[ix].m_radius;
        p.vPos = m_lights[ix].m_position;
        p.vColor = m_lights[ix].m_color;
        m_outerLotLights.numPoint++;
    }
#endif
}

void ELightGrid::EvaluateAmbientAndDirectionalLights()
{
    for (int i = 0; i < m_roomDataCount; i++)
    {
        m_roomData[i].EvaluateAmbientAndDirectionalLights();
    }
}

void ELightGrid::RoomData::EvaluateAmbientAndDirectionalLights()
{
    EILight* l = m_ambient.m_light;
    if (l)
    {
        l->LightingParameters(m_ambient.m_position, m_ambient.m_radius, m_ambient.m_position, m_ambient.m_color);
    }

    for (int i = 0; i < m_nNumDirectional; i++)
    {
        l = m_directional[i].m_light;
        if (l)
        {
            EVec3 crap;
            l->LightingParameters(m_directional[i].m_position, m_directional[i].m_radius, crap,
                                  m_directional[i].m_color);
        }
    }
}

void ELightGrid::EvaluatePortalLights(int begin, int end)
{
    for (int i = begin; i < end; i++)
    {
        EvaluatePortalLight(&m_lights[i], &m_portalData[i]);
    }
}

void ELightGrid::EvaluatePortalLight(ELightGrid::LightData* ld, ELightGrid::PortalData* pd)
{
    EVec3 color(0.0f);
    EIPortalPointLight* pl = (EIPortalPointLight*)ld->m_light;

    short otherRoom;
    short objOtherRoom;
    pl->GetOtherSide(objOtherRoom, otherRoom);

    if (pl->GetRoomId() == Room::kOutsideRoomID && otherRoom != Room::kOutsideRoomID)
    {
        color += m_roomData[otherRoom].m_ambient.m_color * sAmbientPortalScaler;
    }
    if (otherRoom == Room::kOutsideRoomID)
    {
        int nIndexOfStrongestDirectional = m_roomData[otherRoom].GetStrongestDirectionalLightIndex();
        if (nIndexOfStrongestDirectional >= 0)
        {
            color += m_roomData[otherRoom].m_directional[nIndexOfStrongestDirectional].m_color;
        }
    }

    EVec3 pos = ld->m_position;
    for (int i = 0; i < PortalData::kMaxLights; i++)
    {
        LightData* ld = pd->m_lights[i];
        if (!ld)
        {
            break;
        }

        EVec3 v2l = ld->m_position - pos;
        float distSq = v2l.MagSq();
        if (distSq == 0.0f)
        {
            distSq = 0.0001f;
        }

        float radius = ld->m_radius;
        float distanceFactor = radius * radius / distSq;
        distanceFactor = distanceFactor < 1.0f ? distanceFactor : 1.0f;
        EVec3 lightColor = distanceFactor * ld->m_color;
        color += lightColor;
    }

    float hi = k_maxPortalColor;
    if (color.x > hi)
    {
        hi = color.x;
    }
    if (color.y > hi)
    {
        hi = color.y;
    }
    if (color.z > hi)
    {
        hi = color.z;
    }

    float scale = k_maxPortalColor / hi;
    color.x = color.x * scale;
    color.y = color.y * scale;
    color.z = color.z * scale;

    pl->SetColor(color);
    EVec3 crap;
    pl->LightingParameters(crap, ld->m_radius, ld->m_position, ld->m_color);
}

void MergeLightWeights(int roomId,
                       const ELightGrid::VertexData* vd,
                       float w,
                       ELightGrid::LightWeight* lw,
                       int& numAssigned)
{
    for (int i = 0; i < ELightGrid::VertexData::kNumRooms; i++)
    {
        if (vd->m_roomIds[i] != roomId)
        {
            continue;
        }

        const short* ids = vd->m_lightIds[i];
        for (int k = 0; k < ELightGrid::VertexData::kMaxLightsPerRoom; k++)
        {
            short ix = ids[k];
            if (ix == -1)
            {
                break;
            }

            int j;
            for (j = 0; j < numAssigned; j++)
            {
                if (lw[j].m_lightId == ix)
                {
                    lw[j].m_weight += w;
                    break;
                }
            }
            if (j == numAssigned)
            {
                lw[numAssigned].m_lightId = ix;
                lw[numAssigned++].m_weight = w;
            }
        }

        break;
    }
}

void ELightGrid::GetLightWeightsAtLocation(const EVec3& pos, int roomId, ELightGrid::LightWeight* lightWeights)
{
    int x = pos.x;
    int y = pos.y;
    float dx = pos.x - x;
    float dy = pos.y - y;
    // POTENTIAL RETAIL BUG: should be kGridSize - 2
    if (x < 0 || x > kGridSize - 1 || y < 0 || y > kGridSize - 1)
    {
        return;
    }

    float t = 1.0f - dx - dy;
    const VertexData* vd;
    if (t > 0.0f)
    {
        vd = &m_vertices[x][y];
    }
    else
    {
        float tx = 1.0f - dx;
        dx = 1.0f - dy;
        dy = tx;
        t = -t;
        vd = &m_vertices[x + 1][y + 1];
    }

    int numAssigned = 0;
    for (int i = 0; i < VertexData::kNumRooms; i++)
    {
        if (vd->m_roomIds[i] != roomId)
        {
            continue;
        }

        const short* ids = vd->m_lightIds[i];
        for (int j = 0; j < VertexData::kMaxLightsPerRoom; j++)
        {
            short ix = ids[j];
            if (ix == -1)
            {
                break;
            }

            lightWeights[numAssigned].m_lightId = ix;
            lightWeights[numAssigned++].m_weight = t;
        }

        break;
    }

    vd = &m_vertices[x + 1][y];
    MergeLightWeights(roomId, vd, dx, lightWeights, numAssigned);
    vd = &m_vertices[x][y + 1];
    MergeLightWeights(roomId, vd, dy, lightWeights, numAssigned);
}

void ELightGrid::GetDirectional(EDirLight& DirLight, int roomId)
{
    int nIndexOfStrongestDirectional = m_roomData[roomId].GetStrongestDirectionalLightIndex();
    if (nIndexOfStrongestDirectional >= 0)
    {
        DirLight.vColor = m_roomData[roomId].m_directional[nIndexOfStrongestDirectional].m_color;
        DirLight.vDir = m_roomData[roomId].m_directional[nIndexOfStrongestDirectional].m_position;
    }
    else
    {
        DirLight.vColor = EVec3(0.0f);
        DirLight.vDir = EVec3(0.0f, 0.0f, 1.0f);
    }
}

const signed short* ELightGrid::GetLightsAtLocation(const EVec3& pos, int roomId) const
{
    int x = pos.x + 0.5f;
    int y = pos.y + 0.5f;
    x = x < 0 ? 0 : (x > kGridSize - 1 ? kGridSize - 1 : x);
    y = y < 0 ? 0 : (y > kGridSize - 1 ? kGridSize - 1 : y);

    const VertexData* vd = &m_vertices[x][y];
    for (int i = 0; i < VertexData::kNumRooms; i++)
    {
        if (vd->m_roomIds[i] == roomId)
        {
            return vd->m_lightIds[i];
        }
    }

    return m_lightVertexDummy;
}

const ELightGrid::LightData* ELightGrid::FindLightData(const EILight* light) const
{
    for (int i = 0; i < kMaxLights; i++)
    {
        if (m_lights[i].m_light == light)
        {
            return &m_lights[i];
        }
    }

    return NULL;
}

void ELightGrid::LightData::Clear()
{
    m_position = EVec3(0.0f);
    m_color = EVec3(0.0f);
    m_radius = 0.0f;
    m_light = NULL;
}

void ELightGrid::LightData::Evaluate()
{
    EVec3 crap;
    m_light->LightingParameters(crap, m_radius, m_position, m_color);
}
