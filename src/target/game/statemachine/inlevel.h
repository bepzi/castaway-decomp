#ifndef TARGET_GAME_STATEMACHINE_INLEVEL_H
#define TARGET_GAME_STATEMACHINE_INLEVEL_H

#include "target/game/interactor/interactormanager_enums.h"
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/ui/targets/g2dtarget.h"

class CLPTarget;
class COLTarget;
class ERBinary;
class ERC;
class GOLTarget;
class INGTarget;
class KBXTarget;
class KNLTarget;
class MSOTarget;
class NV5Target;
class O2TTarget;
class PLNTarget;
class PPCTarget;
class PRGTarget;
class SVQTarget;

class InLevelBaseState : public StateMachineFlow
{
public:
    virtual ~InLevelBaseState();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float dt);
    virtual void Draw(ERC* prc);
    void HandleFlowToIngameDialog();
    void HandleExitToMainMenu();
    void SavePlayerInteractorState() const;
    void RestorePlayerInteractorState();
    InLevelBaseState(int id);

protected:
    InteractorModule::InteractorType m_InteractorType;
    UIDialog m_UIDialog;
    PRGTarget* m_pPRGTarget;
    O2TTarget* m_pO2TTarget;
    INGTarget* m_pINGTarget;
    MSOTarget* m_pMSOTarget;
    NV5Target* m_pNV5Target;
    PPCTarget* m_pPPCTarget;
    SVQTarget* m_pSVQTarget;
    KNLTarget* m_pKNLTarget;
    KBXTarget* m_pKBXTarget;
    PLNTarget* m_pPLNTarget;
    CLPTarget* m_pCLPTarget;
    COLTarget* m_pCOLTarget;
    GOLTarget* m_pGOLTarget;
    unsigned int m_nPreloadingDataID;
    ERBinary* m_pRandomPetsBin;
    bool m_bPauseMenuActive;
    bool m_bResumeSimulation;
};

class InLevelStoryState : public InLevelBaseState
{
public:
    InLevelStoryState(int id) : InLevelBaseState(id) {}
};

#endif
