#ifndef TARGET_GAME_WII_HOMEBUTTONMENU_H
#define TARGET_GAME_WII_HOMEBUTTONMENU_H

class PetsHomeButton;
#include "target/game/Wii/TRCWiiHomeButton.h"

class TRCHomeButton;

class PetsHomeButton
{
public:
    TRCHomeButton* GetTRCHomeButton() { return pHomeButton; }
    void Enable()
    {
        if (pHomeButton)
        {
            pHomeButton->EnableHomeMenu();
        }
    }
    void Disable(int x, int y)
    {
        if (pHomeButton)
        {
            pHomeButton->DisableHomeMenu(x, y);
        }
    }
    PetsHomeButton();
    ~PetsHomeButton();
    bool Init();
    void PostRenderRestoreStates();
    void UpdateDraw(bool bHomeButtonPressed);
    void PostFrameUpdate(bool bHomeButtonPressed);

private:
    TRCHomeButton* pHomeButton;
    bool m_bOldDPDState;
};

void PauseAllSounds(bool bPause);
void DrawBanIconToFB(unsigned char* pData, int dx, int dy, int w, int h, float alpha);
bool HomeButton_DiskEjectUpdate();
extern PetsHomeButton _wiiHomeButton;

#endif
