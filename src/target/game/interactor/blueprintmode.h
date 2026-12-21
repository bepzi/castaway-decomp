#ifndef TARGET_GAME_INTERACTOR_BLUEPRINTMODE_H
#define TARGET_GAME_INTERACTOR_BLUEPRINTMODE_H

#include "target/game/interactor/interactor.h"

class EVec3;

namespace InteractorModule
{
    class BlueprintInteractor : public InteractorModule::Interactor
    {
    public:
        BlueprintInteractor() { m_blueprintCURRefId = 0; }
        bool GetIsBlueprintModeEnabled() { return m_blueprintMode; }
        void EnterBlueprintMode(bool bReapply);
        void ExitBlueprintMode();
        void SetBlueprintModeInteractorChanging();
        void CheckAndReapplyBlueprintMode();
        static void BlueprintNotifyQuittingBuildbuy();

        static bool m_blueprintMode;
        static bool m_lastBlueprintMode;
        static bool m_blueprintModeChangeInteractor;
        static float m_lastTilt;
        static float m_lastMaxZoom;
        static unsigned int m_lastCamMode;
        static float m_lastZoom;
        static float m_lastRotAng;
        static EVec3 m_vUp;

    private:
        int m_blueprintCURRefId;
    };
} // namespace InteractorModule

#endif
