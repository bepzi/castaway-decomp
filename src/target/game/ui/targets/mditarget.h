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
