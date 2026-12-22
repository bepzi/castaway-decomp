#include <string.h>
#include "common/base/core/e_debug.h"
#include "target/game/animation/adult_sim_animator.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/graphics/e_window.h"
#include "common/base/core/e_vec3.h"
#include "target/game/assets/animations.h"
#include "common/base/e_standard_macros.h"

const unsigned int AdultSimAnimator::s_lRequiredAnimations[34] = { kAnimation_a_idle_to_walk_cw45,
                                                                   kAnimation_a_idle_to_walk_cw90,
                                                                   kAnimation_a_idle_to_walk_cw135,
                                                                   kAnimation_a_idle_to_walk_cw180,
                                                                   kAnimation_a_turn_cw22half,
                                                                   kAnimation_a_turn_cw45,
                                                                   kAnimation_a_turn_cw90,
                                                                   kAnimation_a_turn_cw135,
                                                                   kAnimation_a_turn_cw180,
                                                                   kAnimation_af_walk_base,
                                                                   kAnimation_am_walk_base,
                                                                   kAnimation_af_run,
                                                                   kAnimation_am_run,
                                                                   kAnimation_a_run_stop_leftfootpass,
                                                                   kAnimation_a_run_stop_rightfootpass,
                                                                   kAnimation_a_idle_base,
                                                                   kAnimation_a2o_standing_loop,
                                                                   kAnimation_sadface,
                                                                   kAnimation_happyface,
                                                                   kAnimation_a2o_sit_loop_short,
                                                                   kAnimation_a2o_standing_loop_short,
                                                                   kAnimation_a2o_spearfish_carry_alert,
                                                                   kAnimation_a_carry_rarm_can_large,
                                                                   kAnimation_a_swim_tread,
                                                                   kAnimation_a_swim_idle,
                                                                   kAnimation_a_swim_turninplace_180,
                                                                   kAnimation_a_swim_turninplace_135,
                                                                   kAnimation_a_swim_turninplace_90,
                                                                   kAnimation_a_swim_turninplace_45,
                                                                   kAnimation_a_swim_turninplace_22half,
                                                                   kAnimation_am_cas_idle,
                                                                   kAnimation_af_cas_idle,
                                                                   kAnimation_a_swim_freestyle,
                                                                   kAnimation_a_swim_tread2idle };
float AdultSimAnimator::s_RightArmCarryIndexArray[kAdultNode_Count];
float AdultSimAnimator::s_LeftArmCarryIndexArray[kAdultNode_Count];
float AdultSimAnimator::s_DualArmCarryIndexArray[kAdultNode_Count];
float AdultSimAnimator::s_HeadIndexArray[kAdultNode_Count];
float AdultSimAnimator::s_FXNodeIndexArray[kAdultNode_Count];
float AdultSimAnimator::s_UpperBodyIndexArray[kAdultNode_Count];
static EVec3 zAxis(0.0f, 0.0f, 1.0f);
const unsigned int AdultSimAnimator::s_nNumRequiredAnimations = 34;

AdultSimAnimator::AdultSimAnimator() {}

AdultSimAnimator::~AdultSimAnimator()
{
    const AnimRef* skill;
    bool scale;
    if (m_PendingStateFlags & kPendingStateFlagCarry)
    {
        GetStdAnimRef(m_pPerson, kAnimRightArmCarry, skill, scale);
        _animman.DelRefAsync(skill->id, EResourceManager::ENABLE_CACHING);
        m_PendingStateFlags &= ~kPendingStateFlagCarry;
    }
    for (unsigned int i = 0; i < SAnimator2::kTotalIKBones; i++)
    {
        if (m_pikData[i])
        {
            SAFE_DELETE(m_pikData[i]);
        }
    }
}

void AdultSimAnimator::GetAllIKBoneIndices(SAnimator2::eIKBones eBone,
                                           unsigned int& outRoot,
                                           unsigned int& outMid,
                                           unsigned int& outEnd)
{
    SAnimator2::GetAllIKBoneIndices(eBone, outRoot, outMid, outEnd);
    switch (eBone)
    {
        case SAnimator2::kIKLeftHandBone:
            outRoot = kAdultNode_Bip01_L_UpperArm;
            outMid = kAdultNode_Bip01_L_Forearm;
            outEnd = kAdultNode_Bip01_L_Hand;
            break;
        case SAnimator2::kIKLeftFootBone:
            outRoot = kAdultNode_Bip01_L_Thigh;
            outMid = kAdultNode_Bip01_L_Calf;
            outEnd = kAdultNode_Bip01_L_Foot;
            break;
        case SAnimator2::kIKRightHandBone:
            outRoot = kAdultNode_Bip01_R_UpperArm;
            outMid = kAdultNode_Bip01_R_Forearm;
            outEnd = kAdultNode_Bip01_R_Hand;
            break;
        case SAnimator2::kIKRightFootBone:
            outRoot = kAdultNode_Bip01_R_Thigh;
            outMid = kAdultNode_Bip01_R_Calf;
            outEnd = kAdultNode_Bip01_R_Foot;
            break;
    }
}

bool AdultSimAnimator::Initialize(cXPerson* person)
{
    m_pAwarenessManager = new AwarenessManager();
    SAnimator2::Initialize(person);
    GetAnimController().SetRootTransBone(kAdultNode_Bip01);
    GetAnimController().SetRootRotBone(kAdultNode_Bip01);
    SetBoneIndex(kRightHandBoneID, kAdultNode_handprop1_R);
    SetBoneIndex(kLeftHandBoneID, kAdultNode_handprop1_L);
    SetBoneIndex(kHeadBoneID, kAdultNode_Bip01_Head);
    SetBoneIndex(kPelvisBoneID, kAdultNode_Bip01_Pelvis);
    SetBoneIndex(kTorsoBoneID, kAdultNode_Bip01_Spine1);
    SetBoneIndex(kRightFootBoneID, kAdultNode_Bip01_R_Foot);
    SetBoneIndex(kLeftFootBoneID, kAdultNode_Bip01_L_Foot);
    for (unsigned int i = 0; i < SAnimator2::kTotalIKBones; i++)
    {
        m_pikData[i] = new IKData();
        if (i == 0 || i == 2)
        {
            m_pikData[i]->SetIsArm(true);
        }
        if (i <= 1)
        {
            m_pikData[i]->SetIsLeft(true);
        }
        else
        {
            m_pikData[i]->SetIsLeft(false);
        }
    }
    unsigned int rootBoneIdx;
    unsigned int midBoneIdx;
    unsigned int endBoneIdx;
    for (unsigned int i = 0; i < SAnimator2::kTotalIKBones; i++)
    {
        GetAllIKBoneIndices((SAnimator2::eIKBones)i, rootBoneIdx, midBoneIdx, endBoneIdx);
        GetIKData((SAnimator2::eIKBones)i)->Init(rootBoneIdx, midBoneIdx, endBoneIdx);
    }
    GetAnimController().SetMirrorAxis(E_AC_X_AXIS);
    GetAnimController().AddMirrorBonePair(kAdultNode_Bip01, kAdultNode_Bip01);
    GetAnimController().AddMirrorBonePair(kAdultNode_Bip01_Pelvis, kAdultNode_Bip01_Pelvis);
    GetAnimController().AddMirrorBonePair(kAdultNode_Bip01_Spine, kAdultNode_Bip01_Spine);
    GetAnimController().AddMirrorBonePair(kAdultNode_Bip01_Spine1, kAdultNode_Bip01_Spine1);
    GetAnimController().AddMirrorBonePair(kAdultNode_Bip01_Spine2, kAdultNode_Bip01_Spine2);
    GetAnimController().AddMirrorBonePair(kAdultNode_Bip01_Spine3, kAdultNode_Bip01_Spine3);
    GetAnimController().AddMirrorBonePair(kAdultNode_Bip01_Neck, kAdultNode_Bip01_Neck);
    GetAnimController().AddMirrorBonePair(kAdultNode_Bip01_Head, kAdultNode_Bip01_Head);
    GetAnimController().AddMirrorBonePair(kAdultNode_Bip01_L_Thigh, kAdultNode_Bip01_R_Thigh);
    GetAnimController().AddMirrorBonePair(kAdultNode_Bip01_L_Calf, kAdultNode_Bip01_R_Calf);
    GetAnimController().AddMirrorBonePair(kAdultNode_Bip01_L_Foot, kAdultNode_Bip01_R_Foot);
    GetAnimController().AddMirrorBonePair(kAdultNode_Bip01_L_Toe0, kAdultNode_Bip01_R_Toe0);
    GetAnimController().AddMirrorBonePair(kAdultNode_Bip01_L_Clavicle, kAdultNode_Bip01_R_Clavicle);
    GetAnimController().AddMirrorBonePair(kAdultNode_Bip01_L_UpperArm, kAdultNode_Bip01_R_UpperArm);
    GetAnimController().AddMirrorBonePair(kAdultNode_Bip01_L_Forearm, kAdultNode_Bip01_R_Forearm);
    GetAnimController().AddMirrorBonePair(kAdultNode_Bip01_L_Hand, kAdultNode_Bip01_R_Hand);
    GetAnimController().AddMirrorBonePair(kAdultNode_Bip01_L_Finger0, kAdultNode_Bip01_R_Finger0);
    m_pAwarenessManager->Init(this, &GetAnimController());
    return true;
}

void AdultSimAnimator::DrawCensor(ERC* prc)
{
    if (!m_pSim->HasQueuedOperation() && m_DrawCensor)
    {
        E3DWindow* pWin = EWindow::GetCurrent3DWindow();
        if (pWin)
        {
            EMat4 mOrient;
            GetAnimController().CalcNodeOrient(kAdultNode_Bip01_Spine3, mOrient);
            EVec3 vChest;
            EVec3 vChestWorld;
            vChestWorld = EVec3(0.0f, 0.1f, 0.0f) * mOrient;
            if (pWin->TransformToScreen(vChestWorld, vChest, s_censor_rect_Z_offset))
            {
                GetAnimController().CalcNodeOrient(kAdultNode_Bip01_Spine, mOrient);
                EVec3 vPelvis;
                EVec3 vPelvisWorld;
                vPelvisWorld = EVec3(-0.1f, 0.05f, 0.0f) * mOrient;
                if (pWin->TransformToScreen(vPelvisWorld, vPelvis, s_censor_rect_Z_offset))
                {
                    GetAnimController().CalcNodeOrient(kAdultNode_Bip01_L_Finger0, mOrient);
                    EVec3 vLHand;
                    EVec3 vLHandWorld;
                    vLHandWorld = EVec3(0.0f, 0.1f, 0.0f) * mOrient;
                    if (pWin->TransformToScreen(vLHandWorld, vLHand, s_censor_rect_Z_offset))
                    {
                        GetAnimController().CalcNodeOrient(kAdultNode_Bip01_R_Finger0, mOrient);
                        EVec3 vRHand;
                        EVec3 vRHandWorld;
                        vRHandWorld = EVec3(0.0f, 0.1f, 0.0f) * mOrient;
                        if (pWin->TransformToScreen(vRHandWorld, vRHand, s_censor_rect_Z_offset))
                        {
                            EVec3 vMid = (vChestWorld + vPelvisWorld) * 0.5f;
                            EVec4 vMidEye = EVec4(vMid) * pWin->m_mLookAtDotProjection;
                            float q = 1.0f / vMidEye[3];
                            float length = 1.1f * q * pWin->m_vpIn.vScale[1];
                            if (length < 0.0f)
                            {
                                length = -length;
                            }
                            float z = vChest.z;
                            if (vPelvis.z < z)
                            {
                                z = vPelvis.z;
                            }
                            EVec3 vNaughty;
                            EVec3 vUL;
                            EVec3 vBR;
                            bool brighten = GetSimulator()->GetTimeOfDay() == kNight;
                            vUL.z = z;
                            vBR.z = z;
                            int censorship = m_pPerson->GetPersonData(cXPerson::kPersonDataCensorship);
                            if (m_pPerson->GetPersonData(cXPerson::kPersonDataOutfit) == 1)
                            {
                                if (m_pPerson->IsFemale())
                                {
                                    censorship |= cXPerson::kCensorFlagChest;
                                }
                                censorship |= cXPerson::kCensorFlagPelvis;
                            }
                            if ((censorship & cXPerson::kCensorBodyMask) && !m_pPerson->IsAdult())
                            {
                                vNaughty = 0.83f * vPelvis + 0.17000002f * vChest;
                                vUL.x = vNaughty.x - 0.67f * length;
                                vBR.x = vNaughty.x + 0.67f * length;
                                vUL.y = vNaughty.y - 0.83f * length;
                                vBR.y = vNaughty.y + 0.83f * length;
                                _pGfx->SetCensorRect(vUL, vBR, brighten);
                            }
                            else
                            {
                                if (censorship & cXPerson::kCensorFlagPelvis)
                                {
                                    vNaughty = 0.95f * vPelvis + 0.050000012f * vChest;
                                    vUL.x = vNaughty.x - 0.39f * length;
                                    vBR.x = vNaughty.x + 0.39f * length;
                                    vUL.y = vNaughty.y - 0.35999998f * length;
                                    vBR.y = vNaughty.y + 0.35999998f * length;
                                    _pGfx->SetCensorRect(vUL, vBR, brighten);
                                }
                                if (censorship & cXPerson::kCensorFlagChest)
                                {
                                    vNaughty = 0.2f * vPelvis + 0.8f * vChest;
                                    vUL.x = vNaughty.x - 0.41f * length;
                                    vBR.x = vNaughty.x + 0.41f * length;
                                    vUL.y = vNaughty.y - 0.34f * length;
                                    vBR.y = vNaughty.y + 0.34f * length;
                                    _pGfx->SetCensorRect(vUL, vBR, brighten);
                                }
                                if (censorship & cXPerson::kCensorFlagLap)
                                {
                                    vNaughty = 1.2f * vPelvis + -0.20000005f * vChest;
                                    vUL.x = vNaughty.x - 0.67f * length;
                                    vBR.x = vNaughty.x + 0.67f * length;
                                    vUL.y = vNaughty.y - 0.67f * length;
                                    vBR.y = vNaughty.y + 0.67f * length;
                                    _pGfx->SetCensorRect(vUL, vBR, brighten);
                                }
                                if (censorship & cXPerson::kCensorFlagRightHand)
                                {
                                    float x_offset = 0.37f;
                                    float y_offset = 0.37f;
                                    vNaughty = vRHand;
                                    vUL.x = vNaughty.x - x_offset * length;
                                    vBR.x = vNaughty.x + x_offset * length;
                                    vUL.y = vNaughty.y - y_offset * length;
                                    vBR.y = vNaughty.y + y_offset * length;
                                    vBR.z = vNaughty.z;
                                    vUL.z = vNaughty.z;
                                    _pGfx->SetCensorRect(vUL, vBR, brighten);
                                }
                                if (censorship & cXPerson::kCensorFlagLeftHand)
                                {
                                    float x_offset = 0.37f;
                                    float y_offset = 0.37f;
                                    vNaughty = vLHand;
                                    vUL.x = vNaughty.x - x_offset * length;
                                    vBR.x = vNaughty.x + x_offset * length;
                                    vUL.y = vNaughty.y - y_offset * length;
                                    vBR.y = vNaughty.y + y_offset * length;
                                    vBR.z = vNaughty.z;
                                    vUL.z = vNaughty.z;
                                    _pGfx->SetCensorRect(vUL, vBR, brighten);
                                }
                            }
                            _pGfx->DrawCensorRects(prc);
                            pWin->Select(prc);
                        }
                    }
                }
            }
        }
    }
}

void AdultSimAnimator::InitStaticAnimationElements()
{
    memset(s_RightArmCarryIndexArray, 0, sizeof(s_RightArmCarryIndexArray));
    memset(s_LeftArmCarryIndexArray, 0, sizeof(s_LeftArmCarryIndexArray));
    memset(s_DualArmCarryIndexArray, 0, sizeof(s_DualArmCarryIndexArray));
    memset(s_HeadIndexArray, 0, sizeof(s_HeadIndexArray));
    memset(s_FXNodeIndexArray, 0, sizeof(s_FXNodeIndexArray));
    memset(s_UpperBodyIndexArray, 0, sizeof(s_UpperBodyIndexArray));
    s_RightArmCarryIndexArray[kAdultNode_Bip01_R_Clavicle] = 1.0f;
    s_RightArmCarryIndexArray[kAdultNode_Bip01_R_UpperArm] = 1.0f;
    s_RightArmCarryIndexArray[kAdultNode_Bip01_R_Forearm] = 1.0f;
    s_RightArmCarryIndexArray[kAdultNode_Bip01_R_Hand] = 1.0f;
    s_RightArmCarryIndexArray[kAdultNode_Bip01_R_Finger0] = 1.0f;
    s_RightArmCarryIndexArray[kAdultNode_Bip01_R_Thumb] = 1.0f;
    s_RightArmCarryIndexArray[kAdultNode_handprop1_R] = 1.0f;
    s_RightArmCarryIndexArray[kAdultNode_handprop2_R] = 1.0f;
    s_LeftArmCarryIndexArray[kAdultNode_Bip01_L_Clavicle] = 1.0f;
    s_LeftArmCarryIndexArray[kAdultNode_Bip01_L_UpperArm] = 1.0f;
    s_LeftArmCarryIndexArray[kAdultNode_Bip01_L_Forearm] = 1.0f;
    s_LeftArmCarryIndexArray[kAdultNode_Bip01_L_Hand] = 1.0f;
    s_LeftArmCarryIndexArray[kAdultNode_Bip01_L_Finger0] = 1.0f;
    s_DualArmCarryIndexArray[kAdultNode_Bip01_L_Clavicle] = 1.0f;
    s_DualArmCarryIndexArray[kAdultNode_Bip01_L_UpperArm] = 1.0f;
    s_DualArmCarryIndexArray[kAdultNode_Bip01_L_Forearm] = 1.0f;
    s_DualArmCarryIndexArray[kAdultNode_Bip01_L_Hand] = 1.0f;
    s_DualArmCarryIndexArray[kAdultNode_Bip01_L_Finger0] = 1.0f;
    s_DualArmCarryIndexArray[kAdultNode_Bip01_R_Clavicle] = 1.0f;
    s_DualArmCarryIndexArray[kAdultNode_Bip01_R_UpperArm] = 1.0f;
    s_DualArmCarryIndexArray[kAdultNode_Bip01_R_Forearm] = 1.0f;
    s_DualArmCarryIndexArray[kAdultNode_Bip01_R_Hand] = 1.0f;
    s_DualArmCarryIndexArray[kAdultNode_Bip01_R_Finger0] = 1.0f;
    s_HeadIndexArray[kAdultNode_Bip01_Head] = 1.0f;
    s_FXNodeIndexArray[kAdultNode_propC] = 1.0f;
    s_UpperBodyIndexArray[kAdultNode_Bip01_Spine1] = 1.0f;
    s_UpperBodyIndexArray[kAdultNode_Bip01_Spine2] = 1.0f;
    s_UpperBodyIndexArray[kAdultNode_Bip01_Spine3] = 1.0f;
    s_UpperBodyIndexArray[kAdultNode_Bip01_Neck] = 1.0f;
    s_UpperBodyIndexArray[kAdultNode_Bip01_Head] = 1.0f;
    s_UpperBodyIndexArray[kAdultNode_Bip01_R_Clavicle] = 1.0f;
    s_UpperBodyIndexArray[kAdultNode_Bip01_R_UpperArm] = 1.0f;
    s_UpperBodyIndexArray[kAdultNode_Bip01_R_Forearm] = 1.0f;
    s_UpperBodyIndexArray[kAdultNode_Bip01_R_Hand] = 1.0f;
    s_UpperBodyIndexArray[kAdultNode_Bip01_R_Finger0] = 1.0f;
    s_UpperBodyIndexArray[kAdultNode_Bip01_L_Clavicle] = 1.0f;
    s_UpperBodyIndexArray[kAdultNode_Bip01_L_UpperArm] = 1.0f;
    s_UpperBodyIndexArray[kAdultNode_Bip01_L_Forearm] = 1.0f;
    s_UpperBodyIndexArray[kAdultNode_Bip01_L_Hand] = 1.0f;
    s_UpperBodyIndexArray[kAdultNode_Bip01_L_Finger0] = 1.0f;
}

void AdultSimAnimator::handleMoodAnimations()
{
    int MoodId = kAnimation_happyface;
    float Intensity = 2.0f * GetMotiveMag(m_pSim->GetPerson()->GetMotive(kMotiveMood)) - 1.0f;
    if (Intensity < 0.0f)
    {
        Intensity = -Intensity;
        MoodId = kAnimation_sadface;
    }
    if (MoodId != m_LastHappySadAnimId)
    {
        m_LastHappySadAnimId = MoodId;
        GetAnimController().StopTrack(E_AC_HAPPY_SAD_TRACK);
        if (MoodId != 0)
        {
            EACTrack* pTrack = GetAnimController().SetTrackAnim(E_AC_HAPPY_SAD_TRACK, MoodId, -1, -1.0f, NULL);
            GetAnimController().SetTrackPos(pTrack, 0.0f, true);
            GetAnimController().SetTrackSpeed(pTrack, 0.0f);
            E_ASSERT(GetAnimController().GetNodeCount());
            GetAnimController().SetTrackBlendFactors(pTrack, s_HeadIndexArray);
        }
    }
    if (GetAnimController().IsTrackValid(E_AC_HAPPY_SAD_TRACK))
    {
        GetAnimController().SetTrackIntensity(E_AC_HAPPY_SAD_TRACK, Intensity);
    }
}

void AdultSimAnimator::selectIdleOverlay()
{
    const AnimRef* SkillId;
    bool scale;
    if (!(m_StateFlags & kStateFlagIdleOverlaysDisabled) && m_AnimState != SAnimator2::kAnimStateAWMiddle &&
        !shouldUseLowMotiveIdle() && m_locomotion_state != SAnimator2::SANIMATOR2_LOCOMOTION_WATER &&
        !(m_StateFlags & kStateFlagLongIdleStarted))
    {
        if (m_PendingStateFlags & kPendingStateFlagIdleOverlay)
        {
            bool scale;
            GetStdAnimRef(m_pPerson, (StdAnimIdx)m_pendingIdleOverlay, SkillId, scale);
            if (!_animman.GetRef(SkillId->id))
            {
                return;
            }
            m_PendingStateFlags &= ~kPendingStateFlagIdleOverlay;
            m_pendingIdleOverlay = kAnimBlank;
        }
        else if (!(m_StateFlags & kStateFlagIdleOverlayActive) && rand() % 100 < MiscTweakTool::kIdleOverlayChance)
        {
            int selectionIndex;
            StdAnimIdx idleSelection = kAnimIdleOverlayFidget1;
            static const size_t kNumIdleOverlays = 5;
            int chances[kNumIdleOverlays];
            m_StateFlags |= kStateFlagIdleOverlayActive;
            chances[0] = MiscTweakTool::kIdleOverlayOneChance;
            if (m_pPerson->IsCarrying() == true || (m_StateFlags & kStateFlagDefaultCarry) ||
                m_pAwarenessManager->IsAutoCarryActive())
            {
                chances[1] = chances[0];
            }
            else
            {
                chances[1] = chances[0] + MiscTweakTool::kIdleOverlayTwoChance;
            }
            chances[2] = chances[1] + MiscTweakTool::kIdleOverlayThreeChance;
            chances[3] = chances[2] + MiscTweakTool::kIdleOverlayFourChance;
            chances[4] = chances[3] + MiscTweakTool::kIdleOverlayFiveChance;
            int selectionValue = rand() % chances[4];
            for (selectionIndex = 0; selectionIndex < kNumIdleOverlays; selectionIndex++)
            {
                if (selectionValue <= chances[selectionIndex])
                {
                    break;
                }
            }
            switch (selectionIndex)
            {
                case 0:
                    idleSelection = kAnimIdleOverlayFidget1;
                    break;
                case 1:
                    idleSelection = kAnimIdleOverlayFidget2;
                    break;
                case 2:
                    idleSelection = kAnimIdleOverlayFidget3;
                    break;
                case 3:
                    idleSelection = kAnimIdleOverlayFidget4;
                    break;
                case 4:
                    idleSelection = kAnimIdleOverlayFidget5;
                    break;
            }
            GetStdAnimRef(m_pPerson, idleSelection, SkillId, scale);
            if (_animman.GetRef(SkillId->id))
            {
                _animman.AddRef(SkillId->id, NULL, 0);
            }
            else
            {
                _animman.AddRefAsync(SkillId->id);
                m_pendingIdleOverlay = idleSelection;
                m_PendingStateFlags |= kPendingStateFlagIdleOverlay;
                return;
            }
        }
        else
        {
            return;
        }
        EACTrack* pTrack = GetAnimController().SetTrackAnim(E_AC_IDLE_OVERLAY_TRACK, SkillId->id, -1, -1.0f, NULL);
        _animman.DelRef(SkillId->id, EResourceManager::ENABLE_CACHING);
        float fBlendTime = BlendingTweakTool::kDefaultBlendTime;
        if (pTrack)
        {
            GetAnimController().SetTrackIntensity(pTrack, 0.0001f, true);
            GetAnimController().SetTrackBlendFactors(pTrack, s_UpperBodyIndexArray);
            GetAnimController().SetTrackBlendSmooth(pTrack, 1.0f, fBlendTime, 0.01f);
            pTrack->animDef.endAction = 1;
        }
    }
}

void AdultSimAnimator::lockHandsUpCarryNodes()
{
    E_ASSERT(GetAnimController().GetNodeCount());
    GetAnimController().SetTrackBlendFactors(E_AC_CARRY_TRACK, s_DualArmCarryIndexArray);
}

void AdultSimAnimator::lockCarryArmNodes(float* pNodeList, EACTrack* pTrack)
{
    E_ASSERT(GetAnimController().GetNodeCount());
    GetAnimController().SetTrackBlendFactors(pTrack, pNodeList);
}

void AdultSimAnimator::lockCarryArmNodes(float* pNodeList, int eTrkFlag)
{
    E_ASSERT(GetAnimController().GetNodeCount());
    GetAnimController().SetTrackBlendFactors((eTrackFlags)eTrkFlag, pNodeList);
}

void AdultSimAnimator::LoadCarryAsync()
{
    const AnimRef* skill;
    bool scale;
    GetStdAnimRef(m_pPerson, kAnimRightArmCarry, skill, scale);
    if (!_animman.GetRef(skill->id))
    {
        _animman.AddRefAsync(skill->id);
        m_PendingStateFlags |= kPendingStateFlagCarry;
    }
    else
    {
        _animman.AddRef(skill->id, NULL, 0);
    }
}

bool AdultSimAnimator::CheckPendingCarryAnimation(const AnimRef*& skill, bool& scale)
{
    GetStdAnimRef(m_pPerson, kAnimRightArmCarry, skill, scale);
    if (_animman.GetRef(skill->id))
    {
        m_PendingStateFlags &= ~kPendingStateFlagCarry;
        return true;
    }
    return false;
}

void AdultSimAnimator::startCarry()
{
    ObjectModule* module = GetObjectModule();
    m_carryObjectID = m_pPerson->GetObjectSlot(0)->GetObjectID();
    if (m_carryObjectID != 0)
    {
        cXObject* pObj = module->GetObjectFromID(m_carryObjectID);
        if (pObj->GetISimInstance())
        {
            pObj->GetISimInstance()->ShouldInterestFade(false);
        }
    }
    if (!GetAnimController().IsTrackValid(E_AC_CARRY_TRACK))
    {
        if (!(m_PendingStateFlags & kPendingStateFlagCarry))
        {
            LoadCarryAsync();
        }
        const AnimRef* skill;
        bool scale;
        if (CheckPendingCarryAnimation(skill, scale))
        {
            m_StateFlags |= kStateFlagDefaultCarry;
            EACTrack* pTrack = GetAnimController().SetTrackAnim(E_AC_CARRY_TRACK, skill->id, -1, -1.0f, NULL);
            _animman.DelRef(skill->id, EResourceManager::ENABLE_CACHING);
            GetAnimController().SetTrackIntensity(pTrack, 1.0f, true);
            GetAnimController().SetTrackSpeed(pTrack, m_TimeMultiplier);
            lockCarryArmNodes(s_RightArmCarryIndexArray, pTrack);
            if (m_StateFlags & kStateFlagCarrySuspended)
            {
                GetAnimController().SuspendTrack(pTrack);
            }
        }
    }
}

void AdultSimAnimator::SetFXNodeArrayBlendFactor(EACTrack* pTrack)
{ GetAnimController().SetTrackBlendFactors(pTrack, s_FXNodeIndexArray); }

TreeReturnCode AdultSimAnimator::CarryBehavior(const AnimateNewParam* param,
                                               short animID,
                                               const AnimRef*& skill,
                                               StackElem* elem)
{
    bool scale = false;
    float fBlendTime = 0.0f;
    if (param->GetBehavior() == kAnimateBehaviorBlendedCarry)
    {
        fBlendTime = BlendingTweakTool::kCarryBlendTime;
    }
    if (animID == 0)
    {
        if (GetAnimController().IsTrackValid(E_AC_CARRY_TRACK))
        {
            GetAnimController().SetTrackBlendSmooth(E_AC_CARRY_TRACK, 0.0f, fBlendTime, 0.01f);
        }
        if (m_StateFlags & kStateFlagDefaultCarry)
        {
            m_StateFlags |= kStateFlagDefaultCarryReplaced;
            m_StateFlags &= ~kStateFlagDefaultCarry;
        }
        else
        {
            m_StateFlags &= ~kStateFlagCustomCarry;
        }
        UpdateAnimationValidity();
        return kTrueComplete;
    }
    TreeReturnCode code = resolveSkillForPrimitive(elem, param, skill, scale);
    if (code == kTrueComplete)
    {
        code = loadSkillAnim(skill);
    }
    if (code != kTrueComplete)
    {
        UpdateAnimationValidity();
        return code;
    }
    EACTrack* pTrack = GetAnimController().SetTrackAnim(E_AC_CARRY_TRACK, skill->id, -1, -1.0f, NULL);
    UpdateTrackScale(pTrack, scale);
    GetAnimController().SetTrackIntensity(pTrack, 0.0001f, true);
    GetAnimController().SetTrackBlendSmooth(pTrack, 1.0f, fBlendTime, 0.01f);
    if (skill->id == kAnimation_a_botharms_handsup)
    {
        lockHandsUpCarryNodes();
    }
    else
    {
        lockCarryArmNodes(s_RightArmCarryIndexArray, pTrack);
    }
    if (param->GetBackwards() == true)
    {
        GetAnimController().SetTrackSpeed(pTrack, -m_TimeMultiplier);
        GetAnimController().SetTrackPos(pTrack, 1.0f, true);
    }
    else
    {
        GetAnimController().SetTrackSpeed(pTrack, m_TimeMultiplier);
    }
    m_StateFlags |= kStateFlagCustomCarry;
    m_StateFlags &= ~kStateFlagDefaultCarry;
    UpdateAnimationValidity();
    return kTrueComplete;
}

float AdultSimAnimator::GetMovementVelocityFromStyle(SAnimator2::eWalkRunStyle style)
{
    float fVelocity = MiscTweakTool::kSimMoveWalkVelocity;
    switch (style)
    {
        case kWalkingStyle:
            return fVelocity;
        case kFreeMoveWalkStyle:
            return DirectControlTweakTool::kFreeMoveWalkVelocity;
        case kTiredWalkStyle:
            return m_TiredWalkVelocity;
        case kBladderLowWalkStyle:
            return m_BladderLowWalkVelocity;
        case kRunningStyle:
        case kImmediateRunStyle:
            return MiscTweakTool::kSimMoveRunVelocity;
        case kFreeMoveRunStyle:
            return DirectControlTweakTool::kFreeMoveRunVelocity;
        case kPreSidestepStyle:
        case kPostSidestepStyle:
            return 0.0f;
        case kSidestepStyle:
            return DirectControlTweakTool::kRoutingSidestepVelocity;
    }
    return fVelocity;
}

const char* AdultSimAnimator::GetAutoCarryLabel() { return "Auto Carry"; }
