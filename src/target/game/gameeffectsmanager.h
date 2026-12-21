#ifndef TARGET_GAME_GAMEEFFECTSMANAGER_H
#define TARGET_GAME_GAMEEFFECTSMANAGER_H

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

class EInstance;
struct ELevelDrawData;
class EOrderTableData;
class GameEffectsManager;


class GameEffectsManager
{
public:
    GameEffectsManager();
    static GameEffectsManager* GetSingleton();
    void PreRender() const;
    static void RenderCB(ELevelDrawData& renderParam, EOrderTableData* otd);

    static GameEffectsManager* s_pSingleton;
};

#endif
