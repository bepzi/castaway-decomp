#include "target/game/animation/simulation/tree_branch_manager.h"
#include <EASTL/list.h>
#include "target/game/level/e_igameinstance.h"
#include "common/engine/graphics/e_lights.h"
#include "common/engine/graphics/e_pointlight.h"
#include "target/game/level/e_midlotinstance.h"
#include "target/game/animation/simulation/angular_spring.h"
#include "target/game/level/branch_instance.h"
#include "common/engine/manager/e_modelman.h"
#include "common/engine/manager/e_shaderman.h"
#include "target/game/level/e_lightgrid.h"
#include "target/game/level/tree_instance.h"
#include "target/game/weather/weather_manager.h"
#include "target/game/simulator/core/simulator.h"
#include "common/engine/core/e_engine.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "common/base/e_standard_macros.h"
#include "common/base/core/e_quat.h"
#include "common/engine/resource/e_rmodel.h"
#include "target/game/assets/animations.h"
#include "target/game/assets/characters.h"
#include "target/game/assets/models.h"

#if defined(EA_PLATFORM_REVOLUTION)
static const unsigned int kBranchDefaultPoseAnim = kAnimation_o_istreeleafwiidefaultpose;
static const unsigned int kPalmBranchCharacter = kCharacter_ispalmtreewiileaf;
static const unsigned int kBananaBranchCharacter = kCharacter_isbananatreewiileaf;
static const unsigned int kPalmBranchModel = kModel_ispalmtreewiileaf;
static const unsigned int kDateBranchModel = kModel_isdatepalmtreewiileaf;
static const unsigned int kPapayaBranchModel = kModel_ispapayatreewiileaf;
static const unsigned int kBananaBranchModel = kModel_isbananatreewiileaf;
#else
static const unsigned int kBranchDefaultPoseAnim = kAnimation_o_istreeleaf1;
static const unsigned int kPalmBranchCharacter = kCharacter_ispalmtreeleaf;
static const unsigned int kBananaBranchCharacter = kCharacter_isbananatreeleaf;
static const unsigned int kPalmBranchModel = kModel_ispalmtreeleaf;
static const unsigned int kDateBranchModel = kModel_isdatepalmtreeleaf;
static const unsigned int kPapayaBranchModel = kModel_ispapayatreeleaf;
static const unsigned int kBananaBranchModel = kModel_isbananatreeleaf;
#endif

TreeBranchManager* TreeBranchManager::s_pTreeBranchManager = NULL;
const float TreeBranchManager::DEFAULT_WIND_FORCE_MULTIPLICATION_FACTOR = 10.0f;
const float TreeBranchManager::DEFAULT_MAX_ANGULAR_VELOCITY = 2.0f;

TreeBranchManager::TreeBranchManager()
{
    m_pLevel = NULL;
    Init();
}

TreeBranchManager::~TreeBranchManager()
{
    for (unsigned int j = 0; j < WindTree::kTotalBranchControllers; j++)
    {
        for (unsigned int i = 0; i < WindTree::kTotalBranchOrientations; i++)
        {
            delete m_pBranchInstances[j][i];
        }
    }

    for (unsigned int i = 0; i < WindTree::kTotalBranchOrientations; i++)
    {
        delete m_pAngularSprings[i];
    }
}

void TreeBranchManager::Update()
{
    for (unsigned int j = 0; j < WindTree::kTotalBranchControllers; j++)
    {
        for (unsigned int i = 0; i < WindTree::kTotalBranchOrientations; i++)
        {
            m_lastPosition[j][i] = EVec3(0.0f);
        }
    }

    if (GetWeatherManager()->IsTreeBranchAnimationDisabled())
    {
        return;
    }

    if (!GetWeatherManager()->IsForceRain() && (GetSimulator()->IsPausedAtAll() || GetSimulator()->IsStopped()))
    {
        return;
    }

    for (unsigned int j = 0; j < WindTree::kTotalBranchControllers; j++)
    {
        for (unsigned int i = 0; i < WindTree::kTotalBranchOrientations; i++)
        {
            m_pBranchInstances[j][i]->Update();
        }
    }

    for (unsigned int i = 0; i < WindTree::kTotalBranchOrientations; i++)
    {
        m_pAngularSprings[i]->Update(_dt);
    }

    for (unsigned int i = 1; i < WindTree::kTotalPalmBranchTypes; i++)
    {
        DoLightingCalculations(i - 1);
    }
}

WindTree::eBranchAnimControllers TreeBranchManager::GetBranchControllerForStyle(WindTree::eBranchStyle style)
{
    switch (style)
    {
        case WindTree::kPalmBranch:
            return WindTree::kPalmBranchController;
        case WindTree::kDateBranch:
            return WindTree::kDateBranchController;
        case WindTree::kBananaBranch:
            return WindTree::kBananaBranchController;
        case WindTree::kPapayaBranch:
            return WindTree::kPapayaBranchController;
    }
    return WindTree::kPalmBranchController;
}

TreeBranchManager* TreeBranchManager::GetManager()
{
    if (!s_pTreeBranchManager)
    {
        s_pTreeBranchManager = new TreeBranchManager;
    }
    return s_pTreeBranchManager;
}

void TreeBranchManager::Init()
{
    m_windForceMultiplier = DEFAULT_WIND_FORCE_MULTIPLICATION_FACTOR;
    m_maxAngularVelocity = DEFAULT_MAX_ANGULAR_VELOCITY;
    ComputeMidLotData();

    for (unsigned int j = 0; j < WindTree::kTotalBranchControllers; j++)
    {
        for (unsigned int i = 0; i < WindTree::kTotalBranchOrientations; i++)
        {
            m_TreeBranchAssociation[j][i].Init();
        }
    }

    for (unsigned int i = 0; i < WindTree::kTotalBranchOrientations; i++)
    {
        EVec3 orient = GetBranchDirection((WindTree::eBranchOrientation)i);
        m_pAngularSprings[i] = CreateAngularSpring(orient, 10.0f, 1.0f, true);
    }

    for (unsigned int j = 0; j < WindTree::kTotalBranchControllers; j++)
    {
        for (unsigned int i = 0; i < WindTree::kTotalBranchOrientations; i++)
        {
            m_pBranchInstances[j][i] = new BranchInstance(&m_BranchData[j][i]);
            m_pBranchInstances[j][i]->Init();
            m_pBranchInstances[j][i]->SetBranchOrientation((WindTree::eBranchOrientation)i);
            EVec3 rot = GetBranchCompositeEulerRotation((WindTree::eBranchOrientation)i);
            m_pBranchInstances[j][i]->UpdateDrawRotation(rot);
        }
    }

    InitAddtionalPalmBranchInstances();
}

void TreeBranchManager::ComputeMidLotData()
{
    for (unsigned int j = 0; j < WindTree::kTotalBranchControllers; j++)
    {
        for (unsigned int i = 0; i < WindTree::kTotalBranchOrientations; i++)
        {
            MidLotObject& obj = m_BranchData[j][i];
            obj.animID = kBranchDefaultPoseAnim;
            obj.charID = GetBranchCharID((WindTree::eBranchAnimControllers)j);
            obj.modelID = GetBranchModelID((WindTree::eBranchAnimControllers)j);
            obj.fScale = EVec3(1.0f, 1.0f, 1.0f);
            obj.fTransform = EVec3(0.0f);
            obj.magicCookie = 0;
            obj.replaceShaderID = 0;
            obj.searchShaderID = 0;
            obj.fRotation = GetBranchCompositeEulerRotation((WindTree::eBranchOrientation)i);
        }
    }
}

unsigned int TreeBranchManager::GetBranchCharID(WindTree::eBranchAnimControllers controller)
{
    switch (controller)
    {
        case WindTree::kPalmBranchController:
            return kPalmBranchCharacter;
        case WindTree::kBananaBranchController:
            return kBananaBranchCharacter;
    }
    return kPalmBranchCharacter;
}

unsigned int TreeBranchManager::GetBranchModelID(WindTree::eBranchAnimControllers controller)
{
    switch (controller)
    {
        case WindTree::kPalmBranchController:
            return kPalmBranchModel;
        case WindTree::kBananaBranchController:
            return kBananaBranchModel;
    }
    return kPalmBranchModel;
}

unsigned int TreeBranchManager::GetPalmBranchModelID(WindTree::ePalmBranchType type)
{
    switch (type)
    {
        case WindTree::kPalmBranchTypePalm:
            return kPalmBranchModel;
        case WindTree::kPalmBranchTypeDate:
            return kDateBranchModel;
        case WindTree::kPalmBranchTypePapaya:
            return kPapayaBranchModel;
    }
    return kPalmBranchModel;
}

void TreeBranchManager::InitAddtionalPalmBranchInstances()
{
    for (unsigned int i = 1; i < WindTree::kTotalPalmBranchTypes; i++)
    {
        unsigned int modelId = GetPalmBranchModelID((WindTree::ePalmBranchType)i);
        if (modelId)
        {
            m_AdditionalBranchInstances[i - 1].m_pModel = _modelman.AddRef(modelId, NULL, 0);
            if (!m_AdditionalBranchInstances[i - 1].m_pModel)
            {
                return;
            }
            BuildBranchDigests(i - 1);
        }

        if (m_AdditionalBranchInstances[i - 1].m_pModel->HasModifiableColor())
        {
            m_AdditionalBranchInstances[i - 1].m_materialColorOverride = 0;
        }
    }
}

void TreeBranchManager::BuildBranchDigests(unsigned int idx)
{
    if (!m_AdditionalBranchInstances[idx].m_pModel)
    {
        return;
    }

    m_AdditionalBranchInstances[idx].m_nDigest = m_AdditionalBranchInstances[idx].m_pModel->GetShaderCount();
    if (!m_AdditionalBranchInstances[idx].m_nDigest)
    {
        return;
    }

    m_AdditionalBranchInstances[idx].m_pDigest = (DigestGeomShaderPtr*)MainHeap()->MallocWrapper(
        m_AdditionalBranchInstances[idx].m_nDigest * sizeof(DigestGeomShaderPtr), 0);
    DigestGeomShaderPtr* digest = m_AdditionalBranchInstances[idx].m_pDigest;

    for (int cSubModel = 0; cSubModel < m_AdditionalBranchInstances[idx].m_pModel->m_subModels.GetSize(); cSubModel++)
    {
        ESubModel& sm = m_AdditionalBranchInstances[idx].m_pModel->m_subModels[cSubModel];
        for (int cSubModelShader = 0; cSubModelShader < sm.m_subModelShaders.GetSize(); cSubModelShader++)
        {
            ESubModelShader& sms = sm.m_subModelShaders[cSubModelShader];
            sm.m_subModelShaders[cSubModelShader].m_pParent = &sm;
            digest->m_pShader = _shaderman.AddRef(sms.m_shaderId, NULL, 0);
            digest->m_nNode = sm.m_nNode;
            digest->m_nNodeStateFlags = 0;
            digest->m_pDL = sms.GetDisplayList();
            digest++;
        }
    }
}

static const float kMinLightDistance = 0.000001f;
static const float kMaxInvLightDistance = 1000000.0f;

void TreeBranchManager::DoLightingCalculations(unsigned int idx)
{
    ELights& lightsOut = m_AdditionalBranchInstances[idx].m_lights;
    EVec3 vTargetPos = m_AdditionalBranchInstances[idx].m_boundSphere.vCenter;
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
        const ELightGrid::LightData& ld = rd->m_directional[i];
        EDirLight& dl = lightsOut.dir[i];
        dl.vColor = ld.m_color;
        dl.vDir = ld.m_position;
        lightsOut.numDir++;
    }

    m_pLevel->GetLightsAtLocation(vTargetPos, Room::kOutsideRoomID, lightsOut);

#if defined(EA_PLATFORM_PS2)
    int numDir = lightsOut.numDir;
    for (int i = 0; i < lightsOut.numPoint && numDir < ELights::kMaxDirLights; i++)
    {
        const EPointLight& pl = lightsOut.point[i];

        EVec3 vDir = vTargetPos - pl.vPos;
        float dist = vDir.Mag();
        float invDist = dist > kMinLightDistance ? 1.0f / dist : kMaxInvLightDistance;

        vDir *= invDist;

        float intensity = pl.radius * invDist;
        if (intensity > 1.0f)
        {
            intensity = 1.0f;
        }
        intensity *= intensity;

        lightsOut.dir[numDir].vDir = vDir;
        lightsOut.dir[numDir++].vColor = pl.vColor * intensity;
    }

    lightsOut.numDir = numDir;
    lightsOut.numPoint = 0;
#endif
}

void TreeBranchManager::AssignRandomBranches(TreeInstance* pTree)
{
    unsigned int randBranchOmit = rand() % BRANCH_ANGLES_PER_QUADRANT;
    unsigned int randNum[NUM_RANDOM_BRANCHES];
    for (unsigned int i = 0; i < NUM_RANDOM_BRANCHES; i++)
    {
        randNum[i] = rand() % WindTree::kTotalBranchPitches;
    }

    unsigned int firstOffset;
    unsigned int secondOffset;
    switch (randBranchOmit)
    {
        case 0:
            firstOffset = WindTree::kBranchUp_CCW30;
            secondOffset = WindTree::kBranchUp_CCW60;
            break;
        case 1:
            firstOffset = WindTree::kBranchUp_CCW0;
            secondOffset = WindTree::kBranchUp_CCW60;
            break;
        case 2:
            firstOffset = WindTree::kBranchUp_CCW0;
            secondOffset = WindTree::kBranchUp_CCW30;
            break;
        default:
            firstOffset = WindTree::kBranchUp_CCW0;
            secondOffset = WindTree::kBranchUp_CCW30;
            break;
    }

    for (unsigned int i = 0; i < NUM_BRANCH_QUADRANTS; i++)
    {
        randNum[i] += firstOffset + i * WindTree::kBranchUp_CCW90;
    }

    for (unsigned int i = NUM_BRANCH_QUADRANTS; i < NUM_RANDOM_BRANCHES; i++)
    {
        randNum[i] += secondOffset + (i - NUM_BRANCH_QUADRANTS) * WindTree::kBranchUp_CCW90;
    }

    unsigned int branchCtrlIdx = GetBranchControllerForStyle((WindTree::eBranchStyle)pTree->GetTreeType());
    for (unsigned int i = 0; i < NUM_RANDOM_BRANCHES; i++)
    {
        m_TreeBranchAssociation[branchCtrlIdx][randNum[i]].Add(pTree);
    }

    for (unsigned int i = 0; i < NUM_BRANCH_QUADRANTS; i++)
    {
        m_TreeBranchAssociation[branchCtrlIdx][randBranchOmit * WindTree::kTotalBranchPitches + WindTree::kBranchUp +
                                               i * WindTree::kBranchUp_CCW90]
            .Add(pTree);
        m_TreeBranchAssociation[branchCtrlIdx][randBranchOmit * WindTree::kTotalBranchPitches + WindTree::kBranchDown +
                                               i * WindTree::kBranchUp_CCW90]
            .Add(pTree);
    }
}

void TreeBranchManager::AssignRandomBranches(ISimInstance* pTree)
{
    unsigned int randBranchOmit = rand() % BRANCH_ANGLES_PER_QUADRANT;
    unsigned int randNum[NUM_RANDOM_BRANCHES];
    for (unsigned int i = 0; i < NUM_RANDOM_BRANCHES; i++)
    {
        randNum[i] = rand() % WindTree::kTotalBranchPitches;
    }

    unsigned int firstOffset;
    unsigned int secondOffset;
    switch (randBranchOmit)
    {
        case 0:
            firstOffset = WindTree::kBranchUp_CCW30;
            secondOffset = WindTree::kBranchUp_CCW60;
            break;
        case 1:
            firstOffset = WindTree::kBranchUp_CCW0;
            secondOffset = WindTree::kBranchUp_CCW60;
            break;
        case 2:
            firstOffset = WindTree::kBranchUp_CCW0;
            secondOffset = WindTree::kBranchUp_CCW30;
            break;
        default:
            firstOffset = WindTree::kBranchUp_CCW0;
            secondOffset = WindTree::kBranchUp_CCW30;
            break;
    }

    for (unsigned int i = 0; i < NUM_BRANCH_QUADRANTS; i++)
    {
        randNum[i] += firstOffset + i * WindTree::kBranchUp_CCW90;
    }

    for (unsigned int i = NUM_BRANCH_QUADRANTS; i < NUM_RANDOM_BRANCHES; i++)
    {
        randNum[i] += secondOffset + (i - NUM_BRANCH_QUADRANTS) * WindTree::kBranchUp_CCW90;
    }

    unsigned int branchCtrlIdx = GetBranchControllerForStyle((WindTree::eBranchStyle)pTree->GetTreeType());
    for (unsigned int i = 0; i < NUM_RANDOM_BRANCHES; i++)
    {
        m_TreeBranchAssociation[branchCtrlIdx][randNum[i]].Add(pTree);
    }

    for (unsigned int i = 0; i < NUM_BRANCH_QUADRANTS; i++)
    {
        m_TreeBranchAssociation[branchCtrlIdx][randBranchOmit * WindTree::kTotalBranchPitches + WindTree::kBranchUp +
                                               i * WindTree::kBranchUp_CCW90]
            .Add(pTree);
        m_TreeBranchAssociation[branchCtrlIdx][randBranchOmit * WindTree::kTotalBranchPitches + WindTree::kBranchDown +
                                               i * WindTree::kBranchUp_CCW90]
            .Add(pTree);
    }
}

AngularSpring* TreeBranchManager::CreateAngularSpring(EVec3& orient, float mass, float xArea, bool bEnableGravityUpdate)
{ return new AngularSpring(orient, mass, xArea, bEnableGravityUpdate); }

static const int kBranchYawStep = 90 / TreeBranchManager::BRANCH_ANGLES_PER_QUADRANT;
static const float kBranchPitchAngle = 30.0f;

EVec3 TreeBranchManager::GetBranchCompositeEulerRotation(WindTree::eBranchOrientation branch)
{
    E_ASSERT(branch < WindTree::kTotalBranchOrientations);

    unsigned int pitchIdx = (unsigned int)branch % WindTree::kTotalBranchPitches;
    unsigned int yawIdx = (unsigned int)branch / WindTree::kTotalBranchPitches;
    WindTree::eBranchPitch ePitch = (WindTree::eBranchPitch)pitchIdx;
    float radYaw = ANGLE_DTOR((float)(yawIdx * kBranchYawStep));

    float rotY = 0.0f;
    switch (ePitch)
    {
        case WindTree::kBranchUp:
            rotY = ANGLE_DTOR(-kBranchPitchAngle);
            break;
        case WindTree::kBranchNeutral:
            rotY = 0.0f;
            break;
        case WindTree::kBranchDown:
            rotY = ANGLE_DTOR(kBranchPitchAngle);
            break;
        default:
            E_ASSERT(false);
            break;
    }

    EMat4 rotMat;
    rotMat.RotateY(rotY);
    rotMat.PostRotateZ(radYaw);
    EVec3 eulerRot = rotMat.ToEulerXYZ();
    return eulerRot;
}

EVec3 TreeBranchManager::GetBranchDirection(WindTree::eBranchOrientation branch)
{
    EVec3 eulerRot = GetBranchCompositeEulerRotation(branch);
    EQuat rotQ;
    rotQ.SetEuler(eulerRot.x, eulerRot.y, eulerRot.z);
    EMat4 rotMat;
    rotQ.ToMat4(rotMat);

    EVec3 dir(1.0f, 0.0f, 0.0f);
    dir = dir * rotMat;
    return dir;
}

void TreeBranchManager::AnimateBranch(unsigned int userData,
                                      EACTrack* pTrack,
                                      const EMat4&,
                                      ERCharacter*,
                                      EACNodeState* nodes)
{
    if (!userData || !pTrack)
    {
        return;
    }

    BranchInstance* pBranch = (BranchInstance*)userData;
    AngularSpring* pBranchSpring = GetManager()->GetBranchSpring(pBranch->GetBranchOrient());
    unsigned int nNodes = pBranch->GetAnimController().GetNodeCount();

    for (unsigned int i = 2; i < nNodes; i++)
    {
        EACNodeState newNodeState;
        float mulfac = 2.0f / (nNodes - 1);
        pBranchSpring->ComputeTipRotationTranslation(newNodeState.qRot, newNodeState.vTrans, mulfac);
        newNodeState.vTrans = EVec3(0.0f);
        newNodeState.vScale = EVec3(1.0f);
        newNodeState.flags |= E_ACNS_ANIMATED;
        pBranch->GetAnimController().Layer(1.0f, nodes[i], newNodeState);
    }
}

AngularSpring* TreeBranchManager::GetBranchSpring(WindTree::eBranchOrientation branch)
{ return m_pAngularSprings[branch]; }

EVec3& TreeBranchManager::GetLastPosition(unsigned int branchStyle, unsigned int branchOrient)
{
    unsigned int branchCtrlIdx = GetBranchControllerForStyle((WindTree::eBranchStyle)branchStyle);
    return m_lastPosition[branchCtrlIdx][branchOrient];
}

void TreeBranchManager::SetLastPosition(const EVec3& vec, unsigned int branchStyle, unsigned int branchOrient)
{
    unsigned int branchCtrlIdx = GetBranchControllerForStyle((WindTree::eBranchStyle)branchStyle);
    m_lastPosition[branchCtrlIdx][branchOrient] = vec;
}

void TreeBranchManager::Draw(ERC* prc)
{
    E3DWindow* pWin = EWindow::GetCurrent3DWindow();
    if (!pWin)
    {
        return;
    }

    for (unsigned int j = 0; j < WindTree::kTotalBranchControllers; j++)
    {
        for (unsigned int i = 0; i < WindTree::kTotalBranchOrientations; i++)
        {
            BranchInstance* pBranchInstance = m_pBranchInstances[j][i];
            {
                eastl::list<TreeInstance*, eastl::allocator>::iterator iter;
                eastl::list<TreeInstance*, eastl::allocator>::iterator iterBegin;
                eastl::list<TreeInstance*, eastl::allocator>::iterator iterEnd;
                iterBegin = m_TreeBranchAssociation[j][i].GetMopList().begin();
                iterEnd = m_TreeBranchAssociation[j][i].GetMopList().end();
                for (iter = iterBegin; iter != iterEnd; ++iter)
                {
                    TreeInstance* pTree = *iter;
                    EVec3 tipPos = pTree->GetTreeTipPos();
                    EVec3 deltaPos = tipPos - m_lastPosition[j][i];
                    pBranchInstance->UpdateDrawPosition(deltaPos);
                    m_lastPosition[j][i] = tipPos;

                    unsigned int visFlags = pBranchInstance->VisibilityTest(*pWin);
                    if (visFlags & E_VIS_CULLED)
                    {
                        continue;
                    }

                    float instAlpha = pTree->GetInstAlpha();
                    pBranchInstance->SetInstAlpha(instAlpha);
                    switch (pTree->GetBranchStyle())
                    {
                        case WindTree::kPalmBranch:
                        case WindTree::kBananaBranch:
                            pBranchInstance->Draw(prc, pTree, NULL);
                            break;
                        case WindTree::kDateBranch:
                            pBranchInstance->Draw(prc, pTree,
                                                  &m_AdditionalBranchInstances[WindTree::kPalmBranchTypeDate - 1]);
                            break;
                        case WindTree::kPapayaBranch:
                            pBranchInstance->Draw(prc, pTree,
                                                  &m_AdditionalBranchInstances[WindTree::kPalmBranchTypePapaya - 1]);
                            break;
                        default:
                            pBranchInstance->Draw(prc, pTree, NULL);
                            break;
                    }
                }
            }

            eastl::list<ISimInstance*, eastl::allocator>::iterator iter;
            eastl::list<ISimInstance*, eastl::allocator>::iterator iterBegin;
            eastl::list<ISimInstance*, eastl::allocator>::iterator iterEnd;
            iterBegin = m_TreeBranchAssociation[j][i].GetEdithObjList().begin();
            iterEnd = m_TreeBranchAssociation[j][i].GetEdithObjList().end();
            for (iter = iterBegin; iter != iterEnd; ++iter)
            {
                ISimInstance* pTree = *iter;
                EVec3 tipPos = pTree->GetLastNodePos();
                EVec3 deltaPos = tipPos - m_lastPosition[j][i];
                pBranchInstance->UpdateDrawPosition(deltaPos);
                m_lastPosition[j][i] = tipPos;

                unsigned int visFlags = pBranchInstance->VisibilityTest(*pWin);
                if (visFlags & E_VIS_CULLED)
                {
                    continue;
                }

                float instAlpha = pTree->GetInstAlpha();
                pBranchInstance->SetInstAlpha(instAlpha);
                switch (pTree->GetTreeType())
                {
                    case WindTree::kPalmTree:
                    case WindTree::kBananaTree:
                        pBranchInstance->Draw(prc, pTree, NULL);
                        break;
                    case WindTree::kDateTree:
                        pBranchInstance->Draw(prc, pTree,
                                              &m_AdditionalBranchInstances[WindTree::kPalmBranchTypeDate - 1]);
                        break;
                    case WindTree::kPapayaTree:
                        pBranchInstance->Draw(prc, pTree,
                                              &m_AdditionalBranchInstances[WindTree::kPalmBranchTypePapaya - 1]);
                        break;
                    default:
                        pBranchInstance->Draw(prc, pTree, NULL);
                        break;
                }
            }
        }
    }
}

void TreeBranchManager::SetLevel(ERLevel* pLevel)
{
    for (unsigned int j = 0; j < WindTree::kTotalBranchControllers; j++)
    {
        for (unsigned int i = 0; i < WindTree::kTotalBranchOrientations; i++)
        {
            m_pBranchInstances[j][i]->SetLevel(pLevel);
        }
    }
    m_pLevel = pLevel;
}

void TreeBranchManager::DoAnimation()
{
    for (unsigned int j = 0; j < WindTree::kTotalBranchControllers; j++)
    {
        for (unsigned int i = 0; i < WindTree::kTotalBranchOrientations; i++)
        {
            m_pBranchInstances[j][i]->DoAnimation();
        }
    }
}

void TreeBranchManager::CalculateConstants(float fElasticMod, float fStiffMulFactor, float fDragMulFactor)
{
    for (unsigned int i = 0; i < WindTree::kTotalBranchOrientations; i++)
    {
        m_pAngularSprings[i]->CalculateConstants(fElasticMod, fStiffMulFactor, fDragMulFactor);
    }
}

void TreeBranchManager::RemoveEdithObjectInstance(ISimInstance* pInstance)
{
    for (unsigned int j = 0; j < WindTree::kTotalBranchControllers; j++)
    {
        for (unsigned int i = 0; i < WindTree::kTotalBranchOrientations; i++)
        {
            m_TreeBranchAssociation[j][i].Remove(pInstance);
        }
    }
}

void TreeBranchManager::RemoveMidLotObjectInstance(TreeInstance* pInstance)
{
    for (unsigned int j = 0; j < WindTree::kTotalBranchControllers; j++)
    {
        for (unsigned int i = 0; i < WindTree::kTotalBranchOrientations; i++)
        {
            m_TreeBranchAssociation[j][i].Remove(pInstance);
        }
    }
}

void TreeBranchManager::Reset()
{
    for (unsigned int i = 0; i < WindTree::kTotalBranchOrientations; i++)
    {
        m_pAngularSprings[i]->Reset();
    }
}
