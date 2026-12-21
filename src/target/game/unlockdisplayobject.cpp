#include "target/game/unlockdisplayobject.h"
#include "common/base/e_standard_macros.h"
#include "target/game/assets/models.h"

CUnlockDisplayObject::CUnlockDisplayObject()
{
    m_objectType = eUnlockDisplayType_object;
    m_state = eUnlockDisplayStates_None;
    m_bDrawEnable = false;
    m_bDone = false;
    m_bReady = false;
    m_bHasDrawn = false;
    m_bSimple = true;
    m_pAC = NULL;
    m_next = NULL;
    m_pModel = NULL;
    m_pAnimation = NULL;
    m_characterID = 0;
    m_modelID = 0;
    m_animationID = 0;
    m_bPlayAndHold = false;
    m_animationLoops = 1;
    m_bTrigger = false;
    m_vPos = m_vRot = m_vRotAdd = EVec3(0.0f);
    m_pmOrient = new EMat4();
    m_pmOrient->Id();
    m_radius = 0.0f;
    m_staticModel = new EIStaticModel();
    m_colorIndex = -1;
}

CUnlockDisplayObject::~CUnlockDisplayObject()
{
    delete m_staticModel;
    if (m_state != eUnlockDisplayStates_None)
    {
        if (m_pModel)
        {
            m_pModel->DelRef();
        }
        else
        {
            _modelman.DelRefAsync(m_modelID, EResourceManager::ENABLE_CACHING);
        }
        if (!m_bSimple)
        {
            _animman.DelRefAsync(m_animationID, EResourceManager::ENABLE_CACHING);
        }
    }
    if (m_pAC)
    {
        m_pAC->Shutdown();
        SAFE_DELETE(m_pAC);
    }
    if (m_pmOrient)
    {
        SAFE_DELETE(m_pmOrient);
    }
}

bool CUnlockDisplayObject::ServiceDataReady()
{
    bool ready = false;
    if (!m_pModel)
    {
        m_pModel = (ERModel*)_modelman.GetRef(m_modelID);
    }
    if (!m_bSimple)
    {
        if (!m_pAnimation)
        {
            m_pAnimation = (ERAnim*)_animman.GetRef(m_animationID);
        }
        if (m_pModel && m_pAnimation)
        {
            ready = true;
        }
        return ready;
    }
    else
    {
        if (m_pModel)
        {
            ready = true;
        }
        return ready;
    }
}

void CUnlockDisplayObject::Setup()
{
    if (!m_bSimple)
    {
        m_pAC = new EAnimController();
        m_pAC->Init(m_characterID, E_AC_OBJECT_TYPE, 0);
        m_pAC->SetModelScaler(m_pModel->m_scaler);
    }
    m_staticModel->SetModel(m_modelID, false, NULL, NULL);
}

void CUnlockDisplayObject::Update()
{
    if (m_modelID == 0)
    {
        return;
    }
    if (!m_bSimple)
    {
        if (m_animationID == 0 || m_characterID == 0)
        {
            return;
        }
    }
    switch (m_state)
    {
        case eUnlockDisplayStates_None:
            _modelman.AddRefAsync(m_modelID);
            if (!m_bSimple)
            {
                _animman.AddRefAsync(m_animationID);
            }
            m_state = eUnlockDisplayStates_Init;
            break;
        case eUnlockDisplayStates_Init:
            if (ServiceDataReady())
            {
                Setup();
                EMat4 mat;
                mat.Id();
                if (!m_bSimple)
                {
                    m_pAC->SetTrackAnim(E_AC_IDLE_TRACK, m_animationID, -1, -1.0f, NULL);
                    m_pAC->SetGlobalSpeed(1.0f);
                    m_pAC->SetPostComputeCallback(NULL, (unsigned int)this);
                    m_pAC->SetTrackSpeed(E_AC_MAIN_TRACK, 1.0f);
                }
                EBound3 bound;
                m_pModel->CalcOrientedBoundBox(mat, bound);
                if (m_modelID == kModel_art_sculpture_birdbath)
                {
                    bound.vMin.x *= 0.3f;
                    bound.vMax.x = -bound.vMin.x;
                    bound.vMin.y *= 0.66f;
                    bound.vMax.y = -bound.vMin.y;
                    bound.vMin.z = 0.0f;
                    bound.vMax.z *= 0.2f;
                }
                m_radius = (bound.vMax - bound.vMin).Mag() / 2.0f;
                m_radius = m_radius * m_pModel->m_scaler;
                m_centerPoint = (bound.vMin + bound.vMax) / 2.0f;
                m_centerPoint *= m_pModel->m_scaler;
                m_centerPoint.x += m_pmOrient->d[3][0];
                m_centerPoint.y += m_pmOrient->d[3][1];
                m_centerPoint.z += m_pmOrient->d[3][2];
                m_state = eUnlockDisplayStates_WaitForStart;
            }
            break;
        case eUnlockDisplayStates_WaitForStart:
            m_bReady = true;
            if (m_colorIndex >= 0)
            {
                SetMultiColorIndex(m_colorIndex);
            }
            if (m_bTrigger)
            {
                m_state = eUnlockDisplayStates_Active;
            }
            break;
        case eUnlockDisplayStates_Active:
            m_vRot += m_vRotAdd * (60.0f * _dt);
            m_bDrawEnable = true;
            if (!m_bSimple)
            {
                m_pAC->Update(NULL, NULL, EVec3(1.0f));
                m_pAC->Compute(*m_pmOrient);
                if (m_pAC->IsTrackAnimComplete(E_AC_MAIN_TRACK))
                {
                    if (m_bPlayAndHold)
                    {
                        m_pAC->SetTrackSpeed(E_AC_MAIN_TRACK, 0.0f);
                        m_pAC->SetTrackPos(E_AC_MAIN_TRACK, 0.999f, true);
                        m_state = eUnlockDisplayStates_Done;
                    }
                    else if (m_animationLoops != 0)
                    {
                        m_pAC->RestartTrack(E_AC_MAIN_TRACK);
                    }
                    else
                    {
                        m_state = eUnlockDisplayStates_Done;
                    }
                }
            }
            break;
        case eUnlockDisplayStates_Done:
            m_bDone = true;
            break;
    }
}

void CUnlockDisplayObject::Draw(ERC* prc)
{
    if (m_bDrawEnable)
    {
        if (!m_bSimple && m_pAC)
        {
            m_pAC->Compute(*m_pmOrient);
            int nNodes = m_pAC->GetNodeCount();
            EMat4* pmNodes = m_pAC->GetNodeMatrices();
            if (m_staticModel->GetModel()->AreMatsInDLs())
            {
                prc->ModelMatrixList(pmNodes, nNodes);
            }
            else
            {
                prc->ModelMatrices(pmNodes, nNodes);
            }
            m_staticModel->DrawImmediate(prc, m_pAC);
        }
        else
        {
            EMat4 tmp = *m_pModel->GetScaleMatrix() * *m_pmOrient;
            prc->ModelMatrix(&tmp);
            m_staticModel->DrawImmediate(prc, NULL);
        }
        m_bHasDrawn = true;
    }
}

bool CUnlockDisplayObject::IsActive()
{
    bool rc = false;
    if (m_bDrawEnable && !m_bDone)
    {
        rc = true;
    }
    return rc;
}

void CUnlockDisplayObject::SetMultiColorIndex(int index)
{
    m_colorIndex = index;
    if (m_bReady)
    {
        if (m_staticModel->HasModifiableColor())
        {
            m_staticModel->ModifyColor(index);
            m_colorIndex = -1;
        }
    }
}
