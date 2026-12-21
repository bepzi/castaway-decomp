#ifndef TARGET_GAME_UI_TARGETS_CAS_ARCHETYPE_TARGET_H
#define TARGET_GAME_UI_TARGETS_CAS_ARCHETYPE_TARGET_H

#include "target/game/ui/targets/cas_archetype_target_enums.h"
#include "target/game/cas/caslistener.h"
#include "target/game/cas/cassimdescription.h"
#include "common/base/core/e_vec2.h"
#include "target/game/interactor/interactor.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/targets/tsupport.h"

class CasMediator;
class CasSimDescription;

class CASArchetypeTarget : public UIObjectBase, public CasListener
{
public:
    static const char* GetTextVariableName(int n);
    virtual void SetVariable(const char* szCommand, const char* szParams);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    virtual ~CASArchetypeTarget();
    CasSimDescription& GetStoredSimDescription() { return m_storedSimDescription; }
    Sim::eArchetype GetSelectedArchetype() { return m_selectedArchetype; }
    bool IsCharacterMale()
    { return GetMediator() ? GetMediator()->GetEditSimDescription()->GetFlag(kCharacterFlagMale) : false; }
    CASArchetypeTarget(CasMediator& mediator);
    void ParseDescriptionText(Sim::eArchetype archetype, unsigned short* outStr);
    void ParseNameText(Sim::eArchetype archetype, unsigned short* outStr);

private:
    Sim::eArchetype m_selectedArchetype;
    UIStringGenerator m_archetypeShaderTable;
    int m_buttonFilter;
    CasSimDescription m_storedSimDescription;
#if defined(EA_PLATFORM_REVOLUTION)
    InteractorModule::WiiMoteToGridInteractor m_WiiMoteToGridInteractor;
    InteractorModule::CursorMovementTracker m_CursorTracker;
    EVec2 m_CursorPoint;
#endif
};

#endif
