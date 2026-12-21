#include "target/game/level/e_instance.h"
#include "target/game/level/pemitter.h"
#include "common/engine/resource/e_resource.h"
#include "common/engine/core/e_ordertabledata.h"
#include "common/base/core/e_vec3.h"
#include "common/engine/resource/e_rshader.h"
#include "e_rlevel.h"
#include "common/engine/core/e_engine.h"
#include "common/engine/graphics/e_shader.h"
#include "common/engine/graphics/psystem.h"

class Emitter : public EInstance
{
public:
    virtual ~Emitter();
    virtual unsigned int VisibilityTest(E3DWindow&);
    virtual void Draw(ELevelDrawData&);
    virtual const char* GetInstName(EInstance::InstType& type);
    void Destroy();
    static void PEmitterSubmitParticlesCB(ELevelDrawData& renderParam, EOrderTableData* pOTD);

private:
    pemitter* m_pEmitter;
    EVec3 m_vSortPos;

public:
    EOrderTableData m_otd;
};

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
    if (m_pEmitter)
    {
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
}

const char* Emitter::GetInstName(EInstance::InstType& type)
{
    EResource* pTex = (EResource*)m_pEmitter->pTex;
    type = kInstTypeEmitter;
    if (pTex)
    {
        return pTex->GetResName();
    }
    return "Unnamed Emitter";
}
