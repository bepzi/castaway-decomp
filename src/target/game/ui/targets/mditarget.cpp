#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/targets/mditarget.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/ui/core/uireflow.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/aptstring.h"
#include "target/game/ui/core/uiqd.h"
#include "common/base/core/wcharutil.h"
#include "common/base/core/e_vec2.h"
#include "common/base/core/e_vec4.h"
#include "common/engine/core/e_engine.h"
#include "target/game/assets/shaders.h"

MDITarget::MDITarget()
{
    m_pHead = NULL;
    m_count = 0;
    m_MDILoaded = false;
    m_MDIActive = false;
    m_tweenActive = false;
    m_displayState = false;
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &MDITarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &MDITarget::SetVariable);
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &MDITarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &MDITarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);
    m_className = "MDITarget";
    UIObjectBaseInit();
    InstallUpdate(UIUpdateTable::eHighPriority);
    InstallGetVariableCommand("MDI_exists");
    InstallGetVariableCommand("MDI_swf_Type");
    InstallGetVariableCommand("MDI_swf_boxWidth");
    InstallGetVariableCommand("MDI_swf_boxHeight1");
    InstallGetVariableCommand("MDI_swf_boxHeight2");
    InstallGetVariableCommand("MDI_swf_boxHeight3");
    InstallSetVariableCommand("MDI_show_callback");
    InstallSetVariableCommand("MDI_hide_callback");
    InstallGetLocalizableCommand("MDI_title");
    InstallGetLocalizableCommand("MDI_body");
    Install2DObject("MDI_icon_shdr", kShader_empty, 0);
    Install2DObject("MDI_icon_bg_shdr", kShader_empty, 0);
    m_boxHeight = 0x80;
    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_ModelessDialog);
}

MDITarget::~MDITarget()
{
    DeleteAllModelessDialogs();
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_ModelessDialog);
    UIObjectBaseClean();
}

void MDITarget::SetVariable(const char* szCommand, const char*)
{
    if (strcmp("MDI_show_callback", szCommand) == 0)
    {
        m_tweenActive = false;
    }
    else if (strcmp("MDI_hide_callback", szCommand) == 0)
    {
        m_tweenActive = false;
        UIReflow reflow;
        reflow.ResetVisibility("MDI", false);
        m_MDIActive = false;
    }
}

char* MDITarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(0x20);
    retStr[0] = 0;
    if (strcmp("MDI_exists", szVar) == 0)
    {
        m_MDILoaded = true;
        strcpy(retStr, "loaded");
    }
    else if (UIObjectBase::varcmp("MDI_swf_Type", szVar))
    {
        Sprintf(retStr, "%i", 1);
    }
    else if (UIObjectBase::varcmp("MDI_swf_boxWidth", szVar))
    {
        Sprintf(retStr, "%i", 0x18e);
    }
    else if (UIObjectBase::varcmp("MDI_swf_boxHeight1", szVar))
    {
        Sprintf(retStr, "%i", m_boxHeight);
    }
    else if (UIObjectBase::varcmp("MDI_swf_boxHeight2", szVar))
    {
        Sprintf(retStr, "0");
    }
    else if (UIObjectBase::varcmp("MDI_swf_boxHeight3", szVar))
    {
        Sprintf(retStr, "0");
    }
    strlen(retStr);
    return retStr;
}

unsigned short* MDITarget::GetLocalizable(const char* szVar)
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(4096 * sizeof(*wideStr));
    wideStr[0] = 0;
    if (strcmp("MDI_body", szVar) == 0)
    {
        if (m_pHead)
        {
            ewcscpy(wideStr, m_pHead->m_body.c_str());
        }
    }
    else if (strcmp("MDI_title", szVar) == 0)
    {
        if (m_pHead)
        {
            ewcscpy(wideStr, m_pHead->m_title.c_str());
        }
    }
    ewcslen(wideStr);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    ewcslen(wideStr);
    unsigned short* outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

void MDITarget::Update()
{
    if (m_MDILoaded)
    {
        if (!m_tweenActive)
        {
            if (m_displayState && !m_MDIActive)
            {
                UIReflow reflow;
                reflow.OpenTweenBlock("MDI", 0xfa, 0, "MDI_show_callback");
                reflow.Tween_Alpha(0xff);
                reflow.SubmitTweenBlock();
                m_tweenActive = true;
                m_MDIActive = true;
            }
            else if (!m_displayState && m_MDIActive)
            {
                UIReflow reflow;
                reflow.OpenTweenBlock("MDI", 0xfa, 0, "MDI_hide_callback");
                reflow.Tween_Alpha(0);
                reflow.SubmitTweenBlock();
                m_tweenActive = true;
            }
        }
    }
    if (m_pHead)
    {
        if (!(_globals.m_pG2DTarget && _globals.m_pG2DTarget->IsG2DSpawned()))
        {
            if (m_displayState)
            {
                m_pHead->m_timer -= (int)(1000.0f * _dt);
                if (m_pHead->m_timer < 0)
                {
                    ModelessDialog* p = m_pHead;
                    m_pHead = p->m_pNext;
                    delete p;
                    if (m_pHead)
                    {
                        SetupModelessDialog();
                    }
                    else
                    {
                        HideModelessDialog();
                    }
                }
            }
            else
            {
                SetupModelessDialog();
                ShowModelessDialog();
            }
        }
    }
    else
    {
        HideModelessDialog();
    }
}

void MDITarget::ShowModelessDialog() { m_displayState = true; }

void MDITarget::HideModelessDialog() { m_displayState = false; }

bool MDITarget::IsDuplicate(const UIDialog* pDialog)
{
    bool rc = false;
    ModelessDialog* record = m_pHead;
    while (record && !rc)
    {
        if (record->m_body.compare(pDialog->body) == 0 && record->m_title.compare(pDialog->title) == 0)
        {
            rc = true;
        }
        record = record->m_pNext;
    }
    return rc;
}

void MDITarget::SpawnModelessDialog(UIDialog* pDialog)
{
    if (!IsDuplicate(pDialog))
    {
        ModelessDialog* record = new ModelessDialog;
        m_count++;
        record->m_body = pDialog->body;
        record->m_title = pDialog->title;
        record->m_pNext = NULL;
        record->m_pShader = pDialog->m_pIconShader;
        record->m_shaderId = pDialog->m_iconShaderId;
        record->m_pIconBackgroundShader = pDialog->m_pIconBackgroundShader;
        record->m_iconBackgroundShaderId = pDialog->m_iconBackgroundShaderId;
        if (record->m_pShader)
        {
            record->m_pShader->AddRef();
            record->m_shaderId = 0;
        }
        else if (record->m_shaderId)
        {
            record->m_pShader = (ERShader*)_shaderman.AddRefAsync(record->m_shaderId);
        }
        if (record->m_pIconBackgroundShader)
        {
            record->m_pIconBackgroundShader->AddRef();
            record->m_iconBackgroundShaderId = 0;
        }
        else if (record->m_iconBackgroundShaderId)
        {
            record->m_pIconBackgroundShader = (ERShader*)_shaderman.AddRefAsync(record->m_iconBackgroundShaderId);
        }
        if (pDialog->m_timeoutMS == -1)
        {
            record->m_timer = 1;
        }
        else
        {
            record->m_timer = 2;
        }
        if (pDialog->m_addToFront)
        {
            record->m_textReadTimeFactor = 0.2f;
        }
        else
        {
            record->m_textReadTimeFactor = 0.9f;
        }
        AddToList(record, pDialog->m_addToFront);
    }
}

void MDITarget::AddToList(MDITarget::ModelessDialog* dlg, bool front)
{
    if (front)
    {
        ModelessDialog* record = m_pHead;
        m_pHead = dlg;
        dlg->m_pNext = record;
        m_count = 1;
        while (record)
        {
            record = record->m_pNext;
            m_count++;
        }
    }
    else
    {
        ModelessDialog* record = m_pHead;
        m_count = 1;
        if (!record)
        {
            m_pHead = dlg;
            return;
        }
        m_count = 2;
        while (record->m_pNext)
        {
            record = record->m_pNext;
            m_count++;
        }
        record->m_pNext = dlg;
        dlg->m_pNext = NULL;
    }
}

int MDITarget::CountModelessDialogs() { return m_count; }

void MDITarget::DeleteAllModelessDialogs()
{
    while (m_pHead)
    {
        ModelessDialog* next = m_pHead->m_pNext;
        delete m_pHead;
        m_pHead = next;
    }
    m_count = 0;
}

void MDITarget::CleanupModelessDialogs() { DeleteAllModelessDialogs(); }

void MDITarget::SetupModelessDialog()
{
    EVec2 vIconBGBox(48.0f, 48.0f);
    EVec2 vIconBox(32.0f, 32.0f);
    if (m_pHead->m_pShader)
    {
        Install2DObject("MDI_icon_shdr", m_pHead->m_pShader, 0);
    }
    else if (m_pHead->m_shaderId)
    {
        Install2DObject("MDI_icon_shdr", m_pHead->m_shaderId, 0);
    }
    else
    {
        Install2DObject("MDI_icon_shdr", kShader_icon_info, 0);
    }
    if (m_pHead->m_pIconBackgroundShader)
    {
        Install2DObject("MDI_icon_bg_shdr", m_pHead->m_pIconBackgroundShader, 0);
    }
    else if (m_pHead->m_iconBackgroundShaderId)
    {
        Install2DObject("MDI_icon_bg_shdr", m_pHead->m_iconBackgroundShaderId, 0);
    }
    else
    {
        vIconBox = EVec2(48.0f, 48.0f);
        Install2DObject("MDI_icon_bg_shdr", kShader_empty, 0);
    }
    UIReflow r;
    r.OpenReflowBlock();
    r.Reflow_Id("MDI");
    r.Reflow_X(132);
    r.Reflow_Id("MDI_title");
    r.Reflow_FontSizeOverride(12);
    r.Reflow_Id("MDI_body");
    r.Reflow_FontSizeOverride(12);
    EVec2 vIconPos(8.0f + (59.0f - 0.5f * vIconBGBox.x), 67.0f);
    EVec2 vBodyBox(323.0f, 94.0f);
    EVec2 vBodyPos(59.0f, 24.0f);
    EVec2 vTitleBox(0.0f, 0.0f);
    EVec2 vTitlePos(vBodyPos);
    if (m_pHead->m_title.length() != 0)
    {
        vTitleBox.x = vBodyBox.x;
        vTitleBox.y = 22.0f;
        vBodyPos.y += 22.0f;
        vBodyBox.y -= 22.0f;
    }
    vTitlePos.x += 16.0f;
    vTitleBox.x -= 16.0f;
    vBodyPos.x += 16.0f;
    vBodyBox.x -= 16.0f;
    AptParagraph paragraph;
    EVec4 vColor(1.0f, 1.0f, 1.0f, 1.0f);
    EVec2 vTL(0.0f, 0.0f);
    paragraph.Build(vTL, vBodyBox, 12.0f, vColor, AptStringAlignment_Left, m_pHead->m_body.c_str());
    float backdropHeight = paragraph.GetParagraphHeight();
    float width = paragraph.GetPrintWidth();
    float dtime = width * backdropHeight;
    if (dtime < 3600.0f)
    {
        dtime = 3600.0f;
    }
    dtime *= m_pHead->m_textReadTimeFactor;
    if (m_pHead->m_timer > 2)
    {
        m_pHead->m_timer = 2;
    }
    m_pHead->m_timer = m_pHead->m_timer * (int)dtime;
    if (_globals.Cheats.m_debugSequenceLots)
    {
        m_pHead->m_timer = 500;
    }
    if (m_pHead->m_timer > 14400)
    {
        m_pHead->m_timer = 14400;
    }
    backdropHeight += vTitleBox.y;
    if (vIconBGBox.y > backdropHeight)
    {
        backdropHeight = vIconBGBox.y;
    }
    EVec2 vBackdropBox(398.0f, 16.0f + (24.0f + backdropHeight));
    vIconPos.y = (22.0f + 0.5f * vIconBGBox.y) - 8.0f;
    vBackdropBox.y -= 64.0f;
    unsigned int yMiddleHeight = vBackdropBox.y;
    yMiddleHeight += yMiddleHeight & 1;
    r.Reflow_Id("MDI_icon_shdr");
    r.Reflow_X((unsigned int)vIconPos.x);
    r.Reflow_Y((unsigned int)vIconPos.y);
    r.Reflow_W(vIconBox.x);
    r.Reflow_H(vIconBox.y);
    r.Reflow_Id("MDI_icon_bg_shdr");
    r.Reflow_X((unsigned int)vIconPos.x);
    r.Reflow_Y((unsigned int)vIconPos.y);
    r.Reflow_W(vIconBGBox.x);
    r.Reflow_H(vIconBGBox.y);
    r.Reflow_Id("MDI_title");
    r.Reflow_X((unsigned int)vTitlePos.x);
    r.Reflow_Y((unsigned int)vTitlePos.y);
    r.Reflow_W(vTitleBox.x);
    r.Reflow_Id("MDI_body");
    r.Reflow_X((unsigned int)vBodyPos.x);
    r.Reflow_Y((unsigned int)vBodyPos.y);
    r.Reflow_W((unsigned int)vBodyBox.x);
    m_boxHeight = (unsigned int)(2.0f + (float)(yMiddleHeight + 64));
    r.Reflow_Id("MDI");
    r.Reflow_Visibility(true);
    r.Reflow_Id("MDI_swf");
    r.Reflow_SwfAnimation("a0");
    r.SubmitReflowBlock();
}
