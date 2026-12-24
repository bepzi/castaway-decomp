#pragma once

#include "target/game/interactor/interactor.h"
#include "target/game/interactor/interactorinputmanager.h"

class Interaction;
class InteractionList;
namespace InteractorModule
{
    struct InteractorInfo;
}
namespace InteractorModule
{
    class InteractorVisualizer;
}

namespace InteractorModule
{
    class SocialModeInteractor : public InteractorModule::Interactor
    {
    public:
        virtual ~SocialModeInteractor();
        virtual void OnCreate();
        virtual void OnDestroy();
        virtual void OnStart(const InteractorModule::Interactor::InteractorParams* params);
        virtual void OnStop();
        virtual void Update(float dt);
        virtual void GetInteractorInfo(InteractorModule::InteractorInfo&);
        virtual void OnCommandPressed(InteractorModule::InteractorInputManager::InteractorCommand, float);
        virtual void OnCommandReleased(InteractorModule::InteractorInputManager::InteractorCommand);
        virtual void OnCommandUpdate(InteractorModule::InteractorInputManager::InteractorCommand, float);
        virtual void ResetInputState();
        virtual float GetSelectionRadius();
        virtual bool ChooseAction(Interaction* pInteraction);
        virtual void PreDraw(InteractorModule::InteractorVisualizer& v);
        virtual void Draw(InteractorModule::InteractorVisualizer& v);
        bool GetChosenAction(signed short& actionID) const
        {
            if (m_ChosenActionID == kNoActionChosen)
            {
                return false;
            }

            actionID = m_ChosenActionID;
            return true;
        }

        SocialModeInteractor();
        bool ExecuteActionMenu(InteractionList& interactions);
        void ResetChosenAction();

    private:
        static const signed short kNoActionChosen = -1;
        static const signed short kNullInteractionChosen = -2;

        signed short m_ChosenActionID;
        unsigned int m_externalFilterId;
        unsigned int m_internalFilterId;
        int m_timeOut;
    };
} // namespace InteractorModule
