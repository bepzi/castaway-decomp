#ifndef TARGET_GAME_PANELSTATEMAN_H
#define TARGET_GAME_PANELSTATEMAN_H

class Panelstateman
{
public:
    enum Panelstate
    {
        LIVE_DEFAULT_STATE = 0,
        LIVE_DIALOG_STATE = 1,
        LIVE_ACTIONQ_STATE = 2,
        LIVE_INFOUP_1_STATE = 3,
        LIVE_INFOUP_2_STATE = 4,
        LIVE_PIMENU_STATE = 5,
        LIVE_SIM_EDIT = 6,
        LIVE_TWITCHOMATIC = 7,
        NSTATES = 8
    };
    enum PanelEvent
    {
        kPanelEventNone = 0
    };

public:
    virtual ~Panelstateman() {}
    virtual void SetState(Panelstateman::Panelstate) = 0;
    virtual void SetEvent(Panelstateman::PanelEvent, unsigned int) = 0;
    Panelstateman() : m_state(LIVE_DEFAULT_STATE) {}

protected:
    Panelstateman::Panelstate m_state;
};

#endif
