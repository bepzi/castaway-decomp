#include "target/game/ui/core/helpdialog.h"
#include "target/game/ui/core/callback.hpp"
#include "target/game/assets/shaders.h"

HelpDialog::HelpDialog()
{
    m_callBack = NULL;
    m_enabled = false;
}

void HelpDialog::ResetConfigVariables() { m_useWarningIcon = false; }

HelpDialog::~HelpDialog() {}

bool HelpDialog::SpawnHelpDialog(const char* titleid,
                                 const char* bodyid,
                                 HelpDialogCallback* callBack,
                                 bool useNewUIStrings,
                                 const char* button_string_id)
{
    if (m_enabled)
    {
        return false;
    }

    m_callBack = callBack;
    m_enabled = true;

    if (m_useWarningIcon)
    {
        m_iconWidth = 64;
        m_iconHeight = 64;
        m_iconShaderId = kShader_icon_warning;
    }
    else
    {
        m_iconHeight = m_iconWidth = 0;
    }

    if (useNewUIStrings)
    {
        title = (const unsigned short*)_globals.GetNewUIString(titleid, NULL);
    }
    else
    {
        title = (const unsigned short*)_globals.GetPDAString(titleid);
    }
    if (useNewUIStrings)
    {
        body = (const unsigned short*)_globals.GetNewUIString(bodyid, NULL);
    }
    else
    {
        body = (const unsigned short*)_globals.GetPDAString(bodyid);
    }

    if (!button_string_id)
    {
        selection0 = (const unsigned short*)_globals.GetNewUIString("close_help", NULL);
        useSelectButton = 1;
    }
    else
    {
        selection0 = (const unsigned short*)_globals.GetNewUIString(button_string_id, NULL);
        useSelectButton = 0;
    }

    selection1 = (const unsigned short*)L"";
    selection2 = (const unsigned short*)L"";
    number_of_selections = 1;
    preselected = kSelection0;
    smallDialogFlag = 1;
    continueType = 0;
    positioning = 3;
    timeoutEnabled = 1;

    m_cbFtor = makeFunctor((CBFunctor1<int>*)NULL, *this, &HelpDialog::SelectionCallback);
    m_cbFtorZeroInputs = makeFunctor((CBFunctor0*)NULL, *this, &UIDialog::ZeroInputCallback);
    m_cbFtorDialogClosed = makeFunctor((CBFunctor0*)NULL, *this, &UIDialog::DialogClosedCallback);
    m_dialogName = "Help Dialog";

    SpawnDialog();
    ResetConfigVariables();
    return true;
}

bool HelpDialog::SpawnHelpDialog(const char* uidbHelpStringName,
                                 HelpDialogCallback* callBack,
                                 bool useNewUIStrings,
                                 const char* button_string_id)
{
    char titleid[256];
    char bodyid[256];
    Sprintf(titleid, "%s_title", uidbHelpStringName);
    Sprintf(bodyid, "%s_body", uidbHelpStringName);
    return SpawnHelpDialog(titleid, bodyid, callBack, useNewUIStrings, button_string_id);
}

void HelpDialog::SelectionCallback(int selection)
{
    m_enabled = false;
    if (m_callBack)
    {
        m_callBack->onHelpDialogSelection(selection);
    }
}

bool SimpleOkDialog::SpawnSimpleOkDialog(const unsigned short* titleText, const unsigned short* bodyText)
{
    if (m_enabled)
    {
        return false;
    }

    m_enabled = true;
    title = titleText;
    body = bodyText;

    m_cbFtor = makeFunctor((CBFunctor1<int>*)NULL, *this, &SimpleOkDialog::SelectionCallback);
    m_cbFtorZeroInputs = makeFunctor((CBFunctor0*)NULL, *this, &UIDialog::ZeroInputCallback);
    m_cbFtorDialogClosed = makeFunctor((CBFunctor0*)NULL, *this, &UIDialog::DialogClosedCallback);
    m_dialogName = "Simple Ok Dialog";

    SpawnDialog();
    return true;
}

void SimpleOkDialog::SelectionCallback(int selected) { m_enabled = false; }
