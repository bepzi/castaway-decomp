#include "common/engine/utility/e_debugmenu.h"
#include "common/base/core/e_math.h"
#include "common/base/core/e_vec2.h"
#include "common/base/core/e_vec3.h"
#include "common/base/stdio/ea_printf.h"
#include "common/engine/utility/interestfade.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/resource/e_rfont.h"
#include "common/engine/graphics/e_rc.h"

static const float kLineSpacingScale = 1.1f;

EDebugMenu _debugmenu;

EDebugMenuItem::EDebugMenuItem()
{
    m_pNext = NULL;
    m_pLast = NULL;
}

void EDebugMenu::RemoveAll()
{
    m_itemList.RemoveAll();
    m_cSel = 0;
    m_count = 0;
}

void EDebugMenu::Add(EDebugMenuItem& item)
{
    m_itemList.AddTail(&item);
    m_count++;
    m_maxWidthNeedsComputing = true;
}

static EVec3 _labelColor(0.7f, 1.0f, 0.4f);
static EVec3 _valueColor(1.0f, 1.0f, 0.5f);

void EDebugMenu::ComputeMaxWidth(ERFont* pFont)
{
    char szDescription[kMaxTextLength];
    char szText[kMaxTextLength];

    m_maxWidthNeedsComputing = false;
    m_maxWidth = 0.0f;
    for (EDebugMenuItem* pItem = m_itemList.Head(); pItem; pItem = m_itemList.Next(pItem))
    {
        pItem->GetDescription(szDescription, sizeof(szDescription));
        Sprintf(szText, "%s: ", szDescription);
        m_maxWidth = EMAX(m_maxWidth, pFont->GetStringSize(szText, NULL, true).x);
    }
}

void EDebugMenu::Draw(ERC* prc, ERFont* pFont, const EVec2& vPos, float fontSize)
{
    char szDescription[kMaxTextLength];
    char szText[kMaxTextLength];

    if (!m_enable)
    {
        return;
    }

    pFont->SetSize(fontSize, 1.0f, true);
    pFont->Select(prc);

    if (m_maxWidthNeedsComputing)
    {
        ComputeMaxWidth(pFont);
    }

    EVec2 vLabelPos = vPos;
    int index = 0;
    for (EDebugMenuItem* pItem = m_itemList.Head(); pItem; pItem = m_itemList.Next(pItem))
    {
        pItem->GetDescription(szDescription, sizeof(szDescription));
        Sprintf(szText, "%s:", szDescription);
        pFont->SetColor(EVec4(index == m_cSel ? _valueColor : _labelColor, 1.0f));
        pFont->Draw(prc, szText, vLabelPos, E_FAX_LEFT, E_FAY_TOP, NULL, NULL, E_MATTYPE_APPLYCHAR, NULL, true);

        pItem->GetValue(szText);
        pFont->SetColor(EVec4(_valueColor, 1.0f));
        pFont->Draw(prc, szText, EVec2(vLabelPos.x + m_maxWidth, vLabelPos.y), E_FAX_LEFT, E_FAY_TOP, NULL, NULL,
                    E_MATTYPE_APPLYCHAR, NULL, true);

        vLabelPos.y += pFont->GetLineSpacing(NULL, true) * kLineSpacingScale;
        index++;
    }
}

bool EDebugMenu::GetCmdPressed(EControllerManager* pManager, unsigned int nCommandId, unsigned int* pCtrlIdOut)
{
    return pManager->GetCmdResultAllCtrl(nCommandId, &EController::GetBtnPressedMask, &EController::GetBtnPressedMask,
                                         false, pCtrlIdOut, 0) ||
           pManager->GetCmdResultAllCtrl(nCommandId, &EController::GetBtnPressedMask, &EController::GetBtnPressedMask,
                                         false, pCtrlIdOut, 1) ||
           pManager->GetCmdResultAllCtrl(nCommandId, &EController::GetBtnPressedMask, &EController::GetBtnPressedMask,
                                         false, pCtrlIdOut, 2);
}

void EDebugMenu::SelectedItemInput(EDebugMenuItem* pItem, EDebugMenuButton button, float fAmount, char* pText)
{
    pItem->ButtonPress(button, fAmount);
    pItem->ButtonPress(button);
    pItem->GetValue(pText);
    pItem->GetDescription(pText, 0);
}
