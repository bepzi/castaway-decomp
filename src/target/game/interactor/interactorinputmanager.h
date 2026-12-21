#ifndef TARGET_GAME_INTERACTOR_INTERACTORINPUTMANAGER_H
#define TARGET_GAME_INTERACTOR_INTERACTORINPUTMANAGER_H

#include "target/game/interactor/interactorinputmanager_enums.h"
#include "target/game/compact_map.h"

namespace InteractorModule
{
    class Interactor;
}
namespace InteractorModule
{
    class InteractorInputManager;
}

namespace InteractorModule
{
    class InteractorInputManager
    {
    public:
        enum InteractorCommand
        {
            EICMD_INVALID = -1,
            EICMD_ACCEPT_1 = 0,
            EICMD_ACCEPT_2 = 1,
            EICMD_ACCEPT_3 = 2,
            EICMD_ACCEPT_4 = 3,
            EICMD_CANCEL = 4,
            EICMD_CURSOR_ROTATE_CW = 5,
            EICMD_CURSOR_ROTATE_CCW = 6,
            EICMD_CURSOR_TRANSLATE_X = 7,
            EICMD_CURSOR_TRANSLATE_Y = 8,
            EICMD_CURSOR_NAV_UP = 9,
            EICMD_CURSOR_NAV_DOWN = 10,
            EICMD_CURSOR_NAV_LEFT = 11,
            EICMD_CURSOR_NAV_RIGHT = 12,
            EICMD_CAMERA_ROTATE_CW = 13,
            EICMD_CAMERA_ROTATE_CCW = 14,
            EICMD_CAMERA_TRANSLATE_X = 15,
            EICMD_CAMERA_TRANSLATE_Y = 16,
            EICMD_SWITCH_SIM_NEXT = 17,
            EICMD_SWITCH_SIM_PREV = 18,
            EICMD_SWITCH_TARGETING_MODE = 19,
            EICMD_CHANGE_CONTROL_MODE = 20,
            EICMD_PLAYER_MOVE_X = 21,
            EICMD_PLAYER_MOVE_Y = 22,
            EICMD_SHOW_CATALOG = 23,
            EICMD_EXIT_TOOL = 24,
            EICMD_UNDO = 25,
            EICMD_PAN = 26,
            EICMD_CLONE = 27,
            EICMD_CHANGE_TOOL = 28,
            EICMD_TRACK_CONTROLLER_CURSOR_X = 29,
            EICMD_TRACK_CONTROLLER_CURSOR_Y = 30,

            EICMD_COUNT
        };

    public:
        struct ButtonSemantic;
        class InstanceData;
        struct StickSemantic;
        struct ButtonSemantic
        {
            ECTRL_CMD eCntrCmd;
            InteractorModule::InteractorInputManager::InteractorCommand eInteractorCmd;
        };
        class InstanceData
        {
        public:
            InstanceData();
            ~InstanceData();
            void AddCommandMapping(InteractorModule::InteractorInputManager::InteractorCommand interactorCmd,
                                   ECTRL_CMD controllerCmd);
            void AddCommandMapping(InteractorModule::InteractorInputManager::InteractorCommand interactorCmd,
                                   int nStick,
                                   int nAxis);
            bool OpenSession(int nPlayer,
                             InteractorModule::Interactor* pInteractor,
                             int nButtonMapping,
                             const InteractorModule::InteractorInputManager::ButtonSemantic* buttonSems,
                             int nStickMappings,
                             const InteractorModule::InteractorInputManager::StickSemantic* stickSems,
                             const char* szDebugFilterName,
                             int priority);
            void CloseSession();
            unsigned int GetControllerFilterId() const;
            void Update(float delta);

        private:
            simstd::compact_map<InteractorModule::InteractorInputManager::InteractorCommand,
                                eastl::pair<bool, ECTRL_CMD>,
                                eastl::less<InteractorModule::InteractorInputManager::InteractorCommand>,
                                eastl::allocator>
                m_commandMapping;
            int m_controllerFilterID;
            InteractorModule::Interactor* m_pInteractor;
            int m_initialControlLockoutCounter;
        };
        struct StickSemantic
        {
            signed short nStick;
            signed short nAxis;
            InteractorModule::InteractorInputManager::InteractorCommand eInteractorCmd;
        };

        InteractorInputManager(int nActivePlayers);
        ~InteractorInputManager();
        void Update(float delta);
        bool OpenSession(int nPlayer,
                         InteractorModule::Interactor* pInteractor,
                         int nButtonMapping,
                         const InteractorModule::InteractorInputManager::ButtonSemantic* buttonSems,
                         int nStickMappings,
                         const InteractorModule::InteractorInputManager::StickSemantic* stickSems,
                         const char* szDebugFilterName,
                         int priority);
        void CloseSession(int nPlayer);
        InteractorModule::InteractorInputManager::InstanceData* GetSessionData(int nPlayer);
        static ECTRL_CMD PackStickCommand(int nStick, int nAxis) { return (ECTRL_CMD)((nStick << 16) | nAxis); }
        static void UnpackStickCommand(ECTRL_CMD cmd, int* pStick, int* pAxis)
        {
            *pStick = cmd >> 16;
            *pAxis = cmd & 0xFFFF;
        }

    private:
        InteractorModule::InteractorInputManager::InstanceData* m_pInstanceData;
        int m_nActivePlayers;
    };
} // namespace InteractorModule

namespace InteractorModule
{
    const char* Debug_GetNameFromCommand(InteractorModule::InteractorInputManager::InteractorCommand cmd);
}

#endif
