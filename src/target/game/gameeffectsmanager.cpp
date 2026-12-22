#include "target/game/gameeffectsmanager.h"
#include "common/engine/effects/effectsvisitor.h"
#include "target/game/level/e_instance.h"

#include "common/engine/effects/effectsvisitor.h"
#include "common/engine/effects/effect.h"
#include "common/engine/effects/effectsmanager.h"
#include "common/engine/core/e_ordertabledata.h"
#include "common/engine/core/e_engine.h"
#include "target/game/level/e_rlevel.h"
#include "common/engine/effects/fastparticleemitter.h"
#include "common/engine/ngc/e_ngcengine.h"

class EffectsPreRenderVisitor : public Effects::EffectsVisitor
{
public:
    virtual ~EffectsPreRenderVisitor();
    virtual bool Visit(Effects::Effect&) { return true; }
    virtual bool Visit(Effects::FastParticleEmitter& emitter);
    virtual bool Visit(Effects::EffectsSequencer&) { return true; }
    EffectsPreRenderVisitor();

    static EInstance s_DaveRemoveTheSuck;
};

EInstance EffectsPreRenderVisitor::s_DaveRemoveTheSuck;
GameEffectsManager* GameEffectsManager::s_pSingleton;

bool EffectsPreRenderVisitor::Visit(Effects::FastParticleEmitter& emitter)
{
    if (!emitter.GetEffectFlag(Effects::kEffectFlagRender))
    {
        return true;
    }

    EOrderTableData otd;
    otd.SetDefaults();
    const Effects::Effect::ClientParams& params = emitter.GetClientParams();
    otd.callbackParam1 = (unsigned int)&emitter;

    if (params.m_bUseEmitterPosForAlphaSort || params.m_pSortPos == NULL)
    {
        otd.pvPos = &emitter.GetWorldPos();
    }
    else
    {
        otd.pvPos = params.m_pSortPos;
    }
    otd.sortOffset = params.m_sortOffset;
    otd.pInstance = &s_DaveRemoveTheSuck;
    otd.pfnCallback = GameEffectsManager::RenderCB;

    ERLevel* pLevel = _pEngine->GetCurrentLevel();
    if (!pLevel)
    {
        return false;
    }

    if (params.m_bForegroundEffect)
    {
        otd.sortMode = E_SHADER_SORT_FOREGROUND;
        pLevel->InsertInDOFForegroundObjectList(otd);
    }
    else
    {
        pLevel->InsertInOrderTable(otd);
    }

    return true;
}

GameEffectsManager::GameEffectsManager() {}

GameEffectsManager* GameEffectsManager::GetSingleton()
{
    if (!s_pSingleton)
    {
        s_pSingleton = new GameEffectsManager;
    }
    return s_pSingleton;
}

void GameEffectsManager::PreRender() const
{
    EffectsPreRenderVisitor visitor;
    Effects::EffectsManager::GetSingleton()->ForEachActiveEffect(visitor);
}

inline EffectsPreRenderVisitor::~EffectsPreRenderVisitor() {}

inline EffectsPreRenderVisitor::EffectsPreRenderVisitor() {}

void GameEffectsManager::RenderCB(ELevelDrawData& renderParam, EOrderTableData* otd)
{
    Effects::Effect* pEffect = (Effects::Effect*)otd->callbackParam1;
    if (pEffect)
    {
        pEffect->Render(renderParam.prc);
        renderParam.DirtyShader();
    }
}
