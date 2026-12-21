#ifndef TARGET_GAME_INTERACTOR_HUTPLACEMANIPULATOR_H
#define TARGET_GAME_INTERACTOR_HUTPLACEMANIPULATOR_H

#include "target/game/interactor/interactor.h"
#include "target/game/simulator/core/ctilept.h"
#include "common/base/core/e_vec3.h"
#include "target/game/interactor/objectmanipulator.h"
#include "target/game/interactor/interactorinputmanager.h"

class HUTIO;
class HutRecipe;
class cXObject;

namespace InteractorModule
{
    class HutPlaceManipulator : public InteractorModule::ObjectManipulator
    {
    public:
        struct CallbackData;
        struct HutPlaceManipulatorParams;
        struct CallbackData : public InteractorModule::Interactor::CallbackData
        {
            CallbackData();

            mutable bool m_RestartPlacement;
            int m_ObjSelectorGUID;
            cXObject* m_PlacedObject;
        };
        struct HutPlaceManipulatorParams : public InteractorModule::ObjectManipulator::ObjectManipulatorParams
        {
            HutPlaceManipulatorParams();

            int m_ObjectGUID;
            unsigned char m_ColorIndex;
            bool m_bSetDirection;
            signed short m_Direction;
            bool m_AllowCancel;
            bool m_UseStartPos;
            EVec3 m_StartPos;
            CTilePt m_cTilePtLastPlace;
            HutRecipe* m_pHutRecipe;
            HUTIO* m_pHutio;
            int m_binaryGUID;
        };

        virtual ~HutPlaceManipulator();
        virtual void OnCreate();
        virtual void OnStart(const InteractorModule::Interactor::InteractorParams* pParams);
        virtual void Update(float deltaT);
        virtual void OnCommandPressed(InteractorModule::InteractorInputManager::InteractorCommand cmd, float);
        virtual void OnCommandRepeated(InteractorModule::InteractorInputManager::InteractorCommand cmd, float);
        HutPlaceManipulator();
        void StartPlacement(const InteractorModule::HutPlaceManipulator::HutPlaceManipulatorParams* pParams);
        void TryPlacingCurrentObject();
        void CancelSession();

    private:
        InteractorModule::HutPlaceManipulator::HutPlaceManipulatorParams m_params;
    };
} // namespace InteractorModule

#endif
