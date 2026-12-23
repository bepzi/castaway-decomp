#include "target/game/espriterender.h"
#include "common/base/core/e_debug.h"
#include "target/game/simulator/core/slots.h"
#include "target/game/isiminstance.h"

#include "simulator/core/object.h"
#include "simulator/core/person.h"
#include "simulator/core/treesim.h"
#include "simulator/core/objselector.h"
#include "simulator/core/objectfolder.h"
#include "simulator/core/globs.h"
#include "simulator/core/icongroup.h"
#include "simulator/qdata/resdata.h"
#include "simulator/qdata/objdefinition.h"
#include "simulator/core/spriteidtoresidnode.h"
#include "simulator/core/spriteproperties.h"
#include "esim.h"
#include "global.h"
#include "camera.h"
#include "eorhouse.h"
#include "level/e_rlevel.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "common/engine/graphics/e_window.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/graphics/e_lights.h"
#include "common/engine/graphics/e_submodel.h"
#include "common/engine/graphics/egeparticlelistinfo.h"
#include "common/engine/resource/e_rmodel.h"
#include "common/engine/resource/e_rshader.h"
#include "common/engine/manager/e_modelman.h"
#include "common/engine/manager/e_shaderman.h"
#include "common/engine/core/e_engine.h"
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_bound3.h"
#include "target/game/assets/models.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"

const float ESpriteRender::SKILLMETER_TRANSITION_TIME = 0.3f;
const float ESpriteRender::SKILLMETER_POP_MAXSIZE = 1.5f;

static const float kSpriteDepthOffset = 0.125f;

// IconGroup::kGroupSkillLevel's sprite IDs, drawn as a two digit number
static const int kSkillLevelSpriteFirst = 1000;
static const int kSkillLevelSpriteCount = 100;

unsigned int gValueIndexShaders[10] = { kShader_seven_segment_0, kShader_seven_segment_1, kShader_seven_segment_2,
                                        kShader_seven_segment_3, kShader_seven_segment_4, kShader_seven_segment_5,
                                        kShader_seven_segment_6, kShader_seven_segment_7, kShader_seven_segment_8,
                                        kShader_seven_segment_9 };

ESpriteRender::ESpriteRender()
{
    bMarked = false;
    bMarkedAsNew = false;
    m_skillMeterState = kHeadMarkerPlumbBob;
    m_skillMeterValue = 0.0f;
    m_pSkillMeter = NULL;
    m_skillMeterTransitionTime = 0.0f;
    m_pObj = NULL;
    m_shader = NULL;
    m_shaderBack = NULL;
    m_shaderOverlay = NULL;

    m_otd.SetDefaults();
    m_otd.callbackParam1 = (unsigned int)this;
    m_otd.pfnCallback = SpriteRenderOrderTableCallback;

    m_shaderId = 0;
    m_shaderBackId = 0;
    m_shaderOverlayId = 0;
    m_shaderOnes = NULL;
    m_shaderOnesId = 0;
    m_shaderTens = NULL;
    m_shaderTensId = 0;
}

ESpriteRender::~ESpriteRender()
{
    DeleteShaders();
    SAFE_DEL_REF(m_pSkillMeter);
    m_pObj = NULL;
}

void ESpriteRender::DeleteShaders()
{
    if (m_shader)
    {
        m_shader->DelRef();
    }
    else if (m_shaderId)
    {
        _shaderman.DelRefAsync(m_shaderId, EResourceManager::ENABLE_CACHING);
    }
    m_shaderId = 0;
    m_shader = NULL;

    if (m_shaderBack)
    {
        m_shaderBack->DelRef();
    }
    else if (m_shaderBackId)
    {
        _shaderman.DelRefAsync(m_shaderBackId, EResourceManager::ENABLE_CACHING);
    }
    m_shaderBackId = 0;
    m_shaderBack = NULL;

    if (m_shaderOverlay)
    {
        m_shaderOverlay->DelRef();
    }
    else if (m_shaderOverlayId)
    {
        _shaderman.DelRefAsync(m_shaderOverlayId, EResourceManager::ENABLE_CACHING);
    }
    m_shaderOverlayId = 0;
    m_shaderOverlay = NULL;

    if (m_shaderOnes)
    {
        m_shaderOnes->DelRef();
    }
    else if (m_shaderOnesId)
    {
        _shaderman.DelRefAsync(m_shaderOnesId, EResourceManager::ENABLE_CACHING);
    }
    m_shaderOnes = NULL;
    m_shaderOnesId = 0;

    if (m_shaderTens)
    {
        m_shaderTens->DelRef();
    }
    else if (m_shaderTensId)
    {
        _shaderman.DelRefAsync(m_shaderTensId, EResourceManager::ENABLE_CACHING);
    }
    m_shaderTens = NULL;
    m_shaderTensId = 0;
}

void ESpriteRender::Update()
{
    if (bMarked)
    {
        return;
    }

    // Pick up any shaders that have finished loading.
    if (m_shaderId && !m_shader)
    {
        m_shader = (ERShader*)_shaderman.GetRef(m_shaderId);
    }
    if (m_shaderBackId && !m_shaderBack)
    {
        m_shaderBack = (ERShader*)_shaderman.GetRef(m_shaderBackId);
    }
    if (m_shaderOverlayId && !m_shaderOverlay)
    {
        m_shaderOverlay = (ERShader*)_shaderman.GetRef(m_shaderOverlayId);
    }
    if (m_shaderOnesId && !m_shaderOnes)
    {
        m_shaderOnes = (ERShader*)_shaderman.GetRef(m_shaderOnesId);
    }
    if (m_shaderTensId && !m_shaderTens)
    {
        m_shaderTens = (ERShader*)_shaderman.GetRef(m_shaderTensId);
    }

    const SpriteSlot& sslot = m_pObj->GetSpriteSlot();
    UpdateSkillMeter();

    if (!sslot.IsActive())
    {
        if (m_pObj->GetSelector()->GetIsPerson())
        {
            SetSkillMeterState(kHeadMarkerPlumbBob);
            ESim* pESim = m_pObj->GetESimPerson();
            pESim->SetPlumbBobState(kHeadMarkerPlumbBob);
        }
    }
    else if (m_pObj->GetSelector()->GetIsPerson() && m_shaderId)
    {
        ESim* pESim = m_pObj->GetESimPerson();
        if (pESim->GetPlumbBobState() == kHeadMarkerPlumbBob)
        {
            pESim->SetPlumbBobState(kHeadMarkerIcon);
        }
    }
}

void ESpriteRender::DrawIntoOrderTable()
{
    if (!_globals._pCurHouse)
    {
        return;
    }
    if (bMarked)
    {
        return;
    }

    const SpriteSlot& sslot = m_pObj->GetSpriteSlot();
    if (!sslot.IsActive())
    {
        return;
    }

    ISimInstance* pInstance = m_pObj->GetISimInstance();
    if (!pInstance)
    {
        return;
    }

    EVec3 vPos;
    if (pInstance->GetXOb() && pInstance->GetXOb()->GetSelector()->GetIsPerson())
    {
        pInstance->GetXOb()->GetPerson()->GetSAnimator()->GetBonePos(SAnimator::kHeadBoneID, vPos);
        vPos.z += sslot.GetAltOffset();
    }
    else
    {
        vPos = pInstance->GetBounds().Center();
        vPos.z = sslot.GetAltOffset();
    }

    E3DWindow* pWin = EWindow::GetCurrent3DWindow();
    if (pWin)
    {
        vPos += pWin->m_mLookAtPos[2] * kSpriteDepthOffset;
    }
    m_sortPos = vPos;
    m_otd.pvPos = &m_sortPos;

    if (pInstance->GetXOb()->IsPerson())
    {
        ESim* pESim = pInstance->GetXOb()->GetESimPerson();
        cXPerson* simPerson = pESim->GetPerson();
        if (simPerson && !simPerson->IsSelected())
        {
            E_ASSERT(simPerson->IsInSocialMode());
        }
    }

    _globals._pCurHouse->InsertHouseObject(&m_otd);
}

void ESpriteRender::SpriteRenderOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* potd)
{
    ((ESpriteRender*)potd->callbackParam1)->DrawDirectly(renderParam.prc);
    renderParam.DirtyShader();
    renderParam.DirtyModelMatrix();
    renderParam.DirtyViewMatrix();
}

void ESpriteRender::DrawDirectly(ERC* prc)
{
    if (bMarked)
    {
        return;
    }

    const SpriteSlot& sslot = m_pObj->GetSpriteSlot();
    if (!sslot.IsActive())
    {
        return;
    }
    ISimInstance* pInstance = m_pObj->GetISimInstance();
    if (!pInstance)
    {
        return;
    }

    prc->ModelMatrixId();
    EVec3 vPos;
    if (pInstance->GetXOb() && pInstance->GetXOb()->GetSelector()->GetIsPerson())
    {
        pInstance->GetXOb()->GetPerson()->GetSAnimator()->GetBonePos(SAnimator::kHeadBoneID, vPos);
        vPos.z += sslot.GetAltOffset();
    }
    else
    {
        vPos = pInstance->GetBounds().Center();
        vPos.z = sslot.GetAltOffset();
    }

    E3DWindow* pWin = EWindow::GetCurrent3DWindow();
    if (pWin)
    {
        vPos += pWin->m_mLookAtPos[2] * kSpriteDepthOffset;
    }

    float scaleX = sslot.GetSizeMultiplierX();
    float scaleY = sslot.GetSizeMultiplierY();
    bool drawFore = true;
    if (m_shaderBack)
    {
        const EShaderDef* shader_def = m_shaderBack->GetShader()->GetShaderDef();
        short offset = shader_def->sortOffset;
        EVec3 vPos_offset;
        float offset_scale = 0.01f;
        vPos_offset = pWin->m_mLookAtPos[2] * offset * offset_scale;

        m_backData.m_vColor[3] = sslot.GetAlpha();
        m_shaderBack->Select(prc, 0);
        drawFore = SetUpRect(prc, (m_backData.m_vPos + vPos) + vPos_offset, m_backData.m_vWH[0] * scaleX,
                             m_backData.m_vWH[1] * scaleY, m_backData);
    }

    if (m_shader)
    {
        if (drawFore)
        {
            m_foreData.m_vColor[3] = sslot.GetAlpha();
            m_shader->Select(prc, 0);
            SetUpRect(prc, m_foreData.m_vPos + vPos, m_foreData.m_vWH[0] * scaleX, m_foreData.m_vWH[1] * scaleY,
                      m_foreData);

            if (m_shaderOverlay)
            {
                m_shaderOverlay->Select(prc, 0);
                const EShaderDef* shader_def = m_shaderOverlay->GetShader()->GetShaderDef();
                short offset = shader_def->sortOffset;
                EVec3 vPos_offset;
                float offset_scale = 0.01f;
                vPos_offset = pWin->m_mLookAtPos[2] * offset * offset_scale;
                SetUpRect(prc, (m_overlayData.m_vPos + vPos) + vPos_offset, m_overlayData.m_vWH[0] * scaleX,
                          m_overlayData.m_vWH[1] * scaleY, m_overlayData);
            }
        }
    }
    else if (m_shaderOnes && m_shaderTens)
    {
        m_foreData.m_vColor[3] = sslot.GetAlpha();
        float dx = m_foreData.m_vWH[0] * scaleX;
        float dy = m_foreData.m_vWH[1] * scaleY;
        SetUpDoubleRect(prc, m_foreData.m_vPos + vPos, dx, dy, m_shaderTens, m_shaderOnes, m_foreData);
    }
}

void ESpriteRender::SetSprite()
{
    DeleteShaders();
    const SpriteSlot& sslot = m_pObj->GetSpriteSlot();
    int balloonSpriteID = sslot.GetSpriteID();
    m_foreData.m_vColor = 1.0f;
    m_backData.m_vColor = 1.0f;
    m_overlayData.m_vColor = 1.0f;

    if (sslot.IsSkillMeter())
    {
        ESim* pESim = m_pObj->GetESimPerson();
        if (sslot.IsActive())
        {
            if (sslot.GetSpriteID() < IconGroup::kNumProgressBarSteps)
            {
                SetSkillmeterValue(sslot.GetSpriteID() / (float)IconGroup::kNumProgressBarSteps);
                SetSkillMeterState(kHeadMarkerSkill);
            }
            else
            {
                SetSkillmeterValue((sslot.GetSpriteID() - (float)IconGroup::kNumProgressBarSteps) /
                                   (float)IconGroup::kNumProgressBarSteps);
                SetSkillMeterState(kHeadMarkerRepair);
            }
            pESim->SetPlumbBobState(kHeadMarkerSkill);
        }
        else
        {
            pESim->SetPlumbBobState(kHeadMarkerPlumbBob);
        }
    }
    else if (sslot.IsWantIcon() && sslot.GetSpriteID() != -1)
    {
        m_shaderId = sslot.GetSpriteID();
        if (m_shaderId == 0)
        {
            m_shaderId = kShader_shd_____;
        }
        m_shader = (ERShader*)_shaderman.AddRefAsync(m_shaderId);
        m_foreData.m_vColor = 1.0f;
        m_foreData.m_vPos.Set(0.0f, 0.0f, 0.65f);
        m_foreData.m_vWH.Set(0.2f, 0.2f);
    }
    else if (balloonSpriteID >= kSkillLevelSpriteFirst &&
             balloonSpriteID < kSkillLevelSpriteFirst + kSkillLevelSpriteCount)
    {
        int value = balloonSpriteID - kSkillLevelSpriteFirst;
        if (value >= kSkillLevelSpriteCount)
        {
            value = kSkillLevelSpriteCount - 1;
        }

        int tens = value / 10;
        int ones = value % 10;
        m_shaderTensId = gValueIndexShaders[tens];
        m_shaderOnesId = gValueIndexShaders[ones];
        m_shaderTens = (ERShader*)_shaderman.AddRefAsync(m_shaderTensId);
        m_shaderOnes = (ERShader*)_shaderman.AddRefAsync(m_shaderOnesId);

        m_foreData.m_vPos.Set(0.0f, 0.0f, 0.8f);
        m_foreData.m_vWH.Set(0.03f, 0.0875f);
        m_foreData.m_vColor = 1.0f;
    }
    else if (sslot.GetSpriteID() == -1)
    {
        ObjSelector* pSel = sslot.GetSelector();
        if (pSel && pSel->GetIsPerson())
        {
            pSel->GetThumbnail(&m_shader);
            if (m_shader == NULL)
            {
                m_shaderId = kShader_shd_____;
                m_shader = (ERShader*)_shaderman.AddRefAsync(kShader_shd_____);
            }
            else
            {
                m_shaderId = m_shader->GetResId();
            }
        }
        else
        {
            m_shaderId = kShader_shd_____;
            if (pSel && pSel->GetDefinition()->pResData)
            {
                const ResData* pRes = pSel->GetDefinition()->pResData;
                if (pRes->eorQueueShaderID)
                {
                    m_shaderId = pRes->eorQueueShaderID;
                }
            }
            else
            {
                // Borrow the icon of another object with the same master.
                ObjSelector* pOrigSelMaster = pSel->GetMasterSelector();
                ObjSelector* pSearchSel = GetObjectFolder()->GetNextSelector(NULL);
                while (pSearchSel)
                {
                    if (pSearchSel != pSel)
                    {
                        ObjDefinition* pCurDef = pSearchSel->GetDefinition();
                        if (pSearchSel->GetMasterSelector() == pOrigSelMaster)
                        {
                            const ResData* pRes = pCurDef->pResData;
                            if (pRes && pRes->eorQueueShaderID)
                            {
                                m_shaderId = pRes->eorQueueShaderID;
                                break;
                            }
                        }
                    }
                    pSearchSel = GetObjectFolder()->GetNextSelector(pSearchSel);
                }
            }
            m_shader = (ERShader*)_shaderman.AddRefAsync(m_shaderId);
        }
        m_foreData.m_vPos.Set(0.0f, 0.0f, 0.65f);
        m_foreData.m_vWH.Set(0.2f, 0.2f);
        m_foreData.m_vColor = 1.0f;
    }
    else
    {
        const SpriteIdToResIdNode* pforeNode = _globals.ConvertSpriteIdToResId(balloonSpriteID);
        if (pforeNode)
        {
            m_shaderId = pforeNode->shaderID;
            m_foreData.m_vPos.Set(pforeNode->m_pProps->xpos, pforeNode->m_pProps->ypos, pforeNode->m_pProps->zpos);
            m_foreData.m_vWH.Set(pforeNode->m_pProps->width, pforeNode->m_pProps->height);
            if (m_shaderId == 0)
            {
                m_shaderId = kShader_shd_____;
            }
            m_shader = (ERShader*)_shaderman.AddRefAsync(m_shaderId);
        }
    }

    const SpriteIdToResIdNode* pBackNode = _globals.ConvertSpriteIdToResId(sslot.GetBalloonSpriteID());
    m_shaderBackId = 0;
    if (pBackNode)
    {
        m_shaderBackId = pBackNode->shaderID;
        m_backData.m_vPos.Set(pBackNode->m_pProps->xpos, pBackNode->m_pProps->ypos, pBackNode->m_pProps->zpos);
        m_backData.m_vWH.Set(pBackNode->m_pProps->width, pBackNode->m_pProps->height);
    }
    if (sslot.GetBalloonSpriteID() != -1 && m_shaderBackId)
    {
        m_shaderBack = (ERShader*)_shaderman.AddRefAsync(m_shaderBackId);
    }

    const SpriteIdToResIdNode* pOverlayNode = _globals.ConvertSpriteIdToResId(sslot.GetOverlaySpriteID());
    m_shaderOverlayId = 0;
    if (pOverlayNode)
    {
        m_shaderOverlayId = pOverlayNode->shaderID;
        m_overlayData.m_vPos.Set(pOverlayNode->m_pProps->xpos, pOverlayNode->m_pProps->ypos,
                                 pOverlayNode->m_pProps->zpos);
        m_overlayData.m_vWH.Set(pOverlayNode->m_pProps->width, pOverlayNode->m_pProps->height);
    }
    if (sslot.GetOverlaySpriteID() != -1 && m_shaderOverlayId)
    {
        m_shaderOverlay = (ERShader*)_shaderman.AddRefAsync(m_shaderOverlayId);
    }

    bMarkedAsNew = false;
}

static const int kSpriteCorners = 2;

bool ESpriteRender::SetUpRect(ERC* prc,
                              const EVec3& vPos,
                              float xSize,
                              float ySize,
                              ESpriteRender::SpriteData& data) const
{
    E3DWindow* pWin = EWindow::GetCurrent3DWindow();
    if (!pWin)
    {
        return false;
    }

    EVec3 vDiagonal((EVec3&)(pWin->m_mLookAtPos[0] * xSize + pWin->m_mLookAtPos[1] * ySize));

#if defined(EA_PLATFORM_PS2)
    const EVec4& vColor = data.m_vColor;
    EVec4 vUpperLeft(vPos[0] + vDiagonal[0], vPos[1] + vDiagonal[1], vPos[2] + vDiagonal[2], 0.0f);
    EVec4 vLowerRight(vPos[0] - vDiagonal[0], vPos[1] - vDiagonal[1], vPos[2] - vDiagonal[2], 0.0f);

    prc->ModelMatrices(&pWin->m_mLookAt, 1);
    prc->ViewMatrix(&pWin->m_mLookAt, E_VIEWPLANEBIAS_NONE, 0.0f);

    EGEParticleListInfo info;
    memset(&info, 0, sizeof(info));
    info.unknown0[0] = -1.0f;
    info.unknown0[2] = -1.0f;
    info.unknown2[0] = 1.0f;
    info.unknown1[0] = 1.0f;
    info.width = xSize;
    info.height = ySize;
    info.color0 = vColor;
    info.color1 = vColor;
    info.color2 = vColor;
    info.color3 = vColor;
    info.unknown7[0] = 1.0f;
    info.unknown7[1] = 1.0f;
    info.unknown7[2] = 1.0f;
    info.unknown7[3] = 0.0f;
    prc->ParticleListInfo(&info);

    EGESpriteParticle particle;
    particle.x = 0.5f * (vUpperLeft.x + vLowerRight.x);
    particle.y = 0.5f * (vUpperLeft.y + vLowerRight.y);
    particle.z = 0.5f * (vUpperLeft.z + vLowerRight.z);
    particle.unknownC = 0.0f;
    particle.rot = PI / 4.0f;
    particle.unknown14 = 0.0f;

    void* pParticles = prc->ParticleListBegin(1, kParticleType_Sprite);
    if (pParticles)
    {
        memcpy(pParticles, &particle, sizeof(particle));
        prc->ParticleListEnd(1);
    }
    prc->ViewMatrix(&pWin->m_mLookAt, E_VIEWPLANEBIAS_DEFAULT, 0.0f);
#else
    float* positions = (float*)prc->Alloc(kSpriteCorners * kFloatsPerPosition * sizeof(*positions), kVertexDataAlign);
    float* texCoords = (float*)prc->Alloc(kSpriteCorners * kFloatsPerTexCoord * sizeof(*texCoords), kVertexDataAlign);
    unsigned char* colors = (unsigned char*)prc->Alloc(kSpriteCorners * kBytesPerColor, kVertexDataAlign);

    positions[0] = vPos[0] + vDiagonal[0];
    positions[1] = vPos[1] + vDiagonal[1];
    positions[2] = vPos[2] + vDiagonal[2];
    positions[3] = 0.0f;
    positions[4] = vPos[0] - vDiagonal[0];
    positions[5] = vPos[1] - vDiagonal[1];
    positions[6] = vPos[2] - vDiagonal[2];
    positions[7] = 0.0f;

    texCoords[0] = 1.0f;
    texCoords[1] = 1.0f;
    texCoords[2] = 0.0f;
    texCoords[3] = 0.0f;

    const EVec4& vColor = data.m_vColor;
    colors[0] = colors[4] = 255.0f * vColor[0];
    colors[1] = colors[5] = 255.0f * vColor[1];
    colors[2] = colors[6] = 255.0f * vColor[2];
    colors[3] = colors[7] = 255.0f * vColor[3];
    prc->SpriteList(kSpriteCorners, positions, texCoords, colors, NULL, NULL);
#endif

    return true;
}

bool ESpriteRender::SetUpDoubleRect(ERC* prc,
                                    const EVec3& vPos,
                                    float xSize,
                                    float ySize,
                                    ERShader* shaderLeft,
                                    ERShader* shaderRight,
                                    ESpriteRender::SpriteData& data)
{
    E3DWindow* pWin = EWindow::GetCurrent3DWindow();
    if (!pWin)
    {
        return false;
    }

    // Half the diagonal of one rect, and the sideways shift that puts the left rect in place.
    EVec3 vDiagonal((EVec3&)(pWin->m_mLookAtPos[0] * xSize + pWin->m_mLookAtPos[1] * ySize));
    EVec3 vOffset(0.0f);
    vOffset = pWin->m_mLookAtPos[0] * -m_foreData.m_vWH[0];

#if defined(EA_PLATFORM_PS2)
    shaderLeft->Select(prc, 0);
    const EVec4& vColor = data.m_vColor;
    EVec4 vUpperLeft(vPos[0] + vDiagonal[0] + vOffset[0], vPos[1] + vDiagonal[1] + vOffset[1],
                     vPos[2] + vDiagonal[2] + vOffset[2], 0.0f);
    EVec4 vLowerRight(vPos[0] - vDiagonal[0] + vOffset[0], vPos[1] - vDiagonal[1] + vOffset[1],
                      vPos[2] - vDiagonal[2] + vOffset[2], 0.0f);

    prc->ModelMatrices(&pWin->m_mLookAt, 1);
    prc->ViewMatrix(&pWin->m_mLookAt, E_VIEWPLANEBIAS_NONE, 0.0f);

    EGEParticleListInfo info;
    memset(&info, 0, sizeof(info));
    info.unknown0[0] = -1.0f;
    info.unknown0[2] = -1.0f;
    info.unknown2[0] = 1.0f;
    info.unknown1[0] = 1.0f;
    info.width = xSize;
    info.height = ySize;
    info.color0 = vColor;
    info.color1 = vColor;
    info.color2 = vColor;
    info.color3 = vColor;
    info.unknown7[0] = 1.0f;
    info.unknown7[1] = 1.0f;
    info.unknown7[2] = 1.0f;
    info.unknown7[3] = 0.0f;
    prc->ParticleListInfo(&info);

    EGESpriteParticle particle;
    particle.x = 0.5f * (vUpperLeft.x + vLowerRight.x);
    particle.y = 0.5f * (vUpperLeft.y + vLowerRight.y);
    particle.z = 0.5f * (vUpperLeft.z + vLowerRight.z);
    particle.unknownC = 0.0f;
    particle.rot = PI / 4.0f;
    particle.unknown14 = 0.0f;
    memcpy(prc->ParticleListBegin(1, kParticleType_Sprite), &particle, sizeof(particle));
    prc->ParticleListEnd(1);
    prc->ViewMatrix(&pWin->m_mLookAt, E_VIEWPLANEBIAS_DEFAULT, 0.0f);

    shaderRight->Select(prc, 0);
    vUpperLeft[0] -= 2.0f * vOffset[0];
    vUpperLeft[1] -= 2.0f * vOffset[1];
    vUpperLeft[2] -= 2.0f * vOffset[2];
    vLowerRight[0] -= 2.0f * vOffset[0];
    vLowerRight[1] -= 2.0f * vOffset[1];
    vLowerRight[2] -= 2.0f * vOffset[2];

    prc->ModelMatrices(&pWin->m_mLookAt, 1);
    prc->ViewMatrix(&pWin->m_mLookAt, E_VIEWPLANEBIAS_NONE, 0.0f);
    prc->ParticleListInfo(&info);

    particle.x = 0.5f * (vUpperLeft.x + vLowerRight.x);
    particle.y = 0.5f * (vUpperLeft.y + vLowerRight.y);
    particle.z = 0.5f * (vUpperLeft.z + vLowerRight.z);
    particle.unknownC = 0.0f;
    particle.rot = PI / 4.0f;
    particle.unknown14 = 0.0f;
    memcpy(prc->ParticleListBegin(1, kParticleType_Sprite), &particle, sizeof(particle));
    prc->ParticleListEnd(1);
    prc->ViewMatrix(&pWin->m_mLookAt, E_VIEWPLANEBIAS_DEFAULT, 0.0f);
#else
    float* positions = (float*)prc->Alloc(kSpriteCorners * kFloatsPerPosition * sizeof(*positions), kVertexDataAlign);
    float* texCoords = (float*)prc->Alloc(kSpriteCorners * kFloatsPerTexCoord * sizeof(*texCoords), kVertexDataAlign);
    unsigned char* colors = (unsigned char*)prc->Alloc(kSpriteCorners * kBytesPerColor, kVertexDataAlign);

    shaderLeft->Select(prc, 0);
    positions[0] = vPos[0] + vDiagonal[0];
    positions[1] = vPos[1] + vDiagonal[1];
    positions[2] = vPos[2] + vDiagonal[2];
    positions[3] = 0.0f;
    positions[4] = vPos[0] - vDiagonal[0];
    positions[5] = vPos[1] - vDiagonal[1];
    positions[6] = vPos[2] - vDiagonal[2];
    positions[7] = 0.0f;
    positions[0] += vOffset[0];
    positions[1] += vOffset[1];
    positions[2] += vOffset[2];
    positions[4] += vOffset[0];
    positions[5] += vOffset[1];
    positions[6] += vOffset[2];

    texCoords[0] = 1.0f;
    texCoords[1] = 1.0f;
    texCoords[2] = 0.0f;
    texCoords[3] = 0.0f;

    const EVec4& vColor = data.m_vColor;
    colors[0] = colors[4] = 255.0f * vColor[0];
    colors[1] = colors[5] = 255.0f * vColor[1];
    colors[2] = colors[6] = 255.0f * vColor[2];
    colors[3] = colors[7] = 255.0f * vColor[3];
    prc->SpriteList(kSpriteCorners, positions, texCoords, colors, NULL, NULL);

    // Same rect again, mirrored to the other side of vPos.
    shaderRight->Select(prc, 0);
    positions[0] -= 2.0f * vOffset[0];
    positions[1] -= 2.0f * vOffset[1];
    positions[2] -= 2.0f * vOffset[2];
    positions[4] -= 2.0f * vOffset[0];
    positions[5] -= 2.0f * vOffset[1];
    positions[6] -= 2.0f * vOffset[2];
    prc->SpriteList(kSpriteCorners, positions, texCoords, colors, NULL, NULL);
#endif

    return true;
}

void ESpriteRender::SetSkillMeterState(int newState)
{
    switch (newState)
    {
        case kHeadMarkerPlumbBob:
            if (m_skillMeterState == kHeadMarkerSkill)
            {
                m_skillMeterState = kHeadMarkerSkillOut;
                m_skillMeterTransitionTime = 0.0f;
            }
            else if (m_skillMeterState == kHeadMarkerRepair)
            {
                m_skillMeterState = kHeadMarkerRepairOut;
                m_skillMeterTransitionTime = 0.0f;
            }
            else if (m_skillMeterState != kHeadMarkerPlumbBob && m_skillMeterState != kHeadMarkerSkillOut &&
                     m_skillMeterState != kHeadMarkerRepairOut && m_skillMeterState != kHeadMarkerPlumbBobIn)
            {
                SAFE_DEL_REF(m_pSkillMeter);
                GetObject()->GetESimPerson()->SetSkillMeterRenderer(NULL);
                m_skillMeterState = kHeadMarkerPlumbBobIn;
                m_skillMeterTransitionTime = 0.0f;
            }
            break;

        case kHeadMarkerSkill:
            if (m_skillMeterState == kHeadMarkerPlumbBob)
            {
                m_skillMeterState = kHeadMarkerPlumbBobOutToSkill;
                m_skillMeterTransitionTime = 0.0f;
            }
            else if (m_skillMeterState != kHeadMarkerSkill && m_skillMeterState != kHeadMarkerPlumbBobOutToSkill &&
                     m_skillMeterState != kHeadMarkerSkillIn)
            {
                SAFE_DEL_REF(m_pSkillMeter);
                m_pSkillMeter = _modelman.AddRef(kModel_skillmeter, NULL, 0);
                m_skillMeterState = kHeadMarkerSkillIn;
                m_skillMeterTransitionTime = 0.0f;
            }
            break;

        case kHeadMarkerRepair:
            if (m_skillMeterState == kHeadMarkerPlumbBob)
            {
                m_skillMeterState = kHeadMarkerPlumbBobOutToRepair;
                m_skillMeterTransitionTime = 0.0f;
            }
            else if (m_skillMeterState != kHeadMarkerRepair && m_skillMeterState != kHeadMarkerPlumbBobOutToRepair &&
                     m_skillMeterState != kHeadMarkerRepairIn)
            {
                SAFE_DEL_REF(m_pSkillMeter);
                GetObject()->GetESimPerson()->SetSkillMeterRenderer(this);
                m_pSkillMeter = _modelman.AddRef(kModel_skillmeter, NULL, 0);
                m_skillMeterState = kHeadMarkerRepairIn;
                m_skillMeterTransitionTime = 0.0f;
            }
            break;

        case kHeadMarkerIcon:
            m_skillMeterState = kHeadMarkerIcon;
            break;
    }
}

float ESpriteRender::UpdateSkillMeter(EVec3& vInnerColor, EVec3& vOuterColor)
{
    float scaleFactor = 1.0f;
    switch (m_skillMeterState)
    {
        case kHeadMarkerPlumbBobOutToSkill:
        case kHeadMarkerPlumbBobOutToRepair:
            if (m_skillMeterTransitionTime < SKILLMETER_TRANSITION_TIME)
            {
                scaleFactor = 1.0f - m_skillMeterTransitionTime / SKILLMETER_TRANSITION_TIME;
            }
            else
            {
                SAFE_DEL_REF(m_pSkillMeter);
                GetObject()->GetESimPerson()->SetSkillMeterRenderer(this);
                m_pSkillMeter = _modelman.AddRef(kModel_skillmeter, NULL, 0);
                m_skillMeterState =
                    m_skillMeterState == kHeadMarkerPlumbBobOutToSkill ? kHeadMarkerSkillIn : kHeadMarkerRepairIn;
                m_skillMeterTransitionTime = 0.0f;
            }
            break;

        case kHeadMarkerPlumbBobIn:
            if (m_skillMeterTransitionTime < SKILLMETER_TRANSITION_TIME * kPopGrowPortion)
            {
                scaleFactor = SKILLMETER_POP_MAXSIZE * m_skillMeterTransitionTime /
                              (SKILLMETER_TRANSITION_TIME * kPopGrowPortion);
            }
            else if (m_skillMeterTransitionTime < SKILLMETER_TRANSITION_TIME)
            {
                scaleFactor = (m_skillMeterTransitionTime - SKILLMETER_TRANSITION_TIME * kPopGrowPortion) /
                              (SKILLMETER_TRANSITION_TIME * kPopSettlePortion);
                scaleFactor = (SKILLMETER_POP_MAXSIZE - 1.0f) * (1.0f - scaleFactor) + 1.0f;
            }
            else
            {
                m_skillMeterState = kHeadMarkerPlumbBob;
            }
            break;

        case kHeadMarkerSkillOut:
        case kHeadMarkerRepairOut:
            if (m_skillMeterTransitionTime < SKILLMETER_TRANSITION_TIME)
            {
                scaleFactor = 1.0f - m_skillMeterTransitionTime / SKILLMETER_TRANSITION_TIME;
            }
            else
            {
                SAFE_DEL_REF(m_pSkillMeter);
                GetObject()->GetESimPerson()->SetSkillMeterRenderer(NULL);
                m_skillMeterState = kHeadMarkerPlumbBobIn;
                m_skillMeterTransitionTime = 0.0f;
                scaleFactor = m_skillMeterTransitionTime;
            }
            break;

        case kHeadMarkerSkillIn:
        case kHeadMarkerRepairIn:
            if (m_skillMeterTransitionTime < SKILLMETER_TRANSITION_TIME * kPopGrowPortion)
            {
                scaleFactor = SKILLMETER_POP_MAXSIZE * m_skillMeterTransitionTime /
                              (SKILLMETER_TRANSITION_TIME * kPopGrowPortion);
            }
            else if (m_skillMeterTransitionTime < SKILLMETER_TRANSITION_TIME)
            {
                scaleFactor = (m_skillMeterTransitionTime - SKILLMETER_TRANSITION_TIME * kPopGrowPortion) /
                              (SKILLMETER_TRANSITION_TIME * kPopSettlePortion);
                scaleFactor = (SKILLMETER_POP_MAXSIZE - 1.0f) * (1.0f - scaleFactor) + 1.0f;
            }
            else
            {
                m_skillMeterState = m_skillMeterState == kHeadMarkerSkillIn ? kHeadMarkerSkill : kHeadMarkerRepair;
            }
            break;
    }

    if (m_skillMeterState == kHeadMarkerSkill || m_skillMeterState == kHeadMarkerSkillOut ||
        m_skillMeterState == kHeadMarkerSkillIn)
    {
        vInnerColor = SkillMeterParams::vSkillMeterColor;
    }
    else
    {
        vInnerColor = SkillMeterParams::vRepairMeterColor;
    }
    vOuterColor = vInnerColor * SkillMeterParams::OuterColorScaler;

    return scaleFactor;
}

void ESpriteRender::DrawSkillMeter(ERC* prc)
{
    cXPerson* person = GetObject()->GetPerson();
    if (!person)
    {
        return;
    }

    EVec3 vColorInner;
    EVec3 vColorOuter;
    float scaleFactorZ = UpdateSkillMeter(vColorInner, vColorOuter);
    if (scaleFactorZ == 0.0f)
    {
        return;
    }

    if (m_skillMeterState != kHeadMarkerIcon && m_skillMeterState != kHeadMarkerPlumbBob &&
        m_skillMeterState != kHeadMarkerPlumbBobIn && m_skillMeterState != kHeadMarkerPlumbBobOutToSkill &&
        m_skillMeterState != kHeadMarkerPlumbBobOutToRepair)
    {
        ELights lightInner;
        ELights lightOuter;
        {
            EVec3 vHead;
            person->GetSAnimator()->GetBonePos(SAnimator::kHeadBoneID, vHead);
            ESimsCam* pCam = _globals.GetCam();

            lightInner.numDir = 1;
            lightInner.numPoint = 0;
            lightInner.amb.vColor = vColorInner;
            lightInner.dir[0].vColor = vColorInner;
            lightInner.dir[0].vDir = pCam->GetTarget() - pCam->GetEye();

            float dirxtmp = lightInner.dir[0].vDir.x;
            lightInner.dir[0].vDir.x = -lightInner.dir[0].vDir.y;
            lightInner.dir[0].vDir.y = dirxtmp;
            lightInner.dir[0].vDir.z = vHead.z;
            lightInner.dir[0].vDir.Normalize();

            lightOuter.numDir = 1;
            lightOuter.numPoint = 0;
            lightOuter.amb.vColor = vColorOuter * 0.3f;
            lightOuter.dir[0].vColor = vColorOuter;
            lightOuter.dir[0].vDir = lightInner.dir[0].vDir;
        }

        EMat4 matOuterSubModel;
        EMat4 matInnerSubModel;
        EVec3 vHead;
        person->GetSAnimator()->GetBonePos(SAnimator::kHeadBoneID, vHead);
        matOuterSubModel.Id();
        matOuterSubModel[3] = vHead;
        matOuterSubModel[3][2] += SkillMeterParams::fTranslateZ + SkillMeterParams::fBobHeight;

        float fScaleXYZ = m_pSkillMeter->m_scaler;
        if (_globals._pSelectedSim != person)
        {
            fScaleXYZ *= 0.6f;
        }
        matOuterSubModel.PreScale(fScaleXYZ, fScaleXYZ, fScaleXYZ * scaleFactorZ);
        matInnerSubModel = matOuterSubModel;
        matInnerSubModel.PreScale(1.0f, 1.0f, m_skillMeterValue);
        matInnerSubModel.PreRotateZ(SkillMeterParams::fRotateZ);

        prc->Lights(&lightInner);
        prc->ModelMatrix(&matInnerSubModel);
        m_pSkillMeter->m_subModels[0].Draw(prc);
        prc->Lights(&lightOuter);
        prc->ModelMatrix(&matOuterSubModel);
        m_pSkillMeter->m_subModels[1].Draw(prc);
    }
}

void ESpriteRender::UpdateSkillMeter()
{
    if (m_skillMeterState == kHeadMarkerPlumbBobOutToSkill || m_skillMeterState == kHeadMarkerPlumbBobOutToRepair ||
        m_skillMeterState == kHeadMarkerSkillOut || m_skillMeterState == kHeadMarkerRepairOut ||
        m_skillMeterState == kHeadMarkerPlumbBobIn || m_skillMeterState == kHeadMarkerSkillIn ||
        m_skillMeterState == kHeadMarkerRepairIn)
    {
        m_skillMeterTransitionTime += _dt;
    }

    EVec3 vec1;
    EVec3 vec2;
    UpdateSkillMeter(vec1, vec2);
}
