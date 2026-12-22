#ifndef TARGET_GAME_UI_TARGETS_CAS_PERSONAL_TARGET_H
#define TARGET_GAME_UI_TARGETS_CAS_PERSONAL_TARGET_H

#include "target/game/ui/targets/castarget_tsc6_enums.h"
#include "target/game/cas/caslistener.h"
#include "common/base/core/e_vec2.h"
#include "target/game/interactor/interactor.h"
#include "target/game/ui/core/uibase.h"

class CasMediator;

class CASPersonalTarget : public UIObjectBase, public CasListener
{
public:
    static const size_t kSubnavFieldLength = 2;

public:
    virtual void SetVariable(const char* szCommand, const char* szParams);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    virtual ~CASPersonalTarget();
    bool IsTargetInPersonalityMode() { return m_bLoadPersonality; }
    CASPersonalTarget(CasMediator& mediator, bool bLoadPersonality);
    void HandlePersonalityAnimation(const char* szParams);
    signed short ConvertFromPersonalityTextToEnum(const char* personalityStr);
    void ParseSignText(short signNum, unsigned short* outStr);
    void ParseDescriptionText(short, unsigned short* outStr);
    void ParsePersonalityText(const char* personalityText, unsigned short* outStr);
    void SetVariableSubnav(UIScreenID, int, int);
    void GetLocalizableSubnav(UIScreenID, int, unsigned short*);
    signed char GetSavedPersVal(signed char i);

private:
    unsigned char m_nSavedPersVal[kNumPersonalityTraits];
    bool m_bLoadPersonality;
#if defined(EA_PLATFORM_REVOLUTION)
    InteractorModule::WiiMoteToGridInteractor m_WiiMoteToGridInteractor;
    InteractorModule::CursorMovementTracker m_CursorTracker;
    EVec2 m_CursorPoint;
#endif
};

#endif
