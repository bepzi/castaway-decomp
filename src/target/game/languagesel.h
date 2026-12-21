#ifndef TARGET_GAME_LANGUAGESEL_H
#define TARGET_GAME_LANGUAGESEL_H

#include "target/game/wrapper/wrapper.h"
#include "common/engine/utility/qtimer.h"

class ERC;
class ERFont;
class ERQuickdata;
class MenuPane;

class LanguageSel : private Wrapper
{
public:
    LanguageSel()
        : Wrapper("")
        , m_pSimsUIData(NULL)
        , m_pUrbzUIData(NULL)
        , m_pFont(NULL)
        , m_pMenuPane(NULL)
        , m_iShowMenu(0)
        , m_bWaitingForShowMenu(false)
        , m_iCurrentItem(0)
        , m_bDone(false)
    {
    }
    virtual ~LanguageSel() { Shutdown(); }
    void Startup();
    void Shutdown();
    void Reset();
    virtual void Update();
    virtual void Draw(ERC* prc);
    bool IsDone() { return m_bDone; }

private:
    void SetupMenuPane();
    void MakeMenuSelection(int selValue);
    void MenuPaneShow();
    void MenuPaneHide();
    ERFont* GetFont() { return m_pFont; }
    bool IsMenuReady() { return !m_bWaitingForShowMenu; }

    ERQuickdata* m_pSimsUIData;
    ERQuickdata* m_pUrbzUIData;
    ERFont* m_pFont;
    MenuPane* m_pMenuPane;
    int m_iShowMenu;
    bool m_bWaitingForShowMenu;
    int m_iCurrentItem;
    int m_iDefaultItem;
    bool m_bDone;
    QTimer m_timeoutTimer;
};

#endif
