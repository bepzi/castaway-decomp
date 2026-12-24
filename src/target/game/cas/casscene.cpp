#include "target/game/cas/casscene.h"
#include "target/game/simulator/core/timeofday.h"
#include "common/engine/graphics/e_window.h"
#include "target/game/simulator/qdata/levellightingdata.h"
#include "target/game/weather/weather_manager.h"
#include "common/base/core/e_mat4.h"
#include "common/engine/resource/e_rshader.h"
#include "common/engine/graphics/e_shader.h"
#include "target/game/level/e_ilight.h"
#include "common/engine/core/e_engine.h"
#include "common/base/core/e_math.h"
#include "common/base/core/e_rect.h"
#include "target/game/cas/caseventchangefocus.h"
#include "common/base/core/e_vec3.h"
#include "target/game/cas/castweaktool.h"
#include "target/game/cas/casmediator.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/utility/e_ctrl.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/simulator/core/ambientscoreplayer.h"
#include "target/game/level/e_rlevel.h"
#include "target/game/simulator/core/globs.h"
#include "common/engine/graphics/e_lights.h"
#include "target/game/global.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "common/engine/ngc/e_ngcrenderer.h"
#endif
#include "target/game/level/e_rleveltuning.h"
#include "common/base/e_standard_macros.h"
#include "target/game/simulator/core/rooms.h"
#include "target/game/cas/scenes/casscenedefault.h"
#include "common/engine/resource/e_rambientscore.h"

enum CameraAngleIndex
{
    kCameraAngleDefault = 0,
    kCameraAngleBody = 1,
    kCameraAngleTorso = 2,
    kCameraAngleLegs = 3,
    kCameraAngleHead = 4,
    kCameraAngleShoes = 5,
    kCameraAngleWaist = 6,
    kCameraAngleJewelry = 7,
    kCameraAngleCrew = 8
};

namespace
{
    static const float kRotationSimCAR[CAS_TOTAL_POSITIONS] = { -PI / 4.0f,  -PI / 4.0f,  -PI / 4.0f,
                                                                -0.32f * PI, -PI / 16.0f, -0.42f * PI };
    static EVec3 kSimPosDefault(0.0f, 0.0f, 0.0f);
    static EVec3 kPosSimCAR[CAS_TOTAL_POSITIONS] = {
        EVec3(-4.593f, -5.875f, 0.0f), EVec3(-4.93f, -5.371f, 0.0f), EVec3(-4.258f, -6.391f, 0.0f),
        EVec3(-5.285f, -4.911f, 0.0f), EVec3(-3.502f, -7.22f, 0.0f), EVec3(-5.678f, -4.021f, 0.0f),
    };
    static EVec3 kListenerDir(0.0f, 1.0f, 0.0f);
} // namespace

static const float kMinColorIntensity = 0.000001f;

const float CasScene::DEFAULT_CAMERA_DURATION = 1.0f;
const float CasScene::NO_CAMERA_DURATION = 0.0f;
const float CasScene::DEFAULT_CAMERA_DELAY = 0.4f;
const float CasScene::NO_CAMERA_DELAY = 0.0f;
const CameraAngle CasScene::m_cameraAngles[NUM_CAMERA_ANGLES] = {
    { { 0.3f, -3.96f, 1.83f }, { -0.91f, 1.22f, 0.61f } },    { { 0.3f, -3.05f, 1.52f }, { -1.52f, 2.74f, 0.61f } },
    { { -0.7f, -1.9f, 1.35f }, { 0.0f, 1.2f, 1.25f } },       { { 0.61f, -2.44f, 0.61f }, { -1.83f, 3.35f, 0.61f } },
    { { 0.3f, -0.98f, 1.83f }, { -1.83f, 3.11f, 0.91f } },    { { 0.91f, -1.83f, 0.61f }, { 0.3f, -0.91f, 0.3f } },
    { { 0.61f, -1.83f, 1.22f }, { -1.83f, 3.05f, 0.61f } },   { { 0.61f, -1.83f, 1.83f }, { -2.13f, 3.11f, 0.91f } },
    { { -0.91f, -1.22f, 1.52f }, { -4.27f, -5.03f, 0.76f } },
};
const CameraAngle CasScene::m_altCameraAngles[NUM_CAMERA_ANGLES] = {
    { { 0.3f, -3.96f, 1.83f }, { -0.91f, 1.22f, 0.61f } },    { { 0.3f, -3.96f, 1.83f }, { -0.91f, 1.22f, 0.61f } },
    { { 0.3f, -3.96f, 1.83f }, { -0.91f, 1.22f, 0.61f } },    { { 0.3f, -3.96f, 1.83f }, { -0.91f, 1.22f, 0.61f } },
    { { 0.61f, -1.83f, 1.83f }, { -2.13f, 3.11f, 0.91f } },   { { 0.3f, -3.96f, 1.83f }, { -0.91f, 1.22f, 0.61f } },
    { { 0.3f, -3.96f, 1.83f }, { -0.91f, 1.22f, 0.61f } },    { { 0.3f, -3.96f, 1.83f }, { -0.91f, 1.22f, 0.61f } },
    { { -0.61f, -1.22f, 3.05f }, { -3.96f, -4.88f, 1.22f } },
};

CasScene::CasScene()
    : m_pRoomClothing(NULL)
    , m_cameraPos(EVec3(0.0f))
    , m_cameraTarget(EVec3(0.0f))
    , m_cameraBlend(1.0f)
    , m_cameraMoveDelay(0.0f)
    , m_altCameraBlend(0.0f)
    , m_currentAngle(kCameraAngleBody)
    , m_oldAngle(kCameraAngleBody)
    , m_fov(45.0f)
    , m_pAmbientPlayer(NULL)
    , m_nSecondsToAdvancePerFrame(1)
    , m_bAdvanceWeatherTime(true)
    , m_cameraPosOld(EVec3(0.0f))
    , m_cameraPosNew(EVec3(0.0f))
    , m_altCameraPosNew(EVec3(0.0f))
    , m_altCameraTargetNew(EVec3(0.0f))
    , m_cameraTargetOld(EVec3(0.0f))
    , m_cameraTargetNew(EVec3(0.0f))
    , m_blendDuration(0.0f)
    , m_clipNear(0.25f)
    , m_clipFar(50.0f)
    , m_pWin(NULL)
{
    mRefCount = 0;
    m_pWin = new E3DWindow;
#if defined(EA_PLATFORM_REVOLUTION)
    SyncPerEntity(true);
#endif
}

CasScene::~CasScene()
{
    SAFE_DEL_REF(m_pRoomClothing);
    SAFE_DELETE(m_pWin);
    if (m_pAmbientPlayer)
    {
        m_pAmbientPlayer->Stop();
        SAFE_DELETE(m_pAmbientPlayer);
    }
#if defined(EA_PLATFORM_REVOLUTION)
    SyncPerEntity(false);
#endif
    GetWeatherManager()->Suspend();
}

void CasScene::Init()
{
    SetProjectionParams(m_fov, m_clipNear, m_clipFar);
    Reload();
    InitCamera(kCameraAngleDefault);
    m_pAmbientPlayer = new AmbientScorePlayer;
    m_pAmbientPlayer->SetListenerCount(1);
    m_pAmbientPlayer->Load(GetAmbientScoreName());
    m_pAmbientPlayer->SetListenerCount(1);
    m_pAmbientPlayer->Start();
    m_bFirstUpdate = false;
}

void CasScene::SetMediator(CasMediator* m) { CasListener::SetMediator(m); }

void CasScene::Update(float dt)
{
    UpdateCamera(dt);
    m_pAmbientPlayer->Update();

    if (!m_pRoomClothing)
    {
        return;
    }

    if (!m_bFirstUpdate)
    {
        m_bFirstUpdate = true;
        DoFirstUpdate();
    }

    if (m_bAdvanceWeatherTime)
    {
        m_nCurrentGameTime += m_nSecondsToAdvancePerFrame;
    }

    GetWeatherManager()->SetShaderDT(_dt);
    GetWeatherManager()->Update(m_nCurrentGameTime);

    Level::CreatedLightingEntry lighting;
    m_pRoomClothing->OutsideLightsUpdate(m_nCurrentGameTime.GetTimeInHours(), lighting.lightingEntry, true);
    m_pRoomClothing->Update();
}

void CasScene::Draw(ERC* prc)
{
    SetUpWindow(prc);
    _globals.m_pWhiteShader->Select(prc, 0);
    EMat4 transform;
    transform.Id();
    DrawRoom(prc, transform);
}

void CasScene::ApplyLighting(ERC* prc, const EVec3& pos, bool bApplySimLighting)
{
    ERLevel* pLevel = _pEngine->GetCurrentLevel();
    if (!pLevel)
    {
        return;
    }

    ELights lights;
    const ELightGrid::RoomData* rd = pLevel->m_lightGrid.GetRoomData(Room::kOutsideRoomID);
    if (rd->m_ambient.m_light)
    {
        lights.amb.vColor = rd->m_ambient.m_color;
    }
    else
    {
        lights.amb.vColor = EVec3(0.0f);
    }

    lights.numDir = 0;
    for (int i = 0; i < rd->m_nNumDirectional; i++)
    {
        const ELightGrid::LightData& ld = rd->m_directional[i];
        EDirLight& dl = lights.dir[i];
        dl.vColor = ld.m_color;
        dl.vDir = ld.m_position;
        lights.numDir++;
    }

    pLevel->GetLightsAtLocation(pos, Room::kOutsideRoomID, lights);
#if defined(EA_PLATFORM_PS2)
    POINT_LIGHTS_TO_DIRECTIONAL(lights, pos);
#endif

    if (bApplySimLighting)
    {
        EVec3 ambColor(lights.amb.vColor);
        float brightness = g_simLightingTuning.m_simBrightness;
        ambColor *= brightness;
        float ambMinimum = g_simLightingTuning.m_simAmbientMinimum;
        float x = CalcColorIntensity(ambColor);
        if (x < ambMinimum)
        {
            if (x < kMinColorIntensity)
            {
                ambColor = EVec3(ambMinimum);
            }
            else
            {
                ambColor *= ambMinimum / x;
            }
        }

        lights.amb.vColor = ambColor;

        float contrast = g_simLightingTuning.m_simContrast;
        int i;
        for (i = 0; i < lights.numDir; i++)
        {
            lights.dir[i].vColor *= contrast;
        }

        for (i = 0; i < lights.numPoint; i++)
        {
            lights.point[i].vColor *= contrast;
        }

        EVec3 fillDir(0.0f, 0.0f, -1.0f);
        EMat4 fillOrientation;
        fillOrientation.RotateY(-HALF_PI);
        fillDir = fillDir * fillOrientation;
        EVec3 vDir = m_pWin->m_mLookAtPos.VectorRotate(fillDir);

        if (lights.numDir == ELights::kMaxDirLights)
        {
            lights.numDir--;
        }

        lights.dir[lights.numDir].vDir = vDir;
        lights.dir[lights.numDir].vColor = EVec3(g_simLightingTuning.m_simEdgeLightIntensity);
        lights.numDir++;
    }

    prc->Lights(&lights);
}

void CasScene::SetProjectionParams(float fov, float clipNear, float clipFar)
{
    m_fov = fov;
    m_clipNear = clipNear;
    m_clipFar = clipFar;
}

void CasScene::RepositionCamera(unsigned int newAngleIndex, float duration, float delay)
{
    if ((int)newAngleIndex >= NUM_CAMERA_ANGLES)
    {
        return;
    }

    if (!IsCameraMoving())
    {
        m_cameraMoveDelay = delay;
    }

    m_oldAngle = m_currentAngle;
    m_currentAngle = newAngleIndex;

    CameraAngle newAngle = m_cameraAngles[newAngleIndex];
    CameraAngle newAltAngle = m_altCameraAngles[newAngleIndex];
    EVec3 newPosition(newAngle.position[0], newAngle.position[1], newAngle.position[2]);
    EVec3 newTarget(newAngle.target[0], newAngle.target[1], newAngle.target[2]);
    EVec3 newAltPosition(newAltAngle.position[0], newAltAngle.position[1], newAltAngle.position[2]);
    EVec3 newAltTarget(newAltAngle.target[0], newAltAngle.target[1], newAltAngle.target[2]);
    _gCasTweakTool.SetCamera(newPosition, newTarget);

    if (duration == NO_CAMERA_DURATION)
    {
        m_cameraPos = m_cameraPosNew = newPosition;
        m_altCameraPosNew = newAltPosition;
        m_altCameraTargetNew = newAltTarget;
        m_cameraTarget = m_cameraTargetNew = newTarget;
        m_cameraBlend = 0.0f;
    }
    else
    {
        if (IsCameraMoving())
        {
            m_cameraBlend = m_cameraBlend > 0.5f ? 1.0f - m_cameraBlend : m_cameraBlend;
        }
        else
        {
            m_cameraBlend = 0.0f;
        }

        m_cameraPosOld = m_cameraPos;
        m_cameraTargetOld = m_cameraTarget;
        m_cameraPosNew = newPosition;
        m_altCameraPosNew = newAltPosition;
        m_altCameraTargetNew = newAltTarget;
        m_cameraTargetNew = newTarget;
        m_blendDuration = duration;
        m_altCameraBlend = 0.0f;
    }
}

void CasScene::InitCamera(unsigned int idx)
{
    if ((int)idx >= NUM_CAMERA_ANGLES)
    {
        return;
    }

    m_currentAngle = idx;
    CameraAngle newAngle = m_cameraAngles[idx];
    EVec3 newPosition(newAngle.position[0], newAngle.position[1], newAngle.position[2]);
    EVec3 newTarget(newAngle.target[0], newAngle.target[1], newAngle.target[2]);
    _gCasTweakTool.SetCamera(newPosition, newTarget);

    m_cameraPos = m_cameraPosNew = newPosition;
    m_cameraTarget = m_cameraTargetNew = newTarget;
    m_cameraBlend = 1.0f;
}

void CasScene::UpdateCamera(float dt)
{
    if (m_cameraMoveDelay > 0.0f)
    {
        m_cameraMoveDelay -= dt;
        if (m_cameraMoveDelay > 0.0f)
        {
            return;
        }

        m_cameraMoveDelay = 0.0f;
    }

    if (m_cameraBlend >= 1.0f)
    {
        m_oldAngle = m_currentAngle;
        int playerNum = GetMediator()->GetPlayerNumber();
        int filterId = GetMediator()->GetControllerFilterId(playerNum);

#if defined(EA_PLATFORM_REVOLUTION)
        EController* pCtrl = NULL;
        if (_pCtrlMan->GetPlayerMapped())
        {
            pCtrl = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
        }
        else
        {
            int id = _pCtrlMan->FindActiveController();
            if (id != -1 && id != _pCtrlMan->GetPlayerControllerIndex())
            {
                pCtrl = _pCtrlMan->GetController(id);
            }
        }

        float joystickPos = 0.0f;
        if (pCtrl)
        {
            if (pCtrl->GetCmdDown(ECTRL_CMD_CAMERA_ZOOM_IN, filterId))
            {
                joystickPos = 1.0f;
            }
            else if (pCtrl->GetCmdDown(ECTRL_CMD_CAMERA_ZOOM_OUT, filterId))
            {
                joystickPos = -1.0f;
            }
        }
#else
        EController* pCtrl = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
        float joystickPos = pCtrl->GetStick(E_STICK_RIGHT, E_STICK_AXIS_Y, filterId);
#endif

        if (joystickPos)
        {
            m_altCameraBlend += 2.0f * -joystickPos * _dt;
            m_altCameraBlend = ECLAMP(m_altCameraBlend, 0.0f, 1.0f);

            float altHerm = HermiteBlend(m_altCameraBlend, 0.0f, 0.0f);
            m_cameraPos = m_cameraPosOld + altHerm * (m_altCameraPosNew - m_cameraPosOld);
            m_cameraTarget = m_cameraTargetOld + altHerm * (m_altCameraTargetNew - m_cameraTargetOld);
            _gCasTweakTool.SetCamera(m_cameraPos, m_cameraTarget);
        }
        else if (_globals.Cheats.m_casEnableTweaking)
        {
            _gCasTweakTool.GetCamera(m_cameraPos, m_cameraTarget);
        }
    }
    else
    {
        m_cameraBlend += dt / m_blendDuration;
        if (m_cameraBlend > 1.0)
        {
            m_cameraBlend = 1.0f;
        }

        float herm = HermiteBlend(m_cameraBlend, 0.0f, 0.0f);
        m_cameraPos = m_cameraPosOld + herm * (m_cameraPosNew - m_cameraPosOld);
        m_cameraTarget = m_cameraTargetOld + herm * (m_cameraTargetNew - m_cameraTargetOld);

        if (m_cameraBlend >= 1.0f)
        {
            m_cameraPosOld = m_cameraPos;
            m_cameraTargetOld = m_cameraTarget;
        }
    }
}

void CasScene::SetUpWindow(ERC* prc)
{
    int screenX = _pGfx->GetScreenXSize();
    int screenY = _pGfx->GetScreenYSize();
    m_pWin->SetProjection(m_fov * screenY / screenX, _pGfx->GetScreenAspect(), m_clipNear, m_clipFar);
    m_pWin->SetLookAt(m_cameraPos, m_cameraTarget, EVec3(0.0f, 0.0f, 1.0f));
    m_pWin->SetViewport(TRect<float>(0, 0, 1, 1));
    m_pWin->Select(prc);
}

void CasScene::HandleEventChangeFocus(const CasEventChangeFocus& event)
{
    int nCASMode = UIDB::UIDBGetInt("CAS_mode");
    if (nCASMode == CasMediator::kCasModeCreateAFamily)
    {
        switch (event.GetCurUIFocus())
        {
            case CAF_UI_FOCUS_CREW:
                RepositionCamera(kCameraAngleCrew, DEFAULT_CAMERA_DURATION, NO_CAMERA_DELAY);
                m_pAmbientPlayer->UpdateListener(0, kPosSimCAR[CAS_POSITION1], kListenerDir);
                break;
            case CAF_UI_FOCUS_NEW_CHARACTER:
            case CAF_UI_FOCUS_EDIT_CHARACTER:
                RepositionCamera(kCameraAngleDefault, DEFAULT_CAMERA_DURATION, NO_CAMERA_DELAY);
                m_pAmbientPlayer->UpdateListener(0, kSimPosDefault, kListenerDir);
                break;
            default:
                RepositionCamera(kCameraAngleDefault, DEFAULT_CAMERA_DURATION, NO_CAMERA_DELAY);
                m_pAmbientPlayer->UpdateListener(0, kSimPosDefault, kListenerDir);
                break;
        }

        return;
    }

    switch (event.GetCurUIFocus())
    {
        case CAS_UI_FOCUS_MAIN_BODY:
        case CAS_UI_FOCUS_MAIN_FASHION:
        case CAS_UI_FOCUS_MAIN_ASPIRATION:
        case CAS_UI_FOCUS_MAIN_PERSONALITY:
        case CAS_UI_FOCUS_MAIN_NAME:
        case CAS_UI_FOCUS_MAIN_DONE:
        case CAS_UI_FOCUS_BODY_SKINTONE:
        case CAS_UI_FOCUS_BODY_BODYTYPE:
        case CAS_UI_FOCUS_BODY_MORPHBODY:
        case CAS_UI_FOCUS_BODY_MORPHHEAD:
        case CAS_UI_FOCUS_FASHION_HEAD:
        case CAS_UI_FOCUS_FASHION_TOPS:
        case CAS_UI_FOCUS_FASHION_BOTTOMS_SHOES:
        case CAS_UI_FOCUS_FASHION_ACCESSORIES:
        case CAS_UI_FOCUS_FASHION_DONE:
            RepositionCamera(kCameraAngleBody, DEFAULT_CAMERA_DURATION, DEFAULT_CAMERA_DELAY);
            m_pAmbientPlayer->UpdateListener(0, kSimPosDefault, kListenerDir);
            break;
        case CAS_UI_FOCUS_BODY_HAIR:
        case CAS_UI_FOCUS_MORPHHEAD_HEAD:
        case CAS_UI_FOCUS_MORPHHEAD_EYES:
        case CAS_UI_FOCUS_MORPHHEAD_MOUTH:
        case CAS_UI_FOCUS_MORPHHEAD_NOSE:
        case CAS_UI_FOCUS_MORPHHEAD_JAW:
        case CAS_UI_FOCUS_FASHION_HEAD_HAIR:
        case CAS_UI_FOCUS_FASHION_HEAD_HATS:
        case CAS_UI_FOCUS_FASHION_HEAD_GLASSES:
        case CAS_UI_FOCUS_FASHION_HEAD_FACIALFEATURE:
        case CAS_UI_FOCUS_FASHION_HEAD_FACIALTATTOO:
            RepositionCamera(kCameraAngleHead, DEFAULT_CAMERA_DURATION, DEFAULT_CAMERA_DELAY);
            m_pAmbientPlayer->UpdateListener(0, kSimPosDefault, kListenerDir);
            break;
        case CAS_UI_FOCUS_MORPHBODY_TORSO:
        case CAS_UI_FOCUS_MORPHBODY_ARMS:
        case CAS_UI_FOCUS_FASHION_TOP_UNDERSHIRTS:
        case CAS_UI_FOCUS_FASHION_ACCESSORIES_ARM:
            RepositionCamera(kCameraAngleTorso, DEFAULT_CAMERA_DURATION, DEFAULT_CAMERA_DELAY);
            m_pAmbientPlayer->UpdateListener(0, kSimPosDefault, kListenerDir);
            break;
        case CAS_UI_FOCUS_MORPHBODY_LEGS:
        case CAS_UI_FOCUS_FASHION_BOTTOM_PANTS_SKIRTS:
            RepositionCamera(kCameraAngleLegs, DEFAULT_CAMERA_DURATION, DEFAULT_CAMERA_DELAY);
            m_pAmbientPlayer->UpdateListener(0, kSimPosDefault, kListenerDir);
            break;
        case CAS_UI_FOCUS_FASHION_BOTTOM_SHOES:
            RepositionCamera(kCameraAngleShoes, DEFAULT_CAMERA_DURATION, DEFAULT_CAMERA_DELAY);
            m_pAmbientPlayer->UpdateListener(0, kSimPosDefault, kListenerDir);
            break;
        case CAS_UI_FOCUS_FASHION_ACCESSORIES_WAIST:
            RepositionCamera(kCameraAngleWaist, DEFAULT_CAMERA_DURATION, DEFAULT_CAMERA_DELAY);
            m_pAmbientPlayer->UpdateListener(0, kSimPosDefault, kListenerDir);
            break;
        case CAS_UI_FOCUS_FASHION_ACCESSORIES_JEWELRY:
            RepositionCamera(kCameraAngleJewelry, DEFAULT_CAMERA_DURATION, DEFAULT_CAMERA_DELAY);
            m_pAmbientPlayer->UpdateListener(0, kSimPosDefault, kListenerDir);
            break;
        case CAS_UI_FOCUS_NONE:
        case CAS_UI_FOCUS_UNKNOWN51:
            break;
    }
}

bool CasScene::GetObjectPosition(unsigned int nObject, EVec3& pos, float& rotation)
{
    switch (nObject)
    {
        case 0:
            pos = kSimPosDefault;
            rotation = PI;
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
            pos = kPosSimCAR[nObject - 1];
            rotation = kRotationSimCAR[nObject - 1];
            break;
        default:
            return false;
    }

    return true;
}
