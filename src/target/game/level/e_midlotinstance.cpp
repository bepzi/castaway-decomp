#include "target/game/level/e_midlotinstance.h"
#include "common/base/core/fastallocpool.h"
#include "target/game/simulator/core/simulator.h"
#include "common/base/core/e_vec3.h"
#include "target/game/animation/particleobject.h"
#include "common/engine/manager/e_modelman.h"
#include "common/engine/manager/e_shaderman.h"
#include "common/engine/manager/effects_attachmentman.h"
#include "common/engine/resource/e_ranim.h"
#include "common/engine/resource/e_rmodel.h"
#include "common/engine/graphics/e_submodel.h"
#include "common/engine/graphics/e_submodelshader.h"
#include "target/game/simulator/core/gamesound.h"
#include "target/game/simulator/core/globs.h"
#include "common/engine/core/e_engine.h"
#include "common/base/e_standard_macros.h"
#include "common/base/core/e_quat.h"
#include "e_rlevel.h"
#include "e_lightgrid.h"
#include "target/game/simulator/core/rooms.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/graphics/e_rc.h"
#if defined(EA_PLATFORM_PS2)
#include "common/engine/ps2/e_ps2shader.h"
#endif

EVec3 EMidLotInstance::s_vDistantPointToForceSkySortOrder(1000000.0f);

static const int kOrderTablePoolCount = 256;
static unsigned char g_bERLevelOrderTableDataBuffer[kOrderTablePoolCount * sizeof(EOrderTableData) + kPoolBufferAlign];

EMidLotInstance::EMidLotInstance(MidLotObject* mplObj, EMidLotInstance::eMidLotObjectType objectType)
    : m_instanceFlags(0)
    , m_pObjectData(mplObj)
    , m_eObjectType(objectType)
    , m_eObjectStyle(EMidLotInstance::kNone)
    , m_nFlags(0)
    , m_bMatsInDL(0)
    , m_pLevel(NULL)
    , m_iAnimDuration(0)
    , m_bFreezeAnimation(false)
{
}

EMidLotInstance::~EMidLotInstance()
{
    m_pObjectData = NULL;
    m_pLevel = NULL;
    m_pParticleObjs.DeleteAll();
}

void EMidLotInstance::Init()
{
    MagicCookieInit(m_pObjectData->magicCookie);
    m_instanceData.m_modelId = m_pObjectData->modelID;
    m_instanceAlpha = 1.0f;

    float kDegreeConversion = ANGLE_DTOR(1.0f);
    m_pObjectData->fRotation = m_pObjectData->fRotation * kDegreeConversion;

    EQuat rot;
    rot.SetEuler(m_pObjectData->fRotation.x, m_pObjectData->fRotation.y, m_pObjectData->fRotation.z);
    rot.ToMat4(m_mOrient);
    m_mOrient.PreScale(m_pObjectData->fScale);
    m_mOrient.PostTranslate(m_pObjectData->fTransform);

    m_mNonScaledOrient.Id();
    m_mNonScaledOrient.PostTranslate(m_pObjectData->fTransform);

    SetupModel();
    SetupCharacter();
    SetupAnimation();
}

void EMidLotInstance::MagicCookieInit(unsigned int cookie)
{
    switch (m_eObjectType)
    {
        case kPropSim2Pole:
        case kPropSim4Pole:
        case kPropSim5Pole:
        case kPropSim0Cup:
        case kPropSim3Cup:
        case kPropSim5Cup:
        case kPropSimLeftCup:
        case kPropSimMicrophone:
            break;
        default:
            m_eObjectType = (EMidLotInstance::eMidLotObjectType)(cookie & 0xff);
            m_eObjectStyle = (EMidLotInstance::eMidLotObjectStyle)((cookie & 0xff00) >> 8);
            m_nFlags = cookie >> 16;
            break;
    }
}

void EMidLotInstance::SetupModel()
{
    if (m_instanceData.m_modelId != 0)
    {
        m_instanceData.m_pModel = _modelman.AddRef(m_instanceData.m_modelId, NULL, 0);
        if (m_instanceData.m_pModel == NULL)
        {
            return;
        }

        BuildDigests();
    }

    SetupBounds();
    if (m_pObjectData->charID == 0)
    {
        float newScaler = m_instanceData.m_pModel ? m_instanceData.m_pModel->m_scaler : 1.0f;
        m_mOrient.PreScale(newScaler);
    }

    // POTENTIAL RETAIL BUG: m_pModel may be NULL
    if (m_instanceData.m_pModel->HasModifiableColor())
    {
        m_instanceData.m_materialColorOverride = 0;
    }
}

void EMidLotInstance::SetupCharacter()
{
    if (m_pObjectData->charID != 0)
    {
        m_AC.Init(m_pObjectData->charID, E_AC_OBJECT_TYPE, 0);
        m_AC.SetModelScaler(m_instanceData.m_pModel->m_scaler);
    }
}

void EMidLotInstance::SetupAnimation()
{
    m_AC.SetTrackAnim(E_AC_IDLE_TRACK, m_pObjectData->animID, E_AC_BLEND_DEFAULT, -1.0f, NULL);
    m_AC.Enable(true, m_mOrient);
    if (m_instanceData.m_pModel)
    {
        m_AC.SetModelScaler(m_instanceData.m_pModel->m_scaler);
    }
    m_iAnimDuration = 0;
}

void EMidLotInstance::BuildDigests()
{
    if (!m_instanceData.m_pModel)
    {
        return;
    }

    m_instanceData.m_nDigest = m_instanceData.m_pModel->GetShaderCount();
    if (m_instanceData.m_nDigest != 0)
    {
        m_instanceData.m_pDigest = (DigestGeomShaderPtr*)MainHeap()->MallocWrapper(
            m_instanceData.m_nDigest * sizeof(*m_instanceData.m_pDigest), 0);
        m_bMatsInDL = m_instanceData.m_pModel->AreMatsInDLs() ? 1 : 0;
        DigestGeomShaderPtr* digest = m_instanceData.m_pDigest;

        for (int cSubModel = 0; cSubModel < m_instanceData.m_pModel->m_subModels.GetSize(); cSubModel++)
        {
            ESubModel& sm = m_instanceData.m_pModel->m_subModels[cSubModel];
            for (int cSubModelShader = 0; cSubModelShader < sm.m_subModelShaders.GetSize(); cSubModelShader++)
            {
                ESubModelShader& sms = sm.m_subModelShaders[cSubModelShader];
                sm.m_subModelShaders[cSubModelShader].m_pParent = &sm;
                digest->m_pShader = _shaderman.AddRef(sms.m_shaderId, NULL, 0);
                digest->m_nNode = sm.m_nNode;
                digest->m_nNodeStateFlags = 0;
                digest->m_pDL = sms.GetDisplayList();
                bool isLitFromBothSides;
                digest->UpdateShaderFlags(isLitFromBothSides);
                digest++;
            }
        }
    }

    m_shouldFrontPlaneFade = !m_instanceData.m_pModel->DontFrontPlaneFade();
    m_shouldInterestFade = !m_instanceData.m_pModel->DontInterestFade();
    m_shouldCull = !m_instanceData.m_pModel->DontCull();
}

void EMidLotInstance::Update()
{
    if (m_pObjectData->charID != 0 && !m_bFreezeAnimation)
    {
        m_AC.Update(NULL, NULL, EVec3(1.0f));
        ProcessAnimationNotes();
    }
    LightingCalculation();
}

void EMidLotInstance::ProcessAnimationNotes()
{
    const EACTrack* pTrack = m_AC.GetExecutingTrack();
    if (!pTrack)
    {
        return;
    }

    const ERAnim* pAnim = pTrack->pRAnim.Ptr();
    if (!pAnim)
    {
        return;
    }

    float fTimeMultiplier = 1.0f;
    if (GetSimulator()->GetMode() == cSimulator::kSimMode)
    {
        fTimeMultiplier = GetSimulator()->GetSpeedMultiplier();
    }

    unsigned int iTickUpdateTime = (1000.0f * _dt * fTimeMultiplier * m_AC.GetTrackSpeed(E_AC_IDLE_TRACK));
    unsigned int iSize = pAnim->m_notes.GetSize();
    unsigned int iDelay = 0;
    const TArray<EAnimNote, TArrayERAnimAllocator>* pNotes = &pAnim->m_notes;

    unsigned int iOldDuration = m_iAnimDuration;
    unsigned int iNewDuration = iOldDuration + iTickUpdateTime;
    unsigned int iAnimDuration = pAnim->m_duration;
    bool bLooped = false;
    if (iNewDuration > iAnimDuration)
    {
        bLooped = true;
        iNewDuration = iNewDuration % iAnimDuration;
    }

    for (unsigned int i = 0; i < iSize; i++)
    {
        if ((*pNotes)[i].m_kind == anim::kSound)
        {
            iDelay = cSoundPlayer::kPreLoadTimeMS; // POTENTIAL RETAIL BUG: never reset to 0
        }

        unsigned int iModTime = (*pNotes)[i].m_time - iDelay;
        bool handleEvent = false;
        if (!bLooped && iModTime > iOldDuration && iModTime <= iNewDuration)
        {
            handleEvent = true;
        }
        else if (bLooped && !(iModTime <= iOldDuration && iModTime > iNewDuration))
        {
            handleEvent = true;
        }

        if (handleEvent)
        {
            HandleAnimationEvent((*pNotes)[i], 0);
        }
    }

    m_iAnimDuration = iNewDuration;
}

void EMidLotInstance::HandleAnimationEvent(const EAnimNote& note, unsigned int iNegTime)
{
    switch (note.m_kind)
    {
        case anim::kSound:
            HandleSoundEvent(note.m_value.c_str(), iNegTime);
            break;
        case anim::kParticle:
        case anim::kParticleContinual:
        case anim::kParticleContinualOn:
        case anim::kParticleContinualOff:
            HandleEffectsEvent(note);
            break;
    }
}

void EMidLotInstance::HandleSoundEvent(const char* eventID, unsigned int iNegTime)
{
    if (GetSoundPlayer())
    {
        GetSoundPlayer()->PlayBySource(eventID, 0, iNegTime, false);
    }
}

void EMidLotInstance::HandleEffectsEvent(const EAnimNote& pNote)
{
    const REffectsAttachment* pEffectAttachment =
        (const REffectsAttachment*)g_effectsAttachmentMan.GetRef((const char*)pNote.m_value);
    Effects::EParticleObj* pParticleObj = NULL;
    NLIteratorPtrType* it = NULL;
    if (pEffectAttachment)
    {
        it = m_pParticleObjs.Head();
        pParticleObj = FindMidLotParticleEffect(pEffectAttachment, it);
    }

    switch (pNote.m_kind)
    {
        case anim::kParticleContinualOff:
            if (pParticleObj)
            {
                m_pParticleObjs.Delete(it);
            }
            break;

        case anim::kParticle:
        case anim::kParticleContinual:
        case anim::kParticleContinualOn:
            if (pParticleObj == NULL)
            {
                Effects::EParticleObj* p = new Effects::EParticleObj;
                if (p->CreateEffects(m_mNonScaledOrient, 0.0f,
                                     EResourceManager::CalcId((const char*)pNote.m_value, true)))
                {
                    m_pParticleObjs.AddTail(p);
                }
                else
                {
                    delete p;
                }
            }
            break;
    }
}

Effects::EParticleObj* EMidLotInstance::FindMidLotParticleEffect(const REffectsAttachment* pEffectAttachment,
                                                                 NLIteratorPtrType*& it)
{
    while (it)
    {
        Effects::EParticleObj* pParticleObj = TNodeList<Effects::EParticleObj*>::GetData(it);
        if (pParticleObj->m_pEffectAttachment == pEffectAttachment)
        {
            return pParticleObj;
        }

        it = ENodeList::Next(it);
    }
    return NULL;
}

void EMidLotInstance::DoAnimation()
{
    if (!m_AC.GetNodeCount())
    {
        return;
    }

    m_AC.Compute(m_mOrient);
    DigestGeomShaderPtr* pDigest = m_instanceData.m_pDigest;
    int nDigest = m_instanceData.m_nDigest;

    if (m_AC.AnyNodesHidden())
    {
        const EACNodeState* pNodeStates = m_AC.GetNodeStates();
        for (; nDigest != 0; nDigest--, pDigest++)
        {
            signed short nNewAnimStateFlags = pDigest->m_nNodeStateFlags & ~E_ACNS_HIDDEN;
            if (pDigest->m_nNode != -1)
            {
                nNewAnimStateFlags |= pNodeStates[pDigest->m_nNode].flags & E_ACNS_HIDDEN;
            }
            pDigest->m_nNodeStateFlags = nNewAnimStateFlags;
        }
    }
    else
    {
        for (; nDigest != 0; nDigest--, pDigest++)
        {
            pDigest->m_nNodeStateFlags &= ~E_ACNS_HIDDEN;
        }
    }
}

inline void EMidLotInstance::DrawSetup(ERC* prc, InstanceData* pInstanceData)
{
    if (m_pObjectData->charID != 0)
    {
        const EMat4* modelMatrices = m_AC.GetNodeMatrices();
        int modelMatrixCount = m_AC.GetNodeCount();
        if (m_bMatsInDL)
        {
            prc->ModelMatrixList(modelMatrices, modelMatrixCount);
        }
        else
        {
            prc->ModelMatrices(modelMatrices, modelMatrixCount);
        }
    }
    else
    {
        prc->ModelMatrix(&m_mOrient);
    }

    prc->Lights(&pInstanceData->m_lights);
    prc->SetAlpha(m_instanceAlpha);
}

void EMidLotInstance::DrawDigest(ERC* prc, const DigestGeomShaderPtr* pDigest)
{
    pDigest->m_pShader->Select(prc, m_instanceData.m_materialColorOverride);
    prc->DisplayList(pDigest->m_pDL);
}

void EMidLotInstance::DrawDigests(ERC* prc, EOrderTableData& otd, bool bHasAlpha, InstanceData* pInstanceData)
{
    bool bAlpha;
    const DigestGeomShaderPtr* pDigest = pInstanceData->m_pDigest;
    int nDigest = pInstanceData->m_nDigest;
    for (int iDigest = 0; iDigest < nDigest; pDigest++, iDigest++)
    {
        const EShaderDef* pShaderDef = pDigest->m_pShader->GetShader()->GetShaderDef();
        bAlpha = false;
        if (bHasAlpha || (pDigest->m_nShaderFlags & E_SHADER_SORTALPHA) || pShaderDef->IsAlphaShader())
        {
            bAlpha = true;
        }

        if (bAlpha)
        {
            otd.sortOffset = pShaderDef->sortOffset;
            otd.sortMode = pShaderDef->shaderFlags & E_SHADER_SORT_MASK;
            if (otd.sortMode == 0)
            {
                otd.sortMode = E_SHADER_SORT_DEFAULT;
            }
            otd.callbackParam2 = iDigest;
            m_pLevel->InsertInOrderTable(otd);
        }
        else
        {
            DrawDigest(prc, pDigest);
        }
    }
}

void EMidLotInstance::DrawFinish(ERC* prc)
{
    if (m_instanceAlpha != 1.0f)
    {
        prc->SetAlpha(1.0f);
    }

    if (m_pParticleObjs.IsEmpty())
    {
        return;
    }

    NLIteratorPtrType* it = m_pParticleObjs.Head();
    while (it)
    {
        Effects::EParticleObj* pParticleObj = TNodeList<Effects::EParticleObj*>::GetData(it);
        pParticleObj->UpdateEffectPosAndAlphaFade(m_AC, 0.0f, m_mNonScaledOrient, &m_instanceData.m_boundSphere.vCenter,
                                                  1.0f);
        it = ENodeList::Next(it);
    }
}

void EMidLotInstance::Draw(ERC* prc)
{
    if (!m_instanceData.m_pModel)
    {
        return;
    }

    bool bHasAlpha = m_instanceAlpha < 1.0f;
    EOrderTableData otd;
    otd.pvPos = &m_instanceData.m_boundSphere.vCenter;
    otd.pInstance = (EInstance*)this;
    otd.m_flags = E_OTD_DIRECT_CALLBACK;
    otd.pfnCallback = MidlotOrderTableCallback;

    if (!bHasAlpha)
    {
        DrawSetup(prc, &m_instanceData);
    }
    DrawDigests(prc, otd, bHasAlpha, &m_instanceData);
    if (!bHasAlpha)
    {
        DrawFinish(prc);
    }
}

void EMidLotInstance::DrawShadow(ELevelDrawData& renderParam)
{
    if (!m_instanceData.m_pModel)
    {
        return;
    }

    if (m_pObjectData->charID != 0)
    {
        const EMat4* modelMatrices = m_AC.GetNodeMatrices();
        int modelMatrixCount = m_AC.GetNodeCount();
        if (m_bMatsInDL)
        {
            renderParam.prc->ModelMatrixList(modelMatrices, modelMatrixCount);
        }
        else
        {
            renderParam.prc->ModelMatrices(modelMatrices, modelMatrixCount);
        }
    }
    else
    {
        renderParam.prc->ModelMatrix(GetDrawMatrix());
    }

    const DigestGeomShaderPtr* pDigest = m_instanceData.m_pDigest;
    int nDigest = m_instanceData.m_nDigest;
    for (; nDigest != 0; nDigest--, pDigest++)
    {
        if (!(pDigest->m_nShaderFlags & (E_SHADER_NOSHADOW | E_SHADER_SORT_FLOOR)) &&
            !(pDigest->m_nNodeStateFlags & E_ACNS_HIDDEN))
        {
            renderParam.ChangeShaderShadow(pDigest->m_pShader);
            renderParam.prc->DisplayList(pDigest->m_pDL);
        }
    }
}

void EMidLotInstance::DrawWithShadow(ELevelDrawData& renderParam, EMat4& shadowMatrix, float shadowAlpha)
{
    if (!m_instanceData.m_pModel)
    {
        return;
    }

    if (m_pObjectData->charID != 0)
    {
        const EMat4* modelMatrices = m_AC.GetNodeMatrices();
        int modelMatrixCount = m_AC.GetNodeCount();
        if (m_bMatsInDL)
        {
            renderParam.prc->ModelMatrixList(modelMatrices, modelMatrixCount);
        }
        else
        {
            renderParam.prc->ModelMatrices(modelMatrices, modelMatrixCount);
        }
    }
    else
    {
        renderParam.prc->ModelMatrix(&m_mOrient);
    }

    renderParam.prc->Lights(&m_instanceData.m_lights);
    EShader::SetShadowAlpha(shadowAlpha);
#if defined(EA_PLATFORM_PS2)
    EPs2Shader::SetupShadowPass(renderParam.prc);
#elif !defined(EA_PLATFORM_REVOLUTION)
    renderParam.prc->SetBlendMode(E_BLEND_ZERO, E_BLEND_SRC, E_BLENDALPHA_FIX, E_BLEND_DST,
                                  ECLAMP(shadowAlpha, 0.0f, 1.0f), 0);
#endif
    renderParam.prc->Texture(_pGfx->GetShadowMapTexture(), 0);
    renderParam.prc->TextureMatrix(&shadowMatrix, E_TCSRC_POSITION, false, false, 0);

    const DigestGeomShaderPtr* pDigest = m_instanceData.m_pDigest;
    int nDigest = m_instanceData.m_nDigest;
    for (; nDigest != 0; nDigest--, pDigest++)
    {
        renderParam.prc->DisplayList(pDigest->m_pDL);
    }
}

void EMidLotInstance::MidlotOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* otd)
{
    EMidLotInstance* pInstance = (EMidLotInstance*)otd->pInstance;
    const DigestGeomShaderPtr* pDigest = pInstance->m_instanceData.m_pDigest + otd->callbackParam2;
    if (pDigest->m_nShaderFlags & E_SHADER_SORT_SKYDOME)
    {
        ERLevel* pLevel = _pEngine->GetCurrentLevel();
        if (pLevel)
        {
            otd->pLights = &pLevel->m_skydomeLights;
            renderParam.Lights(otd->pLights);
            otd->pmOrient = (const EMat4*)&renderParam;
            otd->pvPos = &s_vDistantPointToForceSkySortOrder;
        }
    }

    pInstance->DrawSetup(renderParam.prc, &pInstance->m_instanceData);
    pInstance->DrawDigest(renderParam.prc, pDigest);
    pInstance->DrawFinish(renderParam.prc);
}

unsigned int EMidLotInstance::VisibilityTest(E3DWindow& win)
{
    if (m_visMidFlags == E_VIS_CULLED)
    {
        return E_VIS_CULLED;
    }
    return win.Test(m_bPos);
}

void EMidLotInstance::SetupBounds()
{
    if (!m_instanceData.m_pModel)
    {
        return;
    }

    float newScaler = m_instanceData.m_pModel ? m_instanceData.m_pModel->m_scaler : 1.0f;
    EMat4 mOrient(m_mOrient);
    mOrient.PreScale(newScaler);
    m_instanceData.m_pModel->CalcOrientedBoundSphere(mOrient, m_instanceData.m_boundSphere);
    EBound3 b;
    m_instanceData.m_pModel->CalcOrientedBoundBox(mOrient, b);
    m_bPos = b;
}

void EMidLotInstance::FreezeAnimation() { m_bFreezeAnimation = true; }

void EMidLotInstance::LightingCalculation()
{
    const DigestGeomShaderPtr* pDigest = m_instanceData.m_pDigest;
    ELights& lightsOut = m_instanceData.m_lights;

    if (pDigest && (pDigest->m_nShaderFlags & E_SHADER_SORT_SKYDOME))
    {
        lightsOut = m_pLevel->m_skydomeLights;
        if (pDigest->m_nShaderFlags & E_SHADER_ALTLIGHTS)
        {
            m_instanceData.m_lights2 = m_pLevel->m_skydomeLights;
        }
    }
    else
    {
        EVec3 vTargetPos(m_instanceData.m_boundSphere.vCenter);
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
}

void EMidLotInstance::Deallocate()
{
    SAFE_DEL_REF(m_instanceData.m_pModel);
    for (int i = 0; i < m_instanceData.m_nDigest; i++)
    {
        m_instanceData.m_pDigest[i].m_pShader->DelRef();
    }
    m_instanceData.m_nDigest = 0;
    MainHeap()->Free(m_instanceData.m_pDigest);
    m_instanceData.m_pDigest = NULL;
}

void EMidLotInstance::SafeDelete()
{
    Deallocate();
    delete this;
}

void EMidLotInstance::ReplaceShader()
{
    if (m_pObjectData->searchShaderID == 0 || m_pObjectData->replaceShaderID == 0)
    {
        return;
    }

    for (int i = 0; i < m_instanceData.m_nDigest; i++)
    {
        if (m_instanceData.m_pDigest[i].m_pShader->GetResId() == m_pObjectData->searchShaderID)
        {
            m_instanceData.m_pDigest[i].m_pShader->DelRef();
            m_instanceData.m_pDigest[i].m_pShader = _shaderman.AddRef(m_pObjectData->replaceShaderID, NULL, 0);
            break;
        }
    }
}
