#include "common/engine/effects/effectsinterface.h"
#include "common/base/core/e_vec4.h"
#include "common/engine/effects/effectsmanager.h"
#include "common/engine/effects/fastparticleemitter.h"
#include "common/engine/effects/effectsmath.h"

#include "common/base/core/fastallocpool.h"
namespace Effects
{
    static bool l_bIsInitialized;
}

namespace Effects
{
    bool InitializeEffectsSystem()
    {
        if (!l_bIsInitialized)
        {
            l_bIsInitialized = true;
            InitEffectsMath();
            FastParticleEmitter::InitModule();
            return EffectsManager::GetSingleton()->Initialize();
        }
        return false;
    }
} // namespace Effects

namespace Effects
{
    bool ShutdownEffectsSystem()
    {
        if (l_bIsInitialized)
        {
            l_bIsInitialized = false;
            EffectsManager::GetSingleton()->Shutdown();
            return true;
        }
        return false;
    }
} // namespace Effects
