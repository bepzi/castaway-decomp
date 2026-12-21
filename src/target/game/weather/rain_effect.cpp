#include "target/game/weather/rain_effect.h"
#include "common/engine/manager/e_animman.h"
#include "common/engine/resource/e_rmodel.h"
#include "common/engine/resource/e_rcharacter.h"
#include "common/engine/resource/e_ranim.h"
#include "target/game/level/e_midlotinstance.h"
#include "target/game/weather/weather_manager.h"
#include "common/base/core/e_vec4.h"
#include "target/game/camera.h"
#include "target/game/global.h"
#include "target/game/eorhouse.h"
#include "target/game/cameramanager.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/world.h"
#include "target/game/simulator/core/ctilept.h"
#include "target/game/level/midlotinstance_factory.h"
#include "target/game/level/e_igameinstance.h"
#include "common/engine/core/e_engine.h"
#include "common/engine/ngc/e_ngcengine.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "common/engine/graphics/e_window.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "common/engine/manager/e_characterman.h"
#include "common/engine/manager/e_modelman.h"
#include "common/engine/resource/e_rshader.h"
#include "common/base/core/e_boundsphere.h"
#include "common/base/e_standard_macros.h"

const float RainEffect::INVISIBLE_RAIN_OFFSET = -100.0f;

RainEffect::RainEffect(unsigned int nModelID, unsigned int nCharacterID, unsigned int nAnimID)
    : m_pModel(NULL)
    , m_fRainModelRadius(15.0f)
    , m_pCharacter(NULL)
    , m_pAnim(NULL)
    , m_midLotObjectData()
    , m_pMidLotInstance(NULL)
    , m_nBlendAnimID(0)
    , m_pBlendAnim(NULL)
    , m_fBlendDuration(0.0f)
    , m_vHouseOffset()
{
    m_midLotObjectData.fScale = EVec3(1.0f);
    m_midLotObjectData.fRotation = EVec3(0.0f);
    m_midLotObjectData.fTransform = EVec3(0.0f);
    m_midLotObjectData.charID = nCharacterID;
    m_midLotObjectData.modelID = nModelID;
    m_midLotObjectData.animID = nAnimID;
    float offset_x = 0.0f;
    float offset_y = offset_x;
    if (_globals._pCurHouse && _globals._pCurHouse->IsBuilt())
    {
        offset_x = _globals._pCurHouse->GetHouseOff()[0];
        offset_y = _globals._pCurHouse->GetHouseOff()[1];
    }
    m_vHouseOffset.Set(offset_x, offset_y);
    m_pCharacter = (ERCharacter*)_characterman.AddRefAsync(m_midLotObjectData.charID);
    m_pModel = (ERModel*)_modelman.AddRefAsync(m_midLotObjectData.modelID);
    m_pAnim = (ERAnim*)_animman.AddRefAsync(m_midLotObjectData.animID);
    if (m_pCharacter && m_pModel && m_pAnim)
    {
        CreateRainInstance();
    }
}

RainEffect::~RainEffect()
{
    SAFE_DEL_REF(m_pAnim);
    SAFE_DEL_REF(m_pModel);
    SAFE_DEL_REF(m_pCharacter);
    if (m_pMidLotInstance)
    {
        m_pMidLotInstance->SafeDelete();
        m_pMidLotInstance = NULL;
    }
    if (m_pBlendAnim)
    {
        SAFE_DEL_REF(m_pBlendAnim);
    }
    else if (m_nBlendAnimID)
    {
        _animman.DelRefAsync(m_nBlendAnimID, EResourceManager::ENABLE_CACHING);
        m_nBlendAnimID = 0;
    }
}

bool RainEffect::UpdateAssetLoad()
{
    if (m_pMidLotInstance)
    {
        if (m_nBlendAnimID)
        {
            m_pBlendAnim = (ERAnim*)_animman.GetRef(m_nBlendAnimID);
            if (m_pBlendAnim)
            {
                m_pMidLotInstance->GetAnimController().SetTrackAnim(E_AC_IDLE_TRACK, m_nBlendAnimID, 2,
                                                                    m_fBlendDuration, NULL);
                SAFE_DEL_REF(m_pAnim);
                m_pAnim = m_pBlendAnim;
                m_pBlendAnim = NULL;
                m_midLotObjectData.animID = m_nBlendAnimID;
                m_nBlendAnimID = 0;
                SetRainShaderState();
                return true;
            }
            return false;
        }
        return true;
    }
    if (!m_pCharacter)
    {
        m_pCharacter = (ERCharacter*)_characterman.GetRef(m_midLotObjectData.charID);
    }
    if (!m_pModel)
    {
        m_pModel = (ERModel*)_modelman.GetRef(m_midLotObjectData.modelID);
    }
    if (!m_pAnim)
    {
        m_pAnim = (ERAnim*)_animman.GetRef(m_midLotObjectData.animID);
    }
    if (!m_pCharacter || !m_pModel || !m_pAnim)
    {
        return false;
    }
    return CreateRainInstance();
}

bool RainEffect::CreateRainInstance()
{
    m_pMidLotInstance =
        MidLotInstanceFactory::GetSingleton()->CreateMidLotInstance(EMidLotInstance::kRainType, &m_midLotObjectData);
    if (!m_pMidLotInstance)
    {
        return false;
    }
    ERLevel* pLevel = _pEngine->GetCurrentLevel();
    if (!pLevel)
    {
        return false;
    }
    m_pMidLotInstance->SetLevel(pLevel);
    EMat4 mIdent;
    mIdent.Id();
    EBoundSphere rainSphere;
    m_pModel->CalcOrientedBoundSphere(mIdent, rainSphere);
    m_fRainModelRadius = rainSphere.radius * m_pModel->m_scaler;
    m_pMidLotInstance->GetAnimController().SetTrackAnim(E_AC_IDLE_TRACK, m_midLotObjectData.animID, 2, 2.0f, NULL);
    SetRainShaderState();
    return true;
}

void RainEffect::SetRainShaderState()
{
    if (m_pMidLotInstance)
    {
        InstanceData* pInstanceData = m_pMidLotInstance->GetInstanceData();
        if (pInstanceData && pInstanceData->m_nDigest > 0 && pInstanceData->m_pDigest &&
            pInstanceData->m_pDigest->m_pShader)
        {
            pInstanceData->m_pDigest->m_pShader->SetShaderASyncForState(GetWeatherManager()->GetRainLevel());
        }
    }
}

void RainEffect::Update()
{
    if (m_pMidLotInstance)
    {
        m_pMidLotInstance->Update();
    }
}

void RainEffect::DoAnimation()
{
    if (m_pMidLotInstance)
    {
        m_pMidLotInstance->DoAnimation();
    }
}

void RainEffect::Draw(ERC* prc)
{
    if (UpdateAssetLoad())
    {
        E3DWindow* pWin = EWindow::GetCurrent3DWindow();
        if (pWin)
        {
            bool bForceRain = GetWeatherManager()->IsForceRain();
            bool bCameraInHouse = false;
            bool bCameraFacingWindow = false;
            EVec2 vOffsetToWindow(0.0f);
            if (!bForceRain)
            {
                EVec2 vCamPos = GetPositionInFrontOfCamera(0.0f);
                CTilePt cameraTile(vCamPos.y, vCamPos.x, 0);
                cFixedWorld* pWorld = GetFixedWorld();
                unsigned short nCamPosRoomID = pWorld->GetRoom(cameraTile);
                if (nCamPosRoomID && pWorld->HasRoof(cameraTile))
                {
                    float fGroundHeight = 0.0f;
                    ESimsCam* pCam = CameraManager::GetSingleton()->GetCamera();
                    if (pCam)
                    {
                        fGroundHeight = pCam->GetCameraTerrainOffset();
                    }
                    float fRealRoofHeight = 3.0f + fGroundHeight;
                    if (pWin->m_lookPos.z < fRealRoofHeight)
                    {
                        bCameraInHouse = true;
                    }
                    if (bCameraInHouse)
                    {
                        EVec2 vCamPosFront = GetPositionInFrontOfCamera(15.0f);
                        CTilePt camFrontTile(vCamPosFront.y, vCamPosFront.x, 0);
                        unsigned short nCameraFrontRoomID = pWorld->GetRoom(camFrontTile);
                        if (!nCameraFrontRoomID)
                        {
                            bCameraFacingWindow = true;
                            bool bMinDistFound = false;
                            vOffsetToWindow.Set(vCamPosFront.x - vCamPos.x, vCamPosFront.y - vCamPos.y);
                            float fWindowDist = 13.0f;
                            do
                            {
                                EVec2 vCamPosFrontTemp = GetPositionInFrontOfCamera(fWindowDist);
                                CTilePt camFrontTileTemp(vCamPosFrontTemp.y, vCamPosFrontTemp.x, 0);
                                unsigned short nCameraFrontTempRoomID = pWorld->GetRoom(camFrontTileTemp);
                                if (!nCameraFrontTempRoomID)
                                {
                                    vOffsetToWindow.Set(vCamPosFrontTemp.x - vCamPos.x, vCamPosFrontTemp.y - vCamPos.y);
                                }
                                else
                                {
                                    bMinDistFound = true;
                                }
                                fWindowDist -= 2.0f;
                            } while (!bMinDistFound && fWindowDist > 0.0f);
                        }
                    }
                }
            }
            EVec2 pos(pWin->m_lookPos.x, pWin->m_lookPos.y);
            EVec2 dir(pWin->m_lookDir.x, pWin->m_lookDir.y);
            dir.Normalize();
            EMat4 cam_matrix(pWin->m_mLookAtPos);
            EVec2 vEffectPos = pos + dir * m_fRainModelRadius;
            EVec4 vRealPos(vEffectPos.x, vEffectPos.y, pWin->m_lookPos.z, 1.0f);
            if (bCameraInHouse)
            {
                if (bCameraFacingWindow)
                {
                    vRealPos.x = vEffectPos.x + vOffsetToWindow.x;
                    vRealPos.y = vEffectPos.y + vOffsetToWindow.y;
                }
                else
                {
                    vRealPos.z = INVISIBLE_RAIN_OFFSET;
                }
            }
            cam_matrix[3] = vRealPos;
            EMat4* m = m_pMidLotInstance->GetDrawMatrix();
            if (m)
            {
                (*m)[0] = m_windRotMatrix[0];
                (*m)[1] = m_windRotMatrix[1];
                (*m)[2] = m_windRotMatrix[2];
                (*m)[3] = cam_matrix[3];
                m_pMidLotInstance->SetDrawMatrix(*m);
            }
            m_pMidLotInstance->Draw(prc);
        }
    }
}

void RainEffect::SetRainRate(unsigned int nAnimID, float fBlendDuration)
{
    if (nAnimID == m_midLotObjectData.animID || nAnimID == 0)
    {
        return;
    }
    m_nBlendAnimID = nAnimID;
    m_fBlendDuration = 0.0f > fBlendDuration ? 0.0f : fBlendDuration;
    _animman.AddRefAsync(m_nBlendAnimID);
}

void RainEffect::SetWindAcceleration()
{
    float fWindSpeed = GetWeatherManager()->GetWindSpeed();
    EVec3 v3WindDirection = -1.0f * GetWeatherManager()->GetWindDirection();
    EVec3 v3TempWindDirection(v3WindDirection.x * fWindSpeed, v3WindDirection.y * fWindSpeed, -100.0f + fWindSpeed);
    v3TempWindDirection.Normalize();
    EMat4 mat;
    mat.LookAtDirect(_Z_AXIS, v3TempWindDirection, 1.0f);
    mat[0].Normalize();
    mat[1].Normalize();
    mat[2].Normalize();
    mat[3] = EVec4(0.0f, 0.0f, 0.0f, 1.0f);
    m_windRotMatrix = mat;
}

EVec2 RainEffect::GetPositionInFrontOfCamera(float units_in_front)
{
    E3DWindow* pWin = EWindow::GetCurrent3DWindow();
    EVec2 pos(pWin->m_lookPos.x - m_vHouseOffset.x, pWin->m_lookPos.y - m_vHouseOffset.y);
    EVec2 dir(pWin->m_lookDir.x, pWin->m_lookDir.y);
    dir.Normalize();
    return pos + dir * units_in_front;
}
