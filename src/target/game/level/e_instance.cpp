#include "target/game/level/e_instance.h"
#include "common/base/core/e_file.h"
#include "common/base/core/e_storage.h"
#include "common/base/core/e_boundtreenode.h"
#include "target/game/level/e_rlevel.h"
#include "common/base/core/e_storable.h"
#include "common/base/core/e_filecommonoperextract.h"
#include "target/game/level/e_lightgrid.h"
#include "target/game/level/e_iportalpointlight.h"
#include "target/game/simulator/core/rooms.h"

E_IMPLEMENT_TYPE(EInstance, 1);

E_IMPLEMENT_TYPE_STREAMING(EInstance)

EInstance::EInstance()
{
    m_pLevel = NULL;
    m_iAlwaysUpdate = NULL;
    m_iLevelList = NULL;
    m_isLitFromBothSides = false;
    m_isWall = false;
    m_instanceFlags = E_INSTANCE_VISIBLE0 | E_INSTANCE_VISIBLE1 | E_INSTANCE_UNKNOWN2 | E_INSTANCE_UNKNOWN3;
    m_pBoundTreeParent = NULL;
    m_instanceId = 0;
    m_instanceAlpha = 1.0f;
    m_nReceivingPointLights = 0;
    m_portalType = ePortalNone;
    m_thisSideData = 0;
    m_otherSideData = 0;
    m_otherSideFn = NULL;
    m_thisSideFn = NULL;
    m_hiddenFn = NULL;
    m_hiddenData = 0;
    m_shadowOwner = NULL;
    m_isShadowInterpolated = false;
    m_levelRoomIx = -1;
}

EInstance::~EInstance() { RemoveFromLevel(); }

void EInstance::Write(EStream& s)
{
    EStorable::Write(s);
    s << m_instanceId << m_pLevel << m_pBoundTreeParent << m_instanceFlags << m_bPos;
}

void EInstance::Read(EStream& s)
{
    EStorable::Read(s);
    switch (GetReadVersion())
    {
        case 0:
        {
            unsigned int dead1;
            unsigned int dead2;
            s >> m_instanceId >> m_pLevel >> m_pBoundTreeParent >> m_instanceFlags >> m_bPos >> dead1 >> dead2;
            break;
        }
        case 1:
            s >> m_instanceId >> m_pLevel >> m_pBoundTreeParent >> m_instanceFlags >> m_bPos;
            break;
    }
}

void EInstance::Load(EFile& s)
{
    switch (GetReadVersion())
    {
        case 0:
        {
            unsigned int dead1;
            unsigned int dead2;
            s >> m_instanceId >> m_pLevel >> m_pBoundTreeParent >> m_instanceFlags >> m_bPos >> dead1 >> dead2;
            break;
        }
        case 1:
            s >> m_instanceId >> m_pLevel >> m_pBoundTreeParent >> m_instanceFlags >> m_bPos;
            break;
    }
}

void EInstance::SetBounds(const EBound3& b)
{
    if (m_pLevel)
    {
        m_pLevel->SetBounds(this, b);
    }
    else
    {
        m_bPos = b;
    }
}

void EInstance::GetBoundSphere(EBoundSphere& bsOut) { m_bPos.CalcBoundSphere(bsOut); }

void EInstance::RemoveFromLevel()
{
    if (m_pLevel)
    {
        m_pLevel->RemoveInstance(this);
    }
}

void TruncateLightDirection(EVec3& vDir)
{
    vDir.z -= 0.8f;
    vDir.Normalize();
    if (0.0f == vDir.z)
    {
        vDir.z = -0.2f;
    }
}

void EInstance::ShadowDirAtPoint(const EVec3& vTargetPos, EVec3& vTotalDir, int modelLocation)
{
    vTotalDir = EVec3(0.0f);
    const ELightGrid::LightData* lights = m_pLevel->m_lightGrid.GetLights();
    const short* ids = m_pLevel->m_lightGrid.GetLightsAtLocation(vTargetPos, modelLocation);

    for (int i = 0; i < ELightGrid::VertexData::kMaxLightsPerRoom; i++)
    {
        int id = ids[i];
        if (id == -1)
        {
            break;
        }

        const ELightGrid::LightData& l = lights[id];
        if (l.m_position.z >= 0.0f)
        {
            EVec3 dir = vTargetPos - l.m_position;
            float dirMagSq = dir.MagSq();
            if (dirMagSq > 0.0f)
            {
                float intensity = CalcColorIntensity(l.m_color);
                float factor = intensity * l.m_radius / dirMagSq;
                vTotalDir += dir * factor;
            }
        }
    }
}

void EInstance::CalcShadowLight(EVec3& vDir, short modelLocation)
{
    if (modelLocation < 0)
    {
        return;
    }

    const ELightGrid::RoomData* rd = m_pLevel->m_lightGrid.GetRoomData(modelLocation);
    int nIndexOfStrongestDirectional = rd->GetStrongestDirectionalLightIndex();
    if (nIndexOfStrongestDirectional >= 0)
    {
        vDir = rd->m_directional[nIndexOfStrongestDirectional].m_position *
               rd->m_directional[nIndexOfStrongestDirectional].m_light->GetIntensity();
    }
    else
    {
        EVec3 vTargetPos = m_bPos.Center();
        vTargetPos.z = 0.0f;
        if (m_isShadowInterpolated)
        {
            ShadowDirAtPointWeighted(vTargetPos, vDir, modelLocation);
        }
        else
        {
            ShadowDirAtPoint(vTargetPos, vDir, modelLocation);
        }
    }

    TruncateLightDirection(vDir);
}

void NormalizeLightWeights(ELightGrid::LightWeight* pWeights)
{
    float total = 0.0f;
    for (int i = 0; i < ELightGrid::kMaxLightWeights; i++)
    {
        if (pWeights[i].m_lightId == -1)
        {
            break;
        }
        total += pWeights[i].m_weight;
    }

    if (total > 0.0f)
    {
        float scale = 1.0f / total;
        for (int i = 0; i < ELightGrid::kMaxLightWeights; i++)
        {
            if (pWeights[i].m_lightId == -1)
            {
                break;
            }
            pWeights[i].m_weight *= scale;
        }
    }
}

void EInstance::ShadowDirAtPointWeighted(const EVec3& vTargetPos, EVec3& vTotalDir, int modelLocation)
{
    vTotalDir = EVec3(0.0f);
    const ELightGrid::LightData* lights = m_pLevel->m_lightGrid.GetLights();
    ELightGrid::LightWeight lw[ELightGrid::kMaxLightWeights];
    m_pLevel->m_lightGrid.GetLightWeightsAtLocation(vTargetPos, modelLocation, lw);

    for (int i = 0; i < ELightGrid::kMaxLightWeights; i++)
    {
        int id = lw[i].m_lightId;
        if (id == -1)
        {
            break;
        }

        const ELightGrid::LightData& l = lights[id];
        if (l.m_position.z >= 0.0f)
        {
            EVec3 dir = vTargetPos - l.m_position;
            float dirMagSq = dir.MagSq();
            if (dirMagSq > 0.0f)
            {
                float intensity = CalcColorIntensity(l.m_color);
                float factor = lw[i].m_weight * intensity * l.m_radius / dirMagSq;
                vTotalDir += dir * factor;
            }
        }
    }
}

void EInstance::CalcLights(const EVec3& vTargetPos, ELights& lightsOut, bool, bool)
{
    const ELightGrid::RoomData* rd = m_pLevel->m_lightGrid.GetRoomData(Room::kOutsideRoomID);
    if (rd->m_ambient.m_light)
    {
        lightsOut.amb.vColor = rd->m_ambient.m_color;
    }
    else
    {
        lightsOut.amb.vColor = EVec3(0.0f);
    }

    lightsOut.numDir = 0;
    for (int i = 0; i < rd->m_nNumDirectional; i++)
    {
        const ELightGrid::LightData& l = rd->m_directional[i];
        EDirLight& d = lightsOut.dir[i];
        d.vColor = l.m_color;
        d.vDir = l.m_position;
        lightsOut.numDir++;
    }

    m_pLevel->GetLightsAtLocation(vTargetPos, Room::kOutsideRoomID, lightsOut);
#if defined(EA_PLATFORM_PS2)
    POINT_LIGHTS_TO_DIRECTIONAL(lightsOut, vTargetPos);
#endif
}

void EInstance::InsertInOrderTable(EOrderTableData& otd) { m_pLevel->InsertInOrderTable(otd); }
