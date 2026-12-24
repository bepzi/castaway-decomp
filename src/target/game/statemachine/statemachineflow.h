#ifndef TARGET_GAME_STATEMACHINE_STATEMACHINEFLOW_H
#define TARGET_GAME_STATEMACHINE_STATEMACHINEFLOW_H

#include "target/game/statemachine/statemachine.h"

class StateMachineFlow : public StateMachine
{
public:
    enum eGameState
    {
        GAMESTATE_NONE = 0,
        GAMESTATE_MAINMENU = 1,
        GAMESTATE_FREEPLAY_MANAGER = 2,
        GAMESTATE_CREATEASIM = 3,
        GAMESTATE_CREATEASIM_PLAYER1_BACKOUT = 4,
        GAMESTATE_CREATEASIM_PLAYER2_BACKOUT = 5,
        GAMESTATE_CREATEAFAMILY = 6,
        GAMESTATE_CAF_ANIMATION = 7,
        GAMESTATE_WARDROBE = 8,
        GAMESTATE_ENTER_LEVEL = 9,
        GAMESTATE_HUD = 10,
        GAMESTATE_GIVESOCIAL_INVENTORY = 11,
        GAMESTATE_CULTIVATABLE_INVENTORY = 12,
        GAMESTATE_FASTTOOLS_INVENTORY = 13,
        GAMESTATE_PAUSE_MENU_INVENTORY = 14,
        GAMESTATE_PET_POINTS_CONVERSION = 15,
        GAMESTATE_PET_KENNEL = 16,
        GAMESTATE_INGAME_MOVIE = 17,
        GAMESTATE_PLAZASHOP_BAKERY = 18,
        GAMESTATE_PLAZASHOP_TOYSTORE = 19,
        GAMESTATE_PLAZASHOP_EMPORIUM = 20,
        GAMESTATE_PLAZASHOP_SMOOTHIE = 21,
        GAMESTATE_PLAZASHOP_ICE_CREAM = 22,
        GAMESTATE_PLAZASHOP_COFFEE = 23,
        GAMESTATE_PLAZA_PET_PURVEYOR = 24,
        GAMESTATE_INGAME_KEYBOARD = 25,
        GAMESTATE_PAUSE_MENU = 26,
        GAMESTATE_PAUSE_MENU_MIX_ING = 27,
        GAMESTATE_PAUSE_MENU_BUY = 28,
        GAMESTATE_PAUSE_MENU_GAME_SUBMENU = 29,
        GAMESTATE_PAUSE_MENU_GAME_OPTIONS = 30,
        GAMESTATE_PAUSE_MENU_GAME_SAVE = 31,
        GAMESTATE_PAUSE_DEATH_TOMBSTONE_PLAYER1 = 32,
        GAMESTATE_MEMORY_TARGET = 33,
        GAMESTATE_MEMORY_TARGET_LOAD_ACCEPTED = 34,
        GAMESTATE_MEMORY_TARGET_LOAD_CANCELED = 35,
        GAMESTATE_MEMORY_TARGET_BOOTCHECK_ACCEPTED = 36,
        GAMESTATE_MEMORY_TARGET_BOOTCHECK_CANCELED = 37,
        GAMESTATE_PAUSE_MENU_PERSONAL_INFO = 38,
        GAMESTATE_PAUSE_MENU_OPTIONS = 39,
        GAMESTATE_PAUSE_MENU_SAVE_QUIT = 40,
        GAMESTATE_PAUSE_MENU_SAVE_QUIT_NGH = 41,
        GAMESTATE_PAUSE_MENU_NEIGHBORHOOD = 42,
        GAMESTATE_PAUSE_MENU_OBJECT_CATALOG = 43,
        GAMESTATE_PAUSE_MENU_PLANS = 44,
        GAMESTATE_PAUSE_MENU_CLOTHING_PLANS = 45,
        GAMESTATE_PAUSE_MENU_COLLECTIBLES = 46,
        GAMESTATE_PAUSE_MENU_GOALS = 47,
        GAMESTATE_MEMORY_TARGET_DIRECT = 48,
        GAMESTATE_PREGAME = 49,
        GAMESTATE_NEIGHBORHOOD = 50,
        GAMESTATE_PREGAME_SAVEMENU = 51,

        GAMESTATE_MAX
    };

public:
    virtual ~StateMachineFlow();
    static void SetFlowRequest(StateMachineFlow::eGameState state) { m_stateRequest = state; }
    static void AcceptFlowRequest()
    {
        m_stateLast = m_stateCurrent;
        m_stateCurrent = m_stateRequest;
    }
    static bool IsFlowRequestPending() { return m_stateRequest != m_stateCurrent; }
    static StateMachineFlow::eGameState GetFlowRequest() { return m_stateRequest; }
    static StateMachineFlow::eGameState GetCurrentState() { return m_stateCurrent; }
    static StateMachineFlow::eGameState GetLastState() { return m_stateLast; }
    StateMachineFlow(int id, int type);

    static StateMachineFlow::eGameState m_stateRequest;
    static StateMachineFlow::eGameState m_stateCurrent;
    static StateMachineFlow::eGameState m_stateLast;
};

#endif
