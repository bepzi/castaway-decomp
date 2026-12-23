#include "target/game/interactor/blueprintmode.h"
#include "common/base/core/e_vec3.h"
#include "target/game/cameramanager.h"
#include "target/game/camera.h"
#include "target/game/ui/core/uisupport.h"
#include "common/engine/utility/interestfade.h"
#include "common/engine/utility/e_debugmenu.h"
#include "target/game/interactor/blueprintgrid.h"
#include "common/base/e_standard_macros.h"

EVec3 InteractorModule::BlueprintInteractor::m_vUp(0.0f, 0.0f, 1.0f);
bool InteractorModule::BlueprintInteractor::m_blueprintMode = false;
bool InteractorModule::BlueprintInteractor::m_lastBlueprintMode = false;
bool InteractorModule::BlueprintInteractor::m_blueprintModeChangeInteractor = false;
float InteractorModule::BlueprintInteractor::m_lastTilt = 0.0f;
float InteractorModule::BlueprintInteractor::m_lastMaxZoom = 0.0f;
unsigned int InteractorModule::BlueprintInteractor::m_lastCamMode = 0;
float InteractorModule::BlueprintInteractor::m_lastZoom = 0.0f;
float InteractorModule::BlueprintInteractor::m_lastRotAng = 0.0f;

static const float kBlueprintMaxZoom = 40.0f;
static const float kBlueprintZoom = 25.0f;
static const float kBlueprintTilt = 90.0f; // in degrees

void InteractorModule::BlueprintInteractor::EnterBlueprintMode(bool bReapply)
{
    if (!m_pCamera)
    {
        m_pCamera = CameraManager::GetSingleton()->GetCamera();
    }

    if (!m_pCamera)
    {
        return;
    }

    if (!bReapply)
    {
        m_lastCamMode = m_pCamera->GetMode();
    }
    m_pCamera->SetMode(ESimsCam::CAM_MODE_BLUEPRINT_MODE);

    if (!bReapply)
    {
        m_lastMaxZoom = m_pCamera->m_params->m_maxZoom;
    }
    m_pCamera->m_params->m_maxZoom = kBlueprintMaxZoom;

    if (!bReapply)
    {
        m_lastTilt = m_pCamera->GetTilt();
    }
    m_pCamera->SetTilt(kBlueprintTilt);

    if (!bReapply)
    {
        m_lastZoom = m_pCamera->GetZoom();
        m_pCamera->SetZoom(kBlueprintZoom);
    }

    if (!bReapply)
    {
        m_lastRotAng = m_pCamera->GetRotAng();
    }

    if (!bReapply)
    {
        m_vUp = m_pCamera->GetUp();
    }

    m_pCamera->AlignCameraToWorld();
    SnapPositionToTile(m_pos, m_pos, IM_SNAP_CENTER);

    m_blueprintMode = m_lastBlueprintMode = true;
    CURTarget::Instance()->DelVisibilityRef(m_blueprintCURRefId, "BlueprintInteractor::EnterBlueprintMode");
    g_heightFade.SetCeilingForceInvisible(true);

    SAFE_DELETE(s_pBPG);
    s_pBPG = new BluePrintGrid();
}

void InteractorModule::BlueprintInteractor::ExitBlueprintMode()
{
    if (!m_pCamera)
    {
        m_pCamera = CameraManager::GetSingleton()->GetCamera();
    }

    if (!m_pCamera)
    {
        return;
    }

    m_pCamera->SetMode((ESimsCam::CameraMode)m_lastCamMode);
    m_pCamera->m_params->m_maxZoom = m_lastMaxZoom;
    m_pCamera->SetTilt(m_lastTilt);
    m_pCamera->SetZoom(m_lastZoom);
    m_pCamera->SetUp(m_vUp);

    m_blueprintMode = m_lastBlueprintMode = false;
    m_blueprintModeChangeInteractor = false;

    if (m_blueprintCURRefId != 0)
    {
        CURTarget::Instance()->AddVisibilityRef(m_blueprintCURRefId, "BlueprintInteractor::ExitBlueprintMode");
    }

    g_heightFade.SetCeilingForceInvisible(false);
    SAFE_DELETE(s_pBPG);
}

void InteractorModule::BlueprintInteractor::SetBlueprintModeInteractorChanging()
{
    m_blueprintModeChangeInteractor = true;
    g_heightFade.SetCeilingForceInvisible(false);

    if (m_blueprintCURRefId != 0)
    {
        CURTarget::Instance()->AddVisibilityRef(m_blueprintCURRefId, "BlueprintInteractor::ExitBlueprintMode");
    }

    SAFE_DELETE(s_pBPG);
}

void InteractorModule::BlueprintInteractor::CheckAndReapplyBlueprintMode()
{
    if (m_blueprintModeChangeInteractor)
    {
        EnterBlueprintMode(true);
        m_blueprintModeChangeInteractor = false;
    }
}

void InteractorModule::BlueprintInteractor::BlueprintNotifyQuittingBuildbuy()
{
    if (!m_blueprintMode)
    {
        return;
    }

    g_heightFade.SetCeilingForceInvisible(false);
    m_blueprintMode = m_lastBlueprintMode = false;
    m_blueprintModeChangeInteractor = false;
}
