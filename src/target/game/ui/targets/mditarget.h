#ifndef TARGET_GAME_UI_TARGETS_MDITARGET_H
#define TARGET_GAME_UI_TARGETS_MDITARGET_H

#include "target/game/simulator/utility/bstring2.h"
#include "target/game/ui/core/uibase.h"
#include "common/engine/manager/e_shaderman.h"
#include "common/engine/resource/e_rshader.h"

class ERShader;
class UIDialog;

class MDITarget : public UIObjectBase
{
public:
#if defined(EA_PLATFORM_REVOLUTION)
    static const int kDialogX = 132;
    static const int kBoxWidth = 398;
#else
    static const int kDialogX = 97;
    static const int kBoxWidth = 468;
#endif
    static const int kFontSize = 12;
    static const int kFadeDurationMS = 250;
    static const int kMinTextReadTimeMS = 3600;
    static const int kMaxDisplayTimeMS = 14400;

    struct ModelessDialog;
    struct ModelessDialog
    {
        ~ModelessDialog()
        {
            if (m_pShader)
            {
                m_pShader->DelRef();
                m_pShader = NULL;
            }
            else if (m_shaderId)
            {
                _shaderman.DelRefAsync(m_shaderId, EResourceManager::ENABLE_CACHING);
                m_shaderId = 0;
            }

            if (m_pIconBackgroundShader)
            {
                m_pIconBackgroundShader->DelRef();
                m_pIconBackgroundShader = NULL;
            }
            else if (m_iconBackgroundShaderId)
            {
                _shaderman.DelRefAsync(m_iconBackgroundShaderId, EResourceManager::ENABLE_CACHING);
                m_iconBackgroundShaderId = 0;
            }
        }

        BString2 m_body;
        BString2 m_title;
        ERShader* m_pShader;
        unsigned int m_shaderId;
        ERShader* m_pIconBackgroundShader;
        unsigned int m_iconBackgroundShaderId;
        int m_timer;
        float m_textReadTimeFactor;
        MDITarget::ModelessDialog* m_pNext;
    };

    virtual ~MDITarget();
    virtual void SetVariable(const char* szCommand, const char*);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    MDITarget();
    void ShowModelessDialog();
    void HideModelessDialog();
    bool IsDuplicate(const UIDialog* pDialog);
    void SpawnModelessDialog(UIDialog* pDialog);
    void AddToList(MDITarget::ModelessDialog* dlg, bool front);
    int CountModelessDialogs();
    void DeleteAllModelessDialogs();
    void CleanupModelessDialogs();
    void SetupModelessDialog();

private:
    MDITarget::ModelessDialog* m_pHead;
    int m_count;
    int m_boxHeight;
    bool m_MDILoaded;
    bool m_MDIActive;
    bool m_tweenActive;
    bool m_displayState;
};

#endif
