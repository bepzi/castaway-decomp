#include "target/game/simulator/core/edithdialogprim.h"
#include "target/game/ui/core/callback.hpp"
#include "target/game/ui/targets/g2dtarget.h"
#include "common/engine/resource/e_rquickdata.h"
#include "target/game/simulator/core/xprimitives.h"
#include "target/game/simulator/utility/bstring2.h"
#include "target/game/simulator/utility/strset.h"
#include "common/base/core/e_locstring.h"
#include "common/base/core/e_vector.h"
#include "common/base/core/iconsoleunknown.h"
#include "common/engine/resource/e_rshader.h"
#include "common/engine/resource/qd_image.h"
#include "common/engine/manager/e_shaderman.h"
#include "target/game/gamedata.h"
#include "target/game/global.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/simulator/objectdata/ismartdatafactory.h"
#include "target/game/simulator/core/treesim.h"
#include "target/game/simulator/core/behavior.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/objectdata/resourceids.h"
#include "common/base/core/e_string2.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"

static const int kDefaultIconSize = 64;
static const int kThoughtBalloonTimeoutMS = 10000;

EdithDialogPrimitive::EdithDialogPrimitive()
{
    m_cbFtor = makeFunctor((CBFunctor1<int>*)NULL, *this, &EdithDialogPrimitive::SelectionCallback);
    m_cbFtorZeroInputs = makeFunctor((CBFunctor0*)NULL, *this, &UIDialog::ZeroInputCallback);
    m_cbFtorDialogClosed = makeFunctor((CBFunctor0*)NULL, *this, &UIDialog::DialogClosedCallback);
    m_dialogName = "EdithDialogPrimitive";
    m_DialogResult = 0;
}

EdithDialogPrimitive::~EdithDialogPrimitive() {}

void EdithDialogPrimitive::SelectionCallback(int sel)
{
    m_DialogResult = sel;
    if (sel == -1)
    {
        m_DialogResult = number_of_selections - 1;
    }
    cXObject::SetOverrideDialogReturnCode(kTrueComplete);
}

void EdithDialogPrimitive::AssignString(StringSet* strings,
                                        BString2& str,
                                        int id,
                                        const unsigned short* defaultStr,
                                        bool)
{
    if (id <= 0)
    {
        if (defaultStr)
        {
            str.assign(defaultStr);
        }
        else
        {
            str.assign((const unsigned short*)L"");
        }
    }
    else if (id == DialogParam::kStringNone)
    {
        str.assign((const unsigned short*)L"");
    }
    else
    {
        ELocString s;
        s = strings->GetLocString(id);
        if ((const unsigned short*)s && EString2::StrLenC16((const unsigned short*)s))
        {
            str.assign((const unsigned short*)s);
        }
        else if (defaultStr)
        {
            str.assign(defaultStr);
        }
    }
}

void EdithDialogPrimitive::ResetDialogParameters()
{
    body = BString2();
    title = BString2();
    selection0 = BString2();
    selection1 = BString2();
    selection2 = BString2();
    if (m_pIconShader)
    {
        m_pIconShader->DelRef();
        m_pIconShader = NULL;
    }
    if (m_pPictureShader)
    {
        m_pPictureShader->DelRef();
        m_pPictureShader = NULL;
    }
    if (m_pIconBackgroundShader)
    {
        m_pIconBackgroundShader->DelRef();
        m_pIconBackgroundShader = NULL;
    }
    m_iconHeight = 0;
    m_iconWidth = 0;
    m_timeoutMS = kNoTimeout;
}

bool EdithDialogPrimitive::SetDialog(StackElem* elem,
                                     const DialogParam* param,
                                     cXObject* pObject,
                                     bool bParseUseDefaultReplace)
{
    bool bResult;
    ObjSelector* textSel = NULL;
    unsigned int fileID;
    if (param->IsUsingSemiGlobalStrings())
    {
        fileID = elem ? elem->fBehavior->GetSemiGlobalNamespaceID() : -1;
    }
    else
    {
        fileID = elem ? elem->fBehavior->GetNamespaceID() : -1;
    }

    ConsoleAutoRefCount<StringSet> dialogStrings(NULL);
    GetSmartDataFactory().CreateObject(kIID_StringSet, fileID, dialogStrings.AsPPVoidParam());
    dialogStrings->LoadLocRes(fileID, kDialogStringsID);

    ResetDialogParameters();
    AssignString(dialogStrings, body, param->messageStr, NULL, true);
    if (!body.empty())
    {
        pObject->ParseUIString(body, elem, NULL, &textSel, bParseUseDefaultReplace);
    }

    AssignString(dialogStrings, title, param->titleStr, NULL, true);
    if (!title.empty())
    {
        pObject->ParseUIString(title, elem, NULL, &textSel, bParseUseDefaultReplace);
    }

    if (param->GetIconType() != kDialogIconUnknown1 && param->GetIconType() != kDialogIconNone)
    {
        short iconIndex = param->GetIconIndex();
        ERShader* pIconShader = NULL;
        short iconHeight = kDefaultIconSize;
        short iconWidth = kDefaultIconSize;

        if (param->GetIconType() == kDialogIconTable)
        {
            const ERQTable<DialogIconTable>* pDialogIconTable;
            _globals.m_pUrbzUiData->GetTable<DialogIconTable>("DialogIconTable", &pDialogIconTable);
            // POTENTIAL RETAIL BUG: off by one
            if (pDialogIconTable && iconIndex >= 0 && iconIndex <= pDialogIconTable->pData->icons.size())
            {
                const DialogIcon& dialogIcon = pDialogIconTable->pData->icons[iconIndex];
                pIconShader = _shaderman.AddRef(dialogIcon.iconShader, NULL, 0);
                iconHeight = dialogIcon.iconHeight;
                iconWidth = dialogIcon.iconWidth;
            }
        }
        else
        {
            ObjSelector* pSelector = NULL;
            if (iconIndex >= 0 && iconIndex < elem->fNumLocalVars)
            {
                short simulatorID = elem->GetLocals()[iconIndex];
                if (bParseUseDefaultReplace)
                {
                    simulatorID = 1;
                }

                if (param->GetIconType() == kDialogIconNeighbor)
                {
                    Neighbor* pIconNeighbor = GetNeighborhood()->FindNeighborByID(simulatorID);
                    if (pIconNeighbor)
                    {
                        pSelector = pIconNeighbor->GetSelector();
                    }
                    _shaderman.AddRefAsync(kShader_tile_pane_bevel00_fill);
                }
                else if (param->GetIconType() == kDialogIconObject)
                {
                    cXObject* pIconObject = GetObjectModule()->GetObjectFromID(simulatorID);
                    if (pIconObject)
                    {
                        pSelector = pIconObject->GetSelector();
                    }
                }
            }

            if (pSelector)
            {
                pSelector->GetThumbnail(&pIconShader);
            }
        }

        if (pIconShader)
        {
            m_pIconShader = pIconShader;
            m_iconHeight = iconHeight;
            m_iconWidth = iconWidth;
        }
    }

    switch (param->type)
    {
        case kDialogTypeMessage:
        case kDialogTypeOK:
        case kDialogTypeYesNo:
        {
            m_pPictureShader = m_pIconShader;
            m_pIconShader = NULL;

            if (param->type == kDialogTypeOK)
            {
                number_of_selections = 1;
            }
            else if (param->type == kDialogTypeYesNo)
            {
                number_of_selections = 2;
            }
            else
            {
                number_of_selections = 1;
                if (param->noStr != DialogParam::kStringNone)
                {
                    number_of_selections = 2;
                    if (param->cancelStr != DialogParam::kStringNone)
                    {
                        number_of_selections = 3;
                    }
                }
            }

            const char* pKey0 = "yes";
            const char* pKey1 = "no";
            const char* pKey2 = "cancel";
            if (number_of_selections == 1)
            {
                pKey0 = "ok";
            }

            AssignString(dialogStrings, selection0, param->yesStr, _globals.GetNewUIString(pKey0, NULL), true);
            pObject->ParseUIString(selection0, elem, NULL, &textSel, bParseUseDefaultReplace);

            if (number_of_selections >= 2)
            {
                AssignString(dialogStrings, selection1, param->noStr, _globals.GetNewUIString(pKey1, NULL), true);
                pObject->ParseUIString(selection1, elem, NULL, &textSel, bParseUseDefaultReplace);
            }
            else
            {
                selection1.erase();
            }

            if (number_of_selections >= 3)
            {
                AssignString(dialogStrings, selection2, param->cancelStr, _globals.GetNewUIString(pKey2, NULL), true);
                pObject->ParseUIString(selection2, elem, NULL, &textSel, bParseUseDefaultReplace);
            }
            else
            {
                selection2.erase();
            }

            preselected = kSelection0;
            positioning = 0;
            continueType = (number_of_selections <= 0);
            smallDialogFlag = 0;
            timeoutEnabled = 1;
            SpawnDialog();
            bResult = true;
            break;
        }

        case kDialogTypeModeless:
        case kDialogTypeModelessNoTimeout:
            AssignString(dialogStrings, selection0, param->yesStr, NULL, true);
            number_of_selections = 0;
            if (!selection0.empty())
            {
                pObject->ParseUIString(selection0, elem, NULL, &textSel, bParseUseDefaultReplace);
                number_of_selections = 1;
            }

            preselected = kSelection0;
            positioning = 0;
            continueType = (number_of_selections <= 0);
            smallDialogFlag = 0;
            if (param->type == kDialogTypeModelessNoTimeout)
            {
                m_timeoutMS = kNoTimeout;
            }

            if (_gd.m_pH2DTarget)
            {
                _gd.m_pH2DTarget->SpawnModelessDialog(this);
            }
            bResult = true;
            break;

        case kDialogTypeThoughtBalloon:
            AssignString(dialogStrings, selection0, param->yesStr, NULL, true);
            number_of_selections = 0;
            if (!selection0.empty())
            {
                pObject->ParseUIString(selection0, elem, NULL, &textSel, bParseUseDefaultReplace);
                number_of_selections = 1;
            }

            preselected = kSelection0;
            positioning = 0;
            continueType = (number_of_selections <= 0);
            smallDialogFlag = 0;
            m_timeoutMS = kThoughtBalloonTimeoutMS;

            if (_gd.m_pH2DTarget)
            {
                _gd.m_pH2DTarget->SpawnIntroThoughtBalloon(this);
            }
            bResult = true;
            break;

        default:
            number_of_selections = 0;
            title = (const unsigned short*)L"WARNING: DEPRECATED DIALOG";
            selection0 = (const unsigned short*)L"";
            selection1 = selection2 = selection0;
            preselected = kSelection0;
            positioning = 0;
            continueType = 1;
            smallDialogFlag = 0;

            if (_gd.m_pH2DTarget)
            {
                _gd.m_pH2DTarget->SpawnModelessDialog(this);
            }
            bResult = false;
            break;
    }

    ResetDialogParameters();
    return bResult;
}

bool EdithDialogPrimitive::DoPlanThoughtBalloon(int shaderID, int timeoutMS)
{
    ResetDialogParameters();
    if (timeoutMS == -1)
    {
        m_timeoutMS = kPlanBalloonTimeoutMS;
    }
    else
    {
        m_timeoutMS = timeoutMS;
    }

    preselected = kSelection0;
    positioning = 0;
    continueType = (number_of_selections <= 0);
    smallDialogFlag = 0;
    m_iconShaderId = shaderID;
    m_iconHeight = kDefaultIconSize;
    m_iconWidth = kDefaultIconSize;

    if (_gd.m_pH2DTarget)
    {
        _gd.m_pH2DTarget->SpawnIntroThoughtBalloon(this);
    }
    return true;
}
