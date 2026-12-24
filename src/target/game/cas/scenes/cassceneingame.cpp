#include "target/game/cas/scenes/cassceneingame.h"
#include <EASTL/memory.h>
#include <EASTL/internal/generic_iterator.h>
#include "common/base/core/e_vec3.h"
#include "target/game/assets/models.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"

EVec3 CasSceneInGame::kMirrorClothingCorners[EMirrorPortal::kMaxCorners] = {
    EVec3(-0.989f, 0.119f, 0.235f),
    EVec3(-0.563f, 0.532f, 0.235f),
    EVec3(-0.646f, 0.618f, 1.946f),
    EVec3(-1.072f, 0.205f, 1.946f),
};
const unsigned int CasSceneInGame::CAS_INGAME_ROOM_ID = kModel_casroom_02;
const unsigned int CasSceneInGame::kMirrorModelID = kModel_cas_default_clothing_mirror2;
const unsigned int CasSceneInGame::kMirrorPortalShaderID = kShader_mirror;
const float CasSceneInGame::kMirrorCornerOffset = 0.006f;
const float CasSceneInGame::kSceneFOV = 45.0f;
#if defined(EA_PLATFORM_PS2)
const float CasSceneInGame::kSceneNearPlaneDistance = 0.1f;
const float CasSceneInGame::kSceneFarPlaneDistance = 50.0f;
const float CasSceneInGame::kMirrorFOV = 45.0f;
const float CasSceneInGame::kMirrorNearPlaneDistance = 0.0f;
#else
const float CasSceneInGame::kSceneNearPlaneDistance = 0.65f;
const float CasSceneInGame::kSceneFarPlaneDistance = 10000.0f;
const float CasSceneInGame::kMirrorFOV = 35.0f;
const float CasSceneInGame::kMirrorNearPlaneDistance = 0.001f;
#endif
const float CasSceneInGame::kMirrorFarPlaneDistance = 5.0f;

CasSceneInGame::CasSceneInGame()
{
    m_pMirrorModel = NULL;
    m_pMirrorPortal = NULL;
}

CasSceneInGame::~CasSceneInGame()
{
    GetWeatherManager()->SetForceRain(false);
    SAFE_DEL_REF(m_pMirrorModel);
    SAFE_DELETE(m_pMirrorPortal);
}

void CasSceneInGame::Reload()
{
    SetProjectionParams(kSceneFOV, kSceneNearPlaneDistance, kSceneFarPlaneDistance);
    m_bAdvanceWeatherTime = false;
    m_nCurrentGameTime.SetTime(GameTime::GameStartYear, GameTime::GameStartMonth, GameTime::GameStartDay,
                               GameTime::GameStartHour, GameTime::GameStartMinute, GameTime::GameStartSecond);

    SAFE_DEL_REF(m_pRoomClothing);
    SAFE_DEL_REF(m_pMirrorModel);
    SAFE_DELETE(m_pMirrorPortal);

    ERDataset* pSceneDataset = NULL;
    if (_datasetman.IsValid(GetRoomModelId()))
    {
        pSceneDataset = _datasetman.AddRef(GetRoomModelId(), NULL, 0);
    }

    m_pRoomClothing = _levelman.AddRef(GetRoomModelId(), NULL, 0);
    if (m_pRoomClothing)
    {
        _pEngine->SetCurrentLevel(m_pRoomClothing);
        m_pRoomClothing->SetDayNightLightTable(_globals.GetDefaultLightingSequence());
        m_pRoomClothing->SetSunYawOffset(0.0f);
        m_pRoomClothing->SetRoomCount(1);

        m_nCurrentGameTime = UIDB::UIDBGetInt("CAS_CurrentGameTime");
        Level::CreatedLightingEntry lighting;
        m_pRoomClothing->OutsideLightsInit(m_nCurrentGameTime.GetTimeInHours(), lighting.lightingEntry);
        m_pRoomClothing->ResetLightLocations();
        m_pRoomClothing->InitializeLightingGrid();

        if (!m_pRoomClothing->MidLotInitDone())
        {
            m_pRoomClothing->CreateMidLotObjects();
        }
    }

    m_pMirrorModel = _modelman.AddRef(kMirrorModelID, NULL, 0);
    EVec3 vCorners[EMirrorPortal::kMaxCorners];
    EVec3 vOffsetMirrorCorners[EMirrorPortal::kMaxCorners];
    if (GetMirrorCorners(vCorners))
    {
        m_pMirrorPortal = new EMirrorPortal();
        m_pMirrorPortal->SetNumCorners(EMirrorPortal::kMaxCorners);
        m_pMirrorPortal->SetMirrorShader(kMirrorPortalShaderID);
        SetMirrorProjectionParams(kMirrorFOV, kMirrorNearPlaneDistance, kMirrorFarPlaneDistance);

        EVec3 vSideA = vCorners[1] - vCorners[0];
        EVec3 vSideB = vCorners[2] - vCorners[0];
        EVec3 vNormal;
        Effects::Vec3CrossProduct(vSideA, vSideB, vNormal);
        vNormal.Normalize();

        for (int i = 0; i < EMirrorPortal::kMaxCorners; i++)
        {
            vOffsetMirrorCorners[i] = vCorners[i] + vNormal * kMirrorCornerOffset;
            m_pMirrorPortal->SetCorner(i, vOffsetMirrorCorners[i]);
        }
    }

    if (pSceneDataset)
    {
        _datasetman.DelRef(pSceneDataset, EResourceManager::DISABLE_CACHING);
    }
}

void CasSceneInGame::DoFirstUpdate()
{
    WeatherManager* pWeatherManager = GetWeatherManager();
    pWeatherManager->Resume(m_nCurrentGameTime);
    pWeatherManager->SetForceRain(true);
}

void CasSceneInGame::DrawRoom(ERC* prc, const EMat4& transform)
{
    bool bIsViewingMirror = false;
    if (GetMediator())
    {
        CASTargetTSC6* pTarget = GetMediator()->GetNavTarget();
        if (pTarget)
        {
            bIsViewingMirror = false;
            if (pTarget->IsViewingMirror() && m_pMirrorPortal)
            {
                bIsViewingMirror = true;
            }
        }
    }

    if (bIsViewingMirror)
    {
        m_pMirrorPortal->StartRendering(*Get3DWindow(), prc);
        EMat4 mirrorTransform;
        mirrorTransform.Id();
        prc->ModelMatrix(&mirrorTransform);

        if (m_pRoomClothing)
        {
            m_pRoomClothing->Draw(prc);
        }

        GetMediator()->DrawSim(prc);
        m_pMirrorPortal->StopRendering(*Get3DWindow(), prc);
    }

    if (m_pRoomClothing)
    {
        EMat4 finalTransform;
        finalTransform.Id();
        prc->ModelMatrix(&finalTransform);
        m_pRoomClothing->Draw(prc);
    }

    if (m_pMirrorModel && bIsViewingMirror)
    {
        EMat4 finalTransformMirror(*m_pMirrorModel->GetScaleMatrix());
        finalTransformMirror *= transform;
        prc->ModelMatrix(&finalTransformMirror);

        EVec3 pos(finalTransformMirror.d[3][0], finalTransformMirror.d[3][1], finalTransformMirror.d[3][2]);
        ApplyLighting(prc, pos, false);
        m_pMirrorModel->Draw(prc);
    }
}

bool CasSceneInGame::GetMirrorCorners(EVec3* pCorners) const
{
    if (!pCorners)
    {
        return false;
    }

    memcpy(pCorners, kMirrorClothingCorners, sizeof(kMirrorClothingCorners));
    return true;
}

void CasSceneInGame::SetMirrorProjectionParams(float fov, float nearPlane, float farPlane)
{
    if (m_pMirrorPortal)
    {
        m_pMirrorPortal->SetProjectionParams(fov, nearPlane, farPlane);
    }
}
