#include "common/engine/utility/e_debugmenu.h"
#include "common/base/core/e_vec3.h"
#include "common/engine/utility/interestfade.h"
#include "common/engine/manager/e_ctrlmanager.h"

bool EDebugMenu::GetCmdPressed(EControllerManager* pManager, unsigned int nCommandId, unsigned int* pCtrlIdOut)
{
    return pManager->GetCmdResultAllCtrl(nCommandId, &EController::GetBtnPressedMask, &EController::GetBtnPressedMask,
                                         false, pCtrlIdOut, 0) ||
           pManager->GetCmdResultAllCtrl(nCommandId, &EController::GetBtnPressedMask, &EController::GetBtnPressedMask,
                                         false, pCtrlIdOut, 1) ||
           pManager->GetCmdResultAllCtrl(nCommandId, &EController::GetBtnPressedMask, &EController::GetBtnPressedMask,
                                         false, pCtrlIdOut, 2);
}

void EDebugMenu::GetDefaultScales(float* pValues)
{
    pValues[0] = 1.0f;
    pValues[1] = 1.1f;
    pValues[2] = 0.5f;
    pValues[3] = -1.0f;
}

namespace ProfileMenu
{
    const char* GetReportFormat(int i)
    {
        if (i == 0)
        {
            return "Prof [%23.23s]:  last = %.4f   avg = %.4f   max = %.4f  count = %d\n";
        }
        return "";
    }
} // namespace ProfileMenu

namespace ProfileMenu
{
    bool s_enableProfiling = true;
}

namespace ProfileMenu
{
    const char* GetReportLabel(int i)
    {
        if (i == 0)
        {
            return "]:  last = ";
        }
        if (i == 1)
        {
            return "   avg = ";
        }
        return "  count = ";
    }
} // namespace ProfileMenu

EDebugMenu _debugmenu;
static EVec3 _labelColor(0.7f, 1.0f, 0.4f);
static EVec3 _valueColor(1.0f, 1.0f, 0.5f);

EDebugMenuItem::EDebugMenuItem()
{
    m_pNext = NULL;
    m_pLast = NULL;
}

void EDebugMenu::SelectedItemInput(EDebugMenuItem* pItem, EDebugMenuButton button, float fAmount, char* pText)
{
    pItem->ButtonPress(button, fAmount);
    pItem->ButtonPress(button);
    pItem->GetValue(pText);
    pItem->GetDescription(pText, 0);
}
