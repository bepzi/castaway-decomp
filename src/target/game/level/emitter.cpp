#include "target/game/level/e_instance.h"
#include "target/game/level/pemitter.h"
#include "common/engine/resource/e_resource.h"
#include "common/engine/core/e_ordertabledata.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_vec4.h"
#include "common/engine/resource/e_rshader.h"
#include "e_rlevel.h"
#include "common/engine/core/e_engine.h"
#include "common/engine/graphics/e_shader.h"
#include "common/engine/graphics/psystem.h"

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

private:
    pemitter* m_pEmitter;
    EVec3 m_vSortPos;

public:
    EOrderTableData m_otd;
};

int g_nParticleSprites = 0;
ERC* g_pRC = NULL;
PVector4* g_pParticleVectors = NULL;

#if defined(EA_PLATFORM_REVOLUTION)
static EMat4 g_DefaultFacingMat;
#endif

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
