#ifndef TARGET_GAME_INTERACTOR_INTERACTORMANAGER_H
#define TARGET_GAME_INTERACTOR_INTERACTORMANAGER_H

#include "target/game/interactor/interactormanager_enums.h"
#include <EASTL/allocator.h>
#include <EASTL/utility.h>
#include <EASTL/vector.h>
#include "target/game/interactor/interactortypes.h"
#include "target/game/interactor/interactor.h"

namespace InteractorModule
{
    class Interactor;
}
namespace InteractorModule
{
    struct InteractorInfo;
}
namespace InteractorModule
{
    class InteractorInputManager;
}
namespace InteractorModule
{
    class InteractorVisualizer;
}

namespace InteractorModule
{
    class InteractorManager
    {
    public:
        static const int kMaxPlayers = 8;

        struct ActiveInteractor;
        struct InteractorParams;
        struct ActiveInteractor
        {
            ActiveInteractor()
            {
                m_Type = InteractorModule::INVALID_TYPE;
                m_Interactor = NULL;
            }

            InteractorModule::InteractorType m_Type;
            InteractorModule::Interactor* m_Interactor;
        };
        struct InteractorParams
        {
            InteractorParams()
            {
                m_ActivePlayerCount = -1;
                m_MaxPlayerCount = -1;
            }

            int m_ActivePlayerCount;
            int m_MaxPlayerCount;
        };

        InteractorManager();
        ~InteractorManager();
        void Initialize(InteractorModule::InteractorManager::InteractorParams& params);
        void Shutdown();
        void Update(float delta);
        bool ChangeActiveInteractorToNull(int playerId);
        template <class T>
        bool ChangeActiveInteractor(const T* pInterActionParamsType);
        InteractorModule::InteractorType GetPlayerInteractorType(int playerId);
        InteractorModule::Interactor* GetPlayerInteractor(int playerId, InteractorModule::InteractorType type);
        const InteractorModule::InteractorInfo& GetPlayerInteractorInfo(int playerId) const;
        static InteractorModule::InteractorManager* GetSingleton();
        static InteractorModule::InteractorInputManager* GetInputManager();
        static InteractorModule::InteractorVisualizer* GetVisualizer();
        bool IsInitialized();
        void CreatePlayerInteractorSets();
        void DestroyPlayerInteractorSets();
        bool IsValidPlayerId(int playerId) const;
        void UpdateActivePlayerInteractors(float delta);
        eastl::vector<InteractorModule::Interactor*, eastl::allocator>& GetPlayerInteractorSet(int playerId)
        { return m_PlayerInteractorSets[playerId]; }
        eastl::vector<InteractorModule::InteractorManager::ActiveInteractor, eastl::allocator>& GetActiveInteractorSet()
        { return m_ActiveInteractorSet; }

        static InteractorModule::InteractorManager* s_pInteractorManager;
        static InteractorModule::InteractorInputManager* s_pInputManager;
        static InteractorModule::InteractorVisualizer* s_pVisualizer;

    private:
        bool m_bIsInitialized;
        InteractorModule::InteractorManager::InteractorParams m_Params;
        eastl::vector<eastl::vector<InteractorModule::Interactor*, eastl::allocator>, eastl::allocator>
            m_PlayerInteractorSets;
        eastl::vector<InteractorModule::InteractorManager::ActiveInteractor, eastl::allocator> m_ActiveInteractorSet;
        eastl::vector<
            eastl::pair<InteractorModule::InteractorType, const InteractorModule::Interactor::InteractorParams*>,
            eastl::allocator>
            m_ChangeInteractorTypeSet;
        unsigned char m_ChangePlayerInteractorFlags;
        eastl::vector<InteractorModule::InteractorInfo, eastl::allocator> m_InteractorInfo;
    };
} // namespace InteractorModule

namespace InteractorModule
{
    template <class T>
    inline bool InteractorManager::ChangeActiveInteractor(const T* pInterActionParamsType)
    {
        int playerId = pInterActionParamsType->iPlayerID;
        if (!IsValidPlayerId(playerId))
        {
            return false;
        }

        unsigned char playerBitToCheck = 1 << playerId;
        if (m_ChangePlayerInteractorFlags & playerBitToCheck)
        {
            return false;
        }

        m_ChangePlayerInteractorFlags |= playerBitToCheck;
        T* pParams = new T;
        *pParams = *pInterActionParamsType;
        m_ChangeInteractorTypeSet[playerId] = eastl::make_pair(pParams->type, pParams);
        return true;
    }
} // namespace InteractorModule

#endif
