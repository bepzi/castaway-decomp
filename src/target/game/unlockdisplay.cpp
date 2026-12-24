#include "target/game/unlockdisplay.h"
#include "target/game/unlockdisplayobject.h"
#include "unlockdisplayobjectsim.h"
#include "objectdefinition.h"
#include "target/game/assets/animations.h"
#include "target/game/assets/models.h"

static const float kDisplayBoxLeftMargin = 192.0f;
static const float kDisplayBoxTopMargin = 77.0f;
static const float kDisplayBoxRightMargin = 66.0f;
static const float kDisplayBoxBottomMargin = 102.0f;
static const float kMinDisplayBoxSize = 0.01f;

static const float kUnlockDisplayFov = 55.0f;
static const float kUnlockSimTargetHeight = 1.64f;
static const float kUnlockSimEyeDistance = 1.205f;
static const float kUnlockCombinedRadiusScale = 0.925f;
static const float kUnlockCameraDistanceScale = 1.05f;
static const float kUnlockClipRadiusScale = 1.1f;
static const float kMinUnlockClipRange = 0.01f;

CUnlockDisplay::CUnlockDisplay()
{
    m_state = eUnlockDisplayStates_None;
    m_displayBoxLeft = kDisplayBoxLeftMargin / _pGfx->GetScreenXSize();
    m_displayBoxTop = kDisplayBoxTopMargin / _pGfx->GetScreenYSize();
    m_displayBoxRight = (_pGfx->GetScreenXSize() - kDisplayBoxRightMargin) / _pGfx->GetScreenXSize();
    m_displayBoxBottom = (_pGfx->GetScreenYSize() - kDisplayBoxBottomMargin) / _pGfx->GetScreenYSize();
    m_radius = 0.0f;
    m_objectList = NULL;
    m_mode = eUnlockDisplayMode_None;
    m_nNumberOfObjects = 0;
    m_nNumberOfSims = 0;

    memset(&m_lights, 0, sizeof(m_lights));
    SetAmbientLight(0.3f, 0.3f, 0.3f);
    SetDirectLight(0.95f, 0.847f, 0.712f, 0);
    SetDirectLightDir(EVec3(1.0f, 0.0f, -1.0f), false, 0);
    SetDirectLight(0.618f, 0.618f, 0.786f, 1);
    SetDirectLightDir(EVec3(0.0f, 1.0f, 1.0f), false, 1);
    SetDirectLight(0.843f, 0.843f, 0.999f, 2);
    SetDirectLightDir(EVec3(-1.0f, 0.0f, -0.5f), false, 2);

    m_bObjectReady = false;
    m_bDrawEnable = false;
    m_bDone = false;
    m_bHide = false;
    nCamZoomFactor = 1.0f;
    ManualCameraPos(-0.25f, -0.25f, 0.125f);
}

CUnlockDisplay::~CUnlockDisplay() { destroyObjects(); }

void CUnlockDisplay::makeObjects()
{
    int numberOfObjects = 0;
    int numberOfSims = 0;
    CUnlockDisplayObject* pObj;
    switch (m_mode)
    {
        case eUnlockDisplayMode_object:
            numberOfObjects = 1;
            break;
        case eUnlockDisplayMode_promotion:
            numberOfObjects = m_nNumberOfObjects;
            numberOfSims = m_nNumberOfSims;
            break;
        case eUnlockDisplayMode_social:
            numberOfSims = 2;
            break;
    }

    CUnlockDisplayObject* pLast = NULL;
    int j = 0;
    for (int i = 0; i < numberOfObjects; i++, j++)
    {
        pObj = new CUnlockDisplayObject();
        if (j == 0)
        {
            m_objectList = pObj;
        }
        else
        {
            pLast->m_next = pObj;
        }
        pLast = pObj;
    }

    for (int i = 0; i < numberOfSims; i++, j++)
    {
        pObj = new CUnlockDisplayObjectSim();
        if (j == 0)
        {
            m_objectList = pObj;
        }
        else
        {
            pLast->m_next = pObj;
        }
        pLast = pObj;
    }
}

void CUnlockDisplay::destroyObjects()
{
    CUnlockDisplayObject* pObj = m_objectList;
    while (pObj != NULL)
    {
        CUnlockDisplayObject* pNext = pObj->m_next;
        delete pObj;
        pObj = pNext;
    }
    m_objectList = NULL;
}

void CUnlockDisplay::SetupForObject(ObjectDefinition* pData, const EVec3& pos, const EVec3& rot, const EVec3& rotAdd)
{
    unsigned int otherMID;
    unsigned int otherAID;

    m_mode = eUnlockDisplayMode_object;
    makeObjects();

    CUnlockDisplayObject* pObj = m_objectList;
    pObj->SetCharacterID(pData->characterID);
    pObj->SetModelID(pData->modelID);
    pObj->SetAnimationID(pData->animationID);
    pObj->m_next = NULL;
    pObj->SetPos(pos);
    pObj->SetRot(rot);
    pObj->SetRotAdd(rotAdd);
    pObj->SetAnimationLoops(1);

    if (GetBedOtherHalfIDs(pData->modelID, otherMID, otherAID))
    {
        m_objectList->m_next = new CUnlockDisplayObject();
        m_objectList->m_next->SetCharacterID(otherMID);
        m_objectList->m_next->SetModelID(otherMID);
        m_objectList->m_next->SetAnimationID(otherAID);
        m_objectList->m_next->m_next = NULL;
        m_objectList->m_next->SetPos(pos);
        m_objectList->m_next->SetRot(rot);
        m_objectList->m_next->SetRotAdd(rotAdd);
        m_objectList->m_next->SetAnimationLoops(1);
    }
}

void CUnlockDisplay::Update()
{
    if (!m_bHide)
    {
        CUnlockDisplayObject* pObj = m_objectList;
        while (pObj != NULL)
        {
            CUnlockDisplayObject* pNext = pObj->m_next;
            pObj->Update();
            pObj = pNext;
        }
    }

    switch (m_state)
    {
        case eUnlockDisplayStates_None:
            if (m_mode != eUnlockDisplayMode_None)
            {
                m_state = eUnlockDisplayStates_Init;
            }
            break;

        case eUnlockDisplayStates_Init:
            m_state = eUnlockDisplayStates_WaitForObjectsReady;
        case eUnlockDisplayStates_WaitForObjectsReady:
        {
            bool ready = true;
            CUnlockDisplayObject* pObj = m_objectList;
            while (pObj != NULL && ready)
            {
                CUnlockDisplayObject* pNext = pObj->m_next;
                if (!pObj->IsReady())
                {
                    ready = false;
                }
                else
                {
                    float radius = pObj->GetRadius();
                    if (radius > m_radius)
                    {
                        m_radius = radius;
                    }
                }
                pObj = pNext;
            }

            if (!ready)
            {
                break;
            }

            m_state = eUnlockDisplayStates_TriggerAnimations;
        }

        case eUnlockDisplayStates_TriggerAnimations:
        {
            CUnlockDisplayObject* pObj = m_objectList;
            while (pObj != NULL)
            {
                CUnlockDisplayObject* pNext = pObj->m_next;
                pObj->SetTrigger();
                pObj = pNext;
            }

            m_bDrawEnable = true;
            m_state = eUnlockDisplayStates_WaitForAllDone;
        }

        case eUnlockDisplayStates_WaitForAllDone:
        {
            bool bAllDone = true;
            CUnlockDisplayObject* pObj = m_objectList;
            m_bObjectReady = true;
            while (pObj != NULL && bAllDone)
            {
                CUnlockDisplayObject* pNext = pObj->m_next;
                if (!pObj->IsDone())
                {
                    bAllDone = false;
                }
                if (!pObj->IsActive() || !pObj->IsReady())
                {
                    m_bObjectReady = false;
                }
                pObj = pNext;
            }

            if (!bAllDone)
            {
                return;
            }
            break;
        }

        case eUnlockDisplayStates_Done:
            m_bDone = true;
            m_bDrawEnable = false;
            break;
    }
}

void CUnlockDisplay::SetDisplayBox(float l, float t, float r, float b)
{
    m_displayBoxLeft = l;
    m_displayBoxTop = t;
    m_displayBoxRight = r;
    m_displayBoxBottom = b;

    if (!(r - l > 0.0f))
    {
        m_displayBoxRight = kMinDisplayBoxSize + m_displayBoxLeft;
    }
    if (!(b - t > 0.0f))
    {
        m_displayBoxBottom = kMinDisplayBoxSize + m_displayBoxTop;
    }
}

void CUnlockDisplay::ManualCameraPos(float p0, float p1, float p2)
{
    m_vCamPosVals.x = p0;
    m_vCamPosVals.y = p1;
    m_vCamPosVals.z = p2;
}

void CUnlockDisplay::Draw(ERC* prc)
{
    EWindow* pOldWin;
    E3DWindow* pOld3DWin;
    EVec3 vec;
    EMat4 mat;

    if (!m_bDrawEnable)
    {
        return;
    }
    if (m_bHide)
    {
        return;
    }
    if (m_bDone)
    {
        return;
    }

    E3DWindow* win = &m_win;
    EVec3 eye;
    EVec3 target;
    EVec3 up;
    if (m_mode != eUnlockDisplayMode_object)
    {
        float fNear = 0.2f;
        float fFar = 4.0f;
        float fFov = kUnlockDisplayFov;
        win->SetProjection(fFov * _pGfx->GetScreenYSize() / _pGfx->GetScreenXSize(), _pGfx->GetScreenAspect(), fNear,
                           fFar);

        up = EVec3(0.0f, 0.0f, 1.0f);
        target = EVec3(0.0f, 0.0f, kUnlockSimTargetHeight);
        eye = target;
        eye.y += kUnlockSimEyeDistance;
        win->SetLookAt(eye, target, up);
    }
    else
    {
        float fFov = kUnlockDisplayFov;
        up = EVec3(0.0f);
        up.z = 1.0f;

        int objCount = 0;
        CUnlockDisplayObject* pObj = m_objectList;
        target = EVec3(0.0f);
        while (pObj != NULL)
        {
            target += pObj->GetCenter();
            pObj = pObj->m_next;
            objCount++;
        }
        target /= objCount;

        pObj = m_objectList;
        if (pObj->m_next != NULL)
        {
            for (; pObj != NULL; pObj = pObj->m_next)
            {
                if ((pObj->GetCenter() - target).Mag() + pObj->GetRadius() > m_radius)
                {
                    m_radius = kUnlockCombinedRadiusScale * ((pObj->GetCenter() - target).Mag() + pObj->GetRadius());
                }
            }
        }

        vec = m_objectList->GetRot();
        mat.RotateX(vec.x);
        mat.PostRotateY(vec.y);
        mat.PostRotateZ(vec.z);
        vec = m_vCamPosVals;
        vec = mat.VectorRotate(vec);

        eye = target + m_radius * vec;
        eye = target + (eye - target).Normalize() * ((m_radius * sinf(ANGLE_DTOR(90.0f) - ANGLE_DTOR(fFov / 2.0f)) /
                                                          sinf(ANGLE_DTOR(fFov / 2.0f)) +
                                                      m_radius) *
                                                     kUnlockCameraDistanceScale / nCamZoomFactor);
        eye -= m_objectList->GetPos();
        win->SetLookAt(eye, target, up);

        float fFar = (target - eye).Mag() + kUnlockClipRadiusScale * m_objectList->GetRadius();
        float fNear = (target - eye).Mag() - kUnlockClipRadiusScale * m_objectList->GetRadius();
        if (fNear < 0.0f)
        {
            fNear = 0.0f;
        }
        if (fFar <= fNear)
        {
            fFar = kMinUnlockClipRange + fNear;
        }

        win->SetProjection(fFov * _pGfx->GetScreenYSize() / _pGfx->GetScreenXSize(),
                           ((m_displayBoxRight - m_displayBoxLeft) * _pGfx->GetScreenXSize()) /
                               ((m_displayBoxBottom - m_displayBoxTop) * _pGfx->GetScreenYSize()),
                           fNear, fFar);
    }

    win->SetViewport(TRect<float>(m_displayBoxLeft, m_displayBoxTop, m_displayBoxRight, m_displayBoxBottom));

    pOldWin = EWindow::GetCurrentWindow();
    pOld3DWin = EWindow::GetCurrent3DWindow();
    win->Select(prc);
    prc->ZClear(0.0f, 0.0f, 1.0f, 1.0f, 1.0f);

    for (int lightNum = 0; lightNum < m_lights.numDir; lightNum++)
    {
        if (m_bDirectLightIsRelative[lightNum])
        {
            vec = target - eye;
            mat.RotateX(m_vDirLightTransform[lightNum].x);
            mat.PostRotateY(m_vDirLightTransform[lightNum].y);
            mat.PostRotateZ(m_vDirLightTransform[lightNum].z);
            vec = mat.VectorRotate(vec);
            vec.Normalize();
            m_lights.dir[lightNum].vDir = vec;
        }
        else
        {
            vec = m_objectList->GetRot();
            mat.RotateX(vec.x);
            mat.PostRotateY(vec.y);
            mat.PostRotateZ(vec.z);
            vec = m_vDirLightTransform[lightNum];
            vec = mat.VectorRotate(vec);
            vec.Normalize();
            m_lights.dir[lightNum].vDir = vec;
        }
    }

    prc->Lights(&m_lights);

    CUnlockDisplayObject* pObj = m_objectList;
    while (pObj != NULL)
    {
        CUnlockDisplayObject* pNext = pObj->m_next;
        pObj->Draw(prc);
        pObj = pNext;
    }

    if (pOld3DWin != NULL)
    {
        pOld3DWin->Select(prc);
    }
    else if (pOldWin != NULL)
    {
        pOldWin->Select(prc);
    }
}

void CUnlockDisplay::SetDirectLight(float r, float g, float b, int index)
{
    if (index >= ELights::kMaxDirLights)
    {
        return;
    }

    if (index + 1 > m_lights.numDir)
    {
        m_lights.numDir = index + 1;
    }
    m_lights.dir[index].vColor = EVec3(r, g, b);
}

void CUnlockDisplay::SetAmbientLight(float r, float g, float b) { m_lights.amb.vColor = EVec3(r, g, b); }

void CUnlockDisplay::DrawObjects(ERC* prc)
{
    CUnlockDisplayObject* pObj = m_objectList;
    while (pObj != NULL)
    {
        pObj->Draw(prc);
        pObj = pObj->m_next;
    }
}

void CUnlockDisplay::SetMultiColorNumber(int colorIndex)
{
    CUnlockDisplayObject* pObj = m_objectList;
    while (pObj != NULL)
    {
        pObj->SetMultiColorIndex(colorIndex);
        pObj = pObj->m_next;
    }
}

void CUnlockDisplay::SetDirectLightDir(EVec3 vDir, bool bRelative, int index)
{
    if (index >= ELights::kMaxDirLights)
    {
        return;
    }

    if (index + 1 > m_lights.numDir)
    {
        m_lights.numDir = index + 1;
    }
    m_bDirectLightIsRelative[index] = bRelative;
    m_vDirLightTransform[index] = vDir.Normalize();
}

bool CUnlockDisplay::GetBedOtherHalfIDs(unsigned int id, unsigned int& outModel, unsigned int& outAnim)
{
    static const size_t kNumBeds = 5;
    unsigned int modelsL[kNumBeds] = { kModel_bed_double_antique_left, kModel_bed_double_atomic_left,
                                       kModel_bed_double_brass_left, kModel_bed_double_groovy_left,
                                       kModel_bed_double_mission_ep3_left };
    unsigned int modelsR[kNumBeds] = { kModel_bed_double_antique_right, kModel_bed_double_atomic_right,
                                       kModel_bed_double_brass_right, kModel_bed_double_groovy_right,
                                       kModel_bed_double_mission_ep3_right };
    unsigned int animsL[kNumBeds] = { kAnimation_o_bed_double_antique_left_made,
                                      kAnimation_o_bed_double_atomic_left_made, kAnimation_o_bed_double_brass_left_made,
                                      kAnimation_o_bed_double_groovy_left_made,
                                      kAnimation_o_bed_double_mission_ep3_left_made };
    unsigned int animsR[kNumBeds] = { kAnimation_o_bed_double_antique_right_made,
                                      kAnimation_o_bed_double_atomic_right_made,
                                      kAnimation_o_bed_double_brass_right_made,
                                      kAnimation_o_bed_double_groovy_right_made,
                                      kAnimation_o_bed_double_mission_ep3_right_made };

    for (size_t i = 0; i < kNumBeds; i++)
    {
        if (modelsL[i] == id)
        {
            outModel = modelsR[i];
            outAnim = animsR[i];
            return true;
        }
        if (modelsR[i] == id)
        {
            outModel = modelsL[i];
            outAnim = animsL[i];
            return true;
        }
    }

    return false;
}
