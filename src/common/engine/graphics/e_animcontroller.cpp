#include "common/engine/graphics/e_graphics.h"
#include <EABase/eabase.h>
#include "common/engine/resource/e_rmodel.h"
#include "common/engine/graphics/e_quadtree.h"
#include "common/engine/resource/e_rcharacter.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "common/engine/core/e_engine.h"
#include "common/base/e_standard_macros.h"
#include "common/engine/graphics/e_animnodedatapos.h"
#include "common/engine/graphics/eactracknodestreams.h"
#include "common/base/core/e_rotdecomp.h"
#include "common/base/core/e_rotdecomp1dof.h"
#include "common/base/core/e_vec3decomp.h"
#include "common/base/core/scalardecomp.h"
#include "common/base/core/e_visinfodecomp.h"
#include "common/engine/graphics/e_morphweightchannelnodedatapos.h"
#include "common/engine/resource/e_ranim.h"
#include "common/base/core/e_redblacktree.h"
#include "common/base/core/e_nodelist.h"
#include "common/base/core/e_array.h"
#include "common/base/core/e_bound3.h"
#include "common/base/core/e_mat4.h"
#include "common/engine/utility/e_frag.h"
#include "common/engine/resource/e_rmodel.h"
#include "target/game/assets/characters.h"

float kEACDefaultBlendTime = 0.2f;
static const float kBlendZRotationCutoff = ANGLE_DTOR(85.0f);
EA_ALIGNED(EACNodeState, tempNodeStates[3][128], 32);
EA_ALIGNED(float, tempMorphWeightStates[3][EACAttributeStates::kNumMorphWeights], 32);

EACTrack::EACTrack()
{
    pfnUpdateCallback = NULL;
    pfnComputeCallback = NULL;
    pfnCleanupCallback = NULL;
    time = 0.0f;
    pos = 0.0f;
    speed = 1.0f;
    animDef.fps = 1.0f;
    blendType = 0;
    blendU = 0.0f;
    nodeStreams = NULL;
    morphWeightStreams.Deallocate();
    phaseLockMaster = -1;
    phaseLockOffset = 0.0f;
    intensity = 1.0f;
    blendFactors = NULL;
    active = false;
    animID = 0;
    flags = E_AC_NO_TRACK;
    cleanupFlags = 0;
    cleanupParam = 0;
    scale = 1.0f;
}

EAnimController::EAnimController()
{
    m_flags = E_AC_ENABLED;
    m_executingTrack = -1;
    m_numOutgoingTracks = 0;
    m_numMainTracks = 0;
    m_numBlendTracks = 0;
    m_numAllTracks = 0;
    m_pTracks = NULL;
    m_outgoingOrder = NULL;
    m_currentFrameAttributeStates.m_nodeStates = NULL;
    m_currentFrameAttributeStates.m_usingMorphWeights = false;
    m_currentFrameAttributeStates.m_morphWeightStates = NULL;
    m_mNodes = NULL;
    m_mInvNodes = NULL;
    m_mDisabledNodes = NULL;
    m_mPreAllocatedNodes[0] = NULL;
    m_mPreAllocatedNodes[1] = NULL;
    m_pRCharacter = NULL;
    m_lastUpdateFrame = m_lastAllocFrame = m_lastComputeFrame = m_lastInverseFrame = -1;
    m_globalSpeed = 1.0f;
    m_nonUniformScale = false;
    m_mDisabledNodes = NULL;
    m_pfnPostComputeCallback = NULL;
    m_postComputeUserParam = 0;
    m_modelScaler = 1.0f;
    m_mPreAllocatedNodes[1] = NULL;
    m_mPreAllocatedNodes[0] = NULL;
    m_bDoUpdate = true;
    m_drawOverride = false;
    m_mirrorAxis = E_AC_X_AXIS;
    m_RootTransBone = -1;
    m_RootRotBone = -1;
}

EAnimController::~EAnimController() { Deallocate(); }

void EAnimController::Deallocate()
{
    StopAllTracks();
    DeallocateNodes();
    if (m_currentFrameAttributeStates.m_nodeStates)
    {
        MainHeap()->Free(m_currentFrameAttributeStates.m_nodeStates);
        m_currentFrameAttributeStates.m_nodeStates = NULL;
    }
    if (m_currentFrameAttributeStates.m_morphWeightStates)
    {
        MainHeap()->Free(m_currentFrameAttributeStates.m_morphWeightStates);
        m_currentFrameAttributeStates.m_morphWeightStates = NULL;
    }
    if (m_pTracks)
    {
        SAFE_DELETE_ARR(m_pTracks);
    }
    if (m_outgoingOrder)
    {
        MainHeap()->Free(m_outgoingOrder);
        m_outgoingOrder = NULL;
    }
    m_numOutgoingTracks = 0;
    m_executingTrack = -1;
    m_numMainTracks = 0;
    m_numBlendTracks = 0;
    m_numAllTracks = 0;
    m_pRCharacter = NULL;
}

void EAnimController::DeallocateNodes()
{
    if (m_mDisabledNodes)
    {
        _pGfx->Flush();
        MainHeap()->Free(m_mDisabledNodes);
        m_mDisabledNodes = NULL;
    }
    if (m_mPreAllocatedNodes[0] || m_mPreAllocatedNodes[1])
    {
        _pGfx->Flush();
        for (int i = 0; i < kNumPreAllocatedNodes; i++)
        {
            MainHeap()->Free(m_mPreAllocatedNodes[i]);
            m_mPreAllocatedNodes[i] = NULL;
        }
    }
    m_lastAllocFrame = -1;
    m_mNodes = NULL;
}

void EAnimController::Init(unsigned int characterId, eAnimatedObjectType animatedType, unsigned int flags)
{
    int nodeArraySize;
    int i;
    int j;
    int numNodes;
    Deallocate();
    m_pRCharacter = _characterman.AddRef(characterId, NULL, 0);
    m_flags = flags | (m_flags & E_AC_ENABLED);
    if (GetNodeCount() > 0)
    {
        nodeArraySize = GetNodeCount() * sizeof(EMat4);
        for (i = 0; i < kNumPreAllocatedNodes; i++)
        {
            m_mPreAllocatedNodes[i] = (EMat4*)MainHeap()->MallocAlignedWrapper(nodeArraySize, 16, 0, 0);
            if (m_mPreAllocatedNodes[i])
            {
                for (j = 0; j < GetNodeCount(); j++)
                {
                    m_mPreAllocatedNodes[i][j].Id();
                }
            }
        }
        m_mNodes = m_mPreAllocatedNodes[0];
        numNodes = GetNodeCount();
        m_currentFrameAttributeStates.m_nodeStates = (EACNodeState*)MainHeap()->MallocAlignedWrapper(
            numNodes * sizeof(*m_currentFrameAttributeStates.m_nodeStates), 16, 0, 0);
        if (m_currentFrameAttributeStates.m_nodeStates)
        {
            numNodes = GetNodeCount();
            for (j = 0; j < numNodes; j++)
            {
                m_currentFrameAttributeStates.m_nodeStates[j].Reset();
            }
        }
    }
    m_currentFrameAttributeStates.m_usingMorphWeights = false;
    m_currentFrameAttributeStates.m_morphWeightStates = (float*)MainHeap()->MallocAlignedWrapper(
        EACAttributeStates::kNumMorphWeights * sizeof(*m_currentFrameAttributeStates.m_morphWeightStates), 16, 0, 0);
    if (m_currentFrameAttributeStates.m_morphWeightStates)
    {
        memset(m_currentFrameAttributeStates.m_morphWeightStates, 0,
               EACAttributeStates::kNumMorphWeights * sizeof(*m_currentFrameAttributeStates.m_morphWeightStates));
    }
    switch (animatedType)
    {
        case E_AC_SIM_TYPE:
            m_numMainTracks = 6;
            m_numBlendTracks = 9;
            break;
        case E_AC_OBJECT_TYPE:
            m_numMainTracks = 3;
            m_numBlendTracks = 0;
            break;
        case E_AC_CAMERA_TYPE:
            m_numMainTracks = 3;
            m_numBlendTracks = 0;
            break;
        case E_AC_CAS_TYPE:
            m_numMainTracks = 3;
            m_numBlendTracks = 0;
            break;
        case E_AC_HOUSE_SELECT_MAP_TYPE:
            m_numMainTracks = 3;
            m_numBlendTracks = 0;
            break;
        case E_AC_SINGLE_ANIM_TYPE:
            m_numMainTracks = 1;
            m_numBlendTracks = 0;
            break;
        case E_AC_OBJECT_WITH_OVERLAY_TYPE:
            m_numMainTracks = 3;
            m_numBlendTracks = 1;
            break;
        default:
            m_numMainTracks = 6;
            m_numBlendTracks = 9;
            break;
    }
    m_numAllTracks = m_numMainTracks + m_numBlendTracks;
    if (m_numAllTracks > 0)
    {
        m_pTracks = new EACTrack[m_numAllTracks];
    }
    if (m_numMainTracks - 1 > 0)
    {
        m_outgoingOrder = (char*)MainHeap()->MallocWrapper(m_numMainTracks - 1, 0);
    }
    else
    {
        m_outgoingOrder = NULL;
    }
    if (m_pTracks)
    {
        if (m_outgoingOrder)
        {
            memset(m_outgoingOrder, -1, m_numMainTracks - 1);
        }
        for (i = 0; i < m_numAllTracks; i++)
        {
            m_pTracks[i].id = i;
            if (i > m_numMainTracks - 1)
            {
                m_pTracks[i].flags = GetNonMainTrackFlagFromIndex(i);
            }
        }
    }
    else
    {
        if (m_outgoingOrder)
        {
            MainHeap()->Free(m_outgoingOrder);
            m_outgoingOrder = NULL;
        }
        m_numMainTracks = 0;
        m_numBlendTracks = 0;
        m_numAllTracks = 0;
    }
    UpdateEnableBoneTranslationFlag();
}

void EAnimController::Shutdown() { Deallocate(); }

eTrackFlags EAnimController::GetNonMainTrackFlagFromIndex(int index)
{
    if (index == m_numMainTracks)
    {
        return E_AC_IDLE_OVERLAY_TRACK;
    }
    if (index == m_numMainTracks + 1)
    {
        return E_AC_PASSIVE_INFLUENCE_TRACK;
    }
    if (index == m_numMainTracks + 2)
    {
        return E_AC_AWARENESS_ANIM_TRACK;
    }
    if (index == m_numMainTracks + 3)
    {
        return E_AC_CARRY_TRACK;
    }
    if (index == m_numMainTracks + 4)
    {
        return E_AC_AUTO_CARRY_TRACK;
    }
    if (index == m_numMainTracks + 5)
    {
        return E_AC_HAPPY_SAD_TRACK;
    }
    if (index == m_numMainTracks + 6)
    {
        return E_AC_AWARENESS_PROCEDURAL_TRACK;
    }
    if (index == m_numMainTracks + 7)
    {
        return E_AC_FX_TRACK;
    }
    if (index == m_numMainTracks + 8)
    {
        return E_AC_MOVE_CURVE_TRACK;
    }
    return E_AC_NO_TRACK;
}

void FreeWithAllocator(TArrayDefaultAllocator* allocators, int i, void* p) { allocators[i].Free(p); }

bool EAnimController::IsTrackValid(eTrackFlags flags)
{
    int idx = GetTrackIndex(flags);
    if (idx == -1)
    {
        return false;
    }
    return m_pTracks[idx].active == true;
}

void EAnimController::SuspendTrack(EACTrack* pTrack)
{
    if (pTrack && pTrack->active == true)
    {
        pTrack->flags |= E_AC_SUSPENDED_TRACK;
    }
}

void EAnimController::SuspendTrack(eTrackFlags flags)
{
    EACTrack* pTrack = GetTrack(flags);
    if (pTrack && pTrack->active == true)
    {
        pTrack->flags |= E_AC_SUSPENDED_TRACK;
    }
}

void EAnimController::ResumeTrack(eTrackFlags flags)
{
    EACTrack* pTrack = GetTrack(flags);
    if (pTrack && pTrack->active == true)
    {
        pTrack->flags &= ~E_AC_SUSPENDED_TRACK;
    }
}

void EAnimController::CalcOrientMatrix(const EVec3& vPosIn,
                                       const EVec3& vRotIn,
                                       const EVec3& vScaleIn,
                                       EMat4& mOrientOut)
{
    mOrientOut.Scale(vScaleIn);
    if (vRotIn[0] != 0.0f)
    {
        mOrientOut.PostRotateX(vRotIn.x);
    }
    if (vRotIn[1] != 0.0f)
    {
        mOrientOut.PostRotateY(vRotIn.y);
    }
    if (vRotIn[2] != 0.0f)
    {
        mOrientOut.PostRotateZ(vRotIn.z);
    }
    mOrientOut.PostTranslate(vPosIn);
}

void EAnimController::Update(EVec3* pvPosInOut, EVec3* pvRotInOut, EVec3 vScaleIn)
{
    m_lastUpdateFrame = _framecount;
    if ((m_flags >> 1) & 1)
    {
        m_nAccumNodeStateFlags = 0;
        EA_ALIGNED(EVec3, vAccumPos, 4)(0.0f);
        EVec3 vAccumRot(0.0f);
        TNodeList<EACEventRange*> eventRanges;
        int i;
        bool bHasSlaves = false;
        for (i = 0; i < m_numAllTracks; i++)
        {
            if (m_pTracks[i].active == true)
            {
                if (m_pTracks[i].phaseLockMaster == -1)
                {
                    UpdateTrack(&m_pTracks[i], vAccumPos, vAccumRot, eventRanges);
                }
                else
                {
                    bHasSlaves = true;
                }
            }
        }
        if (bHasSlaves == true)
        {
            for (i = 0; i < m_numAllTracks; i++)
            {
                if (m_pTracks[i].active == true)
                {
                    if (m_pTracks[i].phaseLockMaster != -1)
                    {
                        UpdateTrack(&m_pTracks[i], vAccumPos, vAccumRot, eventRanges);
                    }
                }
            }
        }
        if (pvPosInOut)
        {
            vAccumPos = vAccumPos.Mult(vScaleIn);
            if (pvRotInOut)
            {
                EVec3 vTransRot;
                vTransRot.x = pvRotInOut->x + 0.5f * vAccumRot.x;
                vTransRot.y = pvRotInOut->y + 0.5f * vAccumRot.y;
                vTransRot.z = pvRotInOut->z + 0.5f * vAccumRot.z;
                if (vTransRot.x != 0.0f)
                {
                    EMat4 mRotX;
                    mRotX.RotateX(vTransRot.x);
                    vAccumPos = mRotX * vAccumPos;
                }
                if (((const EVec3&)vTransRot).y != 0.0f)
                {
                    EMat4 mRotY;
                    mRotY.RotateY(vTransRot.y);
                    vAccumPos = mRotY * vAccumPos;
                }
                if (((const EVec3&)vTransRot).z != 0.0f)
                {
                    EMat4 mRotZ;
                    mRotZ.RotateZ(vTransRot.z);
                    vAccumPos = mRotZ * vAccumPos;
                }
            }
            *pvPosInOut += vAccumPos;
        }
        if (pvRotInOut)
        {
            *pvRotInOut += vAccumRot;
        }
    }
}

void EAnimController::ProcessEvents(TNodeList<EACEventRange*>& eventRanges, bool addToRunList)
{
    m_eventsToRun.RemoveAll();
    NLIteratorPtrType* i = eventRanges.Head();
    while (i)
    {
        EACEventRange* r = eventRanges.GetData(i);
        if (addToRunList)
        {
            float minrange;
            float maxrange;
            if (r->a <= r->b)
            {
                minrange = r->a;
                maxrange = r->b;
            }
            else
            {
                minrange = r->b;
                maxrange = r->a;
            }
            TArray<EAnimEvent, TArrayERAnimAllocator>& events = r->pTrack->pRAnim->m_events;
            int nEvents = events.GetSize();
            for (int cEvent = 0; cEvent < nEvents; cEvent++)
            {
                float frame = events[cEvent].frame;
                if (frame >= minrange && frame <= maxrange && frame != r->pTrack->lastEventPos)
                {
                    m_eventsToRun.ENodeList::AddTail((unsigned int)&events[cEvent]);
                }
            }
        }
        r->pTrack->lastEventPos = r->b;
        i = eventRanges.Next(i);
    }
    eventRanges.DeleteAll();
}
static inline void AddEventRange(TNodeList<EACEventRange*>& ranges, EACTrack* pTrack, float start, float end)
{
    EACEventRange* pRange = new EACEventRange;
    if (pRange)
    {
        pRange->pTrack = pTrack;
        pRange->a = start;
        pRange->b = end;
        ranges.AddTail(pRange);
    }
}

void EAnimController::UpdateTrack(EACTrack* pTrack,
                                  EVec3& vAccumPos,
                                  EVec3& vAccumRot,
                                  TNodeList<EACEventRange*>& eventRanges)
{
    if (!pTrack->active)
    {
        return;
    }
    pTrack->flags &= ~E_AC_TRACK_NEWLY_STARTED;
    if (pTrack->pRAnim.Ptr())
    {
        TNodeList<EACEventRange*> trackEventRanges;
        if (pTrack->blendType)
        {
            BlendTrackIntensity(pTrack);
            if (!pTrack->active)
            {
                return;
            }
        }
        float intensity = pTrack->intensity;
        if (pTrack->flags & E_AC_MAIN_TRACK)
        {
            intensity = 1.0f;
        }
        bool bEvents = intensity > 0.0f && pTrack->pRAnim->m_events.GetSize() != 0;
        unsigned int accumTransFlags = pTrack->animDef.flags & E_ANIMDEF_ACCUM_TRANS_MASK;
        EVec3 vDelta(0.0f);
        float setPos = 0.0f;
        if (pTrack->lastPos == -1.0f)
        {
            pTrack->lastPos = pTrack->pos;
        }
        if (pTrack->phaseLockMaster == -1 && pTrack->lastSetPosFrame == _framecount)
        {
            setPos = pTrack->pos;
            pTrack->pos = pTrack->lastPos;
        }
        EVec3 vLastTrans;
        if (accumTransFlags)
        {
            vLastTrans = GetAnimRootNodeTrans(pTrack);
        }
        else
        {
            vLastTrans = EVec3(0.0f);
        }
        float lengthm1 = pTrack->pRAnim->m_nFrames - 1;
        bool destroy = false;
        float prevPos = pTrack->pos;
        if (pTrack->phaseLockMaster == -1 && pTrack->lastSetPosFrame != _framecount)
        {
            pTrack->pos = prevPos + pTrack->animDef.fps * (pTrack->speed * (_dt * m_globalSpeed));
            if (pTrack->pos > lengthm1)
            {
                pTrack->animComplete = true;
                switch (pTrack->animDef.endAction)
                {
                    case 0:
                        if (bEvents)
                        {
                            AddEventRange(trackEventRanges, pTrack, prevPos, lengthm1);
                        }
                        if (accumTransFlags)
                        {
                            float changedPos = pTrack->pos;
                            pTrack->pos = lengthm1;
                            EVec3 vEndTrans = GetAnimRootNodeTrans(pTrack);
                            vDelta += vEndTrans - vLastTrans;
                            pTrack->pos = 0.0f;
                            vLastTrans = GetAnimRootNodeTrans(pTrack);
                            pTrack->pos = changedPos;
                        }
                        while (pTrack->pos > lengthm1)
                        {
                            pTrack->pos -= lengthm1;
                        }
                        if (pTrack->pos < 0.0f)
                        {
                            pTrack->pos = 0.0f;
                        }
                        if (bEvents)
                        {
                            AddEventRange(trackEventRanges, pTrack, 0.0f, pTrack->pos);
                        }
                        break;
                    case 1:
                        pTrack->pos = lengthm1;
                        if (bEvents)
                        {
                            AddEventRange(trackEventRanges, pTrack, prevPos, lengthm1);
                        }
                        break;
                    case 2:
                        pTrack->pos = lengthm1;
                        destroy = true;
                        break;
                }
            }
            else
            {
                const float& startPos = 0.0f;
                if (pTrack->pos < startPos)
                {
                    pTrack->animComplete = true;
                    switch (pTrack->animDef.endAction)
                    {
                        case 0:
                            if (bEvents)
                            {
                                AddEventRange(trackEventRanges, pTrack, prevPos, 0.0f);
                            }
                            if (accumTransFlags)
                            {
                                float changedPos = pTrack->pos;
                                pTrack->pos = 0.0f;
                                EVec3 vEndTrans = GetAnimRootNodeTrans(pTrack);
                                vDelta += vEndTrans - vLastTrans;
                                pTrack->pos = lengthm1;
                                vLastTrans = GetAnimRootNodeTrans(pTrack);
                                pTrack->pos = changedPos;
                            }
                            while (pTrack->pos < 0.0f)
                            {
                                pTrack->pos += lengthm1;
                            }
                            if (pTrack->pos >= lengthm1)
                            {
                                pTrack->pos = lengthm1;
                            }
                            if (bEvents)
                            {
                                AddEventRange(trackEventRanges, pTrack, lengthm1, pTrack->pos);
                            }
                            break;
                        case 1:
                            pTrack->pos = startPos;
                            if (bEvents)
                            {
                                AddEventRange(trackEventRanges, pTrack, prevPos, startPos);
                            }
                            break;
                        case 2:
                            pTrack->pos = startPos;
                            break;
                    }
                }
                else if (bEvents)
                {
                    AddEventRange(trackEventRanges, pTrack, prevPos, pTrack->pos);
                }
            }
        }
        else
        {
            setPos = pTrack->phaseLockMaster == -1 ? setPos : GetSlavePos(pTrack, &m_pTracks[pTrack->phaseLockMaster]);
            if (setPos != prevPos)
            {
                float newPos = setPos;
                float distFromLastForward;
                float distFromLastBackward;
                if (newPos > prevPos)
                {
                    distFromLastForward = newPos - prevPos;
                    distFromLastBackward = prevPos + (lengthm1 - newPos);
                }
                else
                {
                    distFromLastForward = newPos + (lengthm1 - prevPos);
                    distFromLastBackward = prevPos - newPos;
                }
                if (distFromLastForward < distFromLastBackward)
                {
                    if (newPos < pTrack->pos)
                    {
                        pTrack->pos = lengthm1;
                        if (bEvents)
                        {
                            AddEventRange(trackEventRanges, pTrack, prevPos, lengthm1);
                            AddEventRange(trackEventRanges, pTrack, 0.0f, newPos);
                        }
                        if (accumTransFlags)
                        {
                            EVec3 vEndTrans = GetAnimRootNodeTrans(pTrack);
                            vDelta += vEndTrans - vLastTrans;
                            pTrack->pos = 0.0f;
                            vLastTrans = GetAnimRootNodeTrans(pTrack);
                        }
                    }
                    else if (bEvents)
                    {
                        AddEventRange(trackEventRanges, pTrack, prevPos, newPos);
                    }
                }
                else
                {
                    if (newPos > pTrack->pos)
                    {
                        pTrack->pos = 0.0f;
                        if (bEvents)
                        {
                            AddEventRange(trackEventRanges, pTrack, prevPos, 0.0f);
                            AddEventRange(trackEventRanges, pTrack, lengthm1, newPos);
                        }
                        if (accumTransFlags)
                        {
                            EVec3 vEndTrans = GetAnimRootNodeTrans(pTrack);
                            vDelta += vEndTrans - vLastTrans;
                            pTrack->pos = lengthm1;
                            vLastTrans = GetAnimRootNodeTrans(pTrack);
                        }
                    }
                    else if (bEvents)
                    {
                        AddEventRange(trackEventRanges, pTrack, prevPos, newPos);
                    }
                }
                pTrack->pos = newPos;
            }
        }
        if (destroy)
        {
            DeactivateTrack(pTrack);
        }
        else
        {
            pTrack->lastPos = pTrack->pos;
            if (pTrack->blendFactors)
            {
                intensity *= pTrack->blendFactors[0];
            }
            if (accumTransFlags)
            {
                EVec3 vFinalTrans = GetAnimRootNodeTrans(pTrack);
                vDelta += vFinalTrans - vLastTrans;
                for (int d = 0; d < 3; d++)
                {
                    if (pTrack->animDef.flags & (E_ANIMDEF_ACCUM_TRANS_X << d))
                    {
                        if (pTrack->animDef.flags & E_ANIMDEF_LAYER)
                        {
                            vAccumPos[d] += intensity * vDelta[d];
                        }
                        else
                        {
                            vAccumPos[d] = BlendFloat(intensity, vAccumPos[d], vDelta[d]);
                        }
                    }
                    else if (!(pTrack->animDef.flags & E_ANIMDEF_LAYER))
                    {
                        vAccumPos[d] = BlendFloat(intensity, vAccumPos[d], 0.0f);
                    }
                }
            }
            else if (!(pTrack->animDef.flags & E_ANIMDEF_LAYER))
            {
                vAccumPos.Lerp(intensity, vAccumPos, _vZero);
            }
            if (bEvents)
            {
                if (!(pTrack->animDef.flags & E_ANIMDEF_LAYER) && intensity == 1.0f)
                {
                    ProcessEvents(eventRanges, false);
                }
                eventRanges.AddTail(trackEventRanges);
            }
        }
    }
    else if (pTrack->pfnUpdateCallback)
    {
        pTrack->pfnUpdateCallback(pTrack->userParam, pTrack, m_pRCharacter.Ptr(), vAccumPos, vAccumRot);
    }
}

float EAnimController::GetSlavePos(EACTrack* pTrack, EACTrack* pMasterTrack)
{
    float lengthm1 = pTrack->pRAnim->m_nFrames - 1;
    float masterLengthM1 = pMasterTrack->pRAnim->m_nFrames - 1;
    float newPos = pTrack->phaseLockOffset + pMasterTrack->pos / masterLengthM1;
    while (newPos > 1.0f)
    {
        newPos -= 1.0f;
    }
    return newPos * lengthm1;
}

inline bool EAnimController::AnimateTrack(EACTrack* pTrack, EACAttributeStates& attributeStates, const EMat4* pOrient)
{
    bool animated = false;
    if (!(pTrack->flags & E_AC_SUSPENDED_TRACK))
    {
        if (pTrack->active == true && pTrack->pRAnim && pTrack->intensity > 0.0f)
        {
            Animate(pTrack, attributeStates);
            if (pTrack->flags & E_AC_MIRROR_IMMEDIATE)
            {
                MirrorBones(attributeStates.m_nodeStates);
            }
            animated = true;
        }
        else if (pTrack->pfnComputeCallback)
        {
            pTrack->pfnComputeCallback(pTrack->userParam, pTrack, *pOrient, m_pRCharacter.Ptr(),
                                       m_currentFrameAttributeStates.m_nodeStates);
        }
    }
    return animated;
}

void EAnimController::Compute(const EMat4& mOrient, int frame)
{
    EACTrack* pSrcTrack = NULL;
    int firstActiveTrack;
    int firstTrackId;
    if (IsComputeNeeded(firstActiveTrack, frame))
    {
        if (firstActiveTrack < m_numAllTracks)
        {
            memset(m_currentFrameAttributeStates.m_morphWeightStates, 0,
                   EACAttributeStates::kNumMorphWeights * sizeof(*m_currentFrameAttributeStates.m_morphWeightStates));
            EACAttributeStates srcTrackAttributeStates;
            EACTrack* pTrack = GetFirstTrack(firstTrackId);
            AvoidInitialization(firstTrackId, pTrack);
            m_nonUniformScale = false;
            AnimateTrack(pTrack, m_currentFrameAttributeStates, NULL);
            FindAndBlendStaticallyBlendedTracks(pTrack);
            ComputeBlendOutgoingTracks(srcTrackAttributeStates, pSrcTrack);
            if (pSrcTrack)
            {
                BlendTrackAttributes(pSrcTrack, srcTrackAttributeStates, m_currentFrameAttributeStates);
            }
            if (IsMirrorNeeded())
            {
                MirrorBones(m_currentFrameAttributeStates.m_nodeStates);
            }
            BlendAllOverlayTracks(srcTrackAttributeStates, mOrient);
            ComputeMatrices(mOrient);
            if (m_pfnPostComputeCallback)
            {
                m_pfnPostComputeCallback(m_postComputeUserParam, mOrient, m_pRCharacter.Ptr(), m_mNodes);
            }
        }
    }
}

void EAnimController::CalcTightBoundBox(const EMat4& mOrient, EBound3& bOut, bool* includeNodes)
{
    Compute(mOrient, _framecount);
    bOut.vMin = bOut.vMax = EVec3(0.0f);
    bool first = true;
    for (int i = 0; i < GetNodeCount(); i++)
    {
        if (includeNodes && !includeNodes[i])
        {
            continue;
        }
        EVec3 v = CalcNodePos(i);
        if (first)
        {
            first = false;
            bOut = v;
        }
        else
        {
            bOut += v;
        }
    }
}

void EAnimController::AnimateSpecial(ERAnim* pAnim,
                                     float pos,
                                     EACTrackNodeStreams* pNodeStreams,
                                     EACNodeState* pNodeState,
                                     EAnimNodeDataPos* pNodeDataPos,
                                     EACNodeState& newNodeState)
{
    int visibility = pNodeDataPos->visibility;
    if (visibility != 0 && !(pNodeState->flags & E_ACNS_VISIBILITY_OVERRIDE))
    {
        bool isVisible;
        if (visibility > 0)
        {
            isVisible = pAnim->m_constantData[visibility] != 0.0f;
        }
        else if (pNodeStreams->pVisInfoDecomp)
        {
            isVisible = pNodeStreams->pVisInfoDecomp->GetFrame(pos);
        }
        else
        {
            isVisible = true;
        }
        if (isVisible)
        {
            newNodeState.flags &= ~E_ACNS_HIDDEN;
        }
        else
        {
            newNodeState.flags |= E_ACNS_HIDDEN;
        }
    }
    int lightColor = pNodeDataPos->lightColor;
    if (lightColor != 0)
    {
        newNodeState.flags |= E_ACNS_LIGHT_COLOR;
        if (lightColor > 0)
        {
            newNodeState.lightColor.Set(pAnim->m_constantData[lightColor], pAnim->m_constantData[lightColor + 1],
                                        pAnim->m_constantData[lightColor + 2]);
        }
        else if (pNodeStreams->pLightColorDecomp)
        {
            newNodeState.lightColor.SetEVec3(pNodeStreams->pLightColorDecomp->GetFrame(pos));
        }
        else
        {
            newNodeState.lightColor.SetEVec3(EVec3(1.0f, 1.0f, 1.0f));
            newNodeState.flags &= ~E_ACNS_LIGHT_COLOR;
        }
    }
    else
    {
        newNodeState.lightColor.SetEVec3(EVec3(1.0f, 1.0f, 1.0f));
    }
    int lightIntensity = pNodeDataPos->lightIntensity;
    if (lightIntensity != 0)
    {
        newNodeState.flags |= E_ACNS_LIGHT_INTENSITY;
        if (lightIntensity > 0)
        {
            newNodeState.lightIntensity = pAnim->m_constantData[lightIntensity];
        }
        else if (pNodeStreams->pLightIntensityDecomp)
        {
            newNodeState.lightIntensity = pNodeStreams->pLightIntensityDecomp->GetFrame(pos);
        }
        else
        {
            newNodeState.lightIntensity = 1.0f;
            newNodeState.flags &= ~E_ACNS_LIGHT_INTENSITY;
        }
    }
    else
    {
        newNodeState.lightIntensity = 1.0f;
    }
    int lightAttenuationStart = pNodeDataPos->lightAttenuationStart;
    if (lightAttenuationStart != 0)
    {
        newNodeState.flags |= E_ACNS_LIGHT_ATTENUATION;
        if (lightAttenuationStart > 0)
        {
            newNodeState.lightAttenuationStart = pAnim->m_constantData[lightAttenuationStart];
        }
        else if (pNodeStreams->pLightAttenuationStartDecomp)
        {
            newNodeState.lightAttenuationStart = pNodeStreams->pLightAttenuationStartDecomp->GetFrame(pos);
        }
        else
        {
            newNodeState.flags &= ~E_ACNS_LIGHT_ATTENUATION;
            newNodeState.lightAttenuationStart = 10.0f;
        }
    }
    else
    {
        newNodeState.lightAttenuationStart = 10.0f;
    }
    int cameraFOV = pNodeDataPos->cameraFOV;
    if (cameraFOV != 0)
    {
        newNodeState.flags |= E_ACNS_CAMERA_FOV;
        if (cameraFOV > 0)
        {
            newNodeState.cameraFOV = pAnim->m_constantData[cameraFOV];
        }
        else if (pNodeStreams->pCameraFOVDecomp)
        {
            newNodeState.cameraFOV = pNodeStreams->pCameraFOVDecomp->GetFrame(pos);
        }
        else
        {
            newNodeState.cameraFOV = 0.0f;
            newNodeState.flags &= ~E_ACNS_CAMERA_FOV;
        }
    }
    else
    {
        newNodeState.cameraFOV = 0.0f;
    }
}

void EAnimController::BlendTrackAttributes(EACTrack* pTrack,
                                           const EACAttributeStates& srcAttributeStates,
                                           EACAttributeStates& destAttributeStates)
{
    float intensity = pTrack->intensity;
    EACNodeState* pSrcNodeState = srcAttributeStates.m_nodeStates;
    EACNodeState* pDestNodeState = destAttributeStates.m_nodeStates;
    unsigned int layer = pTrack->animDef.flags & E_ANIMDEF_LAYER;
    int nNodes = GetNodeCount();
    for (int cNode = 0; cNode < nNodes; cNode++)
    {
        float trackIntensity = intensity;
        if (pTrack->blendFactors)
        {
            trackIntensity = intensity * pTrack->blendFactors[cNode];
        }
        if (trackIntensity != 0.0f)
        {
            if (layer)
            {
                Layer(trackIntensity, *pDestNodeState, *pSrcNodeState);
            }
            else if (trackIntensity == 1.0f)
            {
                *pDestNodeState = *pSrcNodeState;
            }
            else
            {
                EVec3 vAxis(0.0f, 0.0f, 1.0f);
                float xRot;
                float yRot;
                EVec3 vHoldValue = pDestNodeState->vTrans;
                float zRot = pDestNodeState->qRot.ExtractAxisRotation(vAxis);
                float deltaZRot = pSrcNodeState->qRot.ExtractAxisRotation(vAxis);
                Blend(trackIntensity, *pDestNodeState, *pSrcNodeState);
                if (m_RootRotBone != m_RootTransBone || m_pRCharacter->GetResId() == kCharacter_mchimp ||
                    m_pRCharacter->GetResId() == kCharacter_hboar)
                {
                    if ((pTrack->flags & E_AC_SHUFFLE_TRACK) && cNode == m_RootRotBone)
                    {
                        zRot = intensity * deltaZRot;
                        vAxis.x = 1.0f;
                        vAxis.z = 0.0f;
                        xRot = pDestNodeState->qRot.ExtractAxisRotation(vAxis);
                        vAxis.x = 0.0f;
                        vAxis.y = 1.0f;
                        yRot = pDestNodeState->qRot.ExtractAxisRotation(vAxis);
                        pDestNodeState->qRot.Set(xRot, yRot, zRot);
                    }
                }
                else
                {
                    if (cNode <= m_RootTransBone)
                    {
                        EVec2 v2TestDistance = (EVec2&)vHoldValue - (EVec2&)pSrcNodeState->vTrans;
                        if (v2TestDistance.x * v2TestDistance.x + v2TestDistance.y * v2TestDistance.y > 0.122499995f)
                        {
                            pDestNodeState->vTrans.x = vHoldValue.x;
                            pDestNodeState->vTrans.y = vHoldValue.y;
                        }
                        if (EABS(vHoldValue.z - pSrcNodeState->vTrans.z) > 0.35f)
                        {
                            pDestNodeState->vTrans.z = vHoldValue.z;
                        }
                    }
                    if (cNode <= m_RootRotBone)
                    {
                        deltaZRot = zRot - deltaZRot;
                        deltaZRot = EABS(deltaZRot);
                        while (deltaZRot > PI)
                        {
                            deltaZRot -= TWO_PI;
                        }
                        if (deltaZRot > kBlendZRotationCutoff)
                        {
                            vAxis.x = 1.0f;
                            vAxis.z = 0.0f;
                            xRot = pDestNodeState->qRot.ExtractAxisRotation(vAxis);
                            vAxis.x = 0.0f;
                            vAxis.y = 1.0f;
                            yRot = pDestNodeState->qRot.ExtractAxisRotation(vAxis);
                            pDestNodeState->qRot.Set(xRot, yRot, zRot);
                        }
                    }
                }
            }
        }
        pSrcNodeState++;
        pDestNodeState++;
    }
    if (srcAttributeStates.m_usingMorphWeights && !destAttributeStates.m_usingMorphWeights)
    {
        destAttributeStates.m_usingMorphWeights = true;
        memcpy(destAttributeStates.m_morphWeightStates, srcAttributeStates.m_morphWeightStates,
               EACAttributeStates::kNumMorphWeights * sizeof(*destAttributeStates.m_morphWeightStates));
    }
    else if (srcAttributeStates.m_usingMorphWeights && destAttributeStates.m_usingMorphWeights)
    {
        for (int channel = 0; channel < EACAttributeStates::kNumMorphWeights; channel++)
        {
            if (intensity != 0.0f)
            {
                if (layer)
                {
                    destAttributeStates.m_morphWeightStates[channel] +=
                        intensity * srcAttributeStates.m_morphWeightStates[channel];
                }
                else if (intensity == 1.0f)
                {
                    memcpy(destAttributeStates.m_morphWeightStates, srcAttributeStates.m_morphWeightStates,
                           EACAttributeStates::kNumMorphWeights * sizeof(*destAttributeStates.m_morphWeightStates));
                }
                else
                {
                    destAttributeStates.m_morphWeightStates[channel] =
                        destAttributeStates.m_morphWeightStates[channel] +
                        intensity * (srcAttributeStates.m_morphWeightStates[channel] -
                                     destAttributeStates.m_morphWeightStates[channel]);
                }
            }
        }
    }
}

void EAnimController::Animate(EACTrack* pTrack, EACAttributeStates& destAttributes)
{
    EAnimNodeDataPos* pNodeDataPos;
    EACTrackNodeStreams* pNodeStreams;
    ERAnim* pAnim = pTrack->pRAnim.Ptr();
    pNodeStreams = pTrack->nodeStreams;
    pNodeDataPos = &pAnim->m_nodes[0];
    EACNodeState* pNodeState = destAttributes.m_nodeStates;
    float pos = pTrack->pos;
    int nNodes = GetNodeCount();
    if (pNodeStreams)
    {
        for (int cNode = 0; cNode < nNodes; cNode++)
        {
            EACNodeState newNodeState;
            if (pNodeState->flags & E_ACNS_VISIBILITY_OVERRIDE)
            {
                newNodeState.flags = pNodeState->flags & (E_ACNS_HIDDEN | E_ACNS_VISIBILITY_OVERRIDE);
            }
            else
            {
                newNodeState.flags = 0;
            }
            float trackIntensity = pTrack->intensity;
            if (pTrack->blendFactors)
            {
                trackIntensity *= pTrack->blendFactors[cNode];
            }
            if (trackIntensity != 0.0f)
            {
                int rot = pNodeDataPos->rot;
                if (rot == 0)
                {
                    newNodeState.qRot.x = newNodeState.qRot.y = newNodeState.qRot.z = 0.0f;
                    newNodeState.qRot.w = 1.0f;
                }
                else if (rot > 0)
                {
                    newNodeState.qRot = *(EQuat*)&pAnim->m_constantData[rot];
                    newNodeState.flags |= E_ACNS_ANIMATED;
                }
                else if (pNodeStreams->pRotDecomp)
                {
                    newNodeState.qRot = pNodeStreams->pRotDecomp->GetFrame(pos);
                    newNodeState.flags |= E_ACNS_ANIMATED;
                }
                else if (pNodeStreams->pRotDecomp1Dof)
                {
                    newNodeState.qRot = pNodeStreams->pRotDecomp1Dof->GetFrame(pos);
                    newNodeState.flags |= E_ACNS_ANIMATED;
                }
                else
                {
                    newNodeState.qRot.x = newNodeState.qRot.y = newNodeState.qRot.z = 0.0f;
                    newNodeState.qRot.w = 1.0f;
                }
                int trans = pNodeDataPos->trans;
                if (trans == 0)
                {
                    newNodeState.vTrans = EVec3(0.0f);
                }
                else
                {
                    if (trans > 0)
                    {
                        newNodeState.vTrans = *(EVec3*)&pAnim->m_constantData[trans];
                        newNodeState.flags |= E_ACNS_ANIMATED;
                    }
                    else if (pNodeStreams->pTransDecomp)
                    {
                        newNodeState.vTrans = pNodeStreams->pTransDecomp->GetFrame(pos);
                        newNodeState.flags |= E_ACNS_ANIMATED;
                    }
                    else
                    {
                        newNodeState.vTrans = EVec3(0.0f);
                    }
                    if (1.0f != pTrack->GetScale())
                    {
                        newNodeState.vTrans *= pTrack->scale;
                    }
                    if (cNode <= m_RootTransBone)
                    {
                        if (pTrack->flags & E_AC_WALK_TRACK)
                        {
                            newNodeState.vTrans.y = 0.0f;
                        }
                        else if (pTrack->flags & E_AC_SIDESTEP_TRACK)
                        {
                            newNodeState.vTrans.x = 0.0f;
                        }
                    }
                }
                int scale = pNodeDataPos->scale;
                if (scale == 0)
                {
                    newNodeState.vScale = EVec3(1.0f);
                }
                else
                {
                    if (scale > 0)
                    {
                        newNodeState.flags |= E_ACNS_ANIMATED | E_ACNS_SCALED;
                        newNodeState.vScale = *(EVec3*)&pAnim->m_constantData[scale];
                    }
                    else if (pNodeStreams->pScaleDecomp)
                    {
                        newNodeState.vScale = pNodeStreams->pScaleDecomp->GetFrame(pos);
                        newNodeState.flags |= E_ACNS_ANIMATED | E_ACNS_SCALED;
                    }
                    else
                    {
                        newNodeState.vScale = EVec3(1.0f);
                    }
                    if (newNodeState.vScale.x != newNodeState.vScale.y ||
                        newNodeState.vScale.x != newNodeState.vScale.z)
                    {
                        newNodeState.flags |= E_ACNS_NON_UNIFORM_SCALE;
                        m_nonUniformScale = true;
                    }
                }
                if (pNodeDataPos->visibility || pNodeDataPos->lightAttenuationStart || pNodeDataPos->lightIntensity ||
                    pNodeDataPos->lightColor || pNodeDataPos->cameraFOV)
                {
                    AnimateSpecial(pAnim, pos, pNodeStreams, pNodeState, pNodeDataPos, newNodeState);
                }
                if (cNode == 0)
                {
                    for (int axis = 0; axis < 3; axis++)
                    {
                        if (pTrack->animDef.flags & (E_ANIMDEF_ACCUM_TRANS_X << axis))
                        {
                            newNodeState.vTrans[axis] = pTrack->vInitialRootTrans[axis];
                        }
                    }
                }
                *pNodeState = newNodeState;
                m_nAccumNodeStateFlags |= newNodeState.flags;
            }
            pNodeDataPos++;
            pNodeStreams++;
            pNodeState++;
        }
    }
    AnimateMorphChannels(pTrack, destAttributes);
}

void EAnimController::AnimateMorphChannels(EACTrack* pTrack, EACAttributeStates& destAttributes)
{
    int numMorphWeightChannels = pTrack->morphWeightStreams.GetSize();
    destAttributes.m_usingMorphWeights = numMorphWeightChannels > 0;
    ERAnim* pAnim = pTrack->pRAnim.Ptr();
    for (int channelIndex = 0; channelIndex < numMorphWeightChannels; channelIndex++)
    {
        int morphChannelPos = pAnim->m_morphWeightChannels[channelIndex].m_morphWeightChannelPos;
        float currMorphWeightValue;
        if (morphChannelPos == 0)
        {
            currMorphWeightValue = 0.0f;
        }
        else if (morphChannelPos > 0)
        {
            currMorphWeightValue = pAnim->m_constantData[morphChannelPos];
        }
        else if (pTrack->morphWeightStreams[channelIndex].pMorphWeightDecomp)
        {
            currMorphWeightValue = pTrack->morphWeightStreams[channelIndex].pMorphWeightDecomp->GetFrame(pTrack->pos);
        }
        else
        {
            currMorphWeightValue = 0.0f;
        }
        if (pTrack->scale != 1.0f)
        {
            currMorphWeightValue *= pTrack->scale;
        }
        destAttributes.m_morphWeightStates[channelIndex] = 2.0f * currMorphWeightValue;
    }
}

static inline void BlendVec3(EVec3& vCur, const EVec3& vNew, float u) { vCur = vCur + (vNew - vCur) * u; }

void EAnimController::Blend(float u, EACNodeState& curState, const EACNodeState& newState)
{
    curState.flags |= newState.flags;
    curState.qRot.Slerp(u, curState.qRot, newState.qRot);
    BlendVec3(curState.vTrans, newState.vTrans, u);
    BlendVec3(curState.vScale, newState.vScale, u);
}

void EAnimController::Layer(float u, EACNodeState& curState, const EACNodeState& newState)
{
    EQuat qRotScaled;
    curState.flags |= newState.flags;
    qRotScaled.Scale(u, newState.qRot);
    curState.qRot = curState.qRot * qRotScaled;
    curState.vTrans += u * newState.vTrans;
    EVec3 vAddScale = curState.vScale.Mult(newState.vScale);
    BlendVec3(curState.vScale, vAddScale, u);
}

void EAnimController::ComputeNonUniformScaleMatrices(const EMat4& mOrient)
{
    int nodeCounter = GetNodeCount();
    EMat4* mNodes = m_mNodes;
    EMat4* pmNode = mNodes;
    ECharacterNode* pCNode = m_pRCharacter->m_nodes;
    EACNodeState* pNodeState = m_currentFrameAttributeStates.m_nodeStates;
    EMat4* pmParent = NULL;
    unsigned int idx = 0;
    do
    {
        if (pmParent)
        {
            pmParent = &mNodes[pCNode->nParentIndex];
        }
        else
        {
            pmParent = (EMat4*)&mOrient;
        }
        if (pNodeState->flags & E_ACNS_ANIMATED)
        {
            EMat4 mLocal;
            if (pNodeState->flags & E_ACNS_SCALED)
            {
                if ((pNodeState->flags & E_ACNS_NON_UNIFORM_SCALE) && !pCNode->localRotIsIdentity)
                {
                    EMat4 mInvLocalOrient = pCNode->mInvLocalRot;
                    mInvLocalOrient.PreTranslate(EVec3(-pCNode->vPivot.x, -pCNode->vPivot.y, -pCNode->vPivot.z));
                    EMat4 mLocalOrient;
                    (pCNode->qLocal * pNodeState->qRot).ToMat4(mLocalOrient);
                    mLocalOrient.PreScale(pNodeState->vScale);
                    mLocalOrient.PostTranslate(EVec3(pNodeState->vTrans.x + pCNode->vPivot.x,
                                                     pNodeState->vTrans.y + pCNode->vPivot.y,
                                                     pNodeState->vTrans.z + pCNode->vPivot.z));
                    mLocal = mInvLocalOrient * mLocalOrient;
                }
                else
                {
                    pNodeState->qRot.ToMat4(mLocal);
                    mLocal.PreScale(pNodeState->vScale);
                    mLocal.PreTranslate(EVec3(-pCNode->vPivot.x, -pCNode->vPivot.y, -pCNode->vPivot.z));
                    mLocal.PostTranslate(EVec3(pNodeState->vTrans.x + pCNode->vPivot.x,
                                               pNodeState->vTrans.y + pCNode->vPivot.y,
                                               pNodeState->vTrans.z + pCNode->vPivot.z));
                }
            }
            else
            {
                pNodeState->qRot.ToMat4(mLocal);
                mLocal.PreTranslate(EVec3(-pCNode->vPivot.x, -pCNode->vPivot.y, -pCNode->vPivot.z));
                mLocal.PostTranslate(EVec3(pNodeState->vTrans.x + pCNode->vPivot.x,
                                           pNodeState->vTrans.y + pCNode->vPivot.y,
                                           pNodeState->vTrans.z + pCNode->vPivot.z));
            }
            if (m_flags & E_AC_BONE_TRANSLATION_ENABLED)
            {
                RunTimeBoneTranslation(mLocal, idx, false);
            }
            pmNode->Mult4x4(mLocal, *pmParent);
        }
        else if (m_flags & E_AC_BONE_TRANSLATION_ENABLED)
        {
            EMat4 mLocal;
            if (RunTimeBoneTranslation(mLocal, idx, true))
            {
                pmNode->Mult4x4(mLocal, *pmParent);
            }
            else
            {
                *pmNode = *pmParent;
            }
        }
        else
        {
            *pmNode = *pmParent;
        }
        pNodeState->vTrans = (*pmNode)[3];
        nodeCounter--;
        pmNode++;
        pCNode++;
        pNodeState++;
        idx++;
    } while (nodeCounter != 0);
}

bool EAnimController::RunTimeBoneTranslation(EMat4& mLocal, int boneIdx, bool initMatrix)
{
    bool retVal = false;
    RBIteratorPtrType* it = m_boneConstantDeltaTransMap.Find(boneIdx, NULL);
    if (it)
    {
        if (initMatrix)
        {
            mLocal.Id();
            initMatrix = false;
        }
        EVec3* pDeltaTrans = m_boneConstantDeltaTransMap.GetValue(it);
        mLocal.PostTranslate(*pDeltaTrans);
        retVal = true;
    }
    it = m_boneMorphDeltaTransMap.Find(boneIdx, NULL);
    if (it)
    {
        if (initMatrix)
        {
            mLocal.Id();
        }
        EVec3* pDeltaTrans = m_boneMorphDeltaTransMap.GetValue(it);
        mLocal.PostTranslate(*pDeltaTrans);
        retVal = true;
    }
    return retVal;
}

void EAnimController::ComputeUniformScaleMatrices(const EMat4& mOrient)
{
    int nodeCounter = GetNodeCount();
    EMat4* mNodes = m_mNodes;
    EMat4* pmNode = mNodes;
    ECharacterNode* pCNode = m_pRCharacter->m_nodes;
    EACNodeState* pNodeState = m_currentFrameAttributeStates.m_nodeStates;
    EMat4* pmParent = NULL;
    unsigned int idx = 0;
    do
    {
        if (pmParent)
        {
            pmParent = &mNodes[pCNode->nParentIndex];
        }
        else
        {
            pmParent = (EMat4*)&mOrient;
        }
        if (pNodeState->flags & E_ACNS_ANIMATED)
        {
            EMat4 mLocal;
            pNodeState->qRot.ToMat4(mLocal);
            if (pNodeState->flags & E_ACNS_SCALED)
            {
                mLocal.PreScale(pNodeState->vScale);
            }
            mLocal.PreTranslate(EVec3(-pCNode->vPivot.x, -pCNode->vPivot.y, -pCNode->vPivot.z));
            mLocal.PostTranslate(EVec3(pNodeState->vTrans.x + pCNode->vPivot.x, pNodeState->vTrans.y + pCNode->vPivot.y,
                                       pNodeState->vTrans.z + pCNode->vPivot.z));
            if (m_flags & E_AC_BONE_TRANSLATION_ENABLED)
            {
                RunTimeBoneTranslation(mLocal, idx, false);
            }
            pmNode->Mult4x4(mLocal, *pmParent);
        }
        else if (m_flags & E_AC_BONE_TRANSLATION_ENABLED)
        {
            EMat4 mLocal;
            if (RunTimeBoneTranslation(mLocal, idx, true))
            {
                pmNode->Mult4x4(mLocal, *pmParent);
            }
            else
            {
                *pmNode = *pmParent;
            }
        }
        else
        {
            *pmNode = *pmParent;
        }
        pNodeState->vTrans = (*pmNode)[3];
        nodeCounter--;
        pmNode++;
        pCNode++;
        pNodeState++;
        idx++;
    } while (nodeCounter != 0);
}

void EAnimController::ComputeMatrices(const EMat4& mOrient)
{
    if (GetNodeCount() != 0)
    {
        if (m_lastAllocFrame != _framecount)
        {
            m_lastAllocFrame = _framecount;
            if (m_mPreAllocatedNodes[_evenodd])
            {
                m_mNodes = m_mPreAllocatedNodes[_evenodd];
            }
            else if (GetNodeCount() != 0)
            {
                m_mNodes = (EMat4*)_frag.Alloc(GetNodeCount() * sizeof(*m_mNodes), 16);
            }
            else
            {
                m_mNodes = NULL;
            }
        }
        if (m_nonUniformScale)
        {
            ComputeNonUniformScaleMatrices(mOrient);
        }
        else
        {
            ComputeUniformScaleMatrices(mOrient);
        }
        if (1.0f != m_modelScaler)
        {
            EACNodeState* pNodeState;
            EMat4* pmNode;
            int nodeCounter = GetNodeCount();
            pmNode = m_mNodes;
            pNodeState = m_currentFrameAttributeStates.m_nodeStates;
            do
            {
                pmNode->PreScale(m_modelScaler);
                pNodeState->vTrans = (*pmNode)[3];
                pmNode++;
                pNodeState++;
            } while (--nodeCounter != 0);
        }
    }
}

void EAnimController::StopAllTracks()
{
    for (int i = 0; i < m_numAllTracks; i++)
    {
        DeactivateTrack(&m_pTracks[i]);
    }
    m_numOutgoingTracks = 0;
    if (m_outgoingOrder)
    {
        m_outgoingOrder[0] = -1;
    }
}

inline void EAnimController::RemoveTrackFromOutgoingList(EACTrack* pTrack)
{
    int outgoingIndex = pTrack->flags >> 30;
    m_outgoingOrder[outgoingIndex] = -1;
    int lastIdx = m_numMainTracks - 3;
    if (outgoingIndex <= lastIdx)
    {
        if (m_outgoingOrder[outgoingIndex + 1] != -1)
        {
            EACTrack* pTracks = m_pTracks;
            EACTrack* nextOutgoingTrack = &pTracks[m_outgoingOrder[outgoingIndex + 1]];
            if (nextOutgoingTrack != pTrack)
            {
                DeactivateTrack(nextOutgoingTrack);
            }
            else
            {
                unsigned int flags = nextOutgoingTrack->flags & ~E_AC_OUTGOING_INDEX_MASK;
                nextOutgoingTrack->flags = flags | ((outgoingIndex + 1) << 30);
                RemoveTrackFromOutgoingList(nextOutgoingTrack);
            }
        }
    }
    m_numOutgoingTracks = outgoingIndex;
}

void EAnimController::DeactivateTrack(EACTrack* pTrack)
{
    if (!pTrack)
    {
        return;
    }
    if (pTrack->pfnCleanupCallback)
    {
        pTrack->pfnCleanupCallback(pTrack->cleanupParam, pTrack->cleanupFlags);
    }
    RBIteratorPtrType* si = pTrack->slaveTracks.Head();
    EACTrack* pStaticTrack = NULL;
    while (si)
    {
        EACTrack* pSlaveTrack = pTrack->slaveTracks.GetValue(si);
        pSlaveTrack->phaseLockMaster = -1;
        if (pSlaveTrack->flags & E_AC_STATIC_BLEND_TRACK)
        {
            pStaticTrack = pSlaveTrack;
        }
        si = pTrack->slaveTracks.Next(si);
    }
    pTrack->slaveTracks.RemoveAll();
    if (pStaticTrack)
    {
        DeactivateTrack(pStaticTrack);
    }
    if (pTrack->phaseLockMaster != -1)
    {
        SetTrackPhaseLock(pTrack, NULL, 0.0f);
    }
    if (pTrack->flags & E_AC_OUTGOING_TRACK)
    {
        RemoveTrackFromOutgoingList(pTrack);
    }
    if (!pTrack->active)
    {
        pTrack->flags = E_AC_NO_TRACK;
        return;
    }
    DestroyStreams(pTrack);
    pTrack->animID = 0;
    pTrack->pRAnim = NULL;
    pTrack->active = false;
    if (pTrack->flags & E_AC_MAIN_TRACK)
    {
        m_executingTrack = -1;
    }
    pTrack->flags = E_AC_NO_TRACK;
}

void EAnimController::CreateStreams(EACTrack* pTrack)
{
    if (!pTrack || !pTrack->pRAnim.Ptr())
    {
        return;
    }
    int numNodes = GetNodeCount();
    int streamSize = numNodes * sizeof(EACTrackNodeStreams);
    if (streamSize)
    {
        pTrack->nodeStreams = (EACTrackNodeStreams*)MainHeap()->MallocWrapper(streamSize, 0);
    }
    else
    {
        pTrack->nodeStreams = NULL;
    }
    if (!pTrack->nodeStreams)
    {
        return;
    }
    for (int cNode = 0; cNode < numNodes; cNode++)
    {
        EAnimNodeDataPos& node = pTrack->pRAnim->m_nodes[cNode];
        EACTrackNodeStreams& acts = pTrack->nodeStreams[cNode];
        if (node.rot < 0)
        {
            int pos = -node.rot;
            if (pTrack->pRAnim->m_streamData.GetBits(pos, 1) == 1)
            {
                acts.pRotDecomp = NULL;
                acts.pRotDecomp1Dof = new ERotDecomp1Dof;
                if (!acts.pRotDecomp1Dof)
                {
                    return;
                }
                acts.pRotDecomp1Dof->Init(&pTrack->pRAnim->m_streamData, pos + 1);
            }
            else
            {
                acts.pRotDecomp1Dof = NULL;
                acts.pRotDecomp = new ERotDecomp;
                if (!acts.pRotDecomp)
                {
                    return;
                }
                acts.pRotDecomp->Init(&pTrack->pRAnim->m_streamData, pos + 1);
            }
        }
        else
        {
            acts.pRotDecomp = NULL;
            acts.pRotDecomp1Dof = NULL;
        }
        if (node.trans < 0)
        {
            acts.pTransDecomp = new EVec3Decomp;
            if (!acts.pTransDecomp)
            {
                return;
            }
            acts.pTransDecomp->Init(&pTrack->pRAnim->m_streamData, -node.trans);
        }
        else
        {
            acts.pTransDecomp = NULL;
        }
        if (node.scale < 0)
        {
            acts.pScaleDecomp = new EVec3Decomp;
            if (!acts.pScaleDecomp)
            {
                return;
            }
            acts.pScaleDecomp->Init(&pTrack->pRAnim->m_streamData, -node.scale);
        }
        else
        {
            acts.pScaleDecomp = NULL;
        }
        if (node.visibility < 0)
        {
            acts.pVisInfoDecomp = new EVisInfoDecomp;
            if (!acts.pVisInfoDecomp)
            {
                return;
            }
            acts.pVisInfoDecomp->Init(&pTrack->pRAnim->m_streamData, -node.visibility);
        }
        else
        {
            acts.pVisInfoDecomp = NULL;
        }
        if (node.lightColor < 0)
        {
            acts.pLightColorDecomp = new EVec3Decomp;
            if (!acts.pLightColorDecomp)
            {
                return;
            }
            acts.pLightColorDecomp->Init(&pTrack->pRAnim->m_streamData, -node.lightColor);
        }
        else
        {
            acts.pLightColorDecomp = NULL;
        }
        if (node.lightIntensity < 0)
        {
            acts.pLightIntensityDecomp = new ScalarDecomp;
            if (!acts.pLightIntensityDecomp)
            {
                return;
            }
            acts.pLightIntensityDecomp->Init(&pTrack->pRAnim->m_streamData, -node.lightIntensity);
        }
        else
        {
            acts.pLightIntensityDecomp = NULL;
        }
        if (node.lightAttenuationStart < 0)
        {
            acts.pLightAttenuationStartDecomp = new ScalarDecomp;
            if (!acts.pLightAttenuationStartDecomp)
            {
                return;
            }
            acts.pLightAttenuationStartDecomp->Init(&pTrack->pRAnim->m_streamData, -node.lightAttenuationStart);
        }
        else
        {
            acts.pLightAttenuationStartDecomp = NULL;
        }
        if (node.cameraFOV < 0)
        {
            acts.pCameraFOVDecomp = new ScalarDecomp;
            if (!acts.pCameraFOVDecomp)
            {
                return;
            }
            acts.pCameraFOVDecomp->Init(&pTrack->pRAnim->m_streamData, -node.cameraFOV);
        }
        else
        {
            acts.pCameraFOVDecomp = NULL;
        }
    }
    float prevPos = pTrack->pos;
    pTrack->pos = 0.0f;
    pTrack->vInitialRootTrans = GetAnimRootNodeTrans(pTrack);
    pTrack->pos = prevPos;
    streamSize = pTrack->pRAnim->m_morphWeightChannels.GetSize();
    pTrack->morphWeightStreams.SetSize(streamSize, 0);
    for (int channelIndex = 0; channelIndex < streamSize; channelIndex++)
    {
        EACTrackMorphWeightChannelStreams& mwcs = pTrack->morphWeightStreams[channelIndex];
        int morphChannelStreamPos = pTrack->pRAnim->m_morphWeightChannels[channelIndex].m_morphWeightChannelPos;
        if (morphChannelStreamPos < 0)
        {
            mwcs.pMorphWeightDecomp = new ScalarDecomp;
            if (!mwcs.pMorphWeightDecomp)
            {
                return;
            }
            mwcs.pMorphWeightDecomp->Init(&pTrack->pRAnim->m_streamData, -morphChannelStreamPos);
        }
        else
        {
            mwcs.pMorphWeightDecomp = NULL;
        }
    }
}

void EAnimController::DestroyStreams(EACTrack* pTrack)
{
    if (pTrack)
    {
        if (pTrack->nodeStreams)
        {
            int nNodes = GetNodeCount();
            for (int i = 0; i < nNodes; i++)
            {
                EACTrackNodeStreams& s = pTrack->nodeStreams[i];
                SAFE_DELETE(s.pRotDecomp);
                SAFE_DELETE(s.pRotDecomp1Dof);
                SAFE_DELETE(s.pScaleDecomp);
                SAFE_DELETE(s.pTransDecomp);
                SAFE_DELETE(s.pVisInfoDecomp);
                SAFE_DELETE(s.pLightColorDecomp);
                SAFE_DELETE(s.pLightIntensityDecomp);
                SAFE_DELETE(s.pLightAttenuationStartDecomp);
                SAFE_DELETE(s.pCameraFOVDecomp);
            }
            int numMorphChannels = pTrack->morphWeightStreams.GetSize();
            for (int i = 0; i < numMorphChannels; i++)
            {
                ScalarDecomp*& pDecomp = pTrack->morphWeightStreams[i].pMorphWeightDecomp;
                SAFE_DELETE(pDecomp);
            }
            MainHeap()->Free(pTrack->nodeStreams);
            pTrack->nodeStreams = NULL;
        }
        pTrack->morphWeightStreams.Deallocate();
    }
}

void EAnimController::StopTrack(eTrackFlags trackFlags) { DeactivateTrack(GetTrack(trackFlags)); }

unsigned int EAnimController::GetTrackAnimId(eTrackFlags trackFlags)
{
    EACTrack* pTrack = GetTrack(trackFlags);
    if (pTrack && pTrack->active == true && pTrack->pRAnim.Ptr())
    {
        return pTrack->pRAnim->GetResId();
    }
    return 0;
}

inline void EAnimController::AddTrackToOutgoingList(EACTrack* pTrack)
{
    for (unsigned int i = 0; i < m_numOutgoingTracks; i++)
    {
        EACTrack* pOut = &m_pTracks[m_outgoingOrder[i]];
        if (pOut->pRAnim.Ptr())
        {
            if (pOut->pRAnim->GetResId() == pTrack->pRAnim->GetResId())
            {
                DeactivateTrack(pOut);
                break;
            }
        }
        else
        {
            m_outgoingOrder[i] = -1;
            m_numOutgoingTracks = i;
            break;
        }
    }
    for (int i = m_numOutgoingTracks - 1; i >= 0; i--)
    {
        EACTrack* pOut = &m_pTracks[m_outgoingOrder[i]];
        int iNext = i + 1;
        if ((pOut->flags & E_AC_OUTGOING_TRACK) && pOut->active == true)
        {
            if (iNext < m_numMainTracks - 1)
            {
                pOut->flags = (pOut->flags & ~E_AC_OUTGOING_INDEX_MASK) | (iNext << 30);
                m_outgoingOrder[iNext] = pOut->id;
            }
            else
            {
                DeactivateTrack(pOut);
            }
        }
        else
        {
            m_outgoingOrder[iNext] = -1;
            pOut->flags = E_AC_NO_TRACK;
            m_numOutgoingTracks--;
            for (unsigned int j = i; j <= m_numOutgoingTracks - 1; j++)
            {
                if (m_outgoingOrder[j + 1] != -1)
                {
                    m_outgoingOrder[j] = m_outgoingOrder[j + 1];
                    EACTrack* pShift = &m_pTracks[m_outgoingOrder[j]];
                    pShift->flags = (j << 30) | (pShift->flags & ~E_AC_OUTGOING_INDEX_MASK);
                    m_outgoingOrder[j + 1] = -1;
                }
            }
        }
    }
    pTrack->flags &= ~E_AC_OUTGOING_INDEX_MASK;
    m_outgoingOrder[0] = pTrack->id;
    m_numOutgoingTracks++;
}

inline EACTrack* EAnimController::GetFreeMainTrack()
{
    int i;
    int best = -1;
    float bestIntensity = 2.0f;
    for (i = 0; i <= m_numMainTracks - 1; i++)
    {
        if (i != m_executingTrack)
        {
            unsigned int j;
            for (j = 0; j < m_numOutgoingTracks; j++)
            {
                if (i == m_outgoingOrder[j])
                {
                    if (m_pTracks[i].intensity < bestIntensity)
                    {
                        bestIntensity = m_pTracks[i].intensity;
                        best = i;
                    }
                    break;
                }
            }
            if (j >= m_numOutgoingTracks)
            {
                if (!m_pTracks[i].active || !m_pTracks[i].pRAnim.Ptr())
                {
                    m_pTracks[i].active = false;
                    m_pTracks[i].flags = E_AC_NO_TRACK;
                    break;
                }
                if (m_pTracks[i].intensity < bestIntensity)
                {
                    best = i;
                    bestIntensity = m_pTracks[i].intensity;
                }
            }
        }
    }
    if (i > m_numMainTracks - 1)
    {
        DeactivateTrack(&m_pTracks[best]);
        return &m_pTracks[best];
    }
    else
    {
        return &m_pTracks[i];
    }
}

inline void EAnimController::BlendOutMainTrack(EACTrack* pTrack,
                                               unsigned int animId,
                                               int blendType,
                                               float blendDuration)
{
    pTrack->flags &= ~E_AC_MAIN_TRACK;
    if (blendDuration == -1.0)
    {
        blendDuration = kEACDefaultBlendTime;
    }
    switch (blendType)
    {
        case 1:
            SetTrackBlendHermite(pTrack, 0.0f, blendDuration, 0.0f, 0.0f);
            break;
        case 2:
            SetTrackBlendSmooth(pTrack, 0.0f, blendDuration, 0.01f);
            break;
        case 0:
            SetTrackIntensity(pTrack, 0.0f, true);
            break;
        case 3:
            SetTrackBlend(pTrack, 0.0f);
            break;
        case 4:
            break;
        default:
        {
            bool differs = true;
            if (animId == pTrack->pRAnim->GetResId())
            {
                differs = false;
            }
            if (differs)
            {
                if (pTrack->animDef.flags & E_ANIMDEF_SNAP_BLEND)
                {
                    SetTrackBlend(pTrack, 0.0f);
                }
                else
                {
                    SetTrackBlendSmooth(pTrack, 0.0f, blendDuration, 0.01f);
                }
            }
            else
            {
                SetTrackIntensity(pTrack, 0.0f, true);
            }
            break;
        }
    }
    if (pTrack->active)
    {
        pTrack->flags |= E_AC_OUTGOING_TRACK;
    }
}

EACTrack* EAnimController::SetTrackAnim(eTrackFlags trackFlags,
                                        unsigned int animId,
                                        int blendType,
                                        float blendDuration,
                                        EACTrack** ppOutgoingTrack)
{
    EACTrack* pTrack;
    EACTrack* pOutgoingTrack = NULL;
    bool bIsMainTrack = false;
    if (!m_pTracks)
    {
        return NULL;
    }
    if (trackFlags & (E_AC_MAIN_TRACK | 0xFF))
    {
        pTrack = GetExecutingTrack();
        bIsMainTrack = true;
    }
    else
    {
        pTrack = GetTrack(trackFlags);
    }
    if (pTrack && pTrack->active == true && pTrack->pRAnim.Ptr())
    {
        if (animId == pTrack->pRAnim->GetResId())
        {
            if (!pTrack->animComplete)
            {
                if (ppOutgoingTrack)
                {
                    *ppOutgoingTrack = NULL;
                }
                return pTrack;
            }
        }
    }
    ERAnim* const& pNewAnim = _animman.AddRef(animId, NULL, 0);
    if (!pNewAnim)
    {
        return NULL;
    }
    if (bIsMainTrack == true)
    {
        if (pTrack)
        {
            if (pTrack->flags & E_AC_TRACK_NEWLY_STARTED)
            {
                pOutgoingTrack = GetFirstOutgoingTrack();
                SetTrackActive(pTrack, false);
            }
            else
            {
                if (blendType != 5)
                {
                    BlendOutMainTrack(pTrack, animId, blendType, blendDuration);
                    pOutgoingTrack = pTrack;
                    if (pTrack->active == true)
                    {
                        AddTrackToOutgoingList(pTrack);
                    }
                }
                else
                {
                    pTrack->flags &= ~E_AC_MAIN_TRACK;
                    pTrack->flags |= E_AC_STATIC_BLEND_TRACK;
                }
                pTrack = GetFreeMainTrack();
            }
        }
        else
        {
            pTrack = GetFreeMainTrack();
        }
    }
    pTrack->pRAnim = NULL;
    pTrack->pRAnim = pNewAnim;
    if (!pNewAnim)
    {
        DeactivateTrack(pTrack);
        if (ppOutgoingTrack)
        {
            *ppOutgoingTrack = NULL;
        }
        return pTrack;
    }
    pTrack->active = false;
    pTrack->flags = trackFlags | E_AC_TRACK_NEWLY_STARTED;
    if (bIsMainTrack == true)
    {
        pTrack->flags |= E_AC_MAIN_TRACK;
        m_executingTrack = pTrack->id;
    }
    pTrack->animDef = pTrack->pRAnim->m_def;
    pTrack->pfnUpdateCallback = NULL;
    pTrack->pfnComputeCallback = NULL;
    pTrack->time = 0.0f;
    pTrack->pos = 0.0f;
    pTrack->lastPos = -1.0f;
    pTrack->lastSetPosFrame = _framecount - 1;
    pTrack->lastEventPos = -1.0f;
    pTrack->speed = 1.0f;
    pTrack->phaseLockMaster = -1;
    pTrack->phaseLockOffset = 0.0f;
    pTrack->animComplete = false;
    pTrack->blendType = 0;
    pTrack->blendU = 0.0f;
    pTrack->animID = animId;
    pTrack->intensity = 0.0f;
    pTrack->blendFactors = NULL;
    pTrack->scale = 1.0f;
    if (trackFlags == E_AC_WALK_TRACK)
    {
        pTrack->animDef.endAction = 0;
    }
    if (m_pRCharacter.Ptr())
    {
        if (pTrack->pRAnim->m_nodes.GetSize() != m_pRCharacter->m_nodes.GetSize())
        {
            DeactivateTrack(pTrack);
            if (ppOutgoingTrack)
            {
                *ppOutgoingTrack = NULL;
            }
            return NULL;
        }
        if (bIsMainTrack)
        {
            SetTrackIntensity(pTrack, pTrack->animDef.intensity, true);
        }
    }
    if (ppOutgoingTrack)
    {
        if (pOutgoingTrack && pOutgoingTrack->active == true)
        {
            *ppOutgoingTrack = pOutgoingTrack;
        }
        else
        {
            *ppOutgoingTrack = NULL;
        }
    }
    return pTrack;
}

EACTrack* EAnimController::SetTrackAnim(eTrackFlags trackFlags, const char* name)
{
    unsigned int id = EResourceManager::CalcId(name, true);
    return SetTrackAnim(trackFlags, id, -1, -1.0f, NULL);
}

void EAnimController::SetTrackIntensity(eTrackFlags trackFlags, float intensity)
{
    if (intensity < 0.0f)
    {
        intensity = 0.0f;
    }
    if (intensity > 1.0f)
    {
        intensity = 1.0f;
    }
    if (!(intensity >= 0.0f))
    {
        intensity = 0.0f;
    }
    EACTrack* pTrack = GetTrack(trackFlags);
    if (pTrack && pTrack->active == true)
    {
        SetTrackIntensity(pTrack, intensity, true);
    }
}

void EAnimController::SetTrackIntensity(EACTrack* pTrack, float intensity, bool setBlend)
{
    if (intensity < 0.0f)
    {
        intensity = 0.0f;
    }
    if (intensity > 1.0f)
    {
        intensity = 1.0f;
    }
    if (!(intensity >= 0.0f))
    {
        intensity = 0.0f;
    }
    if (setBlend)
    {
        pTrack->blendType = 0;
        pTrack->blendTarget = pTrack->blendStart = intensity;
    }
    pTrack->intensity = intensity;
    if (intensity != 0.0f)
    {
        SetTrackActive(pTrack, true);
        pTrack->lastEventPos = -1.0f;
    }
    else
    {
        SetTrackActive(pTrack, false);
    }
}

float EAnimController::GetTrackIntensity(eTrackFlags trackFlags)
{
    EACTrack* pTrack = GetTrack(trackFlags);
    if (pTrack && pTrack->active == true)
    {
        return pTrack->intensity;
    }
    return 0.0f;
}

float EAnimController::GetTrackSpeed(eTrackFlags trackFlags)
{
    EACTrack* pTrack = GetTrack(trackFlags);
    if (pTrack && pTrack->active == true)
    {
        return pTrack->speed;
    }
    return 0.0f;
}

void EAnimController::BlendAllOutgoingTracks(float intensity, float duration, bool includeExternal)
{
    for (int i = 0; i <= m_numMainTracks - 1; i++)
    {
        if (m_pTracks[i].active == true && (m_pTracks[i].flags & E_AC_OUTGOING_TRACK) && m_pTracks[i].intensity > 0.0f)
        {
            if (includeExternal)
            {
                if (m_pTracks[i].blendType == 0 || m_pTracks[i].blendType == 4)
                {
                    SetTrackBlendSmooth(&m_pTracks[i], intensity, duration, 0.01f);
                }
            }
            else if (m_pTracks[i].blendType == 0)
            {
                SetTrackBlendSmooth(&m_pTracks[i], intensity, duration, 0.01f);
            }
        }
    }
}

void EAnimController::SetTrackBlend(EACTrack* pTrack, float blend)
{
    if (pTrack && pTrack->active == true)
    {
        switch (pTrack->animDef.blendType)
        {
            case 0:
                SetTrackIntensity(pTrack, blend, true);
                break;
            case 1:
            case 2:
                SetTrackBlendSmooth(pTrack, blend, pTrack->animDef.blendSpeed, pTrack->animDef.blendThreshold);
                break;
        }
    }
}

void EAnimController::SetTrackBlendSmooth(EACTrack* pTrack, float target, float speed, float threshold)
{
    if (pTrack && pTrack->active == true)
    {
        if (target != pTrack->blendTarget)
        {
            pTrack->blendType = 2;
            pTrack->blendTarget = target;
            pTrack->blendSpeed = speed;
            pTrack->blendThreshold = threshold;
            pTrack->blendDuration = speed;
            if (target != 0.0f)
            {
                SetTrackActive(pTrack, true);
            }
        }
    }
}

void EAnimController::SetTrackBlendSmooth(eTrackFlags trackFlags, float target, float speed, float threshold)
{
    EACTrack* pTrack = GetTrack(trackFlags);
    SetTrackBlendSmooth(pTrack, target, speed, threshold);
}

void EAnimController::SetTrackBlendHermite(EACTrack* pTrack, float target, float duration, float m1, float m2)
{
    if (pTrack && pTrack->active == true)
    {
        if (target != pTrack->blendTarget)
        {
            pTrack->blendType = 1;
            pTrack->blendStart = pTrack->intensity;
            pTrack->blendTarget = target;
            pTrack->blendM1 = m1;
            pTrack->blendM2 = m2;
            pTrack->blendU = 0.0f;
            float delta = pTrack->blendStart - pTrack->blendTarget;
            duration *= EABS(delta);
            if (0.0f == duration)
            {
                SetTrackIntensity(pTrack, target, true);
                return;
            }
            pTrack->blendDuration = duration;
            if (0.0f != target)
            {
                SetTrackActive(pTrack, true);
            }
        }
    }
}

inline float ClampFloat(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
void EAnimController::BlendTrackIntensity(EACTrack* pTrack)
{
    float newIntensity = pTrack->intensity;
    if (pTrack->blendType == 1)
    {
        pTrack->blendU = pTrack->blendU + _dt * m_globalSpeed / pTrack->blendDuration;
        pTrack->blendU = ClampFloat(pTrack->blendU, 0.0f, 1.0f);
        float hermite = HermiteBlend(pTrack->blendU, pTrack->blendM1, pTrack->blendM2);
        hermite = ClampFloat(hermite, 0.0f, 1.0f);
        newIntensity = BlendFloat(hermite, pTrack->blendStart, pTrack->blendTarget);
    }
    else if (pTrack->blendType == 2)
    {
        pTrack->blendU = pTrack->blendU + _dt * m_globalSpeed / pTrack->blendDuration;
        pTrack->blendU = ClampFloat(pTrack->blendU, 0.0f, 1.0f);
        newIntensity = BlendFloat(pTrack->blendU, pTrack->intensity, pTrack->blendTarget);
        newIntensity = ClampFloat(newIntensity, 0.0f, 1.0f);
        if (EABS(pTrack->blendTarget - newIntensity) < pTrack->blendThreshold)
        {
            newIntensity = pTrack->blendTarget;
        }
    }
    if (newIntensity == pTrack->blendTarget)
    {
        pTrack->blendType = 0;
        pTrack->blendU = 0.0f;
    }
    SetTrackIntensity(pTrack, newIntensity, false);
}

void EAnimController::SetTrackPhaseLock(EACTrack* pTrackToBeLocked, EACTrack* pMasterTrack, float offset)
{
    if (pTrackToBeLocked && pTrackToBeLocked->active == true)
    {
        if (pTrackToBeLocked->phaseLockMaster != -1)
        {
            m_pTracks[pTrackToBeLocked->phaseLockMaster].slaveTracks.Remove(pTrackToBeLocked->id);
        }
        if (pMasterTrack)
        {
            pMasterTrack->slaveTracks.Insert(pTrackToBeLocked->id, pTrackToBeLocked, false);
            pTrackToBeLocked->phaseLockMaster = pMasterTrack->id;
        }
        else
        {
            pTrackToBeLocked->phaseLockMaster = -1;
        }
        pTrackToBeLocked->phaseLockOffset = offset;
    }
}

void EAnimController::SetProceduralTrack(
    eTrackFlags trackFlags,
    void (*pfnUpdateCallback)(unsigned int, EACTrack*, ERCharacter*, EVec3&, EVec3&),
    void (*pfnComputeCallback)(unsigned int, EACTrack*, const EMat4&, ERCharacter*, EACNodeState*),
    unsigned int userParam)
{
    EACTrack* pTrack = GetTrack(trackFlags);
    if (pTrack)
    {
        if (pTrack->pfnUpdateCallback == pfnUpdateCallback && pTrack->pfnComputeCallback == pfnComputeCallback)
        {
            pTrack->userParam = userParam;
        }
        else
        {
            DestroyStreams(pTrack);
            pTrack->pRAnim = NULL;
            pTrack->pfnUpdateCallback = pfnUpdateCallback;
            pTrack->pfnComputeCallback = pfnComputeCallback;
            pTrack->userParam = userParam;
            pTrack->time = 0.0f;
            pTrack->pos = 0.0f;
            pTrack->speed = 1.0f;
            pTrack->animDef.fps = 1.0f;
            pTrack->blendType = 0;
            pTrack->blendU = 0.0f;
            pTrack->nodeStreams = NULL;
            pTrack->morphWeightStreams.Deallocate();
            pTrack->phaseLockMaster = -1;
            pTrack->phaseLockOffset = 0.0f;
            pTrack->intensity = 1.0f;
            pTrack->blendFactors = NULL;
            pTrack->animID = 0;
            pTrack->flags = trackFlags;
            pTrack->active = false;
            SetTrackActive(pTrack, true);
        }
    }
}

void EAnimController::RestartTrack(eTrackFlags trackFlags)
{
    EACTrack* pTrack = GetTrack(trackFlags);
    if (pTrack && pTrack->active == true)
    {
        pTrack->pos = 0.0f;
        pTrack->time = 0.0f;
        pTrack->animComplete = false;
        RBIteratorPtrType* si = pTrack->slaveTracks.Head();
        while (si)
        {
            EACTrack* pSlave = pTrack->slaveTracks.GetValue(si);
            pSlave->pos = GetSlavePos(pSlave, pTrack);
            si = pTrack->slaveTracks.Next(si);
        }
    }
}

void EAnimController::SetTrackFrame(eTrackFlags trackFlags, float frame, bool setFrame)
{
    EACTrack* pTrack = GetTrack(trackFlags);
    if (pTrack && pTrack->active == true)
    {
        if (pTrack->pRAnim.Ptr())
        {
            float lengthm1 = pTrack->pRAnim->m_nFrames - 1;
            frame = (frame < 0.0f) ? 0.0f : ((frame > lengthm1) ? lengthm1 : frame);
            pTrack->pos = frame;
        }
        else
        {
            pTrack->pos = frame;
        }
        if (setFrame)
        {
            pTrack->lastSetPosFrame = _framecount;
        }
    }
}

void EAnimController::SetTrackBlendFactors(EACTrack* pTrack, float* pFactors)
{
    if (pTrack && pTrack->active == true)
    {
        pTrack->blendFactors = pFactors;
    }
}

void EAnimController::SetTrackBlendFactors(eTrackFlags trackFlags, float* pFactors)
{
    EACTrack* pTrack = GetTrack(trackFlags);
    if (pTrack && pTrack->active == true)
    {
        pTrack->blendFactors = pFactors;
    }
}

int EAnimController::GetTrackFrameCount(eTrackFlags trackFlags)
{
    EACTrack* pTrack = GetTrack(trackFlags);
    if (pTrack && pTrack->active == true)
    {
        if (pTrack->pRAnim.Ptr())
        {
            return pTrack->pRAnim->m_nFrames;
        }
    }
    return 0;
}

float EAnimController::GetTrackFrame(eTrackFlags trackFlags)
{
    EACTrack* pTrack = GetTrack(trackFlags);
    if (pTrack && pTrack->active == true)
    {
        return pTrack->pos;
    }
    return 0.0f;
}

float EAnimController::GetTrackPos(eTrackFlags trackFlags)
{
    EACTrack* pTrack = GetTrack(trackFlags);
    if (pTrack && pTrack->active == true)
    {
        return pTrack->pos / (pTrack->pRAnim->m_nFrames - 1);
    }
    return 0.0f;
}

float EAnimController::GetTrackPos(EACTrack* pTrack)
{
    if (pTrack && pTrack->active == true)
    {
        return pTrack->pos / (pTrack->pRAnim->m_nFrames - 1);
    }
    return 0.0f;
}

void EAnimController::SetTrackPos(EACTrack* pTrack, float pos, bool setFrame)
{
    if (pTrack && pTrack->active == true)
    {
        pos = (pos < 0.0f) ? 0.0f : ((pos > 1.0f) ? 1.0f : pos);
        pTrack->pos = pos * (pTrack->pRAnim->m_nFrames - 1);
        if (setFrame)
        {
            pTrack->lastSetPosFrame = _framecount;
        }
    }
}

void EAnimController::SetTrackPos(eTrackFlags trackFlags, float pos, bool setFrame)
{
    EACTrack* pTrack = GetTrack(trackFlags);
    if (pTrack && pTrack->active == true)
    {
        pos = (pos < 0.0f) ? 0.0f : ((pos > 1.0f) ? 1.0f : pos);
        pTrack->pos = pos * (pTrack->pRAnim->m_nFrames - 1);
        if (setFrame)
        {
            pTrack->lastSetPosFrame = _framecount;
        }
    }
}

bool EAnimController::IsTrackAnimComplete(eTrackFlags trackFlags)
{
    EACTrack* pTrack;
    if (trackFlags & (E_AC_MAIN_TRACK | 0xFF))
    {
        pTrack = GetTrack(E_AC_MAIN_TRACK);
    }
    else
    {
        pTrack = GetTrack(trackFlags);
    }
    if (pTrack && (pTrack->flags & trackFlags) && pTrack->active == true)
    {
        return pTrack->animComplete;
    }
    return true;
}

EAnimDef* EAnimController::GetTrackAnimDef(eTrackFlags trackFlags)
{
    EACTrack* pTrack = GetTrack(trackFlags);
    if (pTrack)
    {
        return &pTrack->animDef;
    }
    return NULL;
}

void EAnimController::SetTrackSpeed(EACTrack* pTrack, float speed)
{
    if (pTrack && pTrack->active == true)
    {
        if (speed < 0.0f)
        {
            pTrack->flags |= E_AC_BACKWARDS_TRACK;
        }
        else
        {
            pTrack->flags &= ~E_AC_BACKWARDS_TRACK;
        }
        pTrack->speed = speed;
    }
}

void EAnimController::SetTrackSpeed(eTrackFlags trackFlags, float speed)
{
    EACTrack* pTrack = GetTrack(trackFlags);
    if (pTrack && pTrack->active == true)
    {
        if (speed < 0.0f)
        {
            pTrack->flags |= E_AC_BACKWARDS_TRACK;
        }
        else
        {
            pTrack->flags &= ~E_AC_BACKWARDS_TRACK;
        }
        pTrack->speed = speed;
    }
}

void EAnimController::SetAllTrackSpeed(float speed)
{
    for (int i = 0; i < m_numAllTracks; i++)
    {
        if (m_pTracks[i].flags & E_AC_BACKWARDS_TRACK)
        {
            if (speed > 0.0f)
            {
                m_pTracks[i].speed = -speed;
            }
            else
            {
                m_pTracks[i].speed = speed;
            }
        }
        else
        {
            if (speed > 0.0f)
            {
                m_pTracks[i].speed = speed;
            }
            else
            {
                m_pTracks[i].speed = -speed;
            }
        }
    }
}

unsigned int EAnimController::VisibilityTestNoCompute(const EBoundSphere& sphere, E3DWindow* pWin)
{
    if (pWin)
    {
        return pWin->Test(sphere);
    }
    return 0;
}

#pragma push
#ifdef FORCE_WII_MATCH
#pragma opt_strength_reduction off
#endif
void EAnimController::CalcVisibilitySphere(const EMat4& mOrient, EBoundSphere& sphereOut)
{
    EBoundSphere sphere = m_pRCharacter->m_boundSphere;
    if (GetNodeCount() != 0)
    {
        for (int i = 0; i < m_numAllTracks; i++)
        {
            EACTrack* pTrack = &m_pTracks[i];
            ERAnim* pAnim = pTrack->pRAnim.Ptr();
            if (pAnim)
            {
                float intensity = pTrack->intensity;
                if (intensity < 0.0f)
                {
                    intensity = 0.0f;
                }
                if (intensity > 1.0f)
                {
                    intensity = 1.0f;
                }
#ifdef FORCE_WII_MATCH
                if (intensity >= 0.0f || (intensity = 0.0f) != 0.0f) {}
#else
                if (!(intensity >= 0.0f))
                {
                    intensity = 0.0f;
                }
#endif
                if (intensity != 0.0f)
                {
                    EBoundSphere trackSphere;
                    trackSphere.vCenter = GetAnimRootNodeTrans(pTrack);
                    for (int d = 0; d < 3; d++)
                    {
                        if (pTrack->animDef.flags & (E_ANIMDEF_ACCUM_TRANS_X << d))
                        {
                            trackSphere.vCenter[d] = pTrack->vInitialRootTrans[d];
                        }
                    }
                    trackSphere.radius = pAnim->m_radius;
                    if (pTrack->animDef.flags & E_ANIMDEF_LAYER)
                    {
                        trackSphere.Combine(sphere, trackSphere);
                    }
                    BlendVec3(sphere.vCenter, trackSphere.vCenter, intensity);
                    sphere.radius = sphere.radius + (trackSphere.radius - sphere.radius) * EABS(intensity);
                }
            }
        }
        sphere.vCenter += m_pRCharacter->m_nodes[0].vPivot;
    }
    float maxScale = mOrient.GetMaxScale();
    sphereOut.vCenter = sphere.vCenter * mOrient;
    sphereOut.radius = sphere.radius * maxScale;
}
#pragma pop

EVec3 EAnimController::GetAnimRootNodeTrans(EACTrack* pTrack)
{
    if (GetNodeCount() != 0)
    {
        int trans = pTrack->pRAnim->m_nodes[0].trans;
        if (trans == 0)
        {
            return EVec3(0.0f);
        }
        if (trans > 0)
        {
            return *(EVec3*)&pTrack->pRAnim->m_constantData[trans];
        }
        return pTrack->nodeStreams->pTransDecomp->GetFrame(pTrack->pos);
    }
    return EVec3(0.0f);
}

void EAnimController::Draw(ERC* prc, ERModel* pRModel, const EMat4& mOrient)
{
    if (m_bDoUpdate)
    {
        Compute(mOrient, _framecount);
        pRModel->DrawHierarchical(prc, m_mNodes, m_currentFrameAttributeStates.m_nodeStates, GetNodeCount());
    }
}

void EAnimController::SetVertexMorphWeights(ERC* prc) const
{ prc->VertexMorphWeightsList(m_currentFrameAttributeStates.m_morphWeightStates); }

EVec3 EAnimController::CalcNodePos(int nIndex)
{
    if (nIndex < 0 || nIndex >= GetNodeCount())
    {
        return EVec3(0.0f, 0.0f, 0.0f);
    }
    EMat4& mOrient = GetNodeMatrix(nIndex);
    return mOrient * (m_pRCharacter->m_nodes[nIndex].vPivot * (1.0f / GetModelScaler()));
}

EMat4& EAnimController::GetNodeMatrix(int nIndex)
{
    if (m_mNodes && nIndex >= 0)
    {
        if (nIndex < GetNodeCount())
        {
            return m_mNodes[nIndex];
        }
    }
    static EMat4 unavailable;
    unavailable.Id();
    return unavailable;
}

E_IMPLEMENT_TYPE(EAnimNodeDataPos, 0);

unsigned int EAnimController::GetNodeChildrenSize(unsigned int nIndex)
{
    if (nIndex >= GetNodeCount())
    {
        return 0;
    }
    if (m_pRCharacter.Ptr() && m_pRCharacter->m_nodes)
    {
        return m_pRCharacter->m_nodes[nIndex].childIndices.GetSize();
    }
    return 0;
}

unsigned int EAnimController::GetNodeChildNodeIdx(unsigned int nIndex, unsigned int nChild)
{
    if (nIndex >= GetNodeCount())
    {
        return 0;
    }
    if (m_pRCharacter.Ptr() && m_pRCharacter->m_nodes)
    {
        return m_pRCharacter->m_nodes[nIndex].childIndices[nChild];
    }
    return 0;
}

int EAnimController::GetNodeParentIdx(unsigned int nIndex)
{
    if (nIndex >= GetNodeCount())
    {
        return -1;
    }
    if (m_pRCharacter.Ptr() && m_pRCharacter->m_nodes)
    {
        return m_pRCharacter->m_nodes[nIndex].nParentIndex;
    }
    return -1;
}

void EAnimController::CalcNodeBindPoseInv(int nIndex, EMat4& mOrientOut)
{
    mOrientOut.Id();
    if (nIndex < 0 || nIndex >= GetNodeCount())
    {
        return;
    }
    if (m_pRCharacter.Ptr() && m_pRCharacter->m_nodes)
    {
        ECharacterNode& node = m_pRCharacter->m_nodes[nIndex];
        if (node.localRotIsIdentity)
        {
            mOrientOut.Translate(EVec3(-node.vPivot.x, -node.vPivot.y, -node.vPivot.z));
        }
        else
        {
            mOrientOut = node.mInvLocalRot;
            mOrientOut.PreTranslate(EVec3(-node.vPivot.x, -node.vPivot.y, -node.vPivot.z));
        }
    }
}

void EAnimController::CalcNodeBindPose(int nIndex, EMat4& mOrientOut)
{
    mOrientOut.Id();
    if (nIndex < 0 || nIndex >= GetNodeCount())
    {
        return;
    }
    if (m_pRCharacter.Ptr() && m_pRCharacter->m_nodes)
    {
        ECharacterNode& node = m_pRCharacter->m_nodes[nIndex];
        if (node.localRotIsIdentity)
        {
            mOrientOut.Translate(node.vPivot);
        }
        else
        {
            mOrientOut = node.mLocalRot;
            mOrientOut.PostTranslate(node.vPivot);
        }
    }
}

void EAnimController::CalcNodeOrient(int nIndex, EMat4& mOrientOut)
{
    if (nIndex < 0 || nIndex >= GetNodeCount())
    {
        mOrientOut.Id();
        return;
    }
    EMat4 mNode;
    EMat4 mLocal;
    if (nIndex < 0 || nIndex >= GetNodeCount())
    {
        mNode.Id();
    }
    else
    {
        if (m_mNodes)
        {
            mNode = m_mNodes[nIndex];
        }
        else
        {
            mNode.Id();
        }
        if (1.0f != m_modelScaler)
        {
            mNode.PreScale(1.0f / m_modelScaler);
        }
    }
    if (m_pRCharacter.Ptr() && m_pRCharacter->m_nodes)
    {
        ECharacterNode& node = m_pRCharacter->m_nodes[nIndex];
        if (node.localRotIsIdentity)
        {
            mLocal.Translate(node.vPivot);
        }
        else
        {
            mLocal = node.mLocalRot;
            mLocal.PostTranslate(node.vPivot);
        }
    }
    else
    {
        mLocal.Id();
    }
    mOrientOut = mLocal * mNode;
}

void EAnimController::SetTrackActive(EACTrack* pTrack, bool active)
{
    if (pTrack->active == active)
    {
        if (!active)
        {
            if (pTrack->flags & E_AC_OUTGOING_TRACK)
            {
                RemoveTrackFromOutgoingList(pTrack);
            }
            pTrack->flags = E_AC_NO_TRACK;
        }
    }
    else
    {
        if (!active)
        {
            if ((pTrack->flags & E_AC_MAIN_TRACK) && !(pTrack->flags & E_AC_TRACK_NEWLY_STARTED))
            {
                StopAllTracks();
            }
            DeactivateTrack(pTrack);
        }
        else if (pTrack->pRAnim.Ptr())
        {
            DestroyStreams(pTrack);
            CreateStreams(pTrack);
        }
        pTrack->active = active;
    }
}

void EAnimController::Enable(bool enable, const EMat4& mOrient)
{
    if (enable != IsEnabled())
    {
        if (enable)
        {
            m_flags |= E_AC_ENABLED;
        }
        else
        {
            int size = GetNodeCount() * 64;
            Compute(mOrient, _framecount);
            if (!m_mDisabledNodes)
            {
                m_mDisabledNodes = (EMat4*)MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
            }
            if (m_mDisabledNodes)
            {
                memcpy(m_mDisabledNodes, m_mNodes, size);
                m_mNodes = m_mDisabledNodes;
                m_flags &= ~E_AC_ENABLED;
            }
        }
    }
}

void EAnimController::SetTrackScale(EACTrack* pTrack, float scale)
{
    if (scale <= 0.0f)
    {
        return;
    }
    if (!pTrack)
    {
        return;
    }
    if (pTrack->active != true)
    {
        return;
    }
    pTrack->scale = scale;
}

void EAnimController::MirrorBones(EACNodeState* pNodeStates)
{
    EACNodeState tmp;
    for (RBIteratorPtrType* iter = m_mirrorBoneMap.Head(); iter; iter = m_mirrorBoneMap.Next(iter))
    {
        unsigned int boneId = m_mirrorBoneMap.GetKey(iter);
        unsigned int mirrorBoneId = m_mirrorBoneMap.GetValue(iter);
        if (boneId != mirrorBoneId)
        {
            tmp = pNodeStates[boneId];
            pNodeStates[boneId] = pNodeStates[mirrorBoneId];
            pNodeStates[mirrorBoneId] = tmp;
            pNodeStates[boneId].vTrans[m_mirrorAxis] = -pNodeStates[boneId].vTrans[m_mirrorAxis];
            pNodeStates[mirrorBoneId].vTrans[m_mirrorAxis] = -pNodeStates[mirrorBoneId].vTrans[m_mirrorAxis];
            for (int i = 0; i < 3; i++)
            {
                if (i != m_mirrorAxis)
                {
                    pNodeStates[boneId].qRot.d[i] = -pNodeStates[boneId].qRot.d[i];
                    pNodeStates[mirrorBoneId].qRot.d[i] = -pNodeStates[mirrorBoneId].qRot.d[i];
                }
            }
        }
        else
        {
            pNodeStates[boneId].vTrans[m_mirrorAxis] = -pNodeStates[boneId].vTrans[m_mirrorAxis];
            for (int i = 0; i < 3; i++)
            {
                if (i != m_mirrorAxis)
                {
                    pNodeStates[boneId].qRot.d[i] = -pNodeStates[boneId].qRot.d[i];
                }
            }
        }
    }
}

void EAnimController::UnsetAllTrackCleanup(unsigned int flags)
{
    for (int i = 0; i < m_numAllTracks; i++)
    {
        if (m_pTracks[i].cleanupFlags & flags)
        {
            m_pTracks[i].pfnCleanupCallback = NULL;
        }
    }
}

void EAnimController::SetTrackCleanup(EACTrack* pTrack,
                                      void (*pfn)(unsigned int, unsigned int),
                                      unsigned int param,
                                      unsigned int flags)
{
    if (pTrack)
    {
        pTrack->pfnCleanupCallback = pfn;
        pTrack->cleanupParam = param;
        pTrack->cleanupFlags = flags;
    }
}

bool EAnimController::IsMirrorNeeded()
{
    for (int i = 0; i < m_numMainTracks; i++)
    {
        if (m_pTracks[i].active)
        {
            if (m_pTracks[i].flags & E_AC_IS_MIRRORED)
            {
                if ((ExecutingFlags() & E_AC_IS_SKILL_TRACK) && !(ExecutingFlags() & E_AC_IS_MIRRORED))
                {
                    return false;
                }
                return true;
            }
        }
    }
    return false;
}

void EAnimController::AddBoneConstantTranslations(unsigned int boneId, EVec3* pTrans)
{ m_boneConstantDeltaTransMap.SetValue(boneId, (unsigned int)pTrans); }

void EAnimController::UpdateEnableBoneTranslationFlag()
{
    bool isTransEnabled = false;
    {
        RBIteratorPtrType* iter = m_boneConstantDeltaTransMap.Head();
        while (iter)
        {
            EVec3* pDelta = m_boneConstantDeltaTransMap.GetValue(iter);
            if (PSVECMag((const Vec*)pDelta) > 0.0f)
            {
                isTransEnabled = true;
                break;
            }
            iter = m_boneConstantDeltaTransMap.Next(iter);
        }
    }
    if (isTransEnabled)
    {
        m_flags |= E_AC_BONE_TRANSLATION_ENABLED;
        return;
    }
    {
        RBIteratorPtrType* iter = m_boneMorphDeltaTransMap.Head();
        while (iter)
        {
            EVec3* pDelta = m_boneMorphDeltaTransMap.GetValue(iter);
            if (PSVECMag((const Vec*)pDelta) > 0.0f)
            {
                isTransEnabled = true;
                break;
            }
            iter = m_boneMorphDeltaTransMap.Next(iter);
        }
    }
    if (isTransEnabled)
    {
        m_flags |= E_AC_BONE_TRANSLATION_ENABLED;
        return;
    }
    m_flags &= ~E_AC_BONE_TRANSLATION_ENABLED;
}

void EAnimController::AvoidInitialization(int nTrackIdx, EACTrack* pTrack)
{
    int nNodes = GetNodeCount();
    if (nNodes && (nTrackIdx == -1 || !pTrack->pRAnim.Ptr() || pTrack->intensity != 1.0f || pTrack->blendFactors))
    {
        EACNodeState* state = m_currentFrameAttributeStates.m_nodeStates;
        do
        {
            state->Reset();
            state++;
            nNodes--;
        } while (nNodes != 0);
    }
}

static inline void FindStaticBlendTrack(EACTrack* pTrack, EACTrack*& pStaticBlendTrack)
{
    for (RBIteratorPtrType* si = pTrack->slaveTracks.Head(); si; si = pTrack->slaveTracks.Next(si))
    {
        if (pTrack->slaveTracks.GetValue(si)->flags & E_AC_STATIC_BLEND_TRACK)
        {
            pStaticBlendTrack = pTrack->slaveTracks.GetValue(si);
            break;
        }
    }
}

void EAnimController::FindAndBlendStaticallyBlendedTracks(EACTrack* pTrack)
{
    EACTrack* pStaticBlendTrack = NULL;
    FindStaticBlendTrack(pTrack, pStaticBlendTrack);
    if (pStaticBlendTrack)
    {
        EACAttributeStates staticTrackAttributeStates;
        staticTrackAttributeStates.m_usingMorphWeights = false;
        staticTrackAttributeStates.m_nodeStates = tempNodeStates[2];
        staticTrackAttributeStates.m_morphWeightStates = tempMorphWeightStates[2];
        AnimateTrack(pStaticBlendTrack, staticTrackAttributeStates, NULL);
        if (pTrack->flags & E_AC_IS_MIRRORED)
        {
            if (!(pStaticBlendTrack->flags & E_AC_IS_MIRRORED))
            {
                MirrorBones(staticTrackAttributeStates.m_nodeStates);
            }
        }
        else if (pStaticBlendTrack->flags & E_AC_IS_MIRRORED)
        {
            MirrorBones(staticTrackAttributeStates.m_nodeStates);
        }
        BlendTrackAttributes(pStaticBlendTrack, staticTrackAttributeStates, m_currentFrameAttributeStates);
    }
}

inline void EAnimController::CompactOutgoingTracks()
{
    for (int j = m_numOutgoingTracks - 1; j >= 0; j--)
    {
        if (m_outgoingOrder[j] == -1)
        {
            for (unsigned int k = j; k < m_numOutgoingTracks - 1; k++)
            {
                if (m_outgoingOrder[k + 1] != -1)
                {
                    m_outgoingOrder[k] = m_outgoingOrder[k + 1];
                    m_pTracks[m_outgoingOrder[k]].flags =
                        (m_pTracks[m_outgoingOrder[k]].flags & ~E_AC_OUTGOING_INDEX_MASK) | (k << 30);
                    m_outgoingOrder[k + 1] = -1;
                }
            }
            m_numOutgoingTracks -= 1;
        }
    }
}

void EAnimController::ComputeBlendOutgoingTracks(EACAttributeStates& srcTrackAttributes, EACTrack*& pSrcTrack)
{
    int i = m_numOutgoingTracks - 1;
    int tempNodeArrayIndex = 0;
    EACTrack* pTrack;
    while (i >= 0)
    {
        if (m_outgoingOrder[i] == -1)
        {
            CompactOutgoingTracks();
            i = m_numOutgoingTracks - 1;
        }
        else
        {
            EACAttributeStates outgoingTrackAttributeStates;
            outgoingTrackAttributeStates.m_usingMorphWeights = false;
            EACTrack* pStaticBlendTrack = NULL;
            outgoingTrackAttributeStates.m_nodeStates = tempNodeStates[tempNodeArrayIndex];
            outgoingTrackAttributeStates.m_morphWeightStates = tempMorphWeightStates[tempNodeArrayIndex];
            pTrack = &m_pTracks[m_outgoingOrder[i]];
            FindStaticBlendTrack(pTrack, pStaticBlendTrack);
            if (AnimateTrack(pTrack, outgoingTrackAttributeStates, NULL))
            {
                if (pStaticBlendTrack)
                {
                    EACAttributeStates staticTrackAttributeStates;
                    staticTrackAttributeStates.m_usingMorphWeights = false;
                    staticTrackAttributeStates.m_nodeStates = tempNodeStates[2];
                    staticTrackAttributeStates.m_morphWeightStates = tempMorphWeightStates[2];
                    AnimateTrack(pStaticBlendTrack, staticTrackAttributeStates, NULL);
                    if (pTrack->flags & E_AC_IS_MIRRORED)
                    {
                        if (!(pStaticBlendTrack->flags & E_AC_IS_MIRRORED))
                        {
                            MirrorBones(staticTrackAttributeStates.m_nodeStates);
                        }
                    }
                    else if (pStaticBlendTrack->flags & E_AC_IS_MIRRORED)
                    {
                        MirrorBones(staticTrackAttributeStates.m_nodeStates);
                    }
                    BlendTrackAttributes(pStaticBlendTrack, staticTrackAttributeStates, outgoingTrackAttributeStates);
                }
                if (pSrcTrack)
                {
                    BlendTrackAttributes(pSrcTrack, srcTrackAttributes, outgoingTrackAttributeStates);
                }
            }
            tempNodeArrayIndex++;
            tempNodeArrayIndex %= 2;
            srcTrackAttributes = outgoingTrackAttributeStates;
            pSrcTrack = pTrack;
            i--;
        }
    }
}

inline int EAnimController::FindFirstTrackIndex()
{
    if (m_executingTrack != -1 && m_pTracks[m_executingTrack].pRAnim.Ptr())
    {
        return m_executingTrack;
    }
    for (unsigned int n = 0; n < m_numOutgoingTracks; n++)
    {
        char t = m_outgoingOrder[n];
        if (m_pTracks[t].active && m_pTracks[t].pRAnim.Ptr())
        {
            return t;
        }
    }
    return -1;
}

EACTrack* EAnimController::GetFirstTrack(int& firstTrackId)
{
    int idx = FindFirstTrackIndex();
    firstTrackId = idx;
    if (idx == -1)
    {
        firstTrackId = 0;
        return m_pTracks;
    }
    return &m_pTracks[idx];
}

#pragma push
#ifdef FORCE_WII_MATCH
#pragma opt_propagation off
#endif
void EAnimController::BlendAllOverlayTracks(EACAttributeStates& srcAttributeStates, const EMat4& mOrient)
{
    int i = m_numMainTracks;
    srcAttributeStates.m_nodeStates = tempNodeStates[0];
    srcAttributeStates.m_morphWeightStates = tempMorphWeightStates[0];
    while (i < m_numAllTracks)
    {
        EACTrack* pTrack = &m_pTracks[i];
        if (!(pTrack->flags & E_AC_STATIC_BLEND_TRACK))
        {
            if (AnimateTrack(pTrack, srcAttributeStates, &mOrient))
            {
                BlendTrackAttributes(pTrack, srcAttributeStates, m_currentFrameAttributeStates);
            }
        }
        i++;
    }
}
#pragma pop

bool EAnimController::IsComputeNeeded(int& firstActiveTrack, int frame)
{
    int i;
    if (m_lastComputeFrame == frame && !m_drawOverride)
    {
        return false;
    }
    m_lastComputeFrame = frame;
    if (!(m_flags & E_AC_ENABLED))
    {
        return false;
    }
    if (!m_bDoUpdate)
    {
        return false;
    }
    for (i = 0; i < m_numAllTracks; i++)
    {
        if (m_pTracks[i].active == true)
        {
            break;
        }
    }
    firstActiveTrack = i;
    return true;
}

void EAnimController::UpdateMirrorForTrack(eTrackFlags trackFlags, bool mirror)
{
    EACTrack* pTrack = GetTrack(trackFlags);
    if (pTrack && pTrack->active == true)
    {
        if (mirror)
        {
            pTrack->flags |= E_AC_IS_MIRRORED;
        }
        else
        {
            pTrack->flags &= ~E_AC_IS_MIRRORED;
        }
    }
}

void EAnimController::UpdateTrackPhaseLockOffset(eTrackFlags trackFlags, float offset)
{
    EACTrack* pTrack = GetTrack(trackFlags);
    if (pTrack && pTrack->active == true)
    {
        pTrack->phaseLockOffset = offset;
    }
}

void EAnimController::IgnoreComputeThisFrame()
{
    int idx = FindFirstTrackIndex();
    EACTrack* pTrack = (idx == -1) ? m_pTracks : &m_pTracks[idx];
    if (pTrack)
    {
        if (pTrack->intensity < 1.0f)
        {
            return;
        }
        float firstFramePos = pTrack->animDef.fps * (pTrack->speed * (_dt * m_globalSpeed));
        if (pTrack->pos <= firstFramePos && !pTrack->animComplete)
        {
            return;
        }
    }
    m_lastComputeFrame = _framecount;
}
