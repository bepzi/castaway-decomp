#include "target/game/flashpimenu.h"
#include "target/game/simulator/core/objtestsim.h"
#include "target/game/ui/targets/actionmenu.h"
#include "target/game/simulator/core/interaction.h"
#include "target/game/simulator/qdata/objdefinition.h"
#include "global.h"
#include "gamedata.h"
#include "camera.h"
#include "target/game/ui/targets/hudtarget.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/interactor/interactormanager.h"
#include "target/game/interactor/directinteractor.h"
#include "target/game/interactor/rayinteractor.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/mtobject.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/core/tiles.h"
#include "target/game/simulator/core/findgoodlocationparams.h"
#include "target/game/ui/core/uiaudio.h"
#include "common/base/core/wcharutil.h"
#include "common/base/core/e_locstring.h"
#include "target/game/simulator/utility/bstring2.h"
#include "target/game/simulator/qdata/resdata.h"
#include "common/engine/resource/e_resource.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "common/base/core/e_debug.h"

FlashPiMenu::FlashPiMenu() : m_pGoHereOb(NULL), m_bExit(false) {}

FlashPiMenu::~FlashPiMenu() {}

void FlashPiMenu::Update() {}

bool FlashPiMenu::CreateMenuForGoHere(bool userRequestsGoHere)
{
    if (_globals._pSelectedSim == NULL)
    {
        return false;
    }
    CreateGoHereObjectForMenu();
    if (m_pGoHereOb != NULL)
    {
        InteractionList interactions;
        ObjTestSim testSim(_globals._pSelectedSim, m_pGoHereOb);
        testSim.AppendInteractionsForMenu(interactions, MAX_INTERACTIONS, true);
        if (interactions.size() != 0)
        {
            if (userRequestsGoHere)
            {
                ChooseAction(m_pGoHereOb, interactions.begin(), false);
                CleanupGoHereObject();
                return false;
            }
            CreateInteractionMenu(m_pGoHereOb, interactions);
        }
        return true;
    }
    return false;
}

void FlashPiMenu::SwitchToNextObject()
{
    InteractorModule::InteractorManager* interactorManager = InteractorModule::InteractorManager::GetSingleton();
    bool interactorInitialized = interactorManager->IsInitialized();
    if (interactorInitialized)
    {
        InteractorModule::DirectInteractor* dc_interactor =
            (InteractorModule::DirectInteractor*)interactorManager->GetPlayerInteractor(
                0, InteractorModule::DIRECT_INTERACTOR);
        if (dc_interactor)
        {
            dc_interactor->SetAdvanceRightISim(m_dcData.pFocusObject);
        }
    }
}

void FlashPiMenu::SwitchToPreviousObject()
{
    InteractorModule::InteractorManager* interactorManager = InteractorModule::InteractorManager::GetSingleton();
    bool interactorInitialized = interactorManager->IsInitialized();
    if (interactorInitialized)
    {
        InteractorModule::DirectInteractor* dc_interactor =
            (InteractorModule::DirectInteractor*)interactorManager->GetPlayerInteractor(
                0, InteractorModule::DIRECT_INTERACTOR);
        if (dc_interactor)
        {
            dc_interactor->SetAdvanceLeftISim(m_dcData.pFocusObject);
        }
    }
}

void FlashPiMenu::SwitchToExpandedMenu()
{
    InteractorModule::InteractorManager* interactorManager = InteractorModule::InteractorManager::GetSingleton();
    bool interactorInitialized = interactorManager->IsInitialized();
    if (interactorInitialized)
    {
        InteractorModule::DirectInteractor* dc_interactor =
            (InteractorModule::DirectInteractor*)interactorManager->GetPlayerInteractor(
                0, InteractorModule::DIRECT_INTERACTOR);
        if (dc_interactor)
        {
            dc_interactor->SetExpandedMenuISim(m_dcData.pFocusObject);
        }
    }
}

bool FlashPiMenu::DirectControlCreateObjectMenuFromObjList(TNodeList<ISimInstance*>& objlist,
                                                           bool bShortMenu,
                                                           bool bMoveOccured,
                                                           bool dcObjectChange)
{
    if (!_globals._pSelectedSim || objlist.IsEmpty())
    {
        return false;
    }
    m_dcData.bInDirectControl = true;
    NLIteratorPtrType* nli = objlist.Head();
    bool singleMenu = objlist.Head() == objlist.Tail();
    if (singleMenu || !m_dcData.pFocusObject || !m_dcData.bExpandedMenuLock)
    {
        ISimInstance* pIobject = TNodeList<ISimInstance*>::GetData(nli);
        cXObject* pObj = pIobject->GetXOb();
        if (pObj)
        {
            if (!bShortMenu && !bMoveOccured)
            {
                m_dcData.bExpandedMenuLock = true;
            }
            else
            {
                m_dcData.bExpandedMenuLock = false;
            }
            m_dcData.pFocusObject = pObj;
            m_dcData.bShortMenuEnable = bShortMenu;
            AddObjectInteractionsToMenu(pObj, singleMenu, bShortMenu);
        }
    }
    return _gd.m_pHUDTarget->ShowMenu(dcObjectChange);
}

bool FlashPiMenu::CreateObjectMenuFromObjList(TNodeList<ISimInstance*>& objlist)
{
    if (!_globals._pSelectedSim)
    {
        return false;
    }
    bool userRequestsGoHere = objlist.IsEmpty();
    bool singleMenu = false;
    if (objlist.Head() == objlist.Tail() && !objlist.IsEmpty())
    {
        singleMenu = true;
    }
    for (NLIteratorPtrType* nli = objlist.Head(); nli; nli = ENodeList::Next(nli))
    {
        ISimInstance* pIobject = TNodeList<ISimInstance*>::GetData(nli);
        cXObject* pObj = pIobject->GetXOb();
        if (pObj)
        {
            AddObjectInteractionsToMenu(pObj, singleMenu, false);
        }
    }
    if (!singleMenu)
    {
        if (!CreateMenuForGoHere(userRequestsGoHere))
        {
            return false;
        }
    }
    return _gd.m_pHUDTarget->ShowMenu(false);
}

void FlashPiMenu::AddObjectInteractionsToMenu(cXObject* pObj, bool singleMenu, bool shortMenu)
{
    InteractionList iList;
    CollectInteractionsForObject(pObj, iList, MAX_INTERACTIONS);
    int useCount = iList.size();
    if (useCount > 2)
    {
        BString2 uniqueStrings[2];
        int uniqueStringsIndex = 0;
        int uniqueFound = 0;
        InteractionList::iterator it = iList.begin();
        while (it != iList.end() && uniqueFound < 3)
        {
            Interaction* pAction = it;
            const BString2& name = pAction->GetName();
            int tagSeparator = name.find('/', 1);
            if (tagSeparator != -1)
            {
                BString2 tagString = name.substr(0, tagSeparator);
                switch (uniqueStringsIndex)
                {
                    case 0:
                        uniqueStrings[uniqueStringsIndex++] = tagString;
                        uniqueFound++;
                        break;
                    default:
                        if (!(uniqueStrings[0] == tagString) && !(uniqueStrings[1] == tagString))
                        {
                            if (uniqueStringsIndex == 1 && uniqueStrings[1] != tagString)
                            {
                                uniqueStrings[uniqueStringsIndex] = tagString;
                                uniqueStringsIndex++;
                            }
                            uniqueFound++;
                        }
                        break;
                }
            }
            else
            {
                uniqueFound++;
            }
            ++it;
        }
        useCount = uniqueFound;
    }
    if (shortMenu && useCount > 2)
    {
        iList.clear();
        CollectInteractionsForObject(pObj, iList, 1);
        _gd.m_pH2DTarget->m_pActionMenu->Set2LineMoreEnable(true);
    }
    else
    {
        _gd.m_pH2DTarget->m_pActionMenu->Set2LineMoreEnable(false);
        m_dcData.bShortMenuEnable = false;
    }
    if (iList.size() != 0)
    {
        ERShader* pShader = NULL;
        unsigned int shaderId = GetShaderForObject(pObj, &pShader);
        if (!singleMenu && !m_dcData.bInDirectControl)
        {
            BString2 name(GetObjectMenuName(pObj));
            _gd.m_pHUDTarget->AddMenu(pObj, name, shaderId, pShader);
        }
        if (pShader)
        {
            pShader->DelRef();
        }
        CreateInteractionMenu(pObj, iList);
        if (!singleMenu && !m_dcData.bInDirectControl)
        {
            _gd.m_pHUDTarget->CompleteMenu();
        }
    }
}

void ColorStringForFlash(BString2& text, Interaction::tColor color)
{
    if (color != Interaction::kColorNormal)
    {
        const char* pColorFormatString = "<COLOR_FF%02X%02X%02X>";
        char prefixBuffer[17];
        unsigned char interactionColors[4][3] = {
            { 0x1A, 0xAF, 0x2B }, { 0xF5, 0xF5, 0x00 }, { 0x91, 0x1A, 0x12 }, { 0x80, 0x80, 0x80 }
        };
        const unsigned char* pColors = interactionColors[color - 1];
        Sprintf(prefixBuffer, pColorFormatString, pColors[0], pColors[1], pColors[2]);
        int textLength = text.length();
        for (int i = 0; i < textLength; i++)
        {
            if (text.get_at(i) == 0x20)
            {
                text.replace(i, 1, '_', 1);
            }
        }
        BString2 newText;
        newText.assignDebug(prefixBuffer);
        newText.append(text);
        text = newText;
    }
}

bool ColorIsHigherPriority(Interaction::tColor a, Interaction::tColor b)
{
    if (a == b)
    {
        return false;
    }
    if (a == Interaction::kColorGray)
    {
        return true;
    }
    if (b == Interaction::kColorGray)
    {
        return false;
    }
    if (a == Interaction::kColorNormal)
    {
        return true;
    }
    if (b == Interaction::kColorNormal)
    {
        return false;
    }
    return a > b;
}

bool FlashPiMenu::CreateInteractionMenu(cXObject* pLeadObj, InteractionList& interactions)
{
    E_ASSERT(interactions.begin() != NULL);
    BString2 tag, currentTag, interactionText;
    ERShader* pShader;
    int shaderID = GetShaderForObject(pLeadObj, &pShader);
    InteractionList::iterator it = interactions.begin();
    while (it != interactions.end())
    {
        Interaction* pAction = it;
        const BString2& currentName = pAction->GetName();
        int currentTagEnd = currentName.find('/', 1);
        currentTag = currentName.substr(0, currentTagEnd);
        Interaction::tColor menuColor = pAction->GetTextColor();
        do
        {
            Interaction* pAction = it;
            Interaction::tColor interactionColor = pAction->GetTextColor();
            if (ColorIsHigherPriority(menuColor, interactionColor))
            {
                const BString2& name = pAction->GetName();
                int tagSeparator = name.find('/', 1);
                if (currentTagEnd == tagSeparator && ewcsncmp(currentTag.c_str(), name.c_str(), tagSeparator) == 0)
                {
                    menuColor = interactionColor;
                }
            }
            ++it;
        } while (it != interactions.end());
        BString2 menuTag(currentTag);
        ColorStringForFlash(menuTag, menuColor);
        if (currentTagEnd != -1)
        {
            _gd.m_pHUDTarget->AddMenu(pLeadObj, menuTag, shaderID, pShader);
        }
        it = interactions.begin();
        do
        {
            Interaction* pAction = it;
            const BString2& name = pAction->GetName();
            int tagSeparator = name.find('/', 1);
            int secondSeparator = name.find('/', tagSeparator + 1);
            BString2 firstTag;
            BString2 secondTag;
            if (secondSeparator != -1)
            {
                firstTag = name.substr(0, tagSeparator);
                secondTag = name.substr(tagSeparator, secondSeparator - tagSeparator);
            }
            if (menuTag == firstTag && tagSeparator != -1 && secondSeparator != -1)
            {
                BString2 combinedTag;
                combinedTag = firstTag;
                combinedTag += secondTag;
                ERShader* pItemShader = NULL;
                int shaderID = GetShaderForObject(pAction->GetIconObject(), &pItemShader);
                BString2 useName;
                useName = secondTag.substr(1, secondSeparator - tagSeparator - 1);
                _gd.m_pHUDTarget->AddMenu(pAction->GetIconObject(), useName, shaderID, pItemShader);
                if (pItemShader)
                {
                    pItemShader->DelRef();
                }
                it = interactions.begin();
                do
                {
                    Interaction* pAction = it;
                    const BString2& name = pAction->GetName();
                    int ttagSeparator = name.find('/', 1);
                    int tsecondSeparator = name.find('/', tagSeparator + 1);
                    if (ttagSeparator != -1 && tsecondSeparator != -1)
                    {
                        BString2 tfirstTag;
                        BString2 tsecondTag;
                        tfirstTag = name.substr(0, ttagSeparator);
                        tsecondTag = name.substr(ttagSeparator, tsecondSeparator - ttagSeparator);
                        if (tfirstTag == firstTag && tsecondTag == secondTag)
                        {
                            ERShader* pItemShader = NULL;
                            int shaderID = GetShaderForObject(pAction->GetIconObject(), &pItemShader);
                            interactionText = name.substr(tsecondSeparator + 1);
                            ColorStringForFlash(interactionText, pAction->GetTextColor());
                            _gd.m_pHUDTarget->AddMenuItem(pLeadObj, pAction, interactionText, shaderID, pItemShader, 0,
                                                          pAction->GetDisabled());
                            if (pItemShader)
                            {
                                pItemShader->DelRef();
                            }
                            InteractionList::iterator removeIt = it;
                            ++it;
                            interactions.remove(removeIt);
                        }
                        else
                        {
                            ++it;
                        }
                    }
                    else
                    {
                        ++it;
                    }
                } while (it != interactions.end());
                _gd.m_pHUDTarget->CompleteMenu();
                it = interactions.begin();
            }
            else if (currentTagEnd == tagSeparator &&
                     (currentTagEnd == -1 || ewcsncmp(currentTag.c_str(), name.c_str(), tagSeparator) == 0))
            {
                ERShader* pItemShader = NULL;
                int shaderID = GetShaderForObject(pAction->GetIconObject(), &pItemShader);
                if (currentTagEnd != -1)
                {
                    interactionText = name.substr(currentTagEnd + 1);
                }
                else
                {
                    interactionText = name;
                }
                ColorStringForFlash(interactionText, pAction->GetTextColor());
                _gd.m_pHUDTarget->AddMenuItem(pLeadObj, pAction, interactionText, shaderID, pItemShader, 0,
                                              pAction->GetDisabled());
                if (pItemShader)
                {
                    pItemShader->DelRef();
                }
                InteractionList::iterator removeIt = it;
                ++it;
                interactions.remove(removeIt);
            }
            else
            {
                ++it;
            }
        } while (it != interactions.end());
        if (currentTagEnd != -1)
        {
            _gd.m_pHUDTarget->CompleteMenu();
        }
        it = interactions.begin();
    }
    if (pShader)
    {
        pShader->DelRef();
    }
    return true;
}

void FlashPiMenu::CleanupGoHereObject()
{
    if (m_pGoHereOb != NULL)
    {
        bool found = false;
        cXObject* srch = GetObjectModule()->GetFirst();
        do
        {
            if (srch == m_pGoHereOb)
            {
                found = true;
            }
            srch = srch->GetNext();
        } while (srch != NULL && !found);
        if (found)
        {
            short id = m_pGoHereOb->GetID();
            m_pGoHereOb = NULL;
            GetObjectModule()->KillObject(id);
        }
    }
}

void FlashPiMenu::Die()
{
    if (m_bExit)
    {
        CleanupGoHereObject();
        _gd.GetPlayerCamera()->SetState(Panelstateman::LIVE_DEFAULT_STATE);
        m_bExit = false;
    }
}

void FlashPiMenu::CreateGoHereObjectForMenu()
{
    short objectID = 0;
    InteractorModule::Interactor* pInteractor =
        InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, InteractorModule::INVALID_TYPE);
    if (pInteractor)
    {
        ObjSelector* destSel = GetObjectFolder()->GetSelectorByGUID(kGUID_destination_gohereandshow);
        if (destSel)
        {
            objectID = GetObjectModule()->MakeNewOutOfWorldObject(destSel, NULL);
        }
        if (objectID != 0)
        {
            cXObject* mTarget = GetObjectModule()->GetObjectFromID(objectID);
            if (mTarget)
            {
                const EVec3* pvcurspos;
                if (InteractorModule::RayInteractor::m_SingletonRayInteractor)
                {
                    pvcurspos = &InteractorModule::RayInteractor::m_SingletonRayInteractor->GetCurrentIntersectPos();
                    if (pvcurspos->z == -1.0f)
                    {
                        return;
                    }
                }
                else
                {
                    pvcurspos = &pInteractor->GetPos();
                }
                if (pvcurspos)
                {
                    float fx = pvcurspos->y - _globals._global_house_offy;
                    float fy = pvcurspos->x - _globals._global_house_offx;
                    int xint = fx;
                    int yint = fy;
                    if (fx - (int)fx >= 0.5)
                    {
                        xint++;
                    }
                    if (fy - (int)fy >= 0.5)
                    {
                        yint++;
                    }
                    FTilePt fp(xint, yint);
                    FindGoodLocationParams fglp;
                    fglp.SetStartLocation(fp, 1);
                    fglp.SetStayInRoom(true);
                    fglp.SetPreferEmptyTiles(false);
                    if (!_globals._pSelectedSim->FindGoodLocation(fglp, &fp))
                    {
                        fp.CenterOnTile();
                    }
                    if (!mTarget->CanPlace(fp, 1, NULL, 0))
                    {
                        GetObjectModule()->KillObject(objectID);
                        m_pGoHereOb = NULL;
                        return;
                    }
                    mTarget->Place(fp, 1, NULL, 0);
                    m_pGoHereOb = mTarget;
                }
            }
        }
    }
}

bool FlashPiMenu::ChooseAction(cXObject* pObj, Interaction* pAction, bool calledFromMenu)
{
    m_dcData.Init();
    if (pObj == NULL)
    {
        m_bExit = true;
        Die();
        return true;
    }
    if (pAction == NULL)
    {
        return false;
    }
    ObjectModule* objMod = GetObjectModule();
    if (objMod == NULL)
    {
        return false;
    }
    cXObject* pStack = pAction->GetStackObject();
    cXObject* pPerson = pAction->GetPerson();
    bool bStackObjFound = false;
    bool bPersonFound = false;
    cXObject* srch = objMod->GetFirst();
    while (srch != NULL)
    {
        if (pPerson == pStack && srch == pStack)
        {
            bStackObjFound = true;
            bPersonFound = true;
        }
        else if (srch == pStack)
        {
            bStackObjFound = true;
        }
        else if (srch == pPerson)
        {
            bPersonFound = true;
        }
        if (bPersonFound && bStackObjFound)
        {
            break;
        }
        srch = srch->GetNext();
    }
    bool bAddedAction;
    if (bPersonFound && bStackObjFound)
    {
        InteractorModule::Interactor* pInteractor =
            InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, InteractorModule::INVALID_TYPE);
        if (pInteractor == NULL)
        {
            bAddedAction = false;
        }
        else
        {
            bAddedAction = pInteractor->ChooseAction(pAction);
        }
    }
    else
    {
        bAddedAction = false;
    }
    UIAUDIO::Instance()->PlaySound(bAddedAction ? kSample_ui_select : kSample_ui_out_of_bounds);
    if (bAddedAction && m_pGoHereOb == pObj)
    {
        m_pGoHereOb = NULL;
    }
    if (calledFromMenu)
    {
        m_bExit = true;
        Die();
    }
    return bAddedAction;
}

void FlashPiMenu::BackedOutOfMenu()
{
    m_dcData.Init();
    InteractorModule::Interactor* pInteractor =
        InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, InteractorModule::INVALID_TYPE);
    if (pInteractor)
    {
        pInteractor->ChooseAction(NULL);
    }
}

const unsigned short* GetObjectMenuName(cXObject* pObj)
{
    ObjSelector* pSelector = pObj->GetSelector();
    if (pSelector->GetIsPerson())
    {
        return pSelector->GetUserName().c_str();
    }
    const unsigned short* longstr = pObj->GetObjectCatalogShortName();
    return longstr;
}

int GetShaderForObject(cXObject* pStackOb, ERShader** ppShader)
{
    cXMTObject* mtobj;
    if (ppShader)
    {
        *ppShader = NULL;
    }
    unsigned int shaderId = 0;
    if (pStackOb == NULL)
    {
        return 0;
    }
    if (pStackOb && pStackOb->GetDef()->guid == kGUID_destination_gohereandshow)
    {
        shaderId = kShader_go_here;
    }
    else if (pStackOb->GetSelector()->GetIsPerson())
    {
        shaderId = 0;
        if (ppShader)
        {
            pStackOb->GetSelector()->GetThumbnail(ppShader);
            if (*ppShader)
            {
                shaderId = (*ppShader)->GetResId();
            }
        }
    }
    else if (pStackOb && pStackOb->IsMultiTile())
    {
        mtobj = pStackOb->GetMTObject()->GetFirstMultiTileObject();
        while (mtobj)
        {
            if (mtobj->GetDef()->pResData != NULL)
            {
                shaderId = mtobj->GetDef()->pResData->eorQueueShaderID;
                break;
            }
            mtobj = mtobj->GetNextMultiTileObject();
        }
    }
    else if (pStackOb && pStackOb->GetDef()->pResData != NULL)
    {
        shaderId = pStackOb->GetDef()->pResData->eorQueueShaderID;
    }
    return shaderId;
}
