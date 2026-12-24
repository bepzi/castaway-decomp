#include "target/game/level/e_instance.h"
#include "target/game/level/pemitter.h"
#include "common/engine/resource/e_resource.h"
#include "common/engine/core/e_ordertabledata.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_vec4.h"
#include "common/engine/resource/e_rshader.h"
#include "target/game/level/e_rlevel.h"
#include "common/engine/core/e_engine.h"
#include "common/engine/graphics/e_shader.h"
#include "common/engine/graphics/psystem.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/graphics/egeparticlelistinfo.h"
#include "common/engine/graphics/egevert.h"
#include "common/engine/graphics/e_material.h"
#include "common/engine/resource/e_rmodel.h"
#include "target/game/global.h"
#include "target/game/level/ll.h"
#include "target/game/level/particle.h"
#include "target/game/level/pemitterinfo.h"

class Emitter : public EInstance
{
public:
    Emitter(pemitter* pEmitter);
    virtual ~Emitter();
    virtual unsigned int VisibilityTest(E3DWindow&);
    virtual void Draw(ELevelDrawData&);
    virtual const char* GetInstName(EInstance::InstType& type);
    void Destroy();
    void Pause(bool bPause);
    void SetPos(const EVec3& vPos);
    void SetScale(float fScale);
    void Reset();
    static void GetFacingOrient(const EVec3& vDir, float fSpin, EMat4& mOrient);
    static void PEmitterSubmitParticlesCB(ELevelDrawData& renderParam, EOrderTableData* pOTD);
    static void PreProcessSpritesCB(void* pData);
    static void PreProcessWeatherCB(void* pData);
    static void ProcessSpritesCB(void* pData);
    static void PreProcessModelsCB(void* pData);
    static void SubmitModelCB(particle* pParticle,
                              PVector4* pPos,
                              float fSpin,
                              float fScale,
                              PVector4* pColor,
                              void* pData);
    static void SubmitModelFromListCB(particle* pParticle,
                                      PVector4* pPos,
                                      float fSpin,
                                      float fScale,
                                      PVector4* pColor,
                                      void* pData);
    static void SubmitSpriteCB(particle* pParticle,
                               PVector4* pPos,
                               float fSpin,
                               float fScale,
                               PVector4* pColor,
                               void* pData);
    static Emitter* Create(ERLevel* pLevel, pemitterinfo* pInfo, void* pTex, const EVec3& vPos);

private:
    pemitter* m_pEmitter;
    EVec3 m_vSortPos;

public:
    EOrderTableData m_otd;
};

bool g_bCullEmitters = true;
bool g_bDrawEmitterBounds = false;
int g_nEmittersCreated = 0;
int g_nParticleSprites = 0;
ERC* g_pRC = NULL;
PVector4* g_pParticleVectors = NULL;
float g_fParticleColorScale = 70.0f;
float g_fParticleAlphaScale = 116.0f;

static EMat4 g_DefaultFacingMat;

static const float kMaxFacingZ = 0.75f;

Emitter::Emitter(pemitter* pEmitter) { m_pEmitter = pEmitter; }

void Emitter::Destroy()
{
    if (m_pEmitter)
    {
        PEmitterDestroy(&m_pEmitter);
    }
}

Emitter::~Emitter()
{
    if (m_pEmitter && !(m_pEmitter->nFlags & PEMITTER_FLAG_DEFERDELETE))
    {
        Destroy();
    }
}

void Emitter::Pause(bool bPause)
{
    if (m_pEmitter)
    {
        if (bPause)
        {
            m_pEmitter->nFlags |= PEMITTER_FLAG_PAUSED;
        }
        else
        {
            m_pEmitter->nFlags &= ~PEMITTER_FLAG_PAUSED;
        }
    }
}

void Emitter::SetPos(const EVec3& vPos)
{
    if (m_pEmitter)
    {
        m_pEmitter->LcsWcs.m[3][0] = vPos.x;
        m_pEmitter->LcsWcs.m[3][1] = vPos.y;
        m_pEmitter->LcsWcs.m[3][2] = vPos.z;
    }
}

void Emitter::SetScale(float fScale) { m_pEmitter->fScale = fScale; }

void Emitter::PEmitterSubmitParticlesCB(ELevelDrawData& renderParam, EOrderTableData* pOTD)
{
    pemitter* pEmitter = ((Emitter*)pOTD->pInstance)->m_pEmitter;
    if (pEmitter)
    {
        PEmitterSubmitParticles(pEmitter, _gamedt);
        renderParam.DirtyModelMatrix();
        renderParam.DirtyShader();
        renderParam.DirtyLights();
    }
}

unsigned int Emitter::VisibilityTest(E3DWindow&) { return 0; }

void Emitter::Draw(ELevelDrawData&)
{
    if (!m_pEmitter)
    {
        return;
    }

    m_otd.pInstance = this;
    m_otd.pfnCallback = PEmitterSubmitParticlesCB;

    if (m_pEmitter->nFlags & (PEMITTER_FLAG_MODEL | PEMITTER_FLAG_MODELS))
    {
        m_otd.pvPos = (const EVec3*)&m_pEmitter->LcsWcs.m[3][0];
    }
    else
    {
        ERShader* pShader = (ERShader*)m_pEmitter->pTex;
        m_otd.sortMode = pShader->GetShader()->GetShaderDef()->shaderFlags & E_SHADER_SORT_MASK;
        m_otd.sortOffset = pShader->GetShader()->GetShaderDef()->sortOffset;
        if (m_otd.sortOffset)
        {
            m_otd.pvPos = &m_vSortPos;
        }
        else
        {
            m_otd.pvPos = (const EVec3*)&m_pEmitter->LcsWcs.m[3][0];
        }
    }

    if (m_pEmitter->nFlags & PEMITTER_FLAG_FOREGROUND)
    {
        m_otd.sortMode = E_SHADER_SORT_FOREGROUND;
        GetLevel()->InsertInDOFForegroundObjectList(m_otd);
    }
    else
    {
        InsertInOrderTable(m_otd);
    }
}

static inline void UpdateEmitter(pemitter* pEmitter)
{
    if (!(pEmitter->nFlags & PEMITTER_FLAG_PAUSED))
    {
        PEmitterEmitParticles(pEmitter, _gamedt);
    }
    PEmitterCalcBounds(pEmitter);
    if (g_bCullEmitters)
    {
        PEmitterCull(pEmitter, EWindow::GetCurrent3DWindow());
    }
}

static inline void SetParticleListInfo(EGEParticleListInfo& info, const pemitter* pEmitter)
{
    const pemitterinfo* pInfo = pEmitter->pInfo;
    memset(&info, 0, sizeof(info));
    info.negClrRatio = -pInfo->fClrRatio;
    info.negClrRatio2 = -pInfo->fClrRatio2;
    info.negSclRatio = -pInfo->fSclRatio;
    info.ooCR = pInfo->fOOCR;
    info.ooCR2MinusCR = pInfo->fOOCR2MinusCR;
    info.ooOneMinusCR2 = pInfo->fOOOneMinusCR2;
    info.ooSR = pInfo->fOOSR;
    info.ooOneMinusSR = pInfo->fOOOneMinusSR;
    info.width = pEmitter->fScale * pInfo->fScaleMulX;
    info.height = pEmitter->fScale * pInfo->fScaleMulY;
    info.color0 = *(const EVec4*)&pInfo->IColor;
    info.color1 = *(const EVec4*)&pInfo->TColor1;
    info.color2 = *(const EVec4*)&pInfo->TColor2;
    info.color3 = *(const EVec4*)&pInfo->FColor;
    info.scale0 = pInfo->fIScale;
    info.scale1 = pInfo->fTScale;
    info.scale2 = pInfo->fFScale;
}

static inline int GetMaxSprites(const pemitter* pEmitter)
{
    int nParticles = pEmitter->pLL->nNumElements;
    int nSprites = nParticles;
    if (pEmitter->pInfo->nFlags & PEMITTERINFO_FLAG_DRAW_PREV_POS)
    {
        nSprites += nParticles;
    }
    if (pEmitter->pInfo->nFlags & PEMITTERINFO_FLAG_DRAW_PPREV_POS)
    {
        nSprites += nParticles;
    }
    return nSprites;
}

void Emitter::PreProcessSpritesCB(void* pData)
{
    pemitter* pEmitter = ((Emitter*)pData)->m_pEmitter;
    UpdateEmitter(pEmitter);
    if (pEmitter->iCullStatus != 0)
    {
        return;
    }

    ((ERShader*)pEmitter->pTex)->Select(g_pRC, 0);
    g_pRC->ModelMatrix((const EMat4*)&pEmitter->LcsWcs);

    EGEParticleListInfo info;
    SetParticleListInfo(info, pEmitter);
    g_pRC->ParticleListInfo(&info);

    unsigned int type = (pEmitter->pInfo->nFlags & PEMITTERINFO_FLAG_TYPE1) ? kParticleType_Sprite : kParticleType_Cell;
    g_pParticleVectors = (PVector4*)g_pRC->ParticleListBegin(GetMaxSprites(pEmitter), type);
}

void Emitter::PreProcessWeatherCB(void* pData)
{
    pemitter* pEmitter = ((Emitter*)pData)->m_pEmitter;
    UpdateEmitter(pEmitter);
    if (pEmitter->iCullStatus != 0)
    {
        return;
    }

    ((ERShader*)pEmitter->pTex)->Select(g_pRC, 0);

    EMat4 mOrient;
    mOrient.Translate(*(const EVec3*)&pEmitter->LcsWcs.mat.m30);
    g_pRC->ModelMatrix(&mOrient);

    EGEParticleListInfo info;
    SetParticleListInfo(info, pEmitter);
    info.offset.w = pEmitter->pInfo->fGravity;
    info.gravity =
        EVec4(pEmitter->vLocalGravity.vec.x, pEmitter->vLocalGravity.vec.y, pEmitter->vLocalGravity.vec.z, 0.5f);
    g_pRC->ParticleListInfo(&info);
    g_pParticleVectors = (PVector4*)g_pRC->ParticleListBegin(pEmitter->pLL->nNumElements, kParticleType_Ballistic);
}

void Emitter::ProcessSpritesCB(void* pData)
{
    pemitter* pEmitter = ((Emitter*)pData)->m_pEmitter;
    if (pEmitter->iCullStatus == 0)
    {
        E_ASSERT(g_pParticleVectors);
        E_ASSERT(g_nParticleSprites <= GetMaxSprites(pEmitter));
        g_pRC->ParticleListEnd(g_nParticleSprites);
    }
    g_pParticleVectors = NULL;

    if (g_bDrawEmitterBounds)
    {
        g_pRC->DrawBox(*(const EVec3*)&pEmitter->pInfo->AABBMin, *(const EVec3*)&pEmitter->pInfo->AABBMax);
    }
}

void Emitter::PreProcessModelsCB(void* pData)
{
    pemitter* pEmitter = ((Emitter*)pData)->m_pEmitter;
    UpdateEmitter(pEmitter);
    if (pEmitter->iCullStatus != 0)
    {
        return;
    }

    g_DefaultFacingMat = EWindow::GetCurrent3DWindow()->m_mLookAtPos;
    g_DefaultFacingMat[3] = EVec4(0.0f, 0.0f, 0.0f, 1.0f);
    EMaterial material;
    g_pRC->Material(&material);
    g_pRC->SetDefaultGeometryModes();
}

void Emitter::SubmitSpriteCB(particle* pParticle,
                             PVector4* pPos,
                             float fSpin,
                             float fScale,
                             PVector4* pColor,
                             void* pData)
{
    pemitter* pEmitter = ((Emitter*)pData)->m_pEmitter;
    const pemitterinfo* pInfo = pEmitter->pInfo;
    fScale *= pEmitter->fScale;

    const EMat4& mCamera = EWindow::GetCurrent3DWindow()->m_mLookAtPos;
    const EVec3& vRight = mCamera[0];
    const EVec3& vUp = mCamera[1];
    float fWidth = fScale * pInfo->fScaleMulX;
    float fHeight = fScale * pInfo->fScaleMulY;
    EVec3 vDiagonal = vRight * fWidth + vUp * fHeight;

    EGEVert verts[2];
    const EVec3& vCenter = *(const EVec3*)pPos;
    verts[0].vModel = vCenter + vDiagonal;
    verts[1].vModel = vCenter - vDiagonal;
    verts[0].tc = EVec4(1.0f, 1.0f, 0.0f, 0.0f);
    verts[1].tc = EVec4(0.0f, 0.0f, 0.0f, 0.0f);
    for (int i = 0; i < 2; i++)
    {
        verts[i].color[0] = (unsigned int)(pColor->vec.x * g_fParticleColorScale);
        verts[i].color[1] = (unsigned int)(pColor->vec.y * g_fParticleColorScale);
        verts[i].color[2] = (unsigned int)(pColor->vec.z * g_fParticleColorScale);
        verts[i].color[3] = (unsigned int)(pColor->vec.w * g_fParticleAlphaScale);
    }
    g_pRC->SpriteList(verts, 2);
}

void Emitter::SubmitModelCB(particle* pParticle,
                            PVector4* pPos,
                            float fSpin,
                            float fScale,
                            PVector4* pColor,
                            void* pData)
{
    pemitter* pEmitter = ((Emitter*)pData)->m_pEmitter;
    const pemitterinfo* pInfo = pEmitter->pInfo;
    ERModel* pModel = (ERModel*)pEmitter->pTex;
    fScale *= pEmitter->fScale;

    EMat4 mScale;
    EMat4 mRotate;
    mScale.Scale(fScale * pInfo->fScaleMulX, fScale * pInfo->fScaleMulY, fScale * pInfo->fScaleMulZ);
    mRotate = g_DefaultFacingMat;
    mRotate.PreRotateZ(fSpin);

    EMat4 mOrient(mScale, mRotate);
    EVec3 vPos = *(const EVec3*)pPos * *(const EMat4*)&pEmitter->LcsWcs;
    mOrient.PostTranslate(vPos);
    g_pRC->ModelMatrix(&mOrient);
    pModel->Draw(g_pRC);
}

void Emitter::SubmitModelFromListCB(particle* pParticle,
                                    PVector4* pPos,
                                    float fSpin,
                                    float fScale,
                                    PVector4* pColor,
                                    void* pData)
{
    pemitter* pEmitter = ((Emitter*)pData)->m_pEmitter;
    const pemitterinfo* pInfo = pEmitter->pInfo;
    ERModel* pModel = ((ERModel**)pEmitter->pTex)[(int)pParticle->PPrevPos.vec.w];
    fScale *= pEmitter->fScale;

    EMat4 mScale;
    EMat4 mRotate;
    mScale.Scale(fScale * pInfo->fScaleMulX, fScale * pInfo->fScaleMulY, fScale * pInfo->fScaleMulZ);
    mRotate = g_DefaultFacingMat;
    mRotate.PreRotateZ(fSpin);

    EMat4 mOrient(mScale, mRotate);
    EVec3 vPos = *(const EVec3*)pPos * *(const EMat4*)&pEmitter->LcsWcs;
    mOrient.PostTranslate(vPos);
    g_pRC->ModelMatrix(&mOrient);
    pModel->Draw(g_pRC);
}

void Emitter::GetFacingOrient(const EVec3& vDir, float fSpin, EMat4& mOrient)
{
    static EVec4 UnitVec(0.0f, 0.0f, 1.0f, 0.0f);

    EVec3 vFrom(UnitVec.x, UnitVec.y, UnitVec.z);
    if (vDir.z > kMaxFacingZ)
    {
        vFrom = EVec3(1.0f, 0.0f, 0.0f);
    }
    mOrient.LookAtDirect(vFrom, vDir, 1.0f);
    mOrient.PreRotateZ(fSpin * PI);
}

Emitter* Emitter::Create(ERLevel* pLevel, pemitterinfo* pInfo, void* pTex, const EVec3& vPos)
{
    PVector4 vEmitterPos;
    vEmitterPos.vec.x = vPos.x;
    vEmitterPos.vec.y = vPos.y;
    vEmitterPos.vec.z = vPos.z;
    psystem* pPSystem = g_pParticleSystem;
    if (pInfo->nFlags & (PEMITTERINFO_FLAG_MODEL | PEMITTERINFO_FLAG_MODELS))
    {
        pPSystem = g_pParticleModelSystem;
    }
    else if (pInfo->nFlags & PEMITTERINFO_FLAG_TYPE2)
    {
        pPSystem = g_pParticleWeatherSystem;
    }

    pemitter* pEmitter;
    if (PEmitterCreateLoc(&pEmitter, pPSystem, pInfo, vEmitterPos) != 0)
    {
        return NULL;
    }

    pEmitter->pTex = pTex;
    pEmitter->nFlags |= pInfo->nFlags & (PEMITTER_FLAG_MODEL | PEMITTER_FLAG_MODELS);
    if (pInfo->nFlags & PEMITTERINFO_FLAG_MODELS)
    {
        pEmitter->pPreProcessCB = PreProcessModelsCB;
        pEmitter->pSubmitCB = SubmitModelFromListCB;
    }
    else if (pInfo->nFlags & PEMITTERINFO_FLAG_MODEL)
    {
        pEmitter->pPreProcessCB = PreProcessModelsCB;
        pEmitter->pSubmitCB = SubmitModelCB;
    }
    else if (pInfo->nFlags & PEMITTERINFO_FLAG_TYPE2)
    {
        pEmitter->pPreProcessCB = PreProcessWeatherCB;
        pEmitter->pSubmitCB = SubmitSpriteCB;
        pEmitter->pProcessCB = ProcessSpritesCB;
    }
    else
    {
        pEmitter->pPreProcessCB = PreProcessSpritesCB;
        pEmitter->pSubmitCB = SubmitSpriteCB;
        pEmitter->pProcessCB = ProcessSpritesCB;
    }

    Emitter* pNew = new Emitter(pEmitter);
    pEmitter->pCBData = pNew;
    pLevel->AddInstanceToLevel(pNew);
    g_nEmittersCreated++;
    return pNew;
}

const char* Emitter::GetInstName(EInstance::InstType& type)
{
    ERShader* pShader = (ERShader*)m_pEmitter->pTex;
    type = kInstTypeEmitter;
    if (pShader)
    {
        return pShader->GetResName();
    }
    return "Unnamed Emitter";
}

void Emitter::Reset() { PEmitterReset(m_pEmitter); }
