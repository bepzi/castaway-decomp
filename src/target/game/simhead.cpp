#include "target/game/simhead.h"
#include "common/base/core/e_vec4.h"
#include "common/engine/manager/e_shaderman.h"
#include "target/game/global.h"
#include "target/game/camera.h"
#include "target/game/esim.h"
#include "common/engine/graphics/e_graphics.h"
#include "target/game/simulator/core/person.h"
#include "target/game/cas/simmodel.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/graphics/e_lights.h"
#include "target/game/level/e_istaticmodel.h"
#include "common/engine/resource/e_rmodel.h"
#include "common/engine/resource/e_rshader.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "common/base/core/e_vec2.h"
#include "common/engine/graphics/e_window.h"
#include "target/game/ui/targets/structdrawcbparams.h"
#include "target/game/assets/shaders.h"
#include "target/game/assets/skeleton_enums.h"
#include "common/base/e_standard_macros.h"

static const float kWideScreenHeadOffset = 20.0f;
static const float kExtraHeadViewportHeight = 0.006f;
static const float kHeadBorderMargin = 0.005f;
static const float kHeadAlphaRef = 0.5f;
static const float kHeadEyeDistance = 1.25f;
static const float kAdultCameraRaise = 0.185f;
static const float kDefaultCameraRaise = 0.14f;
static const float kHeadLightOffset = 10.0f;
static const float kHeadLightHeight = -3.0f;

ERShader* ESims3DHead::m_pHeadBorder = NULL;
const float ESims3DHead::ESims3DHead_yfov = 14.0f;
const float ESims3DHead::ESims3DHead_near = 0.5f;
const float ESims3DHead::ESims3DHead_far = 500.0f;
const float ESims3DHead::_p1head_xoff = 0.189063f;
const float ESims3DHead::_p1head_yoff = 0.096f;
const float ESims3DHead::_p2head_xoff = 0.841f;
const float ESims3DHead::_p2head_yoff = 0.788627f;

ESims3DHead::ESims3DHead(ESim* pESim)
{
    m_pESim = pESim;
    m_pPerson = NULL;
    cXPerson* xperson = pESim->GetPerson();
    InitHead(xperson);
    m_mLastOrientMatrix.Id();
}

void ESims3DHead::InitShaders()
{
    if (m_pHeadBorder == NULL)
    {
        m_pHeadBorder = _shaderman.AddRef(kShader_empty, NULL, 0);
    }
}

void ESims3DHead::ResetShaders() { SAFE_DEL_REF(m_pHeadBorder); }

void ESims3DHead::InitHead(cXPerson* pPerson)
{
    m_pPerson = pPerson;
    m_win.SetProjection(ESims3DHead_yfov, 1.0f, ESims3DHead_near, ESims3DHead_far);
    m_WDH[0] = 0.0845f;
    m_WDH[1] = 0.0f;
    m_WDH[2] = 0.11800003f;
}

ESims3DHead::~ESims3DHead() {}

void ESims3DHead::Update() {}

void ESims3DHead::ReloadShaders()
{
    ResetShaders();
    InitShaders();
}

void ESims3DHead::Draw(ERC* prc, structDrawCBparams* params)
{
    if (_globals.m_pCameraDirector && _globals.m_pCameraDirector->IsInControl() &&
        _globals.m_pCameraDirector->GetLetterBox())
    {
        return;
    }

    EWindow* pOldWin = EWindow::GetCurrentWindow();
    E3DWindow* pOld3DWin = EWindow::GetCurrent3DWindow();

#if defined(EA_PLATFORM_REVOLUTION)
    float x1 = params->TL->x + _pGfx->GetWiiWideScreenXOffset();
    float y1 = params->TL->y;
    float x2 = params->BR->x + _pGfx->GetWiiWideScreenXOffset();
    float y2 = params->BR->y;
    if (_pGfx->GetWiiWideScreen())
    {
        x1 -= kWideScreenHeadOffset;
        x2 -= kWideScreenHeadOffset;
    }
#else
    float x1 = params->TL->x;
    float y1 = params->TL->y;
    float x2 = params->BR->x;
    float y2 = params->BR->y;
#endif

    float w = x2 / SCREEN_WIDTH * _pGfx->GetWiiWideScreenXScale();
    float h = y2 / SCREEN_HEIGHT;
    m_pos.x = x1 / SCREEN_WIDTH;
    m_pos.y = 0.0f;
    m_pos.z = y1 / SCREEN_HEIGHT;
    m_win.SetViewport(TRect<float>(m_pos[0], m_pos[2], w, kExtraHeadViewportHeight + h));

    if (m_pESim->HasQueuedOperation())
    {
        m_win.Select(prc);
        prc->ZClear(0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
        prc->ZTest(true, E_ZTEST_LEQUAL, 0, 0);
        prc->AlphaTest(true, E_ALPHATEST_GEQUAL, kHeadAlphaRef, 0);

        if (pOld3DWin)
        {
            pOld3DWin->Select(prc);
        }
        else if (pOldWin)
        {
            pOldWin->Select(prc);
        }

        m_pHeadBorder->Select(prc, 0);
        prc->Rect(EVec2(m_win.m_rClipIn.left - kHeadBorderMargin, m_win.m_rClipIn.top),
                  EVec2(kHeadBorderMargin + m_win.m_rClipIn.right, m_win.m_rClipIn.bottom), EVec2(0.0f, 1.0f),
                  EVec2(1.0f, 0.0f), _YELLOW, 0.0f);
        return;
    }

    EAnimController* AC = &m_pESim->m_AC;
    EMat4 mOrient;
    m_pESim->GetOrient(mOrient);
    AC->Compute(mOrient);
    int nNodes = AC->GetNodeCount();
    EMat4* pmNodes = AC->GetNodeMatrices();
    prc->ModelMatrixList(pmNodes, nNodes);

    EMat4 neckMat;
    float raiseCameraMultiplier = kAdultCameraRaise;
    bool bRotateCamera = false;
    int headBone = kAdultNode_Bip01_Head;
    int neckBone = kAdultNode_Bip01_Neck;
    if (_globals._pSelectedSim->IsChimp())
    {
        headBone = kChimpNode_head;
        neckBone = kChimpNode_neck1;
    }
    else if (_globals._pSelectedSim->IsBoar())
    {
        headBone = kBoarNode_head;
        neckBone = kBoarNode_neck1;
    }
    else
    {
        switch (_globals._pSelectedSim->GetSimType())
        {
            case PersistentData::kAdult:
                break;
            case PersistentData::kChimp:
                headBone = kChimpNode_head;
                neckBone = kChimpNode_neck1;
                break;
            case PersistentData::kBoar:
                headBone = kBoarNode_head;
                neckBone = kBoarNode_neck1;
                break;
            default:
                raiseCameraMultiplier = kDefaultCameraRaise;
                break;
        }
    }

    AC->CalcNodeOrient(neckBone, neckMat);
    EVec3 vTarget((EVec3&)neckMat[3]);
    EVec3 TempVec(0.0f);
    neckMat[3] = TempVec;
    if (neckMat[0][3] == 0.0f && neckMat[1][3] == 0.0f && neckMat[2][3] == 0.0f && neckMat[3][3] == 1.0f) {}
    neckMat[0][3] = 0.0f;
    neckMat[1][3] = 0.0f;
    neckMat[2][3] = 0.0f;
    neckMat[3][3] = 1.0f;

    EMat4 headMat;
    AC->CalcNodeOrient(headBone, headMat);
    headMat[3] = TempVec;
    if (headMat[0][3] == 0.0f && headMat[1][3] == 0.0f && headMat[2][3] == 0.0f && headMat[3][3] == 1.0f) {}
    headMat[0][3] = 0.0f;
    headMat[1][3] = 0.0f;
    headMat[2][3] = 0.0f;
    headMat[3][3] = 1.0f;

    EMat4 M2;
    M2.BlendQuat(0.5f, neckMat, headMat);

    EVec3 vEye;
    vEye = EVec3(0.0f, kHeadEyeDistance, 0.0f);
    vEye *= M2;
    EVec3 vUp;
    vUp = EVec3(1.0f, 0.0f, 0.0f);
    vUp *= M2;
    vTarget += raiseCameraMultiplier * vUp;

    EVec3 vRight;
    vRight = vUp / vEye;
    EVec3 vOut(vEye);
    if (bRotateCamera)
    {
        EMat4 mRot;
        mRot.Id();
        vEye *= mRot;
    }
    vEye += vTarget;

    m_win.SetLookAt(vEye, vTarget, vUp);
    m_win.Select(prc);
    prc->ZClear(0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
    prc->ZTest(true, E_ZTEST_LEQUAL, 0, 0);
    prc->AlphaTest(true, E_ALPHATEST_GEQUAL, kHeadAlphaRef, 0);

    ELights pLights;
    pLights.numDir = 2;
    pLights.numPoint = 0;

    if (m_pPerson->IsGhost())
    {
        pLights.amb.vColor = EVec3(0.65f, 0.65f, 2.0f);
    }
    else if (m_pPerson->IsGreen())
    {
        pLights.amb.vColor = EVec3(0.8f, 1.8f, 0.65f);
    }
    else
    {
        pLights.amb.vColor = EVec3(0.4f, 0.4f, 0.4f);
    }

    pLights.dir[0].vColor = EVec3(0.35f, 0.35f, 0.5f);
    pLights.dir[1].vColor = EVec3(0.5f, 0.5f, 0.45f);
    pLights.dir[0].vDir = vRight * kHeadLightOffset + vUp * kHeadLightHeight + vOut * -kHeadLightOffset;
    pLights.dir[1].vDir = vRight * -kHeadLightOffset + vUp * kHeadLightHeight + vOut * -kHeadLightOffset;
    pLights.dir[0].vDir.Normalize();
    pLights.dir[1].vDir.Normalize();
    prc->Lights(&pLights);

    SimModelTSC6* pSimModel = m_pESim->GetSimModel();
    if (pSimModel && !m_pESim->m_bSimIsHidden)
    {
        Character::eBodyPart bodyParts[Character::kSIM_NUM_BODY_PARTS_TSC6];
        unsigned int numParts = 0;
        pSimModel->GetImageModels(Sim::kIMAGE_MODEL_SET_TYPE_SIMHEAD, bodyParts, Character::kSIM_NUM_BODY_PARTS_TSC6,
                                  numParts);
        for (unsigned int n = 0; n < numParts; n++)
        {
            EIStaticModel* pSM = pSimModel->GetModelPart(bodyParts[n]);
            if (pSM && pSM->GetModel())
            {
                pSM->GetModel()->Draw(prc);
            }
        }

        prc->ModelMatrixList(pmNodes, nNodes);
        if (pSimModel->GetModelPart(Character::kSIM_GLASSES_TSC6))
        {
            pSimModel->GetModelPart(Character::kSIM_GLASSES_TSC6)->GetModel()->Draw(prc);
        }
    }

    prc->ModelMatrixList(pmNodes, nNodes);

    if (pOld3DWin)
    {
        pOld3DWin->Select(prc);
    }
    else if (pOldWin)
    {
        pOldWin->Select(prc);
    }
}
