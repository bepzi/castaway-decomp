#include "target/game/iobject.h"
#include "common/base/core/e_debug.h"
#include <EABase/eabase.h>
#include "target/game/level/e_idirlight.h"
#include "target/game/iobjtileboundrect.h"
#include "common/base/core/e_vec3.h"
#include "target/game/animation/particleobject.h"
#include "target/game/level/e_rlevel.h"
#include "target/game/level/e_iportalpointlight.h"
#include "target/game/level/e_ipointlight.h"
#include "target/game/level/e_ispotlight.h"
#include "target/game/level/e_ilight.h"
#include "common/engine/manager/e_animman.h"
#include "common/engine/manager/e_modelman.h"
#include "common/engine/resource/e_rmodel.h"
#include "target/game/level/e_istaticmodel.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/treesim.h"
#include "target/game/esim.h"
#include "target/game/simulator/core/person.h"
#include "target/game/animation/sanimator2.h"
#include "target/game/animation/simulation/tree_manager.h"
#include "target/game/eorhouse.h"
#include "common/base/core/e_bound3.h"
#include "target/game/simulator/qdata/resdata.h"
#include "target/game/simulator/qdata/objlightdef.h"
#include "common/base/core/lightinfo.h"
#include "target/game/simulator/core/portal.h"
#include "target/game/simulator/core/rooms.h"
#include "target/game/simulator/core/tilewalls.h"
#include "target/game/simulator/core/ctilept.h"
#include "target/game/simulator/core/world.h"
#include "target/game/eroom.h"
#include "common/engine/manager/e_shaderman.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/simulator/utility/tautoptr.h"
#include "target/game/simulator/core/animtable.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/core/slots.h"
#include "common/engine/core/e_ordertabledata.h"
#include "target/game/camera.h"
#include "target/game/global.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "target/game/animation/simulation/tree_branch_manager.h"
#include "plumbbob.h"
#include "common/base/e_standard_macros.h"
#include "target/game/simulator/objectdata/resourceids.h"
#include "target/game/simulator/utility/coordconversions.h"
#include "target/game/assets/animations.h"
#include "target/game/assets/characters.h"
#include "target/game/assets/models.h"

EVec3 _hlcolor2(1.1f, 0.65f, 0.65f);
float _newlightint = 1.1f;
ERShader* ISimsObjectModel::m_pWhiteShader;
bool _ISOM_bUpdateWarn;
bool _ISOM_bInitWarn;
E_IMPLEMENT_TYPE(ISimsObjectModel, 0);
E_IMPLEMENT_TYPE(ISimsWallObjectModel, 0);
E_IMPLEMENT_TYPE(ISimsMultiTileObjectModel, 0);
E_IMPLEMENT_TYPE(ISimsCounterTopObject, 0);
E_IMPLEMENT_TYPE(IShrubObject, 0);

namespace
{
    void ExpandBoundingBox(EBound3& bound)
    {
        EVec3 extraPts[2];
        extraPts[0] = EVec3(bound.vMin.x - 0.5f, bound.vMin.y - 0.5f, bound.vMin.z);
        extraPts[1] = EVec3(0.5f + bound.vMax.x, 0.5f + bound.vMax.y, bound.vMax.z);
        bound.Add(extraPts, 2);
    }

    float QuarterTurn() { return HALF_PI; }
} // namespace

ISimsObjectModel::ISimsObjectModel()
{
    m_pXOb = NULL;
    m_pEHouse = NULL;
    m_pShadow = NULL;
    m_pLightBulb = NULL;
    m_pCurShader = NULL;
    m_lastGraphic = -1;
    m_pWall = NULL;
    bLastSplitLevel = -1;
    m_nTracks = 0;
    m_time = 0.0f;
    m_burpTime = 60.0f;
    m_curState.SetAnimationID(0);
    m_curState.SetModelID(0);
    m_curState.SetSearchShaderID(0);
    m_curState.SetShaderID(0);
    m_curState.SetEffectAttachmentId(0);
    m_instanceFlags |= E_INSTANCE_ALWAYSUPDATE | E_INSTANCE_UNKNOWN9;
    m_cursFlags = 0;
    p1blendidx[0] = 0;
    p1blendidx[1] = 1;
    p2blendidx[0] = 0;
    p2blendidx[1] = 1;
    m_curShdId = 0;
    m_lastdir = 0;
    m_bAnimSleep = 0;
    m_bWasHidden = 0;
    m_bAmOutside = 0;
    m_bSubModel = 0;
    m_bNetWasHidden = 0;
    hold_vPos.x = hold_vPos.y = hold_vPos.z = 0.0f;
    m_fAnimInterval = 0.0f;
    m_iAnimDuration = 0;
    m_loopAnimTags = true;
    m_loopedOnce = false;
    m_AnimPending = 0;
    m_ModelPending = 0;
    m_bAnimLoaded = false;
    m_bModelLoaded = false;
    m_iAnimPlaying = false;
    m_pTrackBase = _modelman.AddRef(kModel_tracking_cursor, NULL, 0);
}

ISimsObjectModel::~ISimsObjectModel()
{
    if (m_pEHouse)
    {
        CleanupStuff(m_pEHouse->GetRLevel());
    }
    m_subModelList.SafeDeleteAll();
    SAFE_DEL_REF(m_pCurShader);
    m_ParticleObjs.DeleteAll();
    if (m_AnimPending)
    {
        _animman.DelRefAsync(m_AnimPending, EResourceManager::ENABLE_CACHING);
        m_AnimPending = 0;
    }
    if (m_ModelPending)
    {
        _modelman.DelRefAsync(m_ModelPending, EResourceManager::ENABLE_CACHING);
        m_ModelPending = 0;
    }
    if (m_pTrackBase)
    {
        _modelman.DelRef(kModel_tracking_cursor, EResourceManager::ENABLE_CACHING);
    }
}

float ISimsObjectModel::GetHeightOffset()
{
    if (m_bSubModel)
    {
        return 0.0f;
    }
    cXObject* pContainerOb = GetObjectModule()->GetObjectFromID(m_pXOb->GetData(cXObject::kObjDataContainerID));
    if (pContainerOb)
    {
        ESim* pESim = pContainerOb->GetESimPerson();
        if (pESim)
        {
            EVec3 vHandPos;
            pESim->GetPerson()->GetSAnimator()->GetBonePos(SAnimator::kRightHandBoneID, vHandPos);
            float height = vHandPos.z;
            if (height > 0.001f)
            {
                return ECLAMP(height, -1.0f, 1.0f);
            }
        }
    }
    return 0.0f;
}

void ISimsObjectModel::InsertSubModelsInHouse(ERLevel* pLevel)
{
    for (NLIteratorPtrType* it = m_subModelList.Head(); it; it = ENodeList::Next(it))
    {
        ISimInstance* pData = TNodeList<ISimInstance*>::GetData(it);
        pLevel->InsertInstance(pData, NULL);
    }
}

void ISimsObjectModel::PropigateFlagsToSubModels()
{
    for (NLIteratorPtrType* it = m_subModelList.Head(); it; it = ENodeList::Next(it))
    {
        ISimInstance* pData = TNodeList<ISimInstance*>::GetData(it);
        pData->SetCursFlags(m_cursFlags);
    }
}

void ISimsObjectModel::CleanupStuff(ERLevel* pLevel)
{
    if (m_pPortalLight[0])
    {
        pLevel->RemoveLight(m_pPortalLight[0]);
    }
    if (m_pPortalLight[1])
    {
        pLevel->RemoveLight(m_pPortalLight[1]);
    }
    int n = m_animatedLights.GetSize();
    for (int i = 0; i < n; i++)
    {
        EILight* l = m_animatedLights[i];
        pLevel->RemoveLight(l);
    }
    m_animatedLights.DeleteAll();
    if (m_pShadow && (void*)m_pShadow != (void*)this)
    {
        pLevel->RemoveInstance(GetShadow());
        SAFE_DELETE(m_pShadow);
    }
    SAFE_DELETE(m_pPortalLight[0]);
    SAFE_DELETE(m_pPortalLight[1]);
    m_ParticleObjs.DeleteAll();
    if (m_pLightBulb)
    {
        pLevel->RemoveLight(m_pLightBulb);
    }
    SAFE_DELETE(m_pLightBulb);
    if (m_AnimPending)
    {
        _animman.DelRefAsync(m_AnimPending, EResourceManager::ENABLE_CACHING);
        m_AnimPending = 0;
    }
}

void ISimsObjectModel::CheckPendingAnimation(const ObjAnimDef& animDef)
{
    unsigned int animToCheck;
    if (m_pXOb->GetObjAnimFlag(cXObject::kUseObjAnimTable))
    {
        animToCheck = GetAnimRefByIndex(m_pXOb->GetData(cXObject::kObjDataAnimIndex), false);
    }
    else
    {
        animToCheck = animDef.GetAnimationID();
    }
    if (animToCheck)
    {
        if (m_AnimPending && m_AnimPending != animToCheck)
        {
            _animman.DelRefAsync(m_AnimPending, EResourceManager::ENABLE_CACHING);
            m_AnimPending = 0;
            m_bAnimLoaded = false;
        }
        else if (m_AnimPending)
        {
            if (_animman.GetRef(m_AnimPending))
            {
                m_AnimPending = 0;
                m_bAnimLoaded = true;
            }
        }
        else if (!m_bAnimLoaded && !m_AnimPending)
        {
            if (_animman.GetRef(animToCheck))
            {
                _animman.AddRef(animToCheck, NULL, 0);
                m_AnimPending = 0;
                m_bAnimLoaded = true;
            }
            else if (_animman.AddRefAsync(animToCheck))
            {
                m_AnimPending = 0;
                m_bAnimLoaded = true;
            }
            else
            {
                m_AnimPending = animToCheck;
            }
        }
    }
    else
    {
        if (m_AnimPending)
        {
            _animman.DelRefAsync(m_AnimPending, EResourceManager::ENABLE_CACHING);
            m_AnimPending = 0;
            m_bAnimLoaded = true;
        }
        else
        {
            m_bAnimLoaded = true;
        }
    }
}

void ISimsObjectModel::CheckPendingModel(const ObjAnimDef& animDef)
{
    if (m_curState.GetModelID() == animDef.GetModelID() || animDef.GetModelID() == 0)
    {
        m_bModelLoaded = true;
    }
    else
    {
        if (m_ModelPending && m_ModelPending != animDef.GetModelID())
        {
            _modelman.DelRefAsync(m_ModelPending, EResourceManager::ENABLE_CACHING);
            m_ModelPending = 0;
        }
        else if (m_ModelPending)
        {
            if (_modelman.GetRef(m_ModelPending))
            {
                m_ModelPending = 0;
                m_bModelLoaded = true;
            }
        }
        if (!m_bModelLoaded && !m_ModelPending)
        {
            if (_modelman.GetRef(animDef.GetModelID()))
            {
                _modelman.AddRef(animDef.GetModelID(), NULL, 0);
                m_ModelPending = 0;
                m_bModelLoaded = true;
            }
            else
            {
                _modelman.AddRefAsync(animDef.GetModelID());
                m_ModelPending = animDef.GetModelID();
            }
        }
    }
}

void ISimsObjectModel::Update()
{
    int dir;
    if (!m_bSubModel)
    {
        if (m_pXOb)
        {
            dir = m_pXOb->GetData(cXObject::kObjDataDirection);
            m_lastdir = dir;
            EMat4 old_Orient;
            if (m_pXOb->IsVehicle() && m_pShadow)
            {
                old_Orient = m_pShadow->GetOrient();
            }
            cXObject* pPlateContainer = m_pXOb->GetContainer();
            cXObject* pSimContainer;
            ISimInstance* pInstance;
            if (pPlateContainer && (pInstance = pPlateContainer->GetISimInstance()) != NULL &&
                (pInstance->GetFlags() & kCursFlagHeld) && (pSimContainer = pPlateContainer->GetContainer()) != NULL &&
                pSimContainer->GetSelector()->GetIsPerson())
            {
                EVec3 pos;
                pInstance->GetPos(pos);
                EMat4 orient;
                GetOrient(orient);
                orient[3].x = pos.x;
                orient[3].y = pos.y;
                orient[3].z = pos.z;
                SetOrient(orient);
            }
            unsigned int graphic = m_pXOb->GetData(cXObject::kObjDataGraphic);
            bool bHasAnimRef;
            if (m_lastGraphic != graphic || (m_lastGraphic == graphic && m_pXOb->GetSyncObject()) ||
                m_pXOb->GetObjAnimFlag(cXObject::kRunImmediate))
            {
                m_pauseAnim = false;
                const ObjAnimDef& animDef = GetAnimDef(graphic, _ISOM_bUpdateWarn);
                bHasAnimRef = animDef.GetAnimationID() != 0;
                CheckPendingAnimation(animDef);
                CheckPendingModel(animDef);
                if (!m_bModelLoaded || !m_bAnimLoaded)
                {
                    return;
                }
                m_bModelLoaded = false;
                m_bAnimLoaded = false;
                unsigned char shouldDelModel = m_curState.GetModelID() != animDef.GetModelID();
                UpdateModel(&animDef);
                if (shouldDelModel)
                {
                    _modelman.DelRef(animDef.GetModelID(), EResourceManager::ENABLE_CACHING);
                }
                UpdateParticle(&animDef);
                int animID;
                if (!m_pXOb->GetObjAnimFlag(cXObject::kUseObjAnimTable))
                {
                    animID = animDef.GetAnimationID();
                    if (m_pXOb->GetDef()->pResData && m_pXOb->GetDef()->pResData->eorcharacterID)
                    {
                        int frame = m_AC.GetTrackFrame(E_AC_MAIN_TRACK);
                        int frameCount = m_AC.GetTrackFrameCount(E_AC_MAIN_TRACK);
                        if (m_lastGraphic == graphic && m_pXOb->GetSyncObject() && frame >= frameCount)
                        {
                            UpdateAnimTrack(&animDef, true);
                        }
                        else
                        {
                            UpdateAnimTrack(&animDef, false);
                        }
                    }
                }
                else
                {
                    animID = GetAnimRefByIndex(m_pXOb->GetData(cXObject::kObjDataAnimIndex), _ISOM_bUpdateWarn);
                    if (m_pXOb->GetObjAnimFlag(cXObject::kObjAnimRestart))
                    {
                        UpdateAnimTrack(&animDef, true);
                        m_pXOb->SetObjAnimFlag(cXObject::kObjAnimRestart, false);
                    }
                    else
                    {
                        UpdateAnimTrack(&animDef, false);
                    }
                }
                if (bHasAnimRef)
                {
                    _animman.DelRef(animID, EResourceManager::ENABLE_CACHING);
                }
                UpdateShader(&animDef);
                if (m_pLightBulb)
                {
                    UpdateBulb(&animDef);
                }
                m_lastGraphic = graphic;
            }
            else
            {
                const ObjAnimDef& animDef = GetAnimDef(m_lastGraphic, true);
                unsigned char shouldRestart = 0;
                if (m_pXOb->HaveGraphicsBeenTagged() && animDef.GetAnimationID())
                {
                    shouldRestart = 1;
                }
                UpdateAnimTrack(&animDef, shouldRestart);
                bHasAnimRef = animDef.GetAnimationID() != 0;
            }
            if (!m_ParticleObjs.IsEmpty())
            {
                if (!m_bWasHidden)
                {
                    if (m_pXOb && m_pXOb->GetData(cXObject::kObjDataHidden))
                    {
                        m_bWasHidden = 1;
                        m_ParticleObjs.DeleteAll();
                    }
                }
            }
            else if (m_bWasHidden && (!m_pXOb || !m_pXOb->GetData(cXObject::kObjDataHidden)) && !bHasAnimRef)
            {
                m_ParticleObjs.DeleteAll();
                m_bWasHidden = 0;
                if (m_curState.GetEffectAttachmentId())
                {
                    Effects::EParticleObj* pParticleObj = new Effects::EParticleObj;
                    EMat4 mOrient;
                    GetOrient(mOrient);
                    if (pParticleObj->CreateEffects(mOrient, 0.0f, &m_curState.animDef))
                    {
                        m_ParticleObjs.AddTail(pParticleObj);
                    }
                    else
                    {
                        delete pParticleObj;
                    }
                }
            }
            if (m_cursFlags & kCursFlagHeld)
            {
                cXObject* pContainerOb =
                    GetObjectModule()->GetObjectFromID(m_pXOb->GetData(cXObject::kObjDataContainerID));
                bool isCarryFlagSet = false;
                if (pContainerOb && (m_cursFlags & kCursFlagFollowsContainer))
                {
                    short slotNum = m_pXOb->GetData(cXObject::kObjDataSlotNum);
                    if (pContainerOb->GetSelector()->GetIsPerson())
                    {
                        EVec3 vRot;
                        EMat4 personHandOrient;
                        pContainerOb->GetESimPerson()->GetPerson()->GetSAnimator()->GetCarryHandPosAndDir(
                            m_vPos, vRot, personHandOrient, slotNum);
                        personHandOrient.PreScale(-1.0f, 1.0f, 1.0f);
                        SetOrient(personHandOrient);
                        int theta = m_pXOb->GetData(cXObject::kObjDataDirection);
                        float ftheta = 0.25f * (PI * theta);
                        m_fRot = ftheta + atan2f(vRot.y, vRot.x);
                        if (m_cursFlags & kCursFlagParentingPropBone)
                        {
                            isCarryFlagSet = true;
                        }
                    }
                    else if (pContainerOb->GetISimInstance()->GetAnimController()->GetNodeCount() != 0)
                    {
                        short slotNum = m_pXOb->GetContainedSlotNum();
                        ObjectSlot* pSlot = pContainerOb->GetObjectSlot(slotNum);
                        EVec3 vOff(0.0f, 0.0f, 0.0f);
                        float xoff = pSlot->GetXOffset() / 16.0f;
                        float yoff = pSlot->GetYOffset() / 16.0f;
                        vOff[0] = xoff;
                        vOff[1] = yoff;
                        EMat4 mParentOr;
                        unsigned int nodeCount = pContainerOb->GetISimInstance()->GetAnimController()->GetNodeCount();
                        if (nodeCount > 1)
                        {
                            pContainerOb->GetISimInstance()->GetAnimController()->CalcNodeOrient(1, mParentOr);
                        }
                        else
                        {
                            pContainerOb->GetISimInstance()->GetAnimController()->CalcNodeOrient(0, mParentOr);
                        }
                        vOff = mParentOr.VectorRotate(vOff);
                        mParentOr[3] += vOff;
                        SetOrient(mParentOr);
                        if (m_cursFlags & kCursFlagParentingPropBone)
                        {
                            isCarryFlagSet = true;
                        }
                    }
                    else
                    {
                        ISimInstance* pContainerInst = pContainerOb->GetISimInstance();
                        if (pContainerInst && pContainerInst->HasModel())
                        {
                            EBoundSphere shpere;
                            pContainerInst->GetBoundSphere(shpere);
                            const EBound3& bound = pContainerInst->GetBounds();
                            m_vPos.Set(shpere.vCenter.x, shpere.vCenter.y, bound.vMax.z);
                            int theta = m_pXOb->GetData(cXObject::kObjDataDirection);
                            float ftheta = 0.25f * (PI * theta);
                            m_fRot = ftheta + ((ISimsObjectModel*)pContainerInst)->GetRot();
                        }
                    }
                }
                if (isCarryFlagSet)
                {
                    CalcDynamicOrient();
                }
                else
                {
                    CalcOrient();
                }
            }
            if (m_pXOb->IsVehicle())
            {
                EBound3 box;
                EMat4 mOrient;
                GetOrient(mOrient);
                m_AC.CalcTightBoundBox(mOrient, box, NULL);
                SetBounds(box);
                box.CalcBoundSphere(m_instanceData.m_boundSphere);
                if (m_pShadow)
                {
                    mOrient = m_AC.GetNodeMatrix(0);
                    EVec3 sun(GetLevel()->GetSun()->GetDir());
                    mOrient[3] += sun;
                    mOrient[3].z = 0.0f;
                    m_pShadow->SlamOrient(mOrient, old_Orient);
                }
            }
        }
    }
}

void ISimsObjectModel::UpdateParticle(const ObjAnimDef* animdef)
{
    if (m_pXOb->GetData(cXObject::kObjDataHidden) == 0)
    {
        if (m_curState.GetEffectAttachmentId() != animdef->GetEffectAttachmentId())
        {
            m_curState.SetEffectAttachmentId(animdef->GetEffectAttachmentId());
            DeleteNonContinualParticleEffects();
            Effects::EParticleObj* pParticleObj = new Effects::EParticleObj;
            EMat4 mOrient;
            GetOrient(mOrient);
            if (pParticleObj->CreateEffects(mOrient, 0.0f, animdef))
            {
                m_ParticleObjs.AddTail(pParticleObj);
            }
            else
            {
                delete pParticleObj;
            }
        }
    }
}

void ISimsObjectModel::DeleteNonContinualParticleEffects()
{
    bool listCleared = false;
    while (!listCleared)
    {
        NLIteratorPtrType* it = m_ParticleObjs.Head();
        NLIteratorPtrType* itToDelete = NULL;
        while (it && !itToDelete)
        {
            Effects::EParticleObj* pParticleObj = TNodeList<Effects::EParticleObj*>::GetData(it);
            if (!pParticleObj->m_bEffectIsContinual)
            {
                itToDelete = it;
            }
            it = ENodeList::Next(it);
        }
        if (itToDelete)
        {
            m_ParticleObjs.Delete(itToDelete);
        }
        else
        {
            listCleared = true;
        }
    }
}

void ISimsObjectModel::SetupCharacter()
{
    const ResData* const pResData = m_pXOb->GetDef()->pResData;
    if (pResData && pResData->eorcharacterID)
    {
        if (m_pXOb->GetDef()->hasAmbientSound)
        {
            m_AC.Init(kCharacter_istreeskeletonwii, E_AC_OBJECT_WITH_OVERLAY_TYPE, 0);
            m_AC.SetProceduralTrack(E_AC_GENERIC_PROCEDURAL_OVERLAY_TRACK, NULL, TreeManager::AnimateEdithTree,
                                    (unsigned int)this);
        }
        else
        {
            m_AC.Init(pResData->eorcharacterID, E_AC_OBJECT_TYPE, 0);
        }
    }
    if (m_instanceData.m_pModel)
    {
        int n = m_instanceData.m_pModel->m_lightInfos.GetSize();
        for (int i = 0; i < n; i++)
        {
            EILight* l = NULL;
            SimsLightInfo& li = m_instanceData.m_pModel->m_lightInfos[i];
            switch (li.m_type)
            {
                case 0:
                {
                    EIPointLight* pPoint = new EIPointLight;
                    pPoint->m_falloffStartDistance = li.m_attenuationStart;
                    pPoint->m_falloffEndDistance = 2.0f * li.m_attenuationStart;
                    pPoint->m_distanceFalloffEnabled = true;
                    pPoint->SetPosition(EVec3(0.0f, 0.0f, 0.0f));
                    l = pPoint;
                    break;
                }
                case 1:
                {
                    EIDirLight* pDir = new EIDirLight;
                    pDir->SetDir(EVec3(0.0f, 0.0f, 0.0f));
                    l = pDir;
                    break;
                }
            }
            if (l)
            {
                l->SetColor(li.m_color);
                l->SetIntensity(li.m_intensity);
                l->m_shadows = true;
                l->Enable(true);
                l->m_pSource = NULL;
                l->UseScaleIntensity(false);
                l->RegisterThisSideFn((unsigned int)GetXOb(), ThisSide);
                m_pEHouse->GetRLevel()->InsertLight(l);
                m_animatedLights.Add(l);
            }
        }
    }
}

void ISimsObjectModel::InitBulb()
{
    const ResData* const pResData = m_pXOb->GetDef()->pResData;
    const ObjLightDef* pLightDef = pResData->pLightDef;
    if (pLightDef)
    {
        EMat4 mOrient;
        GetOrient(mOrient);
        switch (pLightDef->m_lightType)
        {
            case E_OBJ_POINT_LIGHT:
            {
                m_pLightBulb = new EIPointLight;
                EIPointLight* pPoint = (EIPointLight*)m_pLightBulb;
                pPoint->m_falloffStartDistance = pLightDef->m_falloffStartDistance;
                pPoint->m_falloffEndDistance = pLightDef->m_falloffEndDistance;
                EVec3 vPos(pLightDef->m_vOffx, pLightDef->m_vOffy, pLightDef->m_vOffz);
                pPoint->SetPosition(mOrient * vPos);
                pPoint->m_distanceFalloffEnabled = true;
                pPoint->m_shadows = true;
                pPoint->m_falloffStartDistance = pLightDef->m_falloffStartDistance;
                pPoint->m_falloffEndDistance = pLightDef->m_falloffEndDistance;
                break;
            }
            case E_OBJ_SPOT_LIGHT:
            {
                m_pLightBulb = new EISpotLight;
                EISpotLight* pSpot = (EISpotLight*)m_pLightBulb;
                pSpot->m_falloffStartAngle = ANGLE_DTOR(pLightDef->m_falloffStartAngle);
                pSpot->m_falloffEndAngle = ANGLE_DTOR(pLightDef->m_falloffEndAngle);
                pSpot->m_falloffStartDistance = pLightDef->m_falloffStartDistance;
                pSpot->m_falloffEndDistance = pLightDef->m_falloffEndDistance;
                pSpot->m_vDir.Set(pLightDef->m_vDirSpotx, pLightDef->m_vDirSpoty, pLightDef->m_vDirSpotz);
                pSpot->m_vDir = mOrient.VectorRotate(pSpot->m_vDir);
                pSpot->m_vDir.Normalize();
                pSpot->m_vPos.Set(pLightDef->m_vOffx, pLightDef->m_vOffy, pLightDef->m_vOffz);
                pSpot->m_vPos = mOrient * pSpot->m_vPos;
                pSpot->m_distanceFalloffEnabled = true;
                pSpot->m_shadows = true;
                pSpot->m_falloffStartDistance = pLightDef->m_falloffStartDistance;
                pSpot->m_falloffEndDistance = pLightDef->m_falloffEndDistance;
                break;
            }
        }
        float red = pLightDef->m_red / 255.0f;
        float green = pLightDef->m_green / 255.0f;
        float blue = pLightDef->m_blue / 255.0f;
        m_pLightBulb->SetColor(EVec3(red, green, blue));
        m_pLightBulb->Enable(false);
        m_pLightBulb->SetIntensity(_newlightint);
        if (pResData->bLightSource)
        {
            m_pLightBulb->m_pSource = this;
        }
        else
        {
            m_pLightBulb->m_pSource = NULL;
        }
    }
    E_ASSERT(m_pEHouse->GetRLevel());
    if (m_pLightBulb)
    {
        m_pLightBulb->RegisterThisSideFn((unsigned int)GetXOb(), ThisSide);
        m_pEHouse->GetRLevel()->InsertLight(m_pLightBulb);
    }
}

void ISimsObjectModel::UpdateBulb(const ObjAnimDef* animdef)
{
    if (animdef)
    {
        if (m_curState.GetLight() != animdef->GetLight())
        {
            m_curState.SetLight(animdef->GetLight());
            m_pLightBulb->Enable(m_curState.GetLight() == ON);
        }
    }
}

void ISimsObjectModel::SetSOMModel(unsigned int modelId)
{
    modelId = GetTreeModelId(GetTreeType(), modelId);
    unsigned int oldModelId = m_instanceData.m_modelId;
    SetModel(modelId, m_pXOb->IsRoof(), NULL, NULL);
    if (m_pXOb->IsWindow())
    {
        if (GetPortalType() == ePortalNone)
        {
            SetPortalType(ePortalStandardWindow);
        }
    }
    m_AC.SetModelScaler(m_instanceData.m_pModel->m_scaler);
    if (oldModelId != modelId && m_nTracks && m_bAnimSleep)
    {
        EMat4 mOrient;
        GetOrient(mOrient);
        m_AC.Enable(true, mOrient);
        m_AC.Enable(false, mOrient);
    }
}

inline void ISimsObjectModel::UpdateModel(const ObjAnimDef* animdef)
{
    if (m_curState.GetModelID() != animdef->GetModelID())
    {
        m_curState.SetModelID(animdef->GetModelID());
        if (m_curState.GetModelID())
        {
            SetSOMModel(m_curState.GetModelID());
        }
    }
}

inline void ISimsObjectModel::UpdateShader(const ObjAnimDef* animdef)
{
    if (m_curState.GetShaderID() != animdef->GetShaderID() && animdef->GetShaderID())
    {
        m_curState.SetShaderID(animdef->GetShaderID());
        m_curState.SetSearchShaderID(animdef->GetSearchShaderID());
        ChageShader(animdef->GetSearchShaderID(), animdef->GetShaderID());
    }
}

void ISimsObjectModel::AnimStartImmediate(unsigned int animId, float animPosOverrideSecs)
{
    EACTrack* pTrack = m_AC.SetTrackAnim(E_AC_IDLE_TRACK, animId, 0, 0.0f, NULL);
    if (pTrack && pTrack->pRAnim.Ptr())
    {
        float durationInSeconds = pTrack->pRAnim->m_duration / 1000.0f;
        float animPos = m_AC.GetGlobalSpeed() * animPosOverrideSecs / durationInSeconds;
        animPos = (animPos < 0.0f) ? 0.0f : (animPos > 1.0f) ? 1.0f : animPos;
        m_AC.SetTrackPos(pTrack, animPos, true);
    }
    m_nTracks = 1;
}

void ISimsObjectModel::AnimStartBlendIn(unsigned int animId, float animPosOverrideSecs)
{
    EACTrack* pTrack = m_AC.SetTrackAnim(E_AC_IDLE_TRACK, animId, 3, -1.0f, NULL);
    if (pTrack && pTrack->pRAnim.Ptr())
    {
        float durationInSeconds = pTrack->pRAnim->m_duration / 1000.0f;
        float animPos = m_AC.GetGlobalSpeed() * animPosOverrideSecs / durationInSeconds;
        animPos = (animPos < 0.0f) ? 0.0f : (animPos > 1.0f) ? 1.0f : animPos;
        m_AC.SetTrackPos(pTrack, animPos, true);
    }
    m_nTracks = 2;
}

void ISimsObjectModel::KillAllAnimTracks()
{
    m_AC.StopAllTracks();
    m_nTracks = 0;
    if (m_AnimPending)
    {
        _animman.DelRefAsync(m_AnimPending, EResourceManager::ENABLE_CACHING);
        m_AnimPending = 0;
    }
}

inline void ISimsObjectModel::StartNewAnimTrack(const ObjAnimDef* animdef, bool restart)
{
    unsigned int animId;
    if (m_pXOb)
    {
        if (m_pXOb->GetObjAnimFlag(cXObject::kUseObjAnimTable))
        {
            animId = GetAnimRefByIndex(m_pXOb->GetData(cXObject::kObjDataAnimIndex), _ISOM_bUpdateWarn);
        }
        else
        {
            animId = animdef->GetAnimationID();
        }
    }
    else
    {
        animId = animdef->GetAnimationID();
    }
#if defined(EA_PLATFORM_REVOLUTION)
    animId = GetTreeAnimationId(GetTreeType(), animId);
#endif
    if (m_curState.GetAnimationID() != animId || restart)
    {
        if (m_AC.m_pTracks)
        {
            m_fAnimInterval = 0.0f;
            m_iAnimDuration = 0;
            m_loopAnimTags = true;
            m_loopedOnce = false;
            m_eventQueue.erase(m_eventQueue.begin(), m_eventQueue.end());
            float animPosOverrideSecs = 0.0f;
            if (animId && m_pXOb && m_pXOb->GetSyncObject())
            {
                if (!m_pXOb->SyncObjectIsReady(&animPosOverrideSecs))
                {
                    m_pXOb->TagGraphicsField();
                    return;
                }
            }
            m_AC.Enable(true, GetOrient());
            m_bAnimSleep = 0;
            m_time = 0.0f;
            if (ShouldAnimStartBlendIn(animId) == true && !restart)
            {
                AnimStartBlendIn(animId, animPosOverrideSecs);
            }
            else if (ShouldAnimStartImmediate(animId) == true)
            {
                AnimStartImmediate(animId, animPosOverrideSecs);
            }
            else if (ShouldKillAllAnimTracks(animId) == true)
            {
                KillAllAnimTracks();
            }
            m_curState.SetAnimationID(animId);
        }
    }
}

inline void ISimsObjectModel::ProcessPropertyEventTags(const ObjAnimDef* animdef, float timeMultiplier)
{
    ERAnim* pAnim = NULL;
    int animId;
    if (m_pXOb)
    {
        if (m_pXOb->GetObjAnimFlag(cXObject::kUseObjAnimTable))
        {
            animId = GetAnimRefByIndex(m_pXOb->GetData(cXObject::kObjDataAnimIndex), _ISOM_bUpdateWarn);
        }
        else
        {
            animId = animdef->GetAnimationID();
        }
    }
    else
    {
        animId = animdef->GetAnimationID();
    }
    if (animId)
    {
        pAnim = (ERAnim*)_animman.GetRef(animId);
    }
    if (pAnim)
    {
        m_fAnimInterval = m_fAnimInterval + 1000.0f * _dt * timeMultiplier;
        int interval = m_fAnimInterval;
        m_fAnimInterval -= interval;
        if (interval)
        {
            int iEvtTime = processAnimEvents(pAnim, m_iAnimDuration, interval, false);
            if (m_eventQueue.size())
            {
                m_iAnimDuration = iEvtTime + 1;
            }
            else
            {
                m_iAnimDuration += interval;
            }
            int duration = 0;
            if (pAnim)
            {
                duration = pAnim->m_duration;
            }
            if (m_loopAnimTags && m_iAnimDuration > duration)
            {
                if (m_AC.GetExecutingTrack())
                {
                    m_eventQueue.erase(m_eventQueue.begin(), m_eventQueue.end());
                    switch (m_AC.GetExecutingTrack()->animDef.endAction)
                    {
                        case 1:
                            m_iAnimDuration = duration;
                        case 2:
                            m_loopedOnce = true;
                            break;
                        default:
                            m_iAnimDuration -= duration;
                            processAnimEvents(pAnim, 0, m_iAnimDuration, false);
                            break;
                    }
                }
            }
        }
    }
}

void ISimsObjectModel::UpdateTracks()
{
    if (m_nTracks == 1)
    {
        EAnimDef* pAnimDef = m_AC.GetTrackAnimDef(E_AC_MAIN_TRACK);
        if (m_time < 0.24f || (pAnimDef && !pAnimDef->blendType))
        {
            m_AC.Enable(true, GetOrient());
            m_bAnimSleep = 0;
        }
        else
        {
            m_bAnimSleep = 1;
        }
        UpdateAnimController();
        m_bAnimSleep = 0;
    }
    else if (m_nTracks == 2)
    {
        UpdateAnimController();
        if (!m_AC.OutgoingBlendingInProcess())
        {
            m_nTracks = 1;
        }
    }
}

void ISimsObjectModel::UpdateAnimTrack(const ObjAnimDef* animdef, bool restart)
{
    float timeMultiplier;
    if (m_pauseAnim)
    {
        timeMultiplier = 0.0f;
    }
    else if (GetSimulator()->GetMode() == cSimulator::kSimMode)
    {
        timeMultiplier = GetSimulator()->GetSpeedMultiplier();
    }
    else
    {
        timeMultiplier = 1.0f;
    }
    StartNewAnimTrack(animdef, restart);
    ProcessPropertyEventTags(animdef, timeMultiplier);
    m_time += _dt;
    m_AC.SetGlobalSpeed(timeMultiplier);
    UpdateTracks();
}

void ISimsObjectModel::UpdateAnim(const ObjAnimDef* animdef) { UpdateAnimTrack(animdef, false); }

void ISimsObjectModel::RemoveSubModelsFromHouse(ERLevel* pLevel)
{
    NLIteratorPtrType* it;
    ISimInstance* pData;
    for (it = m_subModelList.Head(); it; it = ENodeList::Next(it))
    {
        pData = TNodeList<ISimInstance*>::GetData(it);
        pLevel->RemoveInstance(pData);
        if (pData->GetShadow())
        {
            pLevel->RemoveInstance(pData->GetShadow());
        }
        if (pData->m_pPortalLight[0])
        {
            pLevel->RemoveLight(pData->m_pPortalLight[0]);
        }
        if (pData->m_pPortalLight[1])
        {
            pLevel->RemoveLight(pData->m_pPortalLight[1]);
        }
    }
}

void ISimsObjectModel::ChageShader(unsigned int oldShdId, unsigned int newShdId)
{
    if (m_instanceData.m_pModel)
    {
        SAFE_DEL_REF(m_pCurShader);
        if (newShdId)
        {
            m_pCurShader = _shaderman.AddRef(newShdId, NULL, 0);
        }
        else
        {
            return;
        }
        ChangeShader(oldShdId, newShdId);
    }
}

void OtherSide(unsigned int obj, bool b, short& roomId, short& lightRoomId)
{
    roomId = lightRoomId = ((ISimsObjectModel*)obj)->GetAdjacentRoom(b);
    RoomManager* roomManager = GetRoomManager();
    if (roomManager && VALIDROOMID(roomId))
    {
        Room* room = roomManager->GetRoom(roomId);
        if (room)
        {
            lightRoomId = room->GetLightingGroup();
        }
    }
}

void ThisSide(unsigned int obj, bool b, short& roomId, short& lightRoomId)
{
    roomId = lightRoomId = ((cXObject*)obj)->GetRoom();
    RoomManager* roomManager = GetRoomManager();
    if (roomManager && VALIDROOMID(roomId))
    {
        Room* room = roomManager->GetRoom(roomId);
        if (room)
        {
            lightRoomId = room->GetLightingGroup();
        }
    }
}

bool Hidden(unsigned int obj) { return ((cXObject*)obj)->GetData(cXObject::kObjDataHidden) != 0; }

signed short ISimsObjectModel::GetAdjacentRoom(bool b)
{
    if (b)
    {
        m_pWall = NULL;
    }
    if (m_pXOb->IsPortal())
    {
        if (!m_pWall)
        {
            SetWallForPortal();
        }
        if (m_pWall)
        {
            return m_pWall->GetAdjacentRoom();
        }
    }
    return -1;
}

void ISimsObjectModel::SetWallForPortal()
{
    m_pWall = NULL;
    if (m_pXOb)
    {
        if (m_pXOb->IsPortal())
        {
            if (m_pEHouse)
            {
                if (m_pEHouse->m_pWallMan)
                {
                    cXPortal* pPortal = m_pXOb->GetPortal();
                    ERoom* pERoom = m_pEHouse->m_pWallMan;
                    TileWallsSegment segment = pPortal->GetRequiredSegment();
                    CTilePt point = m_pXOb->GetCTilePt();
                    bool pointInBounds = !GetFixedWorld()->OutOfBounds(point);
                    if (pointInBounds && segment == kNoWalls)
                    {
                        TileWalls walls = GetFixedWorld()->GetWall(point);
                        for (TileWallsSegment segpos = walls.First(); segpos; segpos = walls.Next(segpos))
                        {
                            if (pPortal->GetWallStyle() == walls.GetStyle(segpos))
                            {
                                segment = segpos;
                                break;
                            }
                        }
                    }
                    if (pointInBounds && segment)
                    {
                        m_pWall = pERoom->GetWallFromTileAndSegment(segment, point);
                    }
                }
            }
        }
    }
}

void ISimsObjectModel::CreateShadow()
{
    m_pShadow = NULL;
    if (m_instanceData.m_pModel)
    {
        if (m_instanceData.m_pModel->m_mdfData.receivesShadows)
        {
            m_pShadow = this;
            m_instanceFlags |= E_INSTANCE_SHADOWCASTER;
            EIStaticModel::m_AC = &m_AC;
        }
    }
}

void ISimsObjectModel::CalcOrient()
{
    EMat4 mOrient;
    mOrient.RotateZ(m_fRot);
    mOrient.PostTranslate(m_vPos);
    mOrient.PreScale(-1.0f, -1.0f, 1.0f);
    SetOrient(mOrient);
    if (m_pShadow && m_pShadow != this)
    {
        EMat4 mShadow;
        GetOrient(mShadow);
        mShadow.PostTranslate(0.0f, 0.0f, 0.1f);
        m_pShadow->SetOrient(mShadow);
    }
}

void ISimsObjectModel::CalcDynamicOrient()
{
    if (m_pShadow && m_pShadow != this)
    {
        EMat4 mShadow;
        GetOrient(mShadow);
        mShadow.PostTranslate(0.0f, 0.0f, 0.1f);
        m_pShadow->SetOrient(mShadow);
    }
}

void ISimsObjectModel::SetOutOfWorld() {}

void ISimsObjectModel::StartBurp() {}

TreeReturnCode ISimsObjectModel::TryAnimateObject(short graphicState, short* pLocalForEvent)
{
    const ObjAnimDef& animDef = GetAnimDef(graphicState, _ISOM_bUpdateWarn);
    unsigned int nextAnimID;
    if (m_pXOb->GetObjAnimFlag(cXObject::kUseObjAnimTable))
    {
        nextAnimID = GetAnimRefByIndex(m_pXOb->GetData(cXObject::kObjDataAnimIndex), _ISOM_bUpdateWarn);
    }
    else
    {
        nextAnimID = animDef.GetAnimationID();
    }
    if (m_AnimPending)
    {
        if (nextAnimID != m_AnimPending)
        {
            _animman.DelRefAsync(m_AnimPending, EResourceManager::ENABLE_CACHING);
            m_AnimPending = 0;
            m_iAnimPlaying = false;
        }
        else
        {
            if (!_animman.GetRef(m_AnimPending))
            {
                return kEngaged;
            }
            _animman.DelRef(m_AnimPending, EResourceManager::ENABLE_CACHING);
            m_AnimPending = 0;
        }
    }
    m_loopAnimTags = false;
    m_loopedOnce = false;
    if (!m_iAnimPlaying)
    {
        if (!m_pXOb->GetObjAnimFlag(cXObject::kUseObjAnimTable))
        {
            m_pXOb->SetData(cXObject::kObjDataGraphic, graphicState);
        }
        m_iAnimPlaying = true;
        m_iAnimDuration = 0;
    }
    if (pLocalForEvent)
    {
        if (m_eventQueue.size())
        {
            *pLocalForEvent = m_eventQueue[0];
            m_eventQueue.erase(m_eventQueue.begin(), m_eventQueue.begin() + 1);
            m_pauseAnim = true;
            m_pXOb->SetObjAnimFlag(cXObject::kObjAnimEngaged, false);
            return kFalseComplete;
        }
        *pLocalForEvent = -1;
    }
    else if (m_eventQueue.size())
    {
        m_eventQueue.erase(m_eventQueue.begin(), m_eventQueue.begin() + 1);
    }
    m_pauseAnim = false;
    if (!m_pXOb->GetObjAnimFlag(cXObject::kRunImmediate))
    {
        if (nextAnimID)
        {
            ERAnim* pAnim = (ERAnim*)_animman.GetRef(nextAnimID);
            if (pAnim)
            {
                int duration = 0;
                if (pAnim)
                {
                    duration = pAnim->m_duration;
                }
                if (m_iAnimDuration < duration)
                {
                    return kEngaged;
                }
            }
            else
            {
                m_AnimPending = nextAnimID;
                _animman.AddRefAsync(nextAnimID);
                return kEngaged;
            }
        }
    }
    m_iAnimPlaying = false;
    m_pXOb->SetObjAnimFlag(cXObject::kObjAnimEngaged, false);
    return kTrueComplete;
}

TreeReturnCode ISimsObjectModel::PreloadAnimation(short graphicState)
{
    unsigned int animationID;
    if (m_pXOb->GetObjAnimFlag(cXObject::kUseObjAnimTable))
    {
        animationID = GetAnimRefByIndex(m_pXOb->GetData(cXObject::kObjDataAnimIndex), _ISOM_bUpdateWarn);
    }
    else
    {
        const ObjAnimDef& animDef = GetAnimDef(graphicState, _ISOM_bUpdateWarn);
        animationID = animDef.GetAnimationID();
    }
    if (m_AnimPending)
    {
        if (m_AnimPending != animationID)
        {
            _animman.DelRefAsync(m_AnimPending, EResourceManager::ENABLE_CACHING);
            m_AnimPending = 0;
        }
        else
        {
            if (!_animman.GetRef(m_AnimPending))
            {
                return kFalseComplete;
            }
            _animman.DelRef(m_AnimPending, EResourceManager::ENABLE_CACHING);
            m_AnimPending = 0;
            return kTrueComplete;
        }
    }
    if (!_animman.GetRef(animationID))
    {
        m_AnimPending = animationID;
        _animman.AddRefAsync(animationID);
        return kFalseComplete;
    }
    return kTrueComplete;
}

void ISimsObjectModel::BlendHighlights(ELights* pLights, bool*)
{
    ESimsCam* cam = _gd.GetPlayerCamera();
    float angle = -ANGLE_DTOR(cam->GetRotAng());
    float anglediff = ANGLE_DTOR(45.0f);
    int numLightsCurrentlyOnObject = pLights->numDir;
    float r;
    float g;
    float b;
    if (numLightsCurrentlyOnObject >= 1)
    {
        r = 1.6f * pLights->dir[0].vColor.x;
        r = (0.8f > r) ? 0.8f : r;
        g = 1.5f * pLights->dir[0].vColor.y;
        g = (0.7f > g) ? 0.7f : g;
        b = 1.5f * pLights->dir[0].vColor.z;
        b = (0.7f > b) ? 0.7f : b;
    }
    else
    {
        float angle2 = angle + anglediff;
        b = g = 0.7f;
        r = 0.8f;
        float cosine = cosf(angle2);
        float sine = sinf(angle2);
        pLights->dir[0].vDir.x = sine;
        pLights->dir[0].vDir.y = cosine;
        pLights->dir[0].vDir.z = -0.2f;
        pLights->dir[0].vDir.Normalize();
    }
    pLights->dir[0].vColor.x = r;
    pLights->dir[0].vColor.y = g;
    pLights->dir[0].vColor.z = b;
    if (numLightsCurrentlyOnObject >= 2)
    {
        r = 1.5f * pLights->dir[1].vColor.x;
        r = (0.7f > r) ? 0.7f : r;
        g = 1.6f * pLights->dir[1].vColor.y;
        g = (0.8f > g) ? 0.8f : g;
        b = 1.5f * pLights->dir[1].vColor.z;
        b = (0.7f > b) ? 0.7f : b;
    }
    else
    {
        float angle3 = angle - anglediff;
        float cosine = cosf(angle3);
        float sine = sinf(angle3);
        pLights->dir[1].vDir.x = sine;
        pLights->dir[1].vDir.y = cosine;
        pLights->dir[1].vDir.z = -0.2f;
        pLights->dir[1].vDir.Normalize();
    }
    pLights->dir[1].vColor.x = 0.7f;
    pLights->dir[1].vColor.y = 0.8f;
    pLights->dir[1].vColor.z = 0.7f;
    if (pLights->numDir >= 3)
    {
        r = 0.0f;
    }
    else
    {
        pLights->dir[2].vColor.x = 0.3f;
        pLights->dir[2].vColor.y = 0.3f;
        pLights->dir[2].vColor.z = 0.6f;
        pLights->dir[2].vDir.x = 0.0f;
        pLights->dir[2].vDir.y = 0.0f;
        pLights->dir[2].vDir.z = 1.0f;
        pLights->dir[2].vDir.Normalize();
        pLights->numDir = 3;
    }
}

void ISimsObjectModel::DoLightingCalculation()
{
    if (m_cursFlags & kCursFlagPlacementError)
    {
        m_instanceData.m_lights = ISimInstance::_ERRORLightCur;
        if (m_isLitFromBothSides)
        {
            m_instanceData.m_lights2 = ISimInstance::_ERRORLightCur;
        }
    }
    else if (m_cursFlags & kCursFlagPlacementValid)
    {
        m_instanceData.m_lights.amb.vColor.x = 0.0f;
        m_instanceData.m_lights.amb.vColor.y = 2.0f;
        m_instanceData.m_lights.amb.vColor.z = 0.0f;
        m_instanceData.m_lights.numDir = 0;
        m_instanceData.m_lights.numPoint = 0;
        if (m_isLitFromBothSides)
        {
            m_instanceData.m_lights2 = m_instanceData.m_lights;
        }
    }
    else
    {
        const DigestGeomShaderPtr* pDigest = m_instanceData.m_pDigest;
        if (pDigest && (pDigest->m_nShaderFlags & E_SHADER_SORT_SKYDOME))
        {
            m_instanceData.m_lights = m_pLevel->m_skydomeLights;
            if (m_isLitFromBothSides)
            {
                m_instanceData.m_lights2 = m_pLevel->m_skydomeLights;
            }
        }
        else
        {
            CalcLights(m_instanceData.m_boundSphere.vCenter, m_instanceData.m_lights, false, m_pXOb->IsRoof());
            if (m_isLitFromBothSides)
            {
                CalcLights(m_instanceData.m_boundSphere.vCenter, m_instanceData.m_lights2, true, false);
            }
        }
        bool hilights[2];
        hilights[0] = false;
        hilights[1] = false;
        if (!_globals.Cheats.m_debugDisableObjectHighlighting)
        {
            if (_globals.m_renderPass == 0 && (m_cursFlags & kCursFlagHighlightPlayer1))
            {
                hilights[0] = true;
            }
            if (_globals.m_renderPass == 1 && (m_cursFlags & kCursFlagHighlightPlayer2))
            {
                hilights[1] = true;
            }
            if (hilights[0] || hilights[1])
            {
                BlendHighlights(&m_instanceData.m_lights, hilights);
            }
        }
    }
}

bool ISimsObjectModel::IsVisible()
{
    if (!m_instanceData.m_pModel)
    {
        return false;
    }
    if (m_pXOb && m_pXOb->GetData(cXObject::kObjDataHidden))
    {
        return false;
    }
    return true;
}

void ISimsObjectModel::UpdateAnimController() { m_AC.Update(NULL, NULL, EVec3(1.0f)); }

bool ISimsObjectModel::ShouldPlaceOnWaterSurface()
{
    if (m_pXOb && m_pXOb->WaterSurfacePlacement())
    {
        return true;
    }
    return false;
}

bool ISimsObjectModel::ShouldPlaceOnTerrain()
{
    bool bShouldPlace = true;
    if (!_globals.Cheats.m_enableUnevenTerrain)
    {
        return false;
    }
    if (ShouldPlaceOnWaterSurface())
    {
        return false;
    }
    if (m_pXOb)
    {
        cXObject* pContainer = m_pXOb->GetContainer();
        if (pContainer)
        {
            short slotNum = m_pXOb->GetContainedSlotNum();
            ObjectSlot* pSlot = pContainer->GetObjectSlot(slotNum);
            if (pSlot)
            {
                if (pSlot->GetHeight() == kHeightNonStandard && pSlot->GetAltOffset() == 0.0f)
                {
                    bShouldPlace = false;
                }
            }
            while (pContainer)
            {
                cXPerson* pPerson = pContainer->GetPerson();
                if (pPerson)
                {
                    bShouldPlace = false;
                }
                pContainer = pContainer->GetContainer();
            }
        }
    }
    return bShouldPlace;
}

unsigned int ISimsObjectModel::VisibilityTest(E3DWindow& win)
{
    EBound3 bounds = GetBounds();
    float elevation;
    if (ShouldPlaceOnTerrain())
    {
        if (ERLevel::FindOuterLotIntersectionDown(bounds.Center(), 1000.0f, elevation, &m_lastBoundsHit))
        {
            bounds.vMin.z += elevation;
            bounds.vMax.z += elevation;
        }
    }
    unsigned int visibleResults = win.Test(bounds);
    if (!(visibleResults & E_VIS_CULLED))
    {
        if (!IsVisible() || IsHidden())
        {
            visibleResults = E_VIS_CULLED;
        }
    }
    return visibleResults;
}

void ISimsObjectModel::DoAnimation()
{
    if (m_AC.GetNodeCount())
    {
        EMat4 mOrient = GetOrient();
        float elevation;
        if (ShouldPlaceOnTerrain())
        {
            if (ERLevel::FindOuterLotIntersectionDown(mOrient[3], 1000.0f, elevation, &m_lastElevationHit))
            {
                if (GetXOb())
                {
                    GetXOb()->SetElevation(16.0f * elevation);
                }
                mOrient.d[3][2] += elevation;
            }
        }
        m_mAdjOrient = mOrient;
        m_AC.Compute(mOrient);
        DigestGeomShaderPtr* pDigest = m_instanceData.m_pDigest;
        int nDigest = m_instanceData.m_nDigest;
        if (m_AC.AnyNodesHidden())
        {
            const EACNodeState* pNodeStates = m_AC.GetNodeStates();
            for (; nDigest; nDigest--, pDigest++)
            {
                short nNewAnimStateFlags = pDigest->m_nNodeStateFlags & ~E_ACNS_HIDDEN;
                if (pDigest->m_nNode != -1)
                {
                    nNewAnimStateFlags |= pNodeStates[pDigest->m_nNode].flags & E_ACNS_HIDDEN;
                }
                pDigest->m_nNodeStateFlags = nNewAnimStateFlags;
            }
        }
        else
        {
            for (; nDigest; nDigest--, pDigest++)
            {
                pDigest->m_nNodeStateFlags &= ~E_ACNS_HIDDEN;
            }
        }
    }
    if (m_animatedLights.GetSize() > 0)
    {
        AnimateLights();
    }
}

void ISimsObjectModel::Draw(ELevelDrawData& renderParam)
{
    if (!m_instanceData.m_fadeAsWall || m_pLevel->WallFadeState() != WallDown)
    {
        float instanceAlpha = GetInstAlpha();
        bool isAlphaFadeOn = instanceAlpha < 1.0f;
        EOrderTableData otd;
        otd.SetDefaults();
        otd.pInstance = this;
        otd.pfnCallback = EIStaticModel::AnimOrderTableCallback;
        float elevation = 0.0f;
        m_instanceData.m_sortPos = m_instanceData.m_boundSphere.vCenter;
        if (ShouldPlaceOnTerrain())
        {
            if (ERLevel::FindOuterLotIntersectionDown(m_instanceData.m_boundSphere.vCenter, 1000.0f, elevation,
                                                      &m_lastBndSphereHit))
            {
                m_instanceData.m_sortPos.z += elevation;
            }
        }
        otd.pvPos = &m_instanceData.m_sortPos;
        int MatsInDL = m_bMatsInDL;
        bool bSentMatrices = false;
        const DigestGeomShaderPtr* pDigest = m_instanceData.m_pDigest;
        int nDigest = m_instanceData.m_nDigest;
        for (; nDigest != 0; nDigest--, pDigest++)
        {
            if (pDigest->m_nNode == -1 || !(pDigest->m_nNodeStateFlags & E_ACNS_HIDDEN))
            {
                otd.callbackParam1 = (unsigned int)pDigest->m_pDL;
                if (pDigest->m_nShaderFlags & E_SHADER_ALTLIGHTS)
                {
                    otd.pLights = &m_instanceData.m_lights2;
                }
                else
                {
                    otd.pLights = &m_instanceData.m_lights;
                }
                otd.callbackParam3 = (unsigned int)pDigest->m_pShader;
                if (!isAlphaFadeOn && !(pDigest->m_nShaderFlags & E_SHADER_SORTALPHA))
                {
                    if (!bSentMatrices)
                    {
                        bSentMatrices = true;
                        if (m_nTracks)
                        {
                            renderParam.AnimController(&m_AC, MatsInDL);
                        }
                        else
                        {
                            m_mAdjOrient = *GetDrawMatrix();
                            if (ShouldPlaceOnTerrain())
                            {
                                float elevation;
                                m_mAdjOrient = *GetDrawMatrix();
                                if (ERLevel::FindOuterLotIntersectionDown(m_mAdjOrient[3], 1000.0f, elevation,
                                                                          &m_lastElevationHit))
                                {
                                    if (GetXOb())
                                    {
                                        GetXOb()->SetElevation(16.0f * elevation);
                                    }
                                    m_mAdjOrient.d[3][2] += elevation;
                                    renderParam.ModelMatrix(&m_mAdjOrient);
                                }
                            }
                            otd.pmOrient = &m_mAdjOrient;
                            renderParam.ModelMatrix(&m_mAdjOrient);
                        }
                    }
                    renderParam.Lights(otd.pLights);
                    renderParam.ChangeShader(pDigest->m_pShader, 0);
                    renderParam.prc->DisplayList(pDigest->m_pDL);
                }
                else
                {
                    const EShaderDef* pShaderDef = pDigest->m_pShader->GetShader()->GetShaderDef();
                    otd.sortMode = pShaderDef->shaderFlags & E_SHADER_SORT_MASK;
                    otd.sortOffset = pShaderDef->sortOffset;
                    if (m_nTracks)
                    {
                        otd.callbackParam2 = (unsigned int)&m_AC | MatsInDL;
                        otd.pmOrient = (EMat4*)otd.callbackParam2;
                        m_mAdjOrient = *otd.pmOrient;
                    }
                    else
                    {
                        float elevation;
                        m_mAdjOrient = *GetDrawMatrix();
                        if (ShouldPlaceOnTerrain())
                        {
                            if (ERLevel::FindOuterLotIntersectionDown(m_mAdjOrient[3], 1000.0f, elevation,
                                                                      &m_lastElevationHit))
                            {
                                if (GetXOb())
                                {
                                    GetXOb()->SetElevation(16.0f * elevation);
                                }
                                m_mAdjOrient.d[3][2] += elevation;
                                otd.pmOrient = &m_mAdjOrient;
                            }
                        }
                        otd.callbackParam2 = 0;
                        otd.pmOrient = &m_mAdjOrient;
                    }
                    InsertInOrderTable(otd);
                }
            }
        }
        if (_globals.m_renderPass == 0 && !_globals.m_pCameraDirector->IsInSocialModePlayerControlledCameraMode())
        {
            bool bDoAnimate = false;
            if (m_cursFlags & (kCursFlagHighlightPlayer1 | kCursFlagHighlightPlayer2))
            {
                if (m_cursFlags & kCursFlagHighlightPlayer1)
                {
                    bDoAnimate = true;
                }
                EVec3 vPos = m_mAdjOrient[3];
                DrawCursorHighLight(renderParam.prc, vPos, bDoAnimate);
                renderParam.DirtyShader();
            }
        }
        if (!m_ParticleObjs.IsEmpty())
        {
            EMat4 mOrient;
            GetOrient(mOrient);
            mOrient.d[3][2] += elevation;
            float ftheta = 0.25f * (PI * (m_pXOb ? m_pXOb->GetData(cXObject::kObjDataDirection) : 0));
            NLIteratorPtrType* it;
            for (it = m_ParticleObjs.Head(); it; it = ENodeList::Next(it))
            {
                Effects::EParticleObj* pParticleObj = TNodeList<Effects::EParticleObj*>::GetData(it);
                pParticleObj->UpdateEffectPosAndAlphaFade(m_AC, ftheta, mOrient, &m_instanceData.m_sortPos,
                                                          instanceAlpha);
            }
        }
    }
}

void ISimsObjectModel::DrawAsShadow(ELevelDrawData& renderParam)
{
    if (!m_instanceData.m_pModel || IsHidden())
    {
        return;
    }
    if (m_nTracks && m_AC.GetNodeMatrices() && m_AC.IsEnabled())
    {
        renderParam.AnimController(&m_AC, m_bMatsInDL);
    }
    else
    {
        const EMat4* pmOrient = GetDrawMatrix();
        renderParam.ModelMatrix(pmOrient);
    }
    const DigestGeomShaderPtr* pDigest = m_instanceData.m_pDigest;
    int nDigest = m_instanceData.m_nDigest;
    for (; nDigest; nDigest--, pDigest++)
    {
        if (!(pDigest->m_nShaderFlags & (E_SHADER_NOSHADOW | E_SHADER_SORT_FLOOR)) &&
            !(pDigest->m_nNodeStateFlags & E_ACNS_HIDDEN))
        {
            renderParam.ChangeShaderShadow(pDigest->m_pShader);
            renderParam.prc->DisplayList(pDigest->m_pDL);
        }
    }
}
void ISimsObjectModel::AnimateLights()
{
    E_ASSERT(m_AC.GetCharacterId());
    EACNodeState* nodeStates = m_AC.GetNodeStates();
    int n = m_animatedLights.GetSize();
    for (int i = 0; i < n; i++)
    {
        EILight* l = m_animatedLights[i];
        const SimsLightInfo& li = m_instanceData.m_pModel->m_lightInfos[i];
        int nodeIndex = m_instanceData.m_pModel->m_lightInfos[i].m_nodeIndex;
        switch (li.m_type)
        {
            case 0:
            {
                EIPointLight* pl = (EIPointLight*)l;
                pl->SetPosition(nodeStates[nodeIndex].vTrans);
                if (nodeStates[nodeIndex].flags & E_ACNS_LIGHT_ATTENUATION)
                {
                    pl->m_falloffStartDistance = nodeStates[nodeIndex].lightAttenuationStart;
                    pl->m_falloffEndDistance = 2.0f * nodeStates[nodeIndex].lightAttenuationStart;
                }
                break;
            }
            case 1:
            {
                EIDirLight* dl = (EIDirLight*)l;
                EMat4 mat;
                m_AC.CalcNodeOrient(nodeIndex, mat);
                EVec3 v = dl->GetDir();
                mat.GetColumn(2, v);
                dl->SetDir(v);
                break;
            }
        }
        if (nodeStates[nodeIndex].flags & E_ACNS_LIGHT_COLOR)
        {
            l->SetColor(nodeStates[nodeIndex].lightColor.GetEVec3());
        }
        if (nodeStates[nodeIndex].flags & E_ACNS_LIGHT_INTENSITY)
        {
            l->SetIntensity(nodeStates[nodeIndex].lightIntensity);
        }
        l->RegisterThisSideFn((unsigned int)GetXOb(), ThisSide);
        l->Init();
    }
}

unsigned int ISimsObjectModel::GetAnimRefByIndex(short animIndex, bool)
{
    AUTOPTR<AnimTable> privatetable;
    bool hasPrivateTable = false;
    privatetable.CreateInstance();
    if (privatetable->Load(m_pXOb->GetSelector()->GetNamespaceID(), kObjectAnimTableID + kAnimTableBaseID) != -1)
    {
        hasPrivateTable = true;
    }
    AUTOPTR<AnimTable> semitable;
    bool hasSemiTable = false;
    if (m_pXOb->GetSelector()->GetSemiNamespaceID() != -1)
    {
        semitable.CreateInstance();
        if (semitable->Load(m_pXOb->GetSelector()->GetSemiNamespaceID(), kObjectAnimTableID + kAnimTableBaseID) != -1)
        {
            hasSemiTable = true;
        }
    }
    int iNumStates = 0;
    if (hasPrivateTable)
    {
        iNumStates = privatetable->CountEntries();
    }
    if (hasSemiTable && semitable->CountEntries() > iNumStates)
    {
        iNumStates = semitable->CountEntries();
    }
    if (animIndex >= iNumStates)
    {
        return 0;
    }
    unsigned int tempAnimID =
        !privatetable->GetEntry(animIndex) ? semitable->GetEntry(animIndex)->id : privatetable->GetEntry(animIndex)->id;
    return tempAnimID;
}

ObjAnimDef& ISimsObjectModel::GetAnimDef(int graphic, bool)
{
    int iNumStates;
    if (m_pXOb->GetDef()->pResData)
    {
        iNumStates = m_pXOb->GetDef()->pResData->objectStates.size();
    }
    else
    {
        iNumStates = 0;
    }
    int index = m_pXOb->GetDef()->pResData->objectStates[0].GetGraphic();
    if (index != -1)
    {
        bool found = false;
        for (int i = 0; i < iNumStates; i++)
        {
            const ObjAnimDef& state = m_pXOb->GetDef()->pResData->objectStates[i];
            if (graphic == state.GetGraphic())
            {
                graphic = i;
                found = true;
                break;
            }
        }
        if (!found)
        {
            graphic = 0;
        }
    }
    if (graphic < 0 || graphic >= iNumStates)
    {
        graphic = 0;
    }
    return m_pXOb->GetDef()->pResData->objectStates[graphic];
}

int ISimsObjectModel::processAnimEvents(const ERAnim* pAnim, int iStartTime, int interval, bool bBackward)
{
    int size = 0;
    int delay;
    const TArray<EAnimNote, TArrayERAnimAllocator>* notes = NULL;
    int iEvtTime;
    if (pAnim)
    {
        size = pAnim->m_notes.GetSize();
        notes = &pAnim->m_notes;
    }
    if (!bBackward)
    {
        int modTime;
        iEvtTime = iStartTime + interval;
        for (int i = 0; i < size; i++)
        {
            delay = 0;
            if ((*notes)[i].m_kind == anim::kSound)
            {
                delay = 400;
            }
            modTime = (*notes)[i].m_time - delay;
            int negTime = 0;
            if (modTime < 0)
            {
                negTime = modTime;
                modTime = 0;
            }
            if (modTime >= iStartTime)
            {
                if (interval < 0 || modTime < iStartTime + interval)
                {
                    if (animEventHandler(pAnim, (*notes)[i], i, negTime) && iEvtTime > modTime)
                    {
                        iEvtTime = (*notes)[i].m_time;
                    }
                }
            }
        }
    }
    else
    {
        int rStartTime = pAnim->m_duration - iStartTime;
        int i;
        int modTime;
        iEvtTime = rStartTime - interval;
        for (i = size - 1; i >= 0; i--)
        {
            delay = 0;
            if ((*notes)[i].m_kind == anim::kSound)
            {
                delay = 400;
            }
            modTime = (*notes)[i].m_time - delay;
            int negTime = 0;
            if (modTime < 0)
            {
                negTime = modTime;
                modTime = 0;
            }
            if (modTime <= rStartTime)
            {
                if (interval < 0 || modTime > rStartTime - interval)
                {
                    if (animEventHandler(pAnim, (*notes)[i], i, negTime) && iEvtTime < modTime)
                    {
                        iEvtTime = (*notes)[i].m_time;
                    }
                }
            }
        }
    }
    return iEvtTime;
}

bool ISimsObjectModel::animEventHandler(const ERAnim* pAnim, const EAnimNote& event, int unused, int preLoadMod)
{
    switch (event.m_kind)
    {
        case anim::kSound:
            if (!m_loopedOnce)
            {
                if (GetSoundPlayer())
                {
                    if (m_pXOb)
                    {
                        GetSoundPlayer()->PlayBySource(event.m_value.c_str(), m_pXOb->GetID(), preLoadMod, false);
                    }
                    else
                    {
                        GetSoundPlayer()->PlayBySource(event.m_value.c_str(), 0, preLoadMod, false);
                    }
                }
            }
            break;
        case anim::kXEvt:
        {
            int number = AtoI((const char*)event.m_value);
            m_eventQueue.push_back(number);
            return true;
        }
        case anim::kParticle:
        case anim::kParticleContinual:
        case anim::kParticleContinualOn:
        case anim::kParticleContinualOff:
        {
            NLIteratorPtrType* it = NULL;
            const REffectsAttachment* pEffectAttachment =
                (const REffectsAttachment*)g_effectsAttachmentMan.GetRef((const char*)event.m_value);
            if (pEffectAttachment)
            {
                for (it = m_ParticleObjs.Head(); it; it = ENodeList::Next(it))
                {
                    if (TNodeList<Effects::EParticleObj*>::GetData(it)->m_pEffectAttachment == pEffectAttachment)
                    {
                        break;
                    }
                }
            }
            if (!it && event.m_kind != anim::kParticleContinualOff)
            {
                m_bWasHidden = 0;
                Effects::EParticleObj* pParticleObj = new Effects::EParticleObj;
                EMat4 mOrient;
                if (event.m_kind == anim::kParticleContinual)
                {
                    pParticleObj->m_bEffectIsContinual = true;
                }
                GetOrient(mOrient);
                m_curState.SetEffectAttachmentId(EResourceManager::CalcId((const char*)event.m_value, true));
                if (pParticleObj->CreateEffects(mOrient, 0.0f, &m_curState.animDef))
                {
                    m_ParticleObjs.AddTail(pParticleObj);
                }
                else
                {
                    delete pParticleObj;
                }
            }
            else if (event.m_kind != anim::kParticleContinualOn)
            {
                m_bWasHidden = 1;
                m_ParticleObjs.Delete(it);
            }
            break;
        }
        case anim::kAnchor:
        case anim::kFootstep:
        case anim::kInterruptable:
        case anim::kLeftHand:
        case anim::kRightHand:
        case anim::kRumble:
        case anim::kShadowEvt:
        case anim::kSplash:
        case anim::kCameraBloom:
        case anim::kCameraBlur:
        case anim::kFrameEffectsBloom:
        case anim::kFrameEffectsMotionBlur:
        case anim::kFrameEffectsDepthOfField:
            break;
    }
    return false;
}

void ISimsObjectModel::SetInitalObjectState()
{
    unsigned int graphic = m_pXOb->GetData(cXObject::kObjDataGraphic);
    if (m_lastGraphic != graphic)
    {
        const ObjAnimDef& animDef = GetAnimDef(graphic, _ISOM_bInitWarn);
        m_pauseAnim = false;
        m_lastGraphic = graphic;
        UpdateModel(&animDef);
        SetupCharacter();
        InitBulb();
        if (m_pLightBulb)
        {
            UpdateBulb(&animDef);
        }
        UpdateParticle(&animDef);
        UpdateAnimTrack(&animDef, false);
        UpdateShader(&animDef);
        DoAnimation();
    }
}

void PortalRoom(unsigned int id, bool, short& roomId, short& lightRoomId)
{
    lightRoomId = id;
    roomId = id;
    RoomManager* roomManager = GetRoomManager();
    if (roomManager && VALIDROOMID(roomId))
    {
        Room* room = roomManager->GetRoom(roomId);
        if (room)
        {
            lightRoomId = room->GetLightingGroup();
        }
    }
}

void ISimsObjectModel::Create(cXObject* pXOb, EHouse* pHouse)
{
    m_pXOb = pXOb;
    m_pEHouse = pHouse;
    if (pXOb && pHouse)
    {
        SetObjOrient();
        SetInitalObjectState();
    }
    else
    {
        DoAnimation();
    }
    if (m_instanceData.m_pModel)
    {
        Init();
    }
    if (m_pXOb && m_pXOb->GetDef()->hasAmbientSound)
    {
        TreeBranchManager::GetManager()->AssignRandomBranches(this);
    }
}

unsigned int ISimsObjectModel::GetTreeAnimationId(WindTree::eTreeType treeType, unsigned int id)
{
    switch (treeType)
    {
        case WindTree::kPalmTree:
            return kAnimation_o_istreewiiclimbable1;
        case WindTree::kDateTree:
            return kAnimation_o_treeclimbablewii2;
        case WindTree::kBananaTree:
            return kAnimation_o_istreewiibananapose;
        case WindTree::kPapayaTree:
            return kAnimation_o_istreewiiclimbable1;
        case WindTree::kErrorTree:
            return id;
    }
    return id;
}

unsigned int ISimsObjectModel::GetTreeModelId(WindTree::eTreeType treeType, unsigned int id)
{
    switch (treeType)
    {
        case WindTree::kPalmTree:
            if (id == kModel_ispalmtreetrunkedith)
            {
                return kModel_ispalmtreewiitrunkedith;
            }
            if (id == kModel_ispalmtreetrunkedithfruitfull)
            {
                return kModel_ispalmtreewiitrunkedithfruitfull;
            }
            return id == kModel_ispalmtreetrunkedithfruitsome ? kModel_ispalmtreewiitrunkedithfruitsome :
                                                                kModel_ispalmtreewiitrunk;
        case WindTree::kDateTree:
            if (id == kModel_isdatepalmtreetrunk)
            {
                return kModel_isdatepalmtreewiitrunk;
            }
            if (id == kModel_isdatepalmtreetrunkfruitfull)
            {
                return kModel_isdatepalmtreewiitrunkfruitfull;
            }
            return id == kModel_isdatepalmtreetrunkfruitsome ? kModel_isdatepalmtreewiitrunkfruitsome :
                                                               kModel_isdatepalmtreewiitrunk;
        case WindTree::kBananaTree:
            if (id == kModel_isbananatreetrunk)
            {
                return kModel_isbananatreewiitrunk;
            }
            if (id == kModel_isbananatreetrunkfruitfull)
            {
                return kModel_isbananatreewiitrunkfruitfull;
            }
            return id == kModel_isbananatreetrunkfruitsome ? kModel_isbananatreewiitrunkfruitsome :
                                                             kModel_isbananatreewiitrunk;
        case WindTree::kPapayaTree:
            if (id == kModel_ispapayatreetrunk)
            {
                return kModel_ispapayatreewiitrunk;
            }
            if (id == kModel_ispapayatreetrunkfruitfull)
            {
                return kModel_ispapayatreewiitrunkfruitfull;
            }
            return id == kModel_ispapayatreetrunkfruitsome ? kModel_ispapayatreewiitrunkfruitsome :
                                                             kModel_ispapayatreewiitrunk;
        case WindTree::kErrorTree:
            return id;
    }
    return id;
}

WindTree::eTreeType ISimsObjectModel::GetTreeType()
{
    WindTree::eTreeType eTree;
    if (m_pXOb && m_pXOb->GetDef()->hasAmbientSound)
    {
        eTree = (WindTree::eTreeType)(m_pXOb->GetDef()->hasAmbientSound - 1);
    }
    else
    {
        eTree = WindTree::kErrorTree;
    }
    return eTree;
}

void ISimsObjectModel::SetObjOrient()
{
    cXObject* pXOb = m_pXOb;
    float _xoff = m_pEHouse->GetHouseOff().x;
    float _yoff = m_pEHouse->GetHouseOff().y;
    CTilePt pt = pXOb->GetCTilePt();
    int theta = pXOb->GetData(cXObject::kObjDataDirection);
    float ftheta = 0.25f * (PI * theta);
    m_fRot = ftheta;
    EVec3 vPos(_xoff + pt.GetX(), _yoff + pt.GetY(), 0.0f);
    ApplyMatrix(ftheta, vPos, EVec3(1.0f));
}

void ISimsObjectModel::OrientSubObjects()
{
    NLIteratorPtrType* iter;
    for (iter = m_subModelList.Head(); iter; iter = ENodeList::Next(iter))
    {
        ISimInstance* p = TNodeList<ISimInstance*>::GetData(iter);
        p->OrientSubObject(m_pXOb);
    }
}

void ISimsObjectModel::OrentSubObject()
{
    int theta = m_pXOb->GetData(cXObject::kObjDataDirection);
    float ftheta = 0.25f * (PI * theta);
    EMat4 mOr;
    float _xoff = m_pEHouse->GetHouseOff().x;
    float _yoff = m_pEHouse->GetHouseOff().y;
    CTilePt pt = m_pXOb->GetCTilePt();
    mOr.Id();
    mOr.RotateZ(ftheta);
    mOr.PostTranslate(_xoff + pt.GetX(), _yoff + pt.GetY(), 0.0f);
    mOr.SwapXY();
    SetOrient(mOr);
    Init();
}

ISimsWallObjectModel::ISimsWallObjectModel() {}

ISimsWallObjectModel::~ISimsWallObjectModel() {}

void ISimsWallObjectModel::CreateShadow() {}

void ISimsWallObjectModel::Create(cXObject* pXOb, EHouse* pHouse)
{
    m_pXOb = pXOb;
    m_pEHouse = pHouse;
    SetInitalObjectState();
    ISimsWallObjectModel::SetObjOrient();
    if (m_instanceData.m_pModel)
    {
        Init();
    }
}

void ISimsWallObjectModel::SetObjOrient()
{
    cXObject* pXOb = m_pXOb;
    EMat4 mOr;
    float _HouseXoff = m_pEHouse->GetHouseOff().x;
    float _HouseYoff = m_pEHouse->GetHouseOff().y;
    pXOb->GetDef()->pResData->objectStates[0].GetModelID();
    int theta = pXOb->GetData(cXObject::kObjDataDirection);
    float ftheta = 0.25f * (PI * theta);
    EVec2 vCenter(0.0f);
    if (pXOb->IsMultiTile())
    {
        cXMTObject* pMtOb = pXOb->GetMTObject();
        cXMTObject* pMaster = pMtOb->fLeadObject;
        cXMTObject* pCurObj = pMaster;
        if (!pCurObj)
        {
            pCurObj = pMtOb;
        }
        theta = pXOb->GetData(cXObject::kObjDataDirection);
        ftheta = 0.25f * (PI * theta);
        if (!pMtOb->IsDynamic())
        {
            EIObjTileBoundRect m_tileBoundRect;
            m_tileBoundRect.Set(pXOb->GetCTilePt());
            while (pCurObj)
            {
                m_tileBoundRect.AddTilePt(pCurObj->GetCTilePt());
                pCurObj = pCurObj->fMultiNext;
            }
            m_tileBoundRect.GetCenter(vCenter);
        }
        else
        {
            vCenter.Set(pXOb->GetCTilePt().GetXf(), pXOb->GetCTilePt().GetYf());
        }
    }
    else
    {
        CTilePt pt = pXOb->GetCTilePt();
        vCenter = pt.GetEVec3();
    }
    mOr.Id();
    mOr.RotateZ(ftheta);
    float xoff = 0.0f;
    float yoff = 0.0f;
    switch (theta)
    {
        case 0:
            yoff += 0.45f;
            break;
        case 2:
            xoff -= 0.45f;
            break;
        case 4:
            yoff -= 0.45f;
            break;
        case 6:
            xoff += 0.45f;
            break;
    }
    mOr.PostTranslate(xoff + (_HouseXoff + vCenter[0]), yoff + (_HouseYoff + vCenter[1]), 0.0f);
    mOr.SwapXY();
    SetOrient(mOr);
    OrientSubObjects();
    if (m_pLightBulb)
    {
        const ResData* const pResData = m_pXOb->GetDef()->pResData;
        const ObjLightDef* pLightDef = pResData->pLightDef;
        if (pLightDef)
        {
            EMat4 mOrient;
            GetOrient(mOrient);
            switch (pLightDef->m_lightType)
            {
                case E_OBJ_POINT_LIGHT:
                {
                    EIPointLight* pPoint = (EIPointLight*)m_pLightBulb;
                    EVec3 vPos = mOrient * EVec3(pLightDef->m_vOffx, pLightDef->m_vOffy, pLightDef->m_vOffz);
                    pPoint->SetPosition(vPos);
                    pPoint->Init();
                    break;
                }
                case E_OBJ_SPOT_LIGHT:
                {
                    EISpotLight* pSpot = (EISpotLight*)m_pLightBulb;
                    pSpot->m_vPos.Set(pLightDef->m_vOffx, pLightDef->m_vOffy, pLightDef->m_vOffz);
                    pSpot->m_vPos = mOrient * pSpot->m_vPos;
                    pSpot->m_vDir.Set(pLightDef->m_vDirSpotx, pLightDef->m_vDirSpoty, pLightDef->m_vDirSpotz);
                    pSpot->m_vDir = mOrient.VectorRotate(pSpot->m_vDir);
                    pSpot->m_vDir.Normalize();
                    pSpot->Init();
                    break;
                }
            }
        }
    }
}

ISimsMultiTileObjectModel::ISimsMultiTileObjectModel() {}

ISimsMultiTileObjectModel::~ISimsMultiTileObjectModel() {}

void ISimsMultiTileObjectModel::Create(cXObject* pXOb, EHouse* pHouse)
{
    m_pXOb = pXOb;
    m_pEHouse = pHouse;
    ISimsMultiTileObjectModel::SetObjOrient();
    SetInitalObjectState();
    if (m_instanceData.m_pModel)
    {
        Init();
    }
}

void ISimsMultiTileObjectModel::SetObjOrient()
{
    cXObject* pXOb = m_pXOb;
    cXMTObject* pMtOb = pXOb->GetMTObject();
    cXMTObject* pMaster = pMtOb->fLeadObject;
    if (!pMaster)
    {
        pMaster = pMtOb;
    }
    int theta = pXOb->GetData(cXObject::kObjDataDirection);
    float ftheta = 0.25f * (PI * theta);
    EVec2 vCenter(-1.0f);
    cXMTObject* pCurrent = pMaster;
    cXMTObject* pLeadObjectTile = NULL;
    int anchor = 0;
    while (pCurrent)
    {
        ObjDefinition* pObjDefinition = pCurrent->GetDef();
        if (pObjDefinition && pObjDefinition->multiTileLeadObject > 0)
        {
            pLeadObjectTile = pCurrent;
            anchor++;
        }
        pCurrent = pCurrent->fMultiNext;
    }
    if (anchor)
    {
        vCenter.Set(pLeadObjectTile->GetCTilePt().GetXf(), pLeadObjectTile->GetCTilePt().GetYf());
    }
    else if (!pMtOb->IsDynamic())
    {
        cXMTObject* pCurObj = pMaster;
        EIObjTileBoundRect m_tileBoundRect;
        m_tileBoundRect.Set(pXOb->GetCTilePt());
        while (pCurObj)
        {
            m_tileBoundRect.AddTilePt(pCurObj->GetCTilePt());
            pCurObj = pCurObj->fMultiNext;
        }
        m_tileBoundRect.GetCenter(vCenter);
    }
    else
    {
        vCenter.Set(pXOb->GetCTilePt().GetXf(), pXOb->GetCTilePt().GetYf());
    }
    vCenter += m_pEHouse->GetHouseOff();
    ApplyMatrix(ftheta, EVec3(vCenter.x, vCenter.y, 0.0f), EVec3(1.0f));
    cXPortal* pPortal = m_pXOb->GetPortal();
    if (m_pXOb->IsWindow())
    {
        ERoom* pERoom = m_pEHouse->m_pWallMan;
        TileWallsSegment segment = pPortal->GetRequiredSegment();
        CTilePt point = m_pXOb->GetCTilePt();
        bool pointInBounds = !GetFixedWorld()->OutOfBounds(point);
        if (pointInBounds && segment == kNoWalls)
        {
            TileWalls walls = GetFixedWorld()->GetWall(point);
            TileWallsSegment segpos = walls.First();
            while (segpos)
            {
                if (pPortal->GetWallStyle() == walls.GetStyle(segpos))
                {
                    segment = segpos;
                    break;
                }
                segpos = walls.Next(segpos);
            }
        }
        if (pointInBounds && segment)
        {
            m_pWall = pERoom->GetWallFromTileAndSegment(segment, point);
        }
        for (int i = 0; i < ISimInstance::kNumPortalLights; i++)
        {
            EIPortalPointLight* ppl = m_pPortalLight[i];
            if (ppl)
            {
                ppl->Update();
            }
        }
    }
}

ISimsCounterTopObject::ISimsCounterTopObject() {}

ISimsCounterTopObject::~ISimsCounterTopObject() {}

void ISimsCounterTopObject::Create(cXObject* pXOb, EHouse* pHouse)
{
    m_pXOb = pXOb;
    m_pEHouse = pHouse;
    ISimsCounterTopObject::SetObjOrient();
    SetInitalObjectState();
}

void ISimsCounterTopObject::SetObjOrient()
{
    if (m_pLevel)
    {
        RemoveSubModelsFromHouse(m_pLevel);
    }
    m_subModelList.SafeDeleteAll();
    cXObject* pXOb = m_pXOb;
    int graphic = pXOb->GetData(cXObject::kObjDataGraphic);
    if (graphic >= pXOb->GetDef()->pResData->objectStates.size())
    {
        graphic = 0;
    }
    unsigned int workbenchId = pXOb->GetDef()->pResData->objectStates[graphic].GetModelID();
    const ECntrMdlLkupTable& modelList = _globals.GetCounterModelTable();
    const ECntrMdlLkupNode* pModels = NULL;
    unsigned int workbenchIdKey = pXOb->GetDef()->pResData->objectStates[0].GetModelID();
    for (int count = 0; count < modelList.vCounters.size(); count++)
    {
        if (workbenchIdKey == modelList.vCounters[count].defaultID)
        {
            pModels = &modelList.vCounters[count];
            break;
        }
    }
    CTilePt point = pXOb->GetCTilePt();
    if (point.GetX() < 0 || point.GetX() > GetFixedWorld()->GetXSize() || point.GetY() < 0 ||
        point.GetY() > GetFixedWorld()->GetYSize())
    {
        ISimsObjectModel::SetObjOrient();
        return;
    }
    ObjectIterator i(point, ObjectIterator::kAll);
    for (; !i.finished(); ++i)
    {
        cXObject* pTempOb = *i;
        if (IsSinkId(pTempOb))
        {
            ISimsObjectModel* pSub = new ISimsObjectModel;
            pSub->m_pEHouse = m_pEHouse;
            pSub->SetXOb(pTempOb);
            pSub->RegisterThisSideFn((unsigned int)pTempOb, ThisSide);
            pSub->SetSOMModel(pModels->counterTopID);
            pSub->OrentSubObject();
            m_subModelList.AddTail(pSub);
            pSub->m_bSubModel = 1;
            if (m_pLevel)
            {
                InsertSubModelsInHouse(m_pLevel);
            }
            workbenchId = pModels->counterBaseID;
            break;
        }
    }
    SetSOMModel(workbenchId);
    ISimsObjectModel::SetObjOrient();
    Init();
}

inline bool ISimsCounterTopObject::IsSinkId(cXObject* pOb)
{ return pOb && pOb->GetDef() && pOb->GetDef()->pResData && pOb->GetDef()->pResData->bIsSink; }

IShrubObject::IShrubObject() {}

IShrubObject::~IShrubObject() {}

void IShrubObject::Create(cXObject* pXOb, EHouse* pHouse)
{
    m_pXOb = pXOb;
    m_pEHouse = pHouse;
    IShrubObject::SetObjOrient();
    SetInitalObjectState();
    if (m_instanceData.m_pModel)
    {
        Init();
    }
}

void IShrubObject::SetObjOrient()
{
    cXObject* pXOb = m_pXOb;
    float _xoff = m_pEHouse->GetHouseOff().x;
    float _yoff = m_pEHouse->GetHouseOff().y;
    CTilePt pt = pXOb->GetCTilePt();
    float xs = 1.0f;
    float ys = 1.0f;
    if (pt.GetX() >= 0 && pt.GetX() <= GetFixedWorld()->GetXSize() && pt.GetY() >= 0 &&
        pt.GetY() <= GetFixedWorld()->GetYSize())
    {
        TileWalls walls = Globs::pFixedWorld->GetWall(pt);
        bool bGotVNeighbor = false;
        bool bGotHNeighbor = false;
        ObjectIterator leftIt(CTilePt(pt.GetX() - 1, pt.GetY(), 1), ObjectIterator::kAll);
        while (!leftIt.finished())
        {
            cXObject* pTempOb = *leftIt;
            if (IsShrubId(pTempOb))
            {
                bGotHNeighbor = true;
                break;
            }
            ++leftIt;
        }
        ObjectIterator topIt(CTilePt(pt.GetX(), pt.GetY() + 1, 1), ObjectIterator::kAll);
        while (!topIt.finished())
        {
            cXObject* pTempOb = *topIt;
            if (IsShrubId(pTempOb))
            {
                bGotVNeighbor = true;
                break;
            }
            ++topIt;
        }
        ObjectIterator rightIt(CTilePt(pt.GetX() + 1, pt.GetY(), 1), ObjectIterator::kAll);
        while (!rightIt.finished())
        {
            cXObject* pTempOb = *rightIt;
            if (IsShrubId(pTempOb))
            {
                bGotHNeighbor = true;
                break;
            }
            ++rightIt;
        }
        ObjectIterator botIt(CTilePt(pt.GetX(), pt.GetY() - 1, 1), ObjectIterator::kAll);
        while (!botIt.finished())
        {
            cXObject* pTempOb = *botIt;
            if (IsShrubId(pTempOb))
            {
                bGotVNeighbor = true;
                break;
            }
            ++botIt;
        }
        if (bGotVNeighbor)
        {
            xs = 1.32f;
        }
        if (bGotHNeighbor)
        {
            ys = 1.32f;
        }
    }
    ApplyMatrix(HALF_PI, EVec3(_xoff + pt.GetX(), _yoff + pt.GetY(), 0.0f), EVec3(xs, ys, 1.0f));
}

inline bool IsShrubId(cXObject* pOb)
{
    return pOb && pOb->GetDef() && pOb->GetDef()->pResData && pOb->GetDef()->pResData->objectStates.size() > 0 &&
           pOb->GetDef()->pResData->objectStates[0].GetModelID() == kModel_boxwood_hedge;
}

bool ISimsObjectModel::IsMultiTilePart()
{
    const ResData* const pResData = m_pXOb->GetDef()->pResData;
    return pResData->bIsMtModelMtObj != false;
}

void ISimsObjectModel::ApplyMatrix(float ftheta, const EVec3& vPos, const EVec3& vScale)
{
    if (m_instanceData.m_pModel)
    {
        if (m_pXOb->IsPortal())
        {
            EMat4 mOrient;
            mOrient.Id();
            mOrient.PostRotateZ(ftheta);
            mOrient.PostTranslate(vPos);
            EVec3 vThis(0.0f, 0.5f, 0.0f);
            EVec3 vOther(0.0f, -0.5f, 0.0f);
            vThis = mOrient * vThis;
            vOther = mOrient * vOther;
            CTilePt ptThis(vThis);
            CTilePt ptOther(vOther);
            FTilePt fPtThis(ptThis.ToFTilePt());
            FTilePt fPtOther(ptOther.ToFTilePt());
            unsigned int thisId = GetFixedWorld()->ResolveRoomID(fPtThis, 1);
            unsigned int otherId = GetFixedWorld()->ResolveRoomID(fPtOther, 1);
            RegisterThisSideFn(thisId, PortalRoom);
            RegisterOtherSideFn(otherId, PortalRoom);
        }
        hold_ftheta = ftheta;
        hold_vScale = vScale;
        EVec3 vusePos(vPos);
        EVec2 vShiftPos(vPos.x - _globals._pCurHouse->GetHouseOff().x, vPos.y - _globals._pCurHouse->GetHouseOff().y);
        CTilePt tile(vShiftPos.x, vShiftPos.y, 1);
        int lotXstart = GetFixedWorld()->GetXSize() - 1;
        int lotYstart = GetFixedWorld()->GetYSize() - 1;
        unsigned short roomid = Room::kOutsideRoomID;
        if (tile.mX >= 1 && tile.mX <= lotXstart && tile.mY >= 1 && tile.mY <= lotYstart)
        {
            roomid = GetFixedWorld()->GetRoom(tile);
        }
        Room* pRoom = GetRoomManager()->GetRoom(roomid);
        if (pRoom)
        {
            m_bAmOutside = pRoom->IsOutside() ? 1 : 0;
        }
        else
        {
            m_bAmOutside = 1;
        }
        EMat4 mOr;
        mOr.Id();
        mOr.Scale(hold_vScale);
        mOr.PostRotateZ(ftheta);
        mOr.PostTranslate(vusePos);
        mOr.SwapXY();
        if (m_pXOb->GetData(cXObject::kObjDataAllowedHeightFlags) & ObjectSlot::GetHeightMask(kHeightHand))
        {
            cXObject* pContainerOb = GetObjectModule()->GetObjectFromID(m_pXOb->GetData(cXObject::kObjDataContainerID));
            if (pContainerOb)
            {
                ESim* pESim = ((TreeSim*)pContainerOb)->GetESimPerson();
                if (pESim)
                {
                    SetCursFlags(GetCursFlags() | kCursFlagHeld | kCursFlagFollowsContainer);
                    if (m_pXOb->GetDef()->shouldNotUseBoneOrientation == 0)
                    {
                        SetCursFlags(GetCursFlags() | kCursFlagParentingPropBone);
                    }
                    cXObject* pContained = m_pXOb->GetContainedObject(0);
                    while (pContained)
                    {
                        ISimInstance* pISimContained = pContained->GetISimInstance();
                        if (pISimContained)
                        {
                            pISimContained->SetCursFlags(GetCursFlags() | kCursFlagHeld | kCursFlagFollowsContainer);
                            if (pContained->GetDef()->shouldNotUseBoneOrientation == 0)
                            {
                                pISimContained->SetCursFlags(GetCursFlags() | kCursFlagParentingPropBone);
                            }
                            pISimContained->SetObjOrient();
                        }
                        pContained = pContained->GetContainedObject(0);
                    }
                }
                else if ((pContainerOb->GetISimInstance()->GetCursFlags() & kCursFlagHeld) ||
                         pContainerOb->GetISimInstance()->GetAnimController()->GetNodeCount())
                {
                    SetCursFlags(GetCursFlags() | kCursFlagHeld | kCursFlagFollowsContainer);
                    if (m_pXOb->GetDef()->shouldNotUseBoneOrientation == 0)
                    {
                        SetCursFlags(GetCursFlags() | kCursFlagParentingPropBone);
                    }
                }
            }
            mOr.d[3][2] = GetHeightOffset();
        }
        cXObject* pParent = m_pXOb->GetContainer();
        if (pParent && !m_pXOb->IsMultiTile())
        {
            float slotHeight = 0.0f;
            EA_ALIGNED(EVec3, vOff, 4)(0.0f, 0.0f, 0.0f);
            cXObject* pObject = m_pXOb;
            while (pParent)
            {
                signed short slotNum = pObject->GetContainedSlotNum();
                ObjectSlot* pSlot = pParent->GetObjectSlot(slotNum);
                float xoff = pSlot->GetXOffset() / 16.0f;
                float yoff = pSlot->GetYOffset() / 16.0f;
                vOff[1] += xoff;
                vOff[0] += yoff;
                int theta = pParent->GetData(cXObject::kObjDataDirection);
                float fthetapar = -0.25f * (PI * theta);
                EMat4 mParentOr;
                mParentOr.RotateZ(fthetapar);
                vOff = mParentOr * vOff;
                slotHeight += pSlot->GetAltOffset();
                pObject = pParent;
                pParent = pParent->GetContainer();
            }
            vOff[2] = AltToWorld(slotHeight);
            mOr.PostTranslate(vOff);
        }
        SetOrient(mOr);
        const ResData* const pResData = m_pXOb->GetDef()->pResData;
        if (m_instanceData.m_pModel && pResData && pResData->eorcharacterID)
        {
            EBound3 bound;
            m_instanceData.m_pModel->CalcOrientedBoundBox(m_mOrient, bound);
            bound.CalcBoundSphere(m_instanceData.m_boundSphere);
            ExpandBoundingBox(bound);
            SetBounds(bound);
            m_AC.Enable(true, mOr);
            m_bAnimSleep = 0;
        }
        float dummy;
        mOr.GetHPR(m_fRot, dummy, dummy);
        m_vPos = mOr[3];
        OrientSubObjects();
        if (m_pShadow && m_pShadow != this)
        {
            if (pResData)
            {
                EMat4 mShadow(mOr);
                mShadow.PostTranslate(0.0f, 0.0f, 0.1f);
                m_pShadow->SetOrient(mShadow);
            }
        }
        if (m_pLightBulb)
        {
            const ResData* const pResData = m_pXOb->GetDef()->pResData;
            const ObjLightDef* pLightDef = pResData->pLightDef;
            if (pLightDef)
            {
                EMat4 mOrient;
                GetOrient(mOrient);
                switch (pLightDef->m_lightType)
                {
                    case E_OBJ_POINT_LIGHT:
                    {
                        EIPointLight* pPoint = (EIPointLight*)m_pLightBulb;
                        EVec3 vPos = mOrient * EVec3(pLightDef->m_vOffx, pLightDef->m_vOffy, pLightDef->m_vOffz);
                        pPoint->SetPosition(vPos);
                        pPoint->Init();
                        break;
                    }
                    case E_OBJ_SPOT_LIGHT:
                    {
                        EISpotLight* pSpot = (EISpotLight*)m_pLightBulb;
                        pSpot->m_vPos.Set(pLightDef->m_vOffx, pLightDef->m_vOffy, pLightDef->m_vOffz);
                        pSpot->m_vPos = mOrient * pSpot->m_vPos;
                        pSpot->m_vDir.Set(pLightDef->m_vDirSpotx, pLightDef->m_vDirSpoty, pLightDef->m_vDirSpotz);
                        pSpot->m_vDir = mOrient.VectorRotate(pSpot->m_vDir);
                        pSpot->m_vDir.Normalize();
                        pSpot->Init();
                        break;
                    }
                }
            }
        }
        if (m_pLevel)
        {
            m_pLevel->NotifyInstanceMoved(this);
        }
    }
}

void ISimsObjectModel::DrawCursorHighLight(ERC* prc, EVec3& vPos, bool bDoAnimation)
{
    if (!_globals.Cheats.m_debugDisableObjectHighlighting)
    {
        EVec3 objectColor(PlumbBob::s_plumbBobParms.m_playerColor);
        m_scaletime += _dt;
        if (!bDoAnimation)
        {
            m_scaletime = 0.0f;
            objectColor = EVec3(0.0f, 1.0f, 1.0f);
        }
        int ring_S0 = 0;
        int ring_S1 = 1;
        int it = 1000.0f * m_scaletime;
        it = it % 800;
        if (it > 400)
        {
            ring_S0 = 1;
            ring_S1 = 0;
        }
        it = it % 400;
        float usetime = it / 1000.0f;
        float _range[2] = { 1.1f, 1.6f };
        float mu = HermiteBlend(usetime / 0.4f, 0.0f, 0.0f);
        float wmu = BlendFloat(mu, _range[ring_S0], _range[ring_S1]);
        float xyscale = wmu;
        float zscale = 1.0f;
        if (m_pTrackBase->IsIntVerts())
        {
            xyscale *= m_pTrackBase->m_scaler;
            zscale *= m_pTrackBase->m_scaler;
        }
        EMat4 mStatic;
        mStatic.Id();
        mStatic.Scale(xyscale, xyscale, zscale);
        mStatic.PostTranslate(vPos.x, vPos.y, 0.1f + vPos.z);
        prc->ModelMatrix(&mStatic);
        ELights _deflight;
        _deflight.numDir = 0;
        _deflight.numPoint = 0;
        _deflight.amb.vColor = objectColor;
        prc->Lights(&_deflight);
        m_pTrackBase->Draw(prc);
    }
}
