#include "target/game/isiminstance.h"
#include "target/game/level/e_iportalpointlight.h"
#include "target/game/level/e_rlevel.h"
#include "target/game/ibasesiminstance.h"
#include "common/engine/graphics/e_lights.h"
#include "common/base/core/e_vec3.h"
#include "common/base/e_standard_macros.h"

ELights ISimInstance::_ERRORLightCur;
EVec3 ISimInstance::_ERRORLight;
E_IMPLEMENT_TYPE(ISimInstance, 0);

IBaseSimInstance::~IBaseSimInstance() {}

E_IMPLEMENT_TYPE_STREAMING(ISimInstance)

void ISimInstance::SetPlacementError(bool on) { SetHighlight(kCursFlagPlacementError, on); }

ISimInstance::ISimInstance()
{
    m_pXOb = NULL;
    m_cursFlags = 0;
    _ERRORLight = EVec3(2.0f, 0.0f, 0.0f);
    _ERRORLightCur.numDir = 0;
    _ERRORLightCur.numPoint = 0;
    _ERRORLightCur.amb.vColor = _ERRORLight;
    m_pPortalLight[0] = NULL;
    m_pPortalLight[1] = NULL;
    m_cachedInteractionExpires = 0;
    m_instanceFlags |= E_INSTANCE_SIM;
}

ISimInstance::~ISimInstance()
{
    if (m_pXOb)
    {
        m_pXOb = NULL;
    }

    if (m_pPortalLight[0])
    {
        m_pPortalLight[0]->GetLevel()->RemoveLight(m_pPortalLight[0]);
    }
    SAFE_DELETE(m_pPortalLight[0]);

    if (m_pPortalLight[1])
    {
        m_pPortalLight[1]->GetLevel()->RemoveLight(m_pPortalLight[1]);
    }
    SAFE_DELETE(m_pPortalLight[1]);
}

void ISimInstance::SetHighlight(unsigned int flag, bool on)
{
    if (on)
    {
        m_cursFlags |= flag;
    }
    else
    {
        m_cursFlags &= ~flag;
    }
}

bool ISimInstance::GetIsPerson()
{
    if (m_pXOb)
    {
        return m_pXOb->GetSelector()->GetIsPerson();
    }
    return false;
}

ObjSelector* ISimInstance::GetSelector()
{
    if (m_pXOb)
    {
        return m_pXOb->GetSelector();
    }
    return NULL;
}

bool ISimInstance::HasInteractions()
{
    cXObject* pXObj = GetXOb();
    bool hasInteractions;
    if (GetSimulator()->IsStalled() || m_cachedInteractionExpires > _framecount)
    {
        hasInteractions = m_cachedInterationPresent;
    }
    else
    {
        InteractionList mInteractions;
        mInteractions.clear();
        if (pXObj->GetData(cXObject::kObjDataHidden) == 0)
        {
            CollectInteractionsForObject(pXObj, mInteractions, 1);
        }

        hasInteractions = mInteractions.size() != 0;
        m_cachedInterationPresent = hasInteractions;
        m_cachedInteractionExpires = _framecount + 10 + (rand() & 0xf);
    }

    return hasInteractions;
}

EVec3 ISimInstance::GetLastNodePos()
{
    int numNodes = m_AC.GetNodeCount();
    if (numNodes)
    {
        EMat4 pos;
        m_AC.CalcNodeOrient(numNodes - 1, pos);
        EVec3 retVal = (EVec3&)pos[3];
        return retVal;
    }
    return EVec3(0.0f);
}
