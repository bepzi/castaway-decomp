#ifndef TARGET_GAME_UI_CORE_HELPDIALOG_H
#define TARGET_GAME_UI_CORE_HELPDIALOG_H

#include "target/game/ui/targets/g2dtarget.h"

class HelpDialogCallback;

class HelpDialog : public UIDialog
{
public:
    virtual ~HelpDialog();
    virtual void SelectionCallback(int selection);
    HelpDialog();
    void ResetConfigVariables();
    bool SpawnHelpDialog(const char* titleid,
                         const char* bodyid,
                         HelpDialogCallback* callBack,
                         bool useNewUIStrings,
                         const char* button_string_id);
    bool SpawnHelpDialog(const char* uidbHelpStringName,
                         HelpDialogCallback* callBack,
                         bool useNewUIStrings,
                         const char* button_string_id);

    bool m_useWarningIcon; // POTENTIAL RETAIL BUG: constructor leaves it unset
    bool m_enabled;
    HelpDialogCallback* m_callBack;
};

class HelpDialogCallback
{
public:
    virtual void onHelpDialogSelection(int) {}
};

class SimpleOkDialog : public UIDialog
{
public:
    virtual ~SimpleOkDialog() {}
    virtual void SelectionCallback(int selected);
    bool SpawnSimpleOkDialog(const unsigned short* titleText, const unsigned short* bodyText);

    bool m_enabled;
};

#endif
