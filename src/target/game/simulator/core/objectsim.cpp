#include <cctype>
#include "target/game/ui/targets/ingtarget.h"
#include "target/game/ui/targets/hudtarget.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/ui/targets/kfttarget.h"
#include "target/game/statemachine/loadingscreenstate.h"
#include "target/game/simulator/objectdata/behaviortree.h"
#include "target/game/simulator/core/edithdialogprim.h"
#include "common/base/core/e_array.h"
#include "common/base/core/e_bound3.h"
#include "common/engine/resource/e_rmodel.h"
#include "target/game/simulator/core/soundinfo.h"
#include "target/game/simulator/core/queue.h"
#include "target/game/simulator/core/treetab.h"
#include "target/game/simulator/core/persondata.h"
#include "target/game/ui/targets/nv5target.h"
#include "target/game/simulator/core/syncaudio.h"
#include "target/game/simulator/objectdata/floatconstantsimpl.h"
#include "common/base/core/e_mutex.h"
#include "target/game/simulator/core/object.h"
#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "target/game/simulator/utility/stringbuffer.h"
#include "target/game/simulator/core/object_enums.h"
#include "target/game/wstringutil.h"
#include "objtestsim.h"
#include "ingredientmanager.h"
#include "target/game/interactor/interactormanager.h"
#include "target/game/interactor/directinteractor.h"
#include <common/Eastl/1.03.00/include/EASTL/sort.h>
#include "target/game/hoodmanager.h"
#include "target/game/statemachine/statemachineflow.h"
#include "xprimparam.h"
#include "target/game/iobject.h"
#include "target/game/cameramanager.h"
#include "target/game/camera.h"
#include "killsoundsparam.h"
#include "target/game/ifloor.h"
#include "expressionparam.h"
#include "inventory.h"
#include "clothingitem.h"
#include "planmanager.h"
#include "neighbor.h"
#include "family.h"
#include "person.h"
#include "tiles.h"
#include "common/engine/resource/housedata.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/eroom.h"
#include "target/game/sequencemgr.h"
#include "common/base/e_standard_macros.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/simulator/utility/strset.h"
#include "target/game/simulator/objectdata/resourceids.h"
#include <limits.h>
#include "target/game/ui/targets/kbxtarget.h"
#include "target/game/simulator/utility/coordconversions.h"
#include "common/base/core/e_debug.h"
#include "target/game/cas/casmediator.h"
#include "target/game/simulator/core/bomb.h"
#include "target/game/simulator/core/skilllookup.h"
#include "target/game/simulator/core/objectsim.h"

inline void get_food_replacement_string(short foodid, short, BString2& out);

static const int kNumDefinitionFields = sizeof(ObjDefinition) / sizeof(signed short);

short tempDataPrim;
short cXObject::overrideDialogReturnCode = kGlobalEngaged;
static float* sCurMotiveTabToSort;

#define TREE_ERROR(n)  \
    g_bTreeAssert = 1; \
    fError = n;        \
    Error(n);
#define TREE_ERROR_IF(cond, n) \
    do                         \
    {                          \
        if (cond)              \
        {                      \
            TREE_ERROR(n)      \
            return kError;     \
        }                      \
    } while (0)

bool TryFindSafeLocForSim(cXObject* newObj, FTilePt& loc, int level, cXObject* pTop, int slotNum)
{
    cFixedWorld* pWorld = GetFixedWorld();
    CTilePt dirs[kTileDirectionCount];
    dirs[0] = CTilePt(loc, 1) + CTilePt::sDirections[0];
    dirs[1] = CTilePt(loc, 1) + CTilePt::sDirections[1];
    dirs[2] = CTilePt(loc, 1) + CTilePt::sDirections[2];
    dirs[3] = CTilePt(loc, 1) + CTilePt::sDirections[3];
    dirs[4] = CTilePt(loc, 1) + CTilePt::sDirections[4];
    dirs[5] = CTilePt(loc, 1) + CTilePt::sDirections[5];
    dirs[6] = CTilePt(loc, 1) + CTilePt::sDirections[6];
    dirs[7] = CTilePt(loc, 1) + CTilePt::sDirections[7];
    for (int i = 0; i < kTileDirectionCount; i++)
    {
        CTilePt testDir = dirs[i] + CTilePt::sDirections[i];
        if (!pWorld->OutOfBounds(testDir))
        {
            FTilePt newLoc(dirs[i].mX, dirs[i].mY);
            if (newObj->CanPlace(newLoc, level, pTop, slotNum))
            {
                loc = newLoc;
                return true;
            }
        }
    }
    return false;
}

bool cXObject::AllowIdleOptimization()
{
    bool bSpriteSlotActive = false;
    for (SpriteSlot* i = fSpriteSlots.begin(); i != fSpriteSlots.end(); ++i)
    {
        if (i->IsActive())
        {
            bSpriteSlotActive = true;
            break;
        }
    }
    if (GetType() == kObjTypePerson || fData[kObjDataLockoutCount] != 0 || bSpriteSlotActive)
    {
        return false;
    }
    return true;
}

NodeAction cXObject::HandleBreakpoint(StackElem* elem, BehaviorNode* p1) { return TreeSim::HandleBreakpoint(elem, p1); }

TreeReturnCode cXObject::TryUserEvent(StackElem* elem, XPrimParam* param)
{
    if (elem->fPrimState == 0)
    {
        elem->fPrimState = 1;
        return kEngaged;
    }
    else if (elem->fPrimState == 1)
    {
        elem->fPrimState = 2;
        cXObject* obj = GetObjectFromID(elem->fObjectID);
        TREE_ERROR_IF(obj == NULL, kTreeErrorUnknown23);
        signed short timeout;
        if (InterpValue(param->userEvent.GetTimoutUsesLocal() ? kOwnerLocal : kOwnerLiteral, param->userEvent.timeout,
                        NULL, NULL, &timeout, NULL) == kError)
        {
            return kError;
        }
        BString2 message;
        if (param->userEvent.strIndex)
        {
            AUTOPTR<StringSet> messageStrs;
            messageStrs.CreateInstance();
            unsigned int fileID = elem->fBehavior->GetResFileID(elem->GetTreeID());
            if (fileID != -1)
            {
                messageStrs->LoadLocRes(fileID, kMessageStringsID);
                ELocString mstr = messageStrs->GetLocString(param->userEvent.strIndex);
                if ((const unsigned short*)mstr)
                {
                    message.assign(mstr);
                }
            }
        }
        if (message.length() != 0)
        {
            ParseUIString(message, elem, NULL, NULL, false);
        }
        E_ASSERT(param->userEvent.GetTurnOn());
        E_ASSERT(param->userEvent.GetLiveAction());
        E_ASSERT(param->userEvent.GetShowIfObjectVisible());
        E_ASSERT(param->userEvent.GetJustCenter());
        return kEngaged;
    }
    return kTrueComplete;
}

TreeReturnCode cXObject::TryTestObjectType(StackElem* elem, XPrimParam* param)
{
    int guid = param->testObjectType.guid;
    signed short id;
    if (InterpValue(param->testObjectType.idOwner, param->testObjectType.idData, NULL, NULL, &id, NULL) == kError)
    {
        return kError;
    }
    cXObject* obj = GetObjectFromID(id);
    TREE_ERROR_IF(obj == NULL, kTreeErrorUnknown23);
    ObjSelector* sel = obj->GetSelector();
    if (sel)
    {
        if (param->testObjectType.flags & TestObjectTypeParam::kMatchGUID)
        {
            int stitchguid = fTemp[1];
            stitchguid <<= 16;
            stitchguid |= fTemp[2] & 0xFFFF;
            if (stitchguid == sel->GetGUID())
            {
                return kTrueComplete;
            }
        }
        else if (param->testObjectType.flags & TestObjectTypeParam::kMatchSemiGlobal)
        {
            ObjSelector* matchSel = GetObjectFolder()->GetSelectorByGUID(guid);
            if (matchSel)
            {
                if (sel->GetSemiNamespaceID() == matchSel->GetSemiNamespaceID())
                {
                    return kTrueComplete;
                }
            }
        }
        else if (param->testObjectType.flags & TestObjectTypeParam::kReturnGUID)
        {
            fTemp[2] = guid;
            fTemp[1] = guid >> 16;
            return kTrueComplete;
        }
        else
        {
            if (guid == sel->GetGUID())
            {
                return kTrueComplete;
            }
            if (guid == sel->GetMasterSelector()->GetGUID())
            {
                return kTrueComplete;
            }
        }
    }
    return kFalseComplete;
}

TreeReturnCode cXObject::TryIsPersonInArea(StackElem* elem, XPrimParam* param)
{
    cXPerson* person;
    TreeReturnCode result = kFalseComplete;
    unsigned short searchDist = fTemp[0];
    signed short originID;
    if (searchDist == 0)
    {
        searchDist = 0x1c;
    }
    if (InterpValue(param->isPersonInArea.targetOwner, param->isPersonInArea.targetData, NULL, NULL, &originID, NULL) ==
        kError)
    {
        return kError;
    }
    cXObject* originObject = GetObjectModule()->GetObjectFromID(originID);
    if (originObject == NULL)
    {
        return kError;
    }
    if (originObject->GetType() != kObjTypePortal)
    {
        return kFalseComplete;
    }
    EVec2 originFacing;
    EVec2 originToTarget;
    unsigned char calculatedOrientation = 0;
    unsigned short id = 0;
    while (true)
    {
        person = GetObjectModule()->GetNextPerson(id);
        if (person)
        {
            id = person->GetID();
        }
        else
        {
            person = NULL;
            break;
        }
        if (person->IsGhost())
        {
            person = NULL;
            break;
        }
        switch (param->isPersonInArea.targetType)
        {
            case kAreaTargetAnyPerson:
                break;
            case kAreaTargetNotPrimarySim:
                if (person->IsPrimarySim(0))
                {
                    person = NULL;
                }
                break;
            case kAreaTargetPrimarySim:
                if (!person->IsPrimarySim(0))
                {
                    person = NULL;
                }
                break;
            case kAreaTargetUnknown3:
            {
                int player = -1;
                if (person == _globals._pSelectedSim)
                {
                    player = 0;
                }
                if (player == 0)
                {
                    InteractorModule::InteractorManager* interactorManager =
                        InteractorModule::InteractorManager::GetSingleton();
                    InteractorModule::DirectInteractor* dc_interactor =
                        (InteractorModule::DirectInteractor*)interactorManager->GetPlayerInteractor(
                            player, InteractorModule::DIRECT_INTERACTOR);
                    if (dc_interactor == NULL)
                    {
                        person = NULL;
                    }
                    else if (dc_interactor->IsAutonomous())
                    {
                        person = NULL;
                    }
                }
                else
                {
                    person = NULL;
                }
                break;
            }
            default:
                break;
        }
        if (person)
        {
            EVec2 doorCenter;
            signed short room1 = 0;
            signed short room2 = 0;
            if (calculatedOrientation == 0)
            {
                cXPortal* portal = originObject->GetPortal();
                if (portal == NULL)
                {
                    return kFalseComplete;
                }
                cXObject* pOtherSide = portal->GetOtherSide();
                if (pOtherSide == NULL)
                {
                    return kFalseComplete;
                }
                doorCenter.x = (originObject->GetLocation().x.whole + pOtherSide->GetLocation().x.whole) >> 1;
                doorCenter.y = (originObject->GetLocation().y.whole + pOtherSide->GetLocation().y.whole) >> 1;
                room1 = portal->GetRoom();
                room2 = pOtherSide->GetRoom();
            }
            if (room1 != person->GetRoom() && room2 != person->GetRoom())
            {
                person = NULL;
            }
            else
            {
                originToTarget.x = person->GetLocation().x.whole - doorCenter.x;
                originToTarget.y = person->GetLocation().y.whole - doorCenter.y;
                float distance = originToTarget.Mag();
                if (distance > searchDist)
                {
                    person = NULL;
                }
                else
                {
                    if (distance < GetPersonWidth())
                    {
                        return kTrueComplete;
                    }
                    if (calculatedOrientation == 0)
                    {
                        FTilePt facingVector(originObject->GetData(kObjDataDirection));
                        calculatedOrientation = 1;
                        originFacing.x = facingVector.x.whole;
                        originFacing.x *= 0.0625f;
                        originFacing.y = facingVector.y.whole;
                        originFacing.y *= 0.0625f;
                    }
                    float dotProduct =
                        (originToTarget.x * originFacing.x + originToTarget.y * originFacing.y) / distance;
                    if (dotProduct < 0.866f && dotProduct > -0.866f)
                    {
                        person = NULL;
                    }
                    else if (person)
                    {
                        float facingDir = person->GetSAnimator()->GetRealDir();
                        facingDir += HALF_PI;
                        EVec2 facingVec(sinf(facingDir), cosf(facingDir));
                        float dotProduct2 = facingVec.x * -originToTarget.x + facingVec.y * -originToTarget.y;
                        dotProduct2 /= distance;
                        if (dotProduct2 < 0.866f)
                        {
                            person = NULL;
                        }
                    }
                }
            }
        }
        if (person)
        {
            break;
        }
    }
    if (person)
    {
        result = kTrueComplete;
    }
    return result;
}

TreeReturnCode cXObject::TryFindGoodLocation(StackElem* elem,
                                             XPrimParam* param,
                                             TFGL_ACTIONS* action,
                                             FTilePt* pStart,
                                             int* pLevel,
                                             short* relID)
{
    cXObject* obj = GetObjectFromID(elem->fObjectID);
    TREE_ERROR_IF(obj == NULL, kTreeErrorBadStackObject);
    PlacementSpec::sLookingForRoof = false;
    if (obj->GetMTObject())
    {
        obj->GetMTObject()->AssignOffsets();
    }
    FTilePt start(1, 1);
    int level = 1;
    cXObject* relObj = NULL;
    *relID = elem->fObjectID;
    *action = TFGL_DONT_PLACE;
    if (param->findGoodLocation.GetStartAtRelObj())
    {
        int local = param->findGoodLocation.relObjLocal;
        TREE_ERROR_IF(local < 0 || local >= elem->fNumLocalVars, kTreeErrorBadLocal);
        *relID = elem->GetLocals()[local];
        relObj = GetObjectFromID(*relID);
        TREE_ERROR_IF(relObj == NULL, kTreeErrorUnknown23);
        start = relObj->GetLocation();
        level = relObj->GetLevel();
    }
    int sc = param->findGoodLocation.specialCondition;
    if (param->findGoodLocation.specialCondition == 2)
    {
        if (relObj == NULL)
        {
            relObj = this;
        }
        start = relObj->GetLocation();
        int smokeDir = (relObj->GetData(kObjDataDirection) + 5) % kTileDirectionCount;
        int dirDelta = (smokeDir - obj->GetData(kObjDataDirection) + kTileDirectionCount) % kTileDirectionCount;
        obj->Turn(dirDelta / 2);
        if (smokeDir != obj->GetData(kObjDataDirection))
        {
            TREE_ERROR(kTreeErrorUnknown82) return kError;
        }
        if (obj->CanPlace(start, relObj->GetLevel(), NULL, 0))
        {
            obj->Place(start, relObj->GetLevel(), NULL, 0);
            obj->ForceLocation();
            *action = TFGL_SMOKE;
            *pStart = start;
            *pLevel = relObj->GetLevel();
            return kTrueComplete;
        }
        return kFalseComplete;
    }
    else if (sc == 1)
    {
        if (obj->IsMultiTile())
        {
            cXMTObject* mtObj = obj->GetMTObject();
            if (mtObj && mtObj->IsDynamic())
            {
                mtObj->RemoveFromDynamic();
            }
        }
        obj->Pickup();
        *action = TFGL_OUT_OF_WORLD;
        *pStart = start;
        *pLevel = level;
        cXPerson* person = obj->GetPerson();
        if (person)
        {
            SpriteSlot* slot = &fSpriteSlots[0];
            if (slot)
            {
                slot->Deactivate();
            }
            if (person == _globals._pSelectedSim)
            {
                _gd.m_pHUDTarget->CloseMenu(false);
            }
        }
        return kTrueComplete;
    }
    else if (sc == 3 || sc == 4L)
    {
        TREE_ERROR_IF(relObj == NULL, kTreeErrorNoRelativeObject);
        int directionToSelect = relObj->GetData(kObjDataDirection);
        if (sc == 4)
        {
            directionToSelect += 2;
            directionToSelect %= kTileDirectionCount;
        }
        TREE_ERROR_IF(directionToSelect < -1 || directionToSelect > kTileDirectionNorthWest, kTreeErrorBadDirection);
        TREE_ERROR_IF(directionToSelect != -1 && directionToSelect % 2 != 0, kTreeErrorBadDirection);
        FindGoodLocationParams fglp;
        fglp.SetStartLocation(start, level);
        fglp.SetPreferEmptyTiles(param->findGoodLocation.GetPreferEmptyTiles());
        fglp.SetEditableTilesOnly(param->findGoodLocation.GetEditableTilesOnly());
        fglp.SetStayInRoom(true);
        fglp.SetDirectionVector(directionToSelect);
        fglp.SetPreferUnderRoof(param->findGoodLocation.GetPreferUnderRoof());
        PlacementSpec::sLookingForRoof = param->findGoodLocation.GetPreferUnderRoof();
        if (obj->FindGoodLocation(fglp, &start))
        {
            if (obj->CanPlace(start, level, NULL, 0))
            {
                obj->Place(start, level, NULL, 0);
                if (param->findGoodLocation.GetOrientationInTemp0())
                {
                    short dir = fTemp[0];
                    if (!obj->GetPerson())
                    {
                        dir &= ~1;
                    }
                    obj->SetData(kObjDataDirection, dir);
                    if (obj->GetPerson())
                    {
                        obj->GetPerson()->GetSAnimator()->setAnimationDirectionToPersonDirection();
                    }
                }
                obj->ForceLocation();
                *action = TFGL_NO_FORCE;
                *pStart = start;
                *pLevel = level;
                PlacementSpec::sLookingForRoof = false;
                return kTrueComplete;
            }
        }
        PlacementSpec::sLookingForRoof = false;
        return kFalseComplete;
    }
    else if (sc == 5)
    {
        TREE_ERROR_IF(relObj == NULL, kTreeErrorNoRelativeObject);
        short otherObjectDirection = relObj->GetData(kObjDataDirection) % kTileDirectionCount;
        short directionDelta =
            (otherObjectDirection - obj->GetData(kObjDataDirection) + kTileDirectionCount) % kTileDirectionCount;
        if (directionDelta > 0)
        {
            E_ASSERT(obj->GetPerson());
            obj->Turn(directionDelta / 2);
        }
        cXObject* pRelativeObjectLeader = relObj->GetInteractionLeader();
        cXObject* pStackObjectLeader = obj->GetInteractionLeader();
        TREE_ERROR_IF(pRelativeObjectLeader == NULL, kTreeErrorNoRelativeObject);
        TREE_ERROR_IF(pStackObjectLeader == NULL, kTreeErrorBadStackObject);
        level = pRelativeObjectLeader->GetLevel();
        int relativeX = 0;
        int relativeY = 0;
        int objectX = 0;
        int objectY = 0;
        pRelativeObjectLeader->GetSelector()->GetDefinition()->GetMultiTileOffsets(&relativeX, &relativeY);
        pStackObjectLeader->GetSelector()->GetDefinition()->GetMultiTileOffsets(&objectX, &objectY);
        pRelativeObjectLeader->GetLocation(&start);
        int deltaX = (objectX - relativeX) * 16;
        int deltaY = (objectY - relativeY) * 16;
        CardinalRotateCoords<int>(directionDelta, deltaX, deltaY);
        start.x.whole += deltaX;
        start.y.whole += deltaY;
        if (obj->CanPlace(start, level, NULL, 0))
        {
            obj->Place(start, level, NULL, 0);
            if (param->findGoodLocation.GetOrientationInTemp0())
            {
                short dir = fTemp[0];
                if (!obj->GetPerson())
                {
                    dir &= ~1;
                }
                obj->SetData(kObjDataDirection, dir);
                if (obj->GetPerson())
                {
                    obj->GetPerson()->GetSAnimator()->setAnimationDirectionToPersonDirection();
                }
            }
            obj->ForceLocation();
            *action = TFGL_OVERLAPPING;
            *pStart = start;
            *pLevel = level;
            PlacementSpec::sLookingForRoof = false;
            return kTrueComplete;
        }
        PlacementSpec::sLookingForRoof = false;
        return kFalseComplete;
    }
    else if (sc == 6)
    {
        int timesToTry = 10;
        cFixedWorld* world = GetFixedWorld();
        ObjectModule* module = GetObjectModule();
        do
        {
            timesToTry--;
            CTilePt randTile;
            randTile.SetX(SRand(GetFixedWorld()->GetXSize()));
            randTile.SetY(SRand(GetFixedWorld()->GetYSize()));
            start = randTile.ToFTilePt();
            if (param->findGoodLocation.GetEditableTilesOnly())
            {
                if (world->GetFlags(randTile) & kTileFlagNotEditable)
                {
                    continue;
                }
            }
            if (param->findGoodLocation.GetPreferEmptyTiles())
            {
                if (module->GetTileObjectID(randTile))
                {
                    continue;
                }
            }
            if (obj->CanPlace(start, level, NULL, 0))
            {
                obj->Place(start, level, NULL, 0);
                if (param->findGoodLocation.GetOrientationInTemp0())
                {
                    short dir = fTemp[0];
                    if (!obj->GetPerson())
                    {
                        dir &= ~1;
                    }
                    obj->SetData(kObjDataDirection, dir);
                    if (obj->GetPerson())
                    {
                        obj->GetPerson()->GetSAnimator()->setAnimationDirectionToPersonDirection();
                    }
                }
                obj->ForceLocation();
                *action = TFGL_NO_FORCE;
                *pStart = start;
                *pLevel = level;
                PlacementSpec::sLookingForRoof = false;
                return kTrueComplete;
            }
        } while (timesToTry > 0);
        PlacementSpec::sLookingForRoof = false;
        return kFalseComplete;
    }
    else if (sc == 7)
    {
        TREE_ERROR_IF(relObj == NULL, kTreeErrorNoRelativeObject);
        int directionToSelect = fTemp[1];
        directionToSelect %= kTileDirectionCount;
        TREE_ERROR_IF(directionToSelect < -1 || directionToSelect > kTileDirectionNorthWest, kTreeErrorBadDirection);
        TREE_ERROR_IF(directionToSelect % 2 != 0, kTreeErrorBadDirection);
        FindGoodLocationParams fglp;
        fglp.SetStartLocation(start, level);
        fglp.SetPreferEmptyTiles(param->findGoodLocation.GetPreferEmptyTiles());
        fglp.SetEditableTilesOnly(param->findGoodLocation.GetEditableTilesOnly());
        fglp.SetStayInRoom(true);
        fglp.SetDirectionVector(directionToSelect);
        fglp.SetPreferUnderRoof(param->findGoodLocation.GetPreferUnderRoof());
        PlacementSpec::sLookingForRoof = param->findGoodLocation.GetPreferUnderRoof();
        if (obj->FindGoodLocation(fglp, &start))
        {
            if (obj->CanPlace(start, level, NULL, 0))
            {
                obj->Place(start, level, NULL, 0);
                if (param->findGoodLocation.GetOrientationInTemp0())
                {
                    short dir = fTemp[0];
                    if (!obj->GetPerson())
                    {
                        dir &= ~1;
                    }
                    obj->SetData(kObjDataDirection, dir);
                    if (obj->GetPerson())
                    {
                        obj->GetPerson()->GetSAnimator()->setAnimationDirectionToPersonDirection();
                    }
                }
                obj->ForceLocation();
                *action = TFGL_NO_FORCE;
                *pStart = start;
                *pLevel = level;
                PlacementSpec::sLookingForRoof = false;
                return kTrueComplete;
            }
        }
        PlacementSpec::sLookingForRoof = false;
        return kFalseComplete;
    }
    else if (sc == 8 && obj->GetMTObject())
    {
        FindGoodLocationParams fglp;
        FTilePt list[4];
        FTilePt outOfWorld(-1, -1);
        short bestRotation = -1;
        bool foundSomething = false;
        cXMTObject* lead = obj->GetMTObject()->GetFirstMultiTileObject();
        for (short rotation = 0; rotation < 4; rotation++)
        {
            short direction = rotation * 2;
            for (cXMTObject* srch = lead; srch; srch = srch->fMultiNext)
            {
                srch->SetData(kObjDataDirection, direction);
            }
            obj->GetMTObject()->AssignOffsets();
            FTilePt anchor(start);
            fglp.SetStartLocation(anchor, 1);
            fglp.SetPreferEmptyTiles(param->findGoodLocation.GetPreferEmptyTiles());
            fglp.SetEditableTilesOnly(param->findGoodLocation.GetEditableTilesOnly());
            fglp.SetStayInRoom(true);
            fglp.SetPreferUnderRoof(param->findGoodLocation.GetPreferUnderRoof());
            PlacementSpec::sLookingForRoof = param->findGoodLocation.GetPreferUnderRoof();
            bool success = obj->FindGoodLocation(fglp, &anchor);
            if (success)
            {
                list[rotation] = anchor;
                foundSomething = true;
            }
            else
            {
                list[rotation] = outOfWorld;
            }
        }
        if (!foundSomething && param->findGoodLocation.GetPreferUnderRoof())
        {
            for (short rotation = 0; rotation < 4; rotation++)
            {
                short direction = rotation * 2;
                for (cXMTObject* srch = lead; srch; srch = srch->fMultiNext)
                {
                    srch->SetData(kObjDataDirection, direction);
                }
                obj->GetMTObject()->AssignOffsets();
                FTilePt anchor(start);
                fglp.SetStartLocation(anchor, 1);
                fglp.SetPreferEmptyTiles(param->findGoodLocation.GetPreferEmptyTiles());
                fglp.SetEditableTilesOnly(param->findGoodLocation.GetEditableTilesOnly());
                fglp.SetStayInRoom(true);
                fglp.SetPreferUnderRoof(false);
                PlacementSpec::sLookingForRoof = false;
                bool success = obj->FindGoodLocation(fglp, &anchor);
                if (success)
                {
                    list[rotation] = anchor;
                    foundSomething = true;
                }
                else
                {
                    list[rotation] = outOfWorld;
                }
            }
        }
        if (!foundSomething)
        {
            for (short rotation = 0; rotation < 4; rotation++)
            {
                short direction = rotation * 2;
                for (cXMTObject* srch = lead; srch; srch = srch->fMultiNext)
                {
                    srch->SetData(kObjDataDirection, direction);
                }
                obj->GetMTObject()->AssignOffsets();
                FTilePt anchor(start);
                fglp.SetStartLocation(anchor, 1);
                fglp.SetPreferEmptyTiles(param->findGoodLocation.GetPreferEmptyTiles());
                fglp.SetEditableTilesOnly(param->findGoodLocation.GetEditableTilesOnly());
                fglp.SetStayInRoom(false);
                fglp.SetPreferUnderRoof(false);
                PlacementSpec::sLookingForRoof = false;
                bool success = obj->FindGoodLocation(fglp, &anchor);
                if (success)
                {
                    list[rotation] = anchor;
                    foundSomething = true;
                }
                else
                {
                    list[rotation] = outOfWorld;
                }
            }
        }
        if (!foundSomething)
        {
            PlacementSpec::sLookingForRoof = false;
            return kFalseComplete;
        }
        int bestDist = INT_MAX;
        for (short rotation = 0; rotation < 4; rotation++)
        {
            if (list[rotation] != outOfWorld)
            {
                int dist = start.SquareDist(list[rotation]);
                if (dist < bestDist)
                {
                    bestDist = dist;
                    bestRotation = rotation;
                }
            }
        }
        if (bestRotation > -1)
        {
            start = list[bestRotation];
            short direction = bestRotation * 2;
            for (cXMTObject* srch = lead; srch; srch = srch->fMultiNext)
            {
                srch->SetData(kObjDataDirection, direction);
            }
            obj->GetMTObject()->AssignOffsets();
            if (obj->CanPlace(start, level, NULL, 0))
            {
                obj->Place(start, level, NULL, 0);
                obj->ForceLocation();
                *action = TFGL_NO_FORCE;
                *pStart = start;
                *pLevel = level;
                PlacementSpec::sLookingForRoof = false;
                return kTrueComplete;
            }
        }
        PlacementSpec::sLookingForRoof = false;
        return kFalseComplete;
    }
    else
    {
        FindGoodLocationParams fglp;
        fglp.SetStartLocation(start, level);
        fglp.SetPreferEmptyTiles(param->findGoodLocation.GetPreferEmptyTiles());
        fglp.SetEditableTilesOnly(param->findGoodLocation.GetEditableTilesOnly());
        fglp.SetStayInRoom(true);
        fglp.SetPreferUnderRoof(param->findGoodLocation.GetPreferUnderRoof());
        PlacementSpec::sLookingForRoof = param->findGoodLocation.GetPreferUnderRoof();
        bool success = obj->FindGoodLocation(fglp, &start);
        if (!success)
        {
            if (param->findGoodLocation.GetPreferUnderRoof())
            {
                fglp.SetPreferUnderRoof(false);
                PlacementSpec::sLookingForRoof = false;
                success = obj->FindGoodLocation(fglp, &start);
            }
        }
        if (!success)
        {
            fglp.SetStayInRoom(false);
            success = obj->FindGoodLocation(fglp, &start);
        }
        if (success)
        {
            if (obj->CanPlace(start, level, NULL, 0))
            {
                obj->Place(start, level, NULL, 0);
                if (param->findGoodLocation.GetOrientationInTemp0())
                {
                    short dir = fTemp[0];
                    if (!obj->GetPerson())
                    {
                        dir &= ~1;
                    }
                    obj->SetData(kObjDataDirection, dir);
                    if (obj->GetPerson())
                    {
                        obj->GetPerson()->GetSAnimator()->setAnimationDirectionToPersonDirection();
                    }
                }
                obj->ForceLocation();
                *action = TFGL_FORCE;
                *pStart = start;
                *pLevel = level;
                PlacementSpec::sLookingForRoof = false;
                return kTrueComplete;
            }
        }
        PlacementSpec::sLookingForRoof = false;
        return kFalseComplete;
    }
}

TreeReturnCode cXObject::TrySetBalloon(StackElem* elem, XPrimParam* param)
{
    cXObject* targ;
    if (param->setBalloon.GetOverStackObject())
    {
        targ = GetObjectFromID(elem->fObjectID);
        TREE_ERROR_IF(targ == NULL, kTreeErrorBadStackObject);
    }
    else
    {
        targ = this;
    }
    if ((targ ? targ->fSpriteSlots.size() : 0) == 0)
    {
        return kTrueComplete;
    }
    SpriteSlot* slot = targ ? &targ->fSpriteSlots[0] : NULL;
    int priority;
    switch (param->setBalloon.GetGroup())
    {
        case IconGroup::kGroupAttention:
            priority = kSpritePriorityLowest;
            break;
        case IconGroup::kGroupRelationship:
            priority = kSpritePriorityRelationship;
            break;
        case IconGroup::kGroupProgress:
            priority = kSpritePriorityProgress;
            break;
        default:
            priority = kSpritePriorityNormal;
            break;
    }
    int index = param->setBalloon.GetIndex();
    if (slot->IsActive() && slot->GetPriority() > priority)
    {
        if (index == -1 || param->setBalloon.duration == 0)
        {
            slot->SetOptions(slot->GetOptions() | kSpriteOptionFadeOut | kSpriteOptionDeactivateWhenFaded);
        }
        return kTrueComplete;
    }
    slot->SetPriority(priority);
    if (index == -1 || param->setBalloon.duration == 0)
    {
        slot->Deactivate();
        return kTrueComplete;
    }
    if (param->setBalloon.GetOffsetByTemp0())
    {
        index += fTemp[0];
    }
    slot->Reset();
    slot->SetOptions(kSpriteOptionPop);
    slot->SetPopSize(1.2f);
    switch (param->setBalloon.GetGroup())
    {
        case IconGroup::kGroupRelationshipChange:
            if ((unsigned int)(index - IconGroup::kRelationshipChangeTwoPositives) <=
                IconGroup::kRelationshipChangeTwoNegatives - IconGroup::kRelationshipChangeTwoPositives)
            {
                slot->SetOptions(kSpriteOptionRise | kSpriteOptionPop | kSpriteOptionFadeOut);
            }
            slot->SetPopSize(1.5f);
            break;
        case IconGroup::kGroupConversation:
            if ((unsigned int)(index - IconGroup::kConversationMoneyGain) <=
                IconGroup::kConversationMoneyLost - IconGroup::kConversationMoneyGain)
            {
                slot->SetOptions(kSpriteOptionRise | kSpriteOptionPop | kSpriteOptionFadeOut);
            }
            slot->SetPopSize(1.5f);
            break;
        case IconGroup::kGroupProgress:
            if (index < IconGroup::kNumProgressBarIcons)
            {
                slot->SetOptions(kSpriteOptionSkillMeter);
            }
            else
            {
                slot->SetOptions(kSpriteOptionRise | kSpriteOptionPop | kSpriteOptionFadeOut);
            }
            break;
        case IconGroup::kGroupAttention:
            slot->SetOptions(0);
            break;
        case IconGroup::kGroupSkillLevel:
            slot->SetOptions(0);
            break;
        case IconGroup::kGroupResourceGain:
            slot->SetOptions(kSpriteOptionRise | kSpriteOptionPop | kSpriteOptionFadeOut);
            slot->SetPopSize(1.5f);
            break;
    }
    if (param->setBalloon.GetGroup() == IconGroup::kGroupObject)
    {
        switch (param->setBalloon.GetIndex())
        {
            case 0:
            {
                cXObject* obj = GetObjectFromID(elem->fObjectID);
                if (obj == NULL)
                {
                    return kTrueComplete;
                }
                slot->SetSprite(obj->GetSelector()->GetMasterSelector());
                break;
            }
            case 1:
            {
                Neighbor* n = GetNeighborhood()->FindNeighborByID(elem->fObjectID);
                if (n == NULL || n->GetSelector() == NULL)
                {
                    return kTrueComplete;
                }
                slot->SetSprite(n->GetSelector());
                break;
            }
            case 2:
            {
                signed short localNum = param->setBalloon.GetLocalNum();
                TREE_ERROR_IF(localNum >= elem->fNumLocalVars, kTreeErrorBadLocal);
                cXObject* obj = GetObjectFromID(elem->GetLocals()[localNum]);
                if (obj == NULL)
                {
                    return kTrueComplete;
                }
                slot->SetSprite(obj->GetSelector()->GetMasterSelector());
                break;
            }
            default:
                return kTrueComplete;
        }
    }
    else
    {
        int id;
        if (param->setBalloon.GetGroup() == IconGroup::kGroupProgress && index < IconGroup::kNumProgressBarIcons)
        {
            id = index;
        }
        else
        {
            IconGroup ig(param->setBalloon.GetGroup());
            id = ig.GetSpriteID(index);
            if (id == 0)
            {
                return kTrueComplete;
            }
        }
        slot->SetSprite(id, 1, param->setBalloon.GetReverse());
    }
    if (param->setBalloon.GetBlinkOption())
    {
        int tickPeriod = GetTemp(0);
        if (tickPeriod <= 0)
        {
            tickPeriod = 500;
        }
        slot->AlternateWithSprite(0, tickPeriod);
    }
    slot->UseBalloonSprite(IconGroup::GetBalloonSpriteID((IconGroup::BalloonType)param->setBalloon.GetType()));
    if (param->setBalloon.GetShowNotSign())
    {
        IconGroup balloonIcons(IconGroup::kGroupBalloons);
        slot->UseOverlaySprite(balloonIcons.GetSpriteID(3));
    }
    else
    {
        slot->UseOverlaySprite(0);
    }
    slot->SetShowOverInactivePeople(param->setBalloon.GetShowWhenInactive());
    if (param->setBalloon.duration == -1)
    {
        slot->ActivateForever();
    }
    else if (param->setBalloon.GetDurationIsInLoops())
    {
        slot->ActivateForLoops(param->setBalloon.duration);
    }
    else
    {
        slot->ActivateForTicks(param->setBalloon.duration);
    }
    targ->ClearIdleStatus();
    return kTrueComplete;
}

TreeReturnCode cXObject::TryCallNamedTree(StackElem* elem, XPrimParam* param)
{
    if (elem->fPrimState == 1)
    {
        return GetLastResult() ? kTrueComplete : kFalseComplete;
    }
    unsigned int fileID = 0xFFFFFFFF;
    unsigned int fileID2 = 0xFFFFFFFF;
    if (param->callNamedTree.GetNameGlobal())
    {
        fileID = elem->fBehavior->GetGlobNamespaceID();
    }
    else if (param->callNamedTree.GetNameSemiGlobal())
    {
        fileID = elem->fBehavior->GetSemiGlobalNamespaceID();
    }
    else if (param->callNamedTree.GetNamePrivate())
    {
        fileID = elem->fBehavior->GetNamespaceID();
    }
    else
    {
        signed short treeClass = Behavior::GetTreeClass(elem->GetTreeID());
        if (treeClass == kTreeClassPrivate)
        {
            fileID = elem->fBehavior->GetNamespaceID();
            fileID2 = elem->fBehavior->GetSemiGlobalNamespaceID();
        }
        else if (treeClass == kTreeClassSemiGlobal)
        {
            fileID = elem->fBehavior->GetSemiGlobalNamespaceID();
            fileID2 = elem->fBehavior->GetNamespaceID();
        }
    }
    TREE_ERROR_IF(fileID == 0xFFFFFFFF, kTreeErrorBadNamedTree);
    ConsoleAutoRefCount<StringSet> treeNames(NULL);
    treeNames = GetObjectFolder()->GetNamespaceSelector(fileID)->GetStringSet(param->callNamedTree.stringsID);
    const char* name = NULL;
    if ((StringSet*)treeNames != NULL)
    {
        name = treeNames->GetString(param->callNamedTree.stringIndex, -1);
    }
    if (name == NULL || *name == 0)
    {
        if (fileID2 == 0xFFFFFFFF)
        {
            if (BreakOnCallTreeStringFailure())
            {
                TREE_ERROR_IF((StringSet*)treeNames == NULL, kTreeErrorNoTreeNames);
            }
            return kFalseComplete;
        }
        treeNames = GetObjectFolder()->GetNamespaceSelector(fileID2)->GetStringSet(param->callNamedTree.stringsID);
        if ((StringSet*)treeNames != NULL)
        {
            name = treeNames->GetString(param->callNamedTree.stringIndex, -1);
        }
        if (name == NULL || *name == 0)
        {
            if (BreakOnCallTreeStringFailure())
            {
                TREE_ERROR_IF((StringSet*)treeNames == NULL, kTreeErrorNoTreeNames);
            }
            return kFalseComplete;
        }
    }
    TreeReturnCode retcode;
    cXObject* target;
    cXObject* treeOwner;
    cXObject* stackObj = GetObjectFromID(elem->fObjectID);
    if (stackObj == NULL)
    {
        TREE_ERROR_IF(stackObj == NULL, kTreeErrorBadStackObject);
        return kFalseComplete;
    }
    bool run;
    switch (param->callNamedTree.how)
    {
        case kNamedTreeRunOnMe:
            target = this;
            treeOwner = GetObjectFromID(elem->fObjectID);
            run = true;
            break;
        case kNamedTreeRunOnStackObj:
            target = GetObjectFromID(elem->fObjectID);
            treeOwner = target;
            run = true;
            break;
        case kNamedTreeGosub:
            target = this;
            treeOwner = GetObjectFromID(elem->fObjectID);
            run = false;
            break;
        default:
            TREE_ERROR(kTreeErrorBadNamedTree) return kError;
    }
    Behavior* b = treeOwner->GetBehavior();
    signed short treeID = b->GetTreeIDByNameFast(name);
    if (treeID == 0)
    {
        retcode = kFalseComplete;
    }
    else if (run)
    {
        if (target->RunCheckTree(b, treeOwner->GetID(), treeID, NULL))
        {
            retcode = kTrueComplete;
        }
        else
        {
            retcode = kFalseComplete;
        }
    }
    else if (target == this)
    {
        if (!target->GosubObjectTree(treeOwner, NULL, treeID, false))
        {
            return kFalseComplete;
        }
        elem->fPrimState = 1;
        retcode = kStackLoaded;
    }
    else
    {
        retcode = kFalseComplete;
    }
    return retcode;
}

static void MakeMoneyString(StringBuffer2& outString, int moneyAmount)
{
    StackString2<256> moneyString;
    GetMoneyString(moneyAmount, moneyString, kMoneyStringType0);
    outString.copy(moneyString.c_str());
}

static int ParseOneString(const BString2& rawText,
                          const BString2& subString,
                          int startPos,
                          int* outLen,
                          int* outLocal1,
                          int* outLocal2)
{
    size_t pos = rawText.find(subString, startPos);
    if (pos == -1)
    {
        return pos;
    }
    int i = pos + subString.length();
    int rawLen = rawText.length();
    *outLocal1 = -1;
    *outLocal2 = -1;
    if (i < rawLen && rawText[i] == ':')
    {
        i++;
        StackString<16> numStr;
        while (i < rawLen && rawText[i] < 256 && isdigit(rawText[i]))
        {
            numStr.appendChar(rawText[i]);
            i++;
        }
        if (numStr.length() != 0)
        {
            *outLocal1 = AtoI(numStr.c_str());
        }
        if (i < rawLen && (rawText[i] == ':' || rawText[i] == ','))
        {
            i++;
            numStr.erase();
            while (i < rawLen && rawText[i] < 256 && isdigit(rawText[i]))
            {
                numStr.appendChar(rawText[i]);
                i++;
            }
            if (numStr.length() != 0)
            {
                *outLocal2 = AtoI(numStr.c_str());
            }
        }
    }
    *outLen = i - pos;
    return pos;
}

void cXObject::ParseUIString(BString2& rawText,
                             StackElem* elem,
                             short* stackVars,
                             ObjSelector** stackObjType,
                             bool bUseDefaultReplace)
{
    int local1;
    int local2;
    int length;
    StackString2<32> numStr;
    signed short stackObjectID = elem ? elem->fObjectID : 0;
    BString2 sNeighborSub((const unsigned short*)L"$Neighbor");
    BString2 sMeSub((const unsigned short*)L"$Me");
    BString2 sObjectSub((const unsigned short*)L"$Object");
    BString2 sLocalSub((const unsigned short*)L"$Local");
    BString2 sMoneyLocalSub((const unsigned short*)L"$MoneyLocal");
    BString2 sNameLocal((const unsigned short*)L"$NameLocal");
    BString2 sLastNameLocal((const unsigned short*)L"$LastNameLocal");
    BString2 sTokenNameLocal((const unsigned short*)L"$TokenNameLocal");
    BString2 sPlayerFunds((const unsigned short*)L"$PlayerFunds");
    BString2 sPlayerName((const unsigned short*)L"$PlayerName");
    BString2 sLocationName((const unsigned short*)L"$LocationName");
    BString2 sLocationNameLocal((const unsigned short*)L"$LocationNameLocal");
    BString2 sFoodName((const unsigned short*)L"$FoodName");
    BString2 sJobName((const unsigned short*)L"$JobName");
    BString2 sJobDesc((const unsigned short*)L"$JobDesc");
    BString2 sTimeLocal((const unsigned short*)L"$TimeLocal");
    BString2 sGenderString((const unsigned short*)L"$GS");
    BString2 sJobTrack((const unsigned short*)L"$JobTrackName");

    int pos = 0;
    while ((pos = rawText.find(sNeighborSub, pos)) != -1)
    {
        if (bUseDefaultReplace)
        {
            rawText.replace(pos, sNeighborSub.length(), (const unsigned short*)L"ABCDEFGHI");
        }
        else
        {
            ObjSelector* sel = GetNeighborhood()->GetNeighborSelector(stackObjectID);
            if (sel)
            {
                if (stackObjType)
                {
                    *stackObjType = sel;
                }
                if (sel->GetIsPerson())
                {
                    rawText.replace(pos, sNeighborSub.length(), sel->GetUserName());
                }
                else
                {
                    rawText.replace(pos, sNeighborSub.length(), sel->GetSelectorCatalogName());
                }
                if (stackVars)
                {
                    *stackVars = stackObjectID;
                }
            }
        }
        pos++;
    }

    pos = 0;
    while ((pos = rawText.find(sMeSub, pos)) != -1)
    {
        ObjSelector* sel = GetSelector();
        if (sel->GetIsPerson())
        {
            rawText.replace(pos, sMeSub.length(), sel->GetUserName());
        }
        else
        {
            rawText.replace(pos, sMeSub.length(), GetObjectCatalogName());
        }
        pos++;
    }

    pos = 0;
    while ((pos = rawText.find(sObjectSub, pos)) != -1)
    {
        if (bUseDefaultReplace)
        {
            rawText.replace(pos, sObjectSub.length(), (const unsigned short*)L"ABCDEFGHIJKLMNOPQRST");
        }
        else
        {
            cXObject* obj = GetObjectFromID(stackObjectID);
            if (obj)
            {
                ObjSelector* sel = obj->GetSelector();
                if (sel)
                {
                    if (stackObjType)
                    {
                        *stackObjType = sel;
                    }
                    if (sel->GetIsPerson())
                    {
                        rawText.replace(pos, sObjectSub.length(), sel->GetUserName());
                    }
                    else
                    {
                        rawText.replace(pos, sObjectSub.length(), obj->GetObjectCatalogName());
                    }
                }
            }
        }
        pos++;
    }

    pos = 0;
    while ((pos = ParseOneString(rawText, sNameLocal, pos, &length, &local1, &local2)) != -1)
    {
        if (elem && local1 >= 0 && local1 < elem->fNumLocalVars)
        {
            if (bUseDefaultReplace)
            {
                rawText.replace(pos, length, (const unsigned short*)L"ABCDEFGHIJKLMNOPQRST");
            }
            else
            {
                cXObject* obj = GetObjectFromID(elem->GetLocals()[local1]);
                if (obj)
                {
                    ObjSelector* sel = obj->GetSelector();
                    if (sel)
                    {
                        if (stackObjType)
                        {
                            *stackObjType = sel;
                        }
                        if (sel->GetIsPerson())
                        {
                            rawText.replace(pos, length, sel->GetUserName());
                        }
                        else
                        {
                            rawText.replace(pos, length, obj->GetObjectCatalogName());
                        }
                    }
                }
            }
        }
        pos++;
    }

    pos = 0;
    while ((pos = ParseOneString(rawText, sLastNameLocal, pos, &length, &local1, &local2)) != -1)
    {
        if (elem && local1 >= 0 && local1 < elem->fNumLocalVars)
        {
            if (bUseDefaultReplace)
            {
                rawText.replace(pos, length, (const unsigned short*)L"ABCDEFGHIJKLMNOPQRST");
            }
            else
            {
                cXObject* obj = GetObjectFromID(elem->GetLocals()[local1]);
                if (obj)
                {
                    ObjSelector* sel = obj->GetSelector();
                    if (sel)
                    {
                        if (stackObjType)
                        {
                            *stackObjType = sel;
                        }
                        if (sel->GetIsPerson())
                        {
                            rawText.replace(pos, length, sel->GetUserLastName());
                        }
                    }
                }
            }
        }
        pos++;
    }

    pos = 0;
    while ((pos = ParseOneString(rawText, sTokenNameLocal, pos, &length, &local1, &local2)) != -1)
    {
        if (elem && local1 >= 0 && local1 < elem->fNumLocalVars)
        {
            if (bUseDefaultReplace)
            {
                rawText.replace(pos, length, (const unsigned short*)L"ABCDEFGHIJ_TOKENNAME");
            }
            else
            {
                const InventoryTokens* pToken = InventoryItems::GetTokenFromID(elem->GetLocals()[local1]);
                ELocString name;
                if (pToken)
                {
                    if (pToken->GetName(name))
                    {
                        rawText.replace(pos, length, name.c_str());
                    }
                }
            }
        }
        pos++;
    }

    pos = 0;
    while ((pos = ParseOneString(rawText, sLocalSub, pos, &length, &local1, &local2)) != -1)
    {
        if (elem && local1 >= 0 && local1 < elem->fNumLocalVars)
        {
            numStr.erase();
            numStr.appendNum(bUseDefaultReplace ? 999999 : elem->GetLocals()[local1]);
            rawText.replace(pos, length, numStr.c_str());
        }
        pos++;
    }

    pos = 0;
    while ((pos = ParseOneString(rawText, sMoneyLocalSub, pos, &length, &local1, &local2)) != -1)
    {
        if (elem && local1 >= 0 && local1 < elem->fNumLocalVars)
        {
            MakeMoneyString(numStr, bUseDefaultReplace ? 999999 : elem->GetLocals()[local1]);
            rawText.replace(pos, length, numStr.c_str());
        }
        pos++;
    }

    pos = 0;
    while ((pos = ParseOneString(rawText, sPlayerFunds, pos, &length, &local1, &local2)) != -1)
    {
        MakeMoneyString(numStr, GetSimulator()->GetFunds());
        rawText.replace(pos, length, numStr.c_str());
        pos++;
    }

    pos = 0;
    while ((pos = ParseOneString(rawText, sLocationName, pos, &length, &local1, &local2)) != -1)
    {
        if (elem && local1 >= 0)
        {
            const ERQTable<HouseData>* pHouseData;
            _globals.m_pUrbzUiData->GetTable("HouseData", &pHouseData);
            if (local1 < pHouseData->uNumRows)
            {
                BString2 locationStr(pHouseData->pData[local1].dialogHouseName);
                rawText.replace(pos, length, locationStr);
            }
        }
        pos++;
    }

    pos = 0;
    while ((pos = ParseOneString(rawText, sLocationNameLocal, pos, &length, &local1, &local2)) != -1)
    {
        if (elem && elem->GetLocals()[local1])
        {
            const ERQTable<HouseData>* pHouseData;
            _globals.m_pUrbzUiData->GetTable("HouseData", &pHouseData);
            signed short lotNum = elem->GetLocals()[local1];
            if (lotNum < pHouseData->uNumRows)
            {
                BString2 locationStr(pHouseData->pData[lotNum].dialogHouseName);
                rawText.replace(pos, length, locationStr);
            }
        }
        pos++;
    }

    pos = 0;
    while ((pos = ParseOneString(rawText, sPlayerName, pos, &length, &local1, &local2)) != -1)
    {
        if (local1 == 1)
        {
            Neighbor* neighbor = _gd.GetPlayer()->GetSelectedNeighbor();
            rawText.replace(pos, length, neighbor->GetSelector()->GetUserName());
        }
        pos++;
    }

    bool getreplacement = true;
    BString2 replacement;
    pos = 0;
    while ((pos = ParseOneString(rawText, sFoodName, pos, &length, &local1, &local2)) != -1)
    {
        if (getreplacement)
        {
            getreplacement = false;
            signed short foodid = GetTemp(0);
            signed short foodstate = GetTemp(1);
            get_food_replacement_string(foodid, foodstate, replacement);
        }
        rawText.replace(pos, length, replacement);
        pos++;
    }

    pos = 0;
    while ((pos = ParseOneString(rawText, sJobName, pos, &length, &local1, &local2)) != -1)
    {
        if (elem && local1 >= 0 && local1 < elem->fNumLocalVars && local2 >= 0 && local2 < elem->fNumLocalVars)
        {
            BString2 tempStr((const unsigned short*)L"Temp name for Job.  Add code support. ");
            rawText.replace(pos, length, tempStr);
        }
        pos++;
    }

    pos = 0;
    while ((pos = ParseOneString(rawText, sJobDesc, pos, &length, &local1, &local2)) != -1)
    {
        if (elem && local1 >= 0 && local1 < elem->fNumLocalVars && local2 >= 0 && local2 < elem->fNumLocalVars)
        {
            BString2 tempStr((const unsigned short*)L"Temp description for Job.  Add code support. ");
            rawText.replace(pos, length, tempStr);
        }
        pos++;
    }

    pos = 0;
    while ((pos = ParseOneString(rawText, sJobTrack, pos, &length, &local1, &local2)) != -1)
    {
        pos++;
    }

    pos = 0;
    while ((pos = ParseOneString(rawText, sTimeLocal, pos, &length, &local1, &local2)) != -1)
    {
        if (elem && local1 >= 0 && local1 < elem->fNumLocalVars)
        {
            int hour = elem->GetLocals()[local1];
            StackString2<256> timeStr;
            GetTimeString(hour, 0, NULL, timeStr);
            rawText.replace(pos, length, timeStr.c_str());
        }
        pos++;
    }

    pos = 0;
    while ((pos = ParseOneString(rawText, sGenderString, pos, &length, &local1, &local2)) != -1)
    {
        char testStr[8];
        char gStr[8];
        CUCS2ToUTF8(rawText.c_str() + pos + 3, 2, testStr);
        testStr[2] = 0;
        if (isdigit(testStr[0]) && isdigit(testStr[1]) && (testStr[2] == ' ' || testStr[2] == 0))
        {
            length += 2;
            strcpy(gStr, "GS");
            strcat(gStr, testStr);
            bool male = _globals._pSelectedSim->IsMale();
            BString2 genderStr;
            genderStr = _globals.GetGenderString(gStr, male);
            rawText.replace(pos, length, genderStr.c_str());
        }
        pos++;
    }
}

inline void get_food_replacement_string(short foodid, short, BString2& out)
{
    const unsigned short* pName = (const unsigned short*)L"UNKNOWN";
    IngredientManager* pIngredientManager = GetIngredientManager();
    if (pIngredientManager)
    {
        const FoodResult* pFoodResult = pIngredientManager->FindFoodResult(foodid);
        if (pFoodResult)
        {
            pName = pFoodResult->m_UnpreppedName;
            if (pName)
            {
                out.assign(pName);
            }
        }
    }
}

TreeReturnCode cXObject::TryMakeActionString(StackElem* elem, XPrimParam* param)
{
    bool bIsMenuInProgress = ObjTestSim::IsMenuInProgress();
    bool bIsExecutingInMainSim = IsExecutingInMainSim();
    signed short stringIndex;
    if (!bIsMenuInProgress && !bIsExecutingInMainSim)
    {
        return kTrueComplete;
    }
    if (param->makeActionString.GetUseOwnerCombo())
    {
        if (InterpValue(param->makeActionString.idOwner, param->makeActionString.idData, NULL, NULL, &stringIndex,
                        NULL) == kError)
        {
            return kError;
        }
        stringIndex++;
    }
    else
    {
        stringIndex = param->makeActionString.stringIndex;
    }
    AUTOPTR<StringSet> strings;
    strings.CreateInstance();
    strings->LoadLocRes(elem->fBehavior->GetNamespaceID(), param->makeActionString.stringsID);
    TREE_ERROR_IF(stringIndex < 0 || stringIndex > strings->Count(-1), kTreeErrorBadStringIndex);
    BString2 rawText;
    ELocString locText = strings->GetLocString(stringIndex);
    if ((const unsigned short*)locText)
    {
        rawText.assign(locText);
    }
    signed short stackVars[4] = { 0, 0, 0, 0 };
    ObjSelector* unused;
    ParseUIString(rawText, elem, stackVars, &unused, false);
    if (bIsMenuInProgress)
    {
        if (stackVars[0] == 0)
        {
            stackVars[0] = elem ? elem->fObjectID : 0;
        }
        ObjTestSim::MakeNewMenuItem(rawText.c_str(), stackVars, elem, GetData(kObjDataCheckTreeResult));
    }
    else if (bIsExecutingInMainSim)
    {
        cXPerson* p = GetPerson();
        if (p)
        {
            p->SetCurrentActionText(rawText);
        }
    }
    return kTrueComplete;
}

TreeReturnCode cXObject::TryPushAction(StackElem* elem, XPrimParam* xparam)
{
    PushActionParam& pushAction = *(PushActionParam*)xparam;
    int paramNum = pushAction.dataForInteractingObject;
    signed short objectID;
    if (pushAction.GetUseLocal())
    {
        TREE_ERROR_IF(paramNum < 0 || paramNum > elem->fNumLocalVars, kTreeErrorBadLocal);
        objectID = elem->GetLocals()[paramNum];
    }
    else
    {
        TREE_ERROR_IF(paramNum < 0 || paramNum > elem->fNumParams, kTreeErrorBadParam);
        objectID = elem->GetParams()[paramNum];
    }
    cXObject* object = GetObjectFromID(objectID);
    if (object == NULL)
    {
        TREE_ERROR_IF(object == NULL, kTreeErrorUnknown23);
        return kFalseComplete;
    }
    if (object->IsMultiTile())
    {
        object = object->GetInteractionLeader();
    }
    int interactionID;
    if (pushAction.GetUseTemp())
    {
        TREE_ERROR_IF(pushAction.interactionIndex >= kNumTemps, kTreeErrorBadTemp);
        interactionID = fTemp[pushAction.interactionIndex];
    }
    else
    {
        interactionID = pushAction.interactionIndex;
    }
    const ITreeTable* treeTab = object->GetTreeTab();
    if (treeTab)
    {
        const ITreeTableEntry* entry = treeTab->GetEntryByIndex(interactionID);
        if (entry == NULL)
        {
            TREE_ERROR(kTreeErrorBadInteraction) return kError;
        }
    }
    else
    {
        TREE_ERROR(kTreeErrorUnknown31) return kError;
    }
    cXObject* targetObject = GetObjectFromID(elem->fObjectID);
    if (targetObject)
    {
        cXPerson* person = targetObject->GetPerson();
        if (targetObject->GetType() != kObjTypePerson || person == NULL)
        {
            TREE_ERROR(kTreeErrorNotAPerson) return kError;
        }
        int priority = 1;
        switch (pushAction.priority)
        {
            case 0:
                if (GetType() == kObjTypePerson)
                {
                    cXPerson* me = GetPerson();
                    if (me)
                    {
                        priority = me->GetPersonData(cXPerson::kPersonDataPriority);
                    }
                }
                break;
            case 1:
                priority = 100;
                break;
            case 2:
                priority = 2;
                break;
            case 3:
                priority = 50;
                break;
            default:
                TREE_ERROR(kTreeErrorBadPushPriority) return kError;
        }
        Interaction interaction(person, object, interactionID, priority);
        interaction.SetCarryNameOver(pushAction.GetCarryNameOver());
        if (pushAction.GetUseSpecialIcon())
        {
            int localNum = pushAction.stackLocalForIconObject;
            TREE_ERROR_IF(localNum < 0 || localNum >= elem->fNumLocalVars, kTreeErrorBadLocal);
            signed short iconObjectID = elem->GetLocals()[localNum];
            cXObject* obj = GetObjectFromID(iconObjectID);
            interaction.SetIconObject(obj);
        }
        interaction.SetContinuation(pushAction.GetContinue());
        interaction.SetPushToHead(pushAction.GetPushToHead());
        interaction.SetRunAsSub(pushAction.GetRunAsSub());
        TREE_ERROR_IF(interaction.GetContinuation() && person->IsIdle(), kTreeErrorContinuationWhileIdle);
        if (person->AddAction(&interaction))
        {
            return kTrueComplete;
        }
        return kFalseComplete;
    }
    TREE_ERROR(kTreeErrorBadStackObject) return kError;
}

bool _MotiveLessThan(int a, int b)
{
    float val1 = sCurMotiveTabToSort[a];
    float val2 = sCurMotiveTabToSort[b];
    return val1 < val2;
}

TreeReturnCode cXObject::TryFind5WorstMotives(StackElem* elem, XPrimParam* xparam)
{
    int srchTarget = xparam->find5WorstMotives.whoToSearch;
    int motivesToTest[8] = { kMotiveEnergy,  kMotiveComfort, kMotiveHunger, kMotiveHygiene,
                             kMotiveBladder, kMotiveSocial,  kMotiveFun,    kMotiveRoom };
    cXPerson* person;
    switch (srchTarget)
    {
        default:
        case 0:
            person = GetPerson();
            break;
        case 1:
            person = GetObjectFromID(GetCurElem()->fObjectID)->GetPerson();
            break;
        case 2:
            person = NULL;
            break;
    }
    TREE_ERROR_IF(person == NULL || person->GetType() != kObjTypePerson, kTreeErrorUnknown10);
    switch (person->GetSimType())
    {
        case PersistentData::kCat:
            motivesToTest[7] = 10;
            break;
        case PersistentData::kLargeDog:
        case PersistentData::kSmallDog:
            motivesToTest[7] = 12;
            break;
    }
    sCurMotiveTabToSort = person->GetMotiveRef(0);
    eastl::sort(motivesToTest, motivesToTest + 8, _MotiveLessThan);
    fTemp[0] = motivesToTest[0];
    fTemp[1] = motivesToTest[1];
    fTemp[2] = motivesToTest[2];
    fTemp[3] = motivesToTest[3];
    fTemp[4] = motivesToTest[4];
    return kTrueComplete;
}

TreeReturnCode cXObject::TryRelationship2(StackElem* elem, XPrimParam* _param)
{
    int key;
    RelMatrix* matrix;
    Neighborhood* ngh = GetNeighborhood();
    Neighbor* pHudNeighbor = NULL;
    if (_param->relationship2.GetPetOwnership())
    {
        cXObject* relObj = NULL;
        cXObject* thePet = NULL;
        Neighbor* thePetNeighbor = NULL;
        switch (_param->relationship2.whichRel)
        {
            case kRelMeToStackObj:
                relObj = this;
                if (_param->relationship2.GetUseNeighbors())
                {
                    thePetNeighbor = ngh->FindNeighborByID(elem->fObjectID);
                }
                else
                {
                    thePet = GetObjectFromID(elem->fObjectID);
                }
                break;
            case kRelStackObjToMe:
                TREE_ERROR_IF(_param->relationship2.GetUseNeighbors(), kTreeErrorUnknown91);
                relObj = GetObjectFromID(elem->fObjectID);
                thePetNeighbor = ngh->FindNeighborByID(fID);
                break;
            case kRelStackObjToLocal:
                TREE_ERROR_IF(_param->relationship2.localForObject >= elem->fNumLocalVars, kTreeErrorBadLocal);
                relObj = GetObjectFromID(elem->fObjectID);
                if (_param->relationship2.GetUseNeighbors())
                {
                    thePetNeighbor = ngh->FindNeighborByID(elem->GetLocals()[_param->relationship2.localForObject]);
                }
                else
                {
                    thePet = GetObjectFromID(elem->GetLocals()[_param->relationship2.localForObject]);
                }
                break;
            case kRelLocalToStackObj:
                TREE_ERROR_IF(_param->relationship2.localForObject >= elem->fNumLocalVars, kTreeErrorBadLocal);
                relObj = GetObjectFromID(elem->GetLocals()[_param->relationship2.localForObject]);
                if (_param->relationship2.GetUseNeighbors())
                {
                    thePetNeighbor = ngh->FindNeighborByID(elem->fObjectID);
                }
                else
                {
                    thePet = GetObjectFromID(elem->fObjectID);
                }
                break;
        }
        if (!_param->relationship2.GetUseNeighbors())
        {
            TREE_ERROR_IF(thePet == NULL || thePet->GetPerson() == NULL, kTreeErrorNoPet);
            thePetNeighbor = thePet->GetPerson()->GetNeighbor();
        }
        TREE_ERROR_IF(relObj == NULL || thePetNeighbor == NULL, kTreeErrorBadStackObject);
        matrix = &relObj->GetRelMatrix();
        key = thePetNeighbor->GetID();
    }
    else if (_param->relationship2.GetUseNeighbors())
    {
        cXPerson* aPerson;
        Neighbor* neighbor = NULL;
        Neighbor* relNeighbor = NULL;
        switch (_param->relationship2.whichRel)
        {
            case kRelMeToStackObj:
            {
                aPerson = GetPerson();
                TREE_ERROR_IF(aPerson == NULL, kTreeErrorNotAPerson);
                neighbor = ngh->FindNeighborByID(aPerson->GetNeighborID());
                relNeighbor = ngh->FindNeighborByID(elem->fObjectID);
                break;
            }
            case kRelStackObjToMe:
            {
                aPerson = GetPerson();
                TREE_ERROR_IF(aPerson == NULL, kTreeErrorNotAPerson);
                neighbor = ngh->FindNeighborByID(elem->fObjectID);
                relNeighbor = ngh->FindNeighborByID(aPerson->GetNeighborID());
                break;
            }
            case kRelStackObjToLocal:
                TREE_ERROR_IF(_param->relationship2.localForObject >= elem->fNumLocalVars, kTreeErrorBadLocal);
                neighbor = ngh->FindNeighborByID(elem->fObjectID);
                relNeighbor = ngh->FindNeighborByID(elem->GetLocals()[_param->relationship2.localForObject]);
                break;
            case kRelLocalToStackObj:
                TREE_ERROR_IF(_param->relationship2.localForObject >= elem->fNumLocalVars, kTreeErrorBadLocal);
                neighbor = ngh->FindNeighborByID(elem->GetLocals()[_param->relationship2.localForObject]);
                relNeighbor = ngh->FindNeighborByID(elem->fObjectID);
                break;
        }
        pHudNeighbor = neighbor;
        TREE_ERROR_IF(neighbor == NULL || relNeighbor == NULL, kTreeErrorBadStackObject);
        if (_param->relationship2.whichVar == 2)
        {
            TREE_ERROR(kTreeErrorUnknown86) return kError;
        }
        matrix = &neighbor->GetRelations();
        key = relNeighbor->GetID();
        fModule->RelationshipAccessed(neighbor, relNeighbor, _param->relationship2.whichVar,
                                      _param->relationship2.GetAssign());
    }
    else
    {
        cXObject* person = NULL;
        cXObject* relObj = NULL;
        switch (_param->relationship2.whichRel)
        {
            case kRelMeToStackObj:
                person = this;
                relObj = GetObjectFromID(elem->fObjectID);
                break;
            case kRelStackObjToMe:
                relObj = this;
                person = GetObjectFromID(elem->fObjectID);
                break;
            case kRelStackObjToLocal:
                TREE_ERROR_IF(_param->relationship2.localForObject >= elem->fNumLocalVars, kTreeErrorBadLocal);
                relObj = GetObjectFromID(elem->GetLocals()[_param->relationship2.localForObject]);
                person = GetObjectFromID(elem->fObjectID);
                break;
            case kRelLocalToStackObj:
                TREE_ERROR_IF(_param->relationship2.localForObject >= elem->fNumLocalVars, kTreeErrorBadLocal);
                person = GetObjectFromID(elem->GetLocals()[_param->relationship2.localForObject]);
                relObj = GetObjectFromID(elem->fObjectID);
                break;
        }
        TREE_ERROR_IF(person == NULL || relObj == NULL, kTreeErrorBadStackObject);
        matrix = &person->GetRelMatrix();
        key = relObj->GetID();
        if (person->GetType() == kObjTypePerson && relObj->GetType() == kObjTypePerson)
        {
            cXPerson* aPerson = person->GetPerson();
            Neighbor* aNeighbor = ngh->FindNeighborByID(aPerson->GetNeighborID());
            pHudNeighbor = aNeighbor;
            matrix = &aNeighbor->GetRelations();
            aPerson = relObj->GetPerson();
            key = aPerson->GetNeighborID();
            if (_param->relationship2.whichVar == 2)
            {
                TREE_ERROR(kTreeErrorUnknown86) return kError;
            }
            fModule->RelationshipAccessed(aNeighbor, ngh->FindNeighborByID(key), _param->relationship2.whichVar,
                                          _param->relationship2.GetAssign());
        }
        else
        {
            fModule->RelationshipAccessed(person, relObj, _param->relationship2.whichVar,
                                          _param->relationship2.GetAssign());
        }
    }
    const signed short* stackVar;
    signed short val;
    if (matrix->GetArraySize(key) <= _param->relationship2.whichVar)
    {
        if (!_param->relationship2.GetCreate())
        {
            return kFalseComplete;
        }
        matrix->SetArraySize(key, _param->relationship2.whichVar + 1);
        if (matrix->GetArraySize(key) <= _param->relationship2.whichVar)
        {
            return kTrueComplete;
        }
    }
    if (InterpValue(_param->relationship2.owner, _param->relationship2.data, &stackVar, NULL, &val, NULL) == kError)
    {
        return kError;
    }
    if (_param->relationship2.GetAssign())
    {
        int oldVal = matrix->GetValue(key, _param->relationship2.whichVar);
        matrix->SetValue(key, _param->relationship2.whichVar, val);
        if (_globals._pSelectedSim && pHudNeighbor && pHudNeighbor == _globals._pSelectedSim->GetNeighbor() &&
            _gd.m_pH2DTarget && oldVal)
        {
            _gd.m_pH2DTarget->RelationshipChangeOccured(val - oldVal);
        }
    }
    else
    {
        TREE_ERROR_IF(stackVar == NULL, kTreeErrorNullVariable);
        InterpWriteValue(_param->relationship2.owner, _param->relationship2.data, &stackVar,
                         matrix->GetValue(key, _param->relationship2.whichVar));
    }
    return kTrueComplete;
}

TreeReturnCode cXObject::TryRelationship(StackElem* elem, XPrimParam* param)
{
    bool bSet;
    int key;
    cXPerson* aPerson;
    RelMatrix* matrix;
    int index = param->relationship.index;
    Neighborhood* ngh = GetNeighborhood();
    bSet = param->relationship.doSet != 0;
    if (param->relationship.GetUseNeighbors())
    {
        Neighbor* neighbor = NULL;
        Neighbor* relNeighbor = NULL;
        switch (param->relationship.whoseRelationship)
        {
            case kWhoseRelMeToStackObj:
            {
                cXPerson* aPerson = GetPerson();
                TREE_ERROR_IF(aPerson == NULL, kTreeErrorNotAPerson);
                neighbor = ngh->FindNeighborByID(aPerson->GetNeighborID());
                relNeighbor = ngh->FindNeighborByID(elem->fObjectID);
                break;
            }
            case kWhoseRelStackObjToMe:
            {
                aPerson = GetPerson();
                TREE_ERROR_IF(aPerson == NULL, kTreeErrorNotAPerson);
                neighbor = ngh->FindNeighborByID(elem->fObjectID);
                relNeighbor = ngh->FindNeighborByID(aPerson->GetNeighborID());
                break;
            }
            case kWhoseRelStackObjToParam0:
                neighbor = ngh->FindNeighborByID(elem->fObjectID);
                relNeighbor = ngh->FindNeighborByID(elem->GetParams()[0]);
                break;
            case kWhoseRelParam0ToStackObj:
                neighbor = ngh->FindNeighborByID(elem->GetParams()[0]);
                relNeighbor = ngh->FindNeighborByID(elem->fObjectID);
                break;
        }
        TREE_ERROR_IF(neighbor == NULL || relNeighbor == NULL, kTreeErrorBadStackObject);
        matrix = &neighbor->GetRelations();
        key = relNeighbor->GetID();
        fModule->RelationshipAccessed(neighbor, relNeighbor, index, bSet);
    }
    else
    {
        cXObject* person = NULL;
        cXObject* relObj = NULL;
        switch (param->relationship.whoseRelationship)
        {
            case kWhoseRelMeToStackObj:
                person = this;
                relObj = GetObjectFromID(elem->fObjectID);
                break;
            case kWhoseRelStackObjToMe:
                relObj = this;
                person = GetObjectFromID(elem->fObjectID);
                break;
            case kWhoseRelStackObjToParam0:
                relObj = GetObjectFromID(elem->GetParams()[0]);
                person = GetObjectFromID(elem->fObjectID);
                break;
            case kWhoseRelParam0ToStackObj:
                person = GetObjectFromID(elem->GetParams()[0]);
                relObj = GetObjectFromID(elem->fObjectID);
                break;
        }
        TREE_ERROR_IF(person == NULL || relObj == NULL, kTreeErrorBadStackObject);
        matrix = &person->GetRelMatrix();
        key = relObj->GetID();
        if (person->GetType() == kObjTypePerson && relObj->GetType() == kObjTypePerson)
        {
            cXPerson* aPerson = person->GetPerson();
            Neighbor* aNeighbor = ngh->FindNeighborByID(aPerson->GetNeighborID());
            matrix = &aNeighbor->GetRelations();
            aPerson = relObj->GetPerson();
            key = aPerson->GetNeighborID();
            fModule->RelationshipAccessed(aNeighbor, ngh->FindNeighborByID(key), index, bSet);
        }
        else
        {
            fModule->RelationshipAccessed(person, relObj, index, bSet);
        }
    }
    if (matrix->GetArraySize(key) <= index)
    {
        if (!param->relationship.GetCreate())
        {
            return kFalseComplete;
        }
        matrix->SetArraySize(key, index + 1);
        if (matrix->GetArraySize(key) <= index)
        {
            return kTrueComplete;
        }
    }
    int stackParam = param->relationship.stackVar;
    TREE_ERROR_IF(stackParam < 0 || elem->fNumParams == 0, kTreeErrorBadParam);
    signed short* stackVar = &elem->GetParams()[stackParam];
    if (param->relationship.doSet)
    {
        matrix->SetValue(key, index, *stackVar);
    }
    else
    {
        *stackVar = matrix->GetValue(key, index);
    }
    return kTrueComplete;
}

TreeReturnCode cXObject::TryTutorial(StackElem* elem, XPrimParam* xparam)
{
    TreeReturnCode result;
    switch (xparam->tutorial.action)
    {
        case 0:
            if (fModule->SetTutorialObject(this))
            {
                result = kTrueComplete;
            }
            else
            {
                result = kFalseComplete;
            }
            break;
        case 1:
            if (this == fModule->GetTutorialObject() && fModule->SetTutorialObject(NULL))
            {
                result = kTrueComplete;
            }
            else
            {
                result = kFalseComplete;
            }
            break;
        default:
            TREE_ERROR(kTreeErrorBadTutorialCommand) result = kError;
            break;
    }
    return result;
}

TreeReturnCode StartFireAtObjectLoc(cXObject* obj, ObjSelector* const fireSel)
{
    if (obj == NULL || fireSel == NULL)
    {
        return kFalseComplete;
    }
    ObjectIterator oi(obj->GetCTilePt(), ObjectIterator::kAll);
    while (!oi.finished())
    {
        if ((*oi)->GetSelector() == fireSel)
        {
            return kFalseComplete;
        }
        ++oi;
    }
    signed short newFireID = GetObjectModule()->MakeNewOutOfWorldObject(fireSel, NULL);
    if (newFireID == 0)
    {
        return kFalseComplete;
    }
    cXObject* fireObj = GetObjectModule()->GetObjectFromID(newFireID);
    FTilePt loc(obj->GetLocation());
    loc.CenterOnTile();
    if (fireObj->CanPlace(loc, obj->GetLevel(), NULL, 0))
    {
        fireObj->Place(loc, obj->GetLevel(), NULL, 0);
    }
    else
    {
        GetObjectModule()->KillObject(newFireID);
        return kFalseComplete;
    }
    return kTrueComplete;
}

TreeReturnCode cXObject::TryBurn(StackElem* elem, XPrimParam* param)
{
    cXObject* obj = GetObjectFromID(elem->fObjectID);
    TREE_ERROR_IF(obj == NULL, kTreeErrorBadStackObject);
    if (!obj->IsInWorld())
    {
        return kFalseComplete;
    }
    ObjSelector* const fireSel = GetFolder()->GetSelectorByGUID(kGUID_efx_fire);
    FTilePt location(obj->fLocation);
    int level = obj->fLevel;
    if (param->burn.what == 1)
    {
        FTilePt loc(obj->fLocation);
        loc += FTilePt(obj->fData[kObjDataDirection]);
        location = loc;
        level = obj->fLevel;
    }
    CTilePt cloc(location, level);
    if (GetFixedWorld()->OutOfBounds(cloc))
    {
        return kFalseComplete;
    }
    if (param->burn.what == 1)
    {
        TileWalls tw = GetFixedWorld()->GetWall(cloc);
        TileWallsSegment seg = TileWalls::RotateSegment(kBottomLeft, obj->fData[kObjDataDirection] / 2);
        if (tw.HasWall(seg))
        {
            WallStyle style = tw.GetStyle(seg);
            if (!IsDoorStyle(style))
            {
                return kFalseComplete;
            }
        }
        if (tw.HasDiagonal())
        {
            return kFalseComplete;
        }
    }
    obj = NULL;
    ObjectIterator oi(cloc, ObjectIterator::kAll);
    while (!oi.finished())
    {
        if ((*oi)->CanBurn())
        {
            obj = *oi;
        }
        if ((*oi)->IsFireproof() || (*oi)->GetSelector() == fireSel)
        {
            return kFalseComplete;
        }
        ++oi;
    }
    int nFires = 0;
    cXObject* srch = GetObjectModule()->GetFirst();
    while (srch)
    {
        if (srch->GetDef()->guid == kGUID_efx_fire)
        {
            nFires++;
        }
        srch = srch->GetNext();
    }
    if (nFires + 1 > 30)
    {
        return kFalseComplete;
    }
    if (obj == NULL)
    {
        TREE_ERROR_IF(!fireSel->IsPreloaded(), kTreeErrorFireNotPreloaded);
        signed short newFireID = fModule->MakeNewOutOfWorldObject(fireSel, NULL);
        if (newFireID == 0)
        {
            return kFalseComplete;
        }
        cXObject* fireObj = GetObjectFromID(newFireID);
        if (fireObj->CanPlace(location, level, NULL, 0))
        {
            fireObj->Place(location, level, NULL, 0);
            return kTrueComplete;
        }
        fModule->KillObject(newFireID);
        return kFalseComplete;
    }
    if (!obj->CanBurn())
    {
        return kFalseComplete;
    }
    if (!param->burn.GetAllowBusyObjects())
    {
        if (obj->IsOccupied())
        {
            return kFalseComplete;
        }
        if (obj->fData[kObjDataUseCount] > 0)
        {
            return kFalseComplete;
        }
    }
    if (obj->IsMultiTile())
    {
        cXMTObject* mt = obj->GetMTObject();
        int nFiresNeeded = 0;
        if (!mt->IsDynamic())
        {
            mt = mt->GetFirstMultiTileObject();
            while (mt)
            {
                nFiresNeeded++;
                mt = mt->GetNextMultiTileObject();
            }
        }
        else
        {
            return kFalseComplete;
        }
        if (nFiresNeeded + nFires > 30)
        {
            return kFalseComplete;
        }
        {
            cXMTObject* mt = obj->GetMTObject();
            if (!mt->IsDynamic())
            {
                unsigned char madeAFire = 0;
                mt = mt->GetFirstMultiTileObject();
                while (mt)
                {
                    if (StartFireAtObjectLoc(mt, fireSel) == kTrueComplete && madeAFire == 0)
                    {
                        madeAFire = 1;
                    }
                    mt = mt->GetNextMultiTileObject();
                }
                return madeAFire != 0 ? kTrueComplete : kFalseComplete;
            }
        }
    }
    else
    {
        if (obj->GetType() == kObjTypePerson)
        {
            FTilePt location(obj->GetLocation());
            int level = obj->GetLevel();
            int lastCostume = 0;
            cXPerson* pPerson = obj->GetPerson();
            if (pPerson && pPerson->GetSAnimator())
            {
                lastCostume = pPerson->GetSAnimator()->GetLastCostume();
            }
            obj->Cleanup(NULL);
            if (pPerson && pPerson->GetSAnimator())
            {
                pPerson->GetSAnimator()->SetLastCostume(lastCostume);
            }
            location.CenterOnTile();
            obj->Place(location, level, NULL, 0);
            obj->ForceLocation();
        }
        return StartFireAtObjectLoc(obj, fireSel);
    }
    return kFalseComplete;
}

TreeReturnCode cXObject::TryCreateObject(StackElem* elem, XPrimParam* param)
{
    ObjSelector* selector;
    int guid;
    if (param->createObject.GetCreateNeighborInStackObj())
    {
        selector = GetNeighborhood()->GetNeighborSelector(elem->fObjectID);
    }
    else if (param->createObject.GetUseGUID())
    {
        guid = fTemp[1];
        guid <<= 16;
        guid |= fTemp[2] & 0xFFFF;
        selector = GetObjectFolder()->GetSelectorByGUID(guid);
    }
    else
    {
        guid = param->createObject.guid;
        TREE_ERROR_IF(guid == 0, kTreeErrorUnknown12);
        selector = GetObjectFolder()->GetSelectorByGUID(guid);
        GuidIsOk(param->createObject.guid);
    }
    if (selector == NULL)
    {
        return kFalseComplete;
    }
    ObjectFolder* const pFolder = GetObjectFolder();
    bool bLoaded = pFolder->ForceDataPreload(selector, false);
    if (!bLoaded)
    {
        if (TreeSim::sInMainSim)
        {
            return kEngaged;
        }
    }
    int level = fLevel;
    FTilePt loc;
    cXObject* top = NULL;
    int slotNum = 0;
    bool place = true;
    unsigned short requiredRoom = Room::kInvalidRoomID;
    int wallCheck = -1;
    switch (param->createObject.where)
    {
        case kCreateBesideMeInLocalDirection:
        {
            signed short dir;
            if (InterpValue(kOwnerLocal, param->createObject.local, NULL, NULL, &dir, NULL) == kError)
            {
                return kError;
            }
            int xoff = 0;
            int yoff = -1;
            CardinalRotateCoords<int>((dir + fData[kObjDataDirection]) % kTileDirectionCount, xoff, yoff);
            loc = fLocation;
            loc += FTilePt(xoff, yoff);
            wallCheck = (dir + fData[kObjDataDirection] + 4) % kTileDirectionCount;
            break;
        }
        case kCreateInFrontOfMe:
            loc = fLocation;
            loc += FTilePt(fData[kObjDataDirection]);
            break;
        case kCreateUnknown1:
            loc = fLocation;
            top = this;
            break;
        case kCreateOnMe:
            loc = fLocation;
            top = this;
            break;
        case kCreateInFrontOfStackObj:
        {
            cXObject* stackObj = GetObjectFromID(elem->fObjectID);
            if (stackObj)
            {
                level = stackObj->GetLevel();
                loc = stackObj->GetLocation();
                loc += FTilePt(stackObj->fData[kObjDataDirection]);
                requiredRoom = stackObj->GetRoom();
            }
            else
            {
                return kFalseComplete;
            }
            break;
        }
        case kCreateOnStackObj:
        {
            cXObject* stackObj = GetObjectFromID(elem->fObjectID);
            top = stackObj;
            if (stackObj)
            {
                level = stackObj->GetLevel();
                stackObj->GetLocation(&loc);
                slotNum = 0;
                requiredRoom = stackObj->GetRoom();
            }
            else
            {
                return kFalseComplete;
            }
            break;
        }
        case kCreateAtMyLocation:
            loc = fLocation;
            break;
        case kCreateAtParam0Object:
        {
            TREE_ERROR_IF(elem->fNumParams == 0, kTreeErrorBadParam);
            cXObject* obj = GetObjectFromID(elem->GetParams()[0]);
            if (obj == NULL)
            {
                return kFalseComplete;
            }
            level = obj->GetLevel();
            obj->GetLocation(&loc);
            break;
        }
        case kCreateAtLocalObject:
        {
            TREE_ERROR_IF(param->createObject.local < 0 || param->createObject.local >= elem->fNumLocalVars,
                          kTreeErrorBadParam);
            cXObject* obj = GetObjectFromID(elem->GetLocals()[param->createObject.local]);
            if (obj == NULL)
            {
                return kFalseComplete;
            }
            level = obj->GetLevel();
            obj->GetLocation(&loc);
            break;
        }
        case kCreateOutOfWorld:
            level = 1;
            loc.Set(-1, -1);
            place = false;
            break;
    }
    CTilePt cloc(loc, level);
    if (param->createObject.GetNoDuplicate())
    {
        ObjectIterator oi(cloc, ObjectIterator::kAll);
        while (!oi.finished())
        {
            if ((*oi)->GetSelector() == selector)
            {
                return kFalseComplete;
            }
            ++oi;
        }
    }
    if (param->createObject.GetEmptyTilesOnly())
    {
        ObjectIterator oi(cloc, ObjectIterator::kAll);
        if (!oi.finished())
        {
            return kFalseComplete;
        }
    }
    if (place)
    {
        if (GetFixedWorld()->OutOfBounds(CTilePt(loc, 0)))
        {
            return kFalseComplete;
        }
        if (GetFixedWorld()->GetFlags(cloc) & kTileFlagNotRoutable)
        {
            return kFalseComplete;
        }
        if (requiredRoom != Room::kInvalidRoomID && requiredRoom != GetFixedWorld()->GetRoom(cloc))
        {
            return kFalseComplete;
        }
    }
    if (wallCheck != -1)
    {
        int wallBlockFlags = GetWallBlockFlagsAtTile(cloc, wallCheck);
        if (wallBlockFlags & (1 << kTileDirectionNorth))
        {
            return kFalseComplete;
        }
    }
    signed short newObjectID = fModule->MakeNewOutOfWorldObject(selector, NULL);
    if (newObjectID == 0)
    {
        return kFalseComplete;
    }
    cXObject* newObj = GetObjectFromID(newObjectID);
    if (param->createObject.GetUseDirectionOfStackObj())
    {
        cXObject* stackObj = GetObjectFromID(elem->fObjectID);
        if (stackObj)
        {
            int dir = stackObj->GetData(kObjDataDirection);
            for (int cnt = 0; cnt < 4; cnt++)
            {
                if (dir == newObj->GetData(kObjDataDirection))
                {
                    break;
                }
                newObj->Turn(1);
            }
        }
    }
    if (place)
    {
        cXMTObject* mtObj = NULL;
        if (newObj->IsMultiTile())
        {
            mtObj = newObj->GetMTObject();
        }
        if (mtObj && mtObj->IsDynamic())
        {
            loc.x.SetFrac(8);
            loc.y.SetFrac(8);
        }
        if (!newObj->CanPlace(loc, level, top, slotNum))
        {
            bool bCanPlace = false;
            if (newObj->GetSelector()->GetIsPerson())
            {
                bCanPlace = TryFindSafeLocForSim(newObj, loc, level, top, slotNum);
            }
            if (!bCanPlace)
            {
                fModule->KillObject(newObjectID);
                return kFalseComplete;
            }
        }
        newObj->Place(loc, level, top, slotNum);
        if (mtObj && mtObj->IsDynamic())
        {
            mtObj->MergeInPlace();
        }
    }
    if (param->createObject.GetCreateNeighborInStackObj())
    {
        cXPerson* person = newObj->GetPerson();
        if (person && person->IsVisitor())
        {
            Behavior* b = person->GetBehavior();
            signed short initVisitorTree = b->GetTreeIDByName("init visitor");
            if (initVisitorTree != 0)
            {
                person->RunOneTickTree(b, person->GetID(), initVisitorTree, NULL);
            }
        }
    }
    if (param->createObject.GetPassMyIDAndStackObjID())
    {
        TREE_ERROR_IF(param->createObject.GetPassTemp0(), kTreeErrorUnknown55);
        if (newObj->GetStackSize() > 0)
        {
            StackElem* newElem = newObj->GetNthElem(0);
            if (newElem)
            {
                newElem->GetParams()[0] = GetID();
                newElem->fObjectID = elem->fObjectID;
            }
        }
    }
    else if (param->createObject.GetPassTemp0())
    {
        if (newObj->GetStackSize() > 0)
        {
            StackElem* newElem = newObj->GetNthElem(0);
            if (newElem)
            {
                newElem->GetParams()[0] = fTemp[0];
            }
        }
    }
    elem->fObjectID = newObjectID;
    return kTrueComplete;
}

TreeReturnCode cXObject::TryPreloadObject(StackElem* elem, XPrimParam* param)
{
    ObjectFolder* const pFolder = GetObjectFolder();
    if (param->preloadObject.GetUnload())
    {
        pFolder->FreeUnusedData();
        return kTrueComplete;
    }
    if (param->preloadObject.guid)
    {
        ObjSelector* selector = pFolder->GetSelectorByGUID(param->preloadObject.guid);
        if (selector)
        {
            bool bLoaded = pFolder->ForceDataPreload(selector, false);
            if (!bLoaded)
            {
                return kEngaged;
            }
            return kTrueComplete;
        }
    }
    return kFalseComplete;
}

TreeReturnCode cXObject::TryDropOnto(StackElem* elem, XPrimParam* param)
{
    int sourceSlotNum;
    int destSlotNum;
    if (param->dropOnto.srcInStackVar == 0)
    {
        sourceSlotNum = param->dropOnto.src;
    }
    else
    {
        TREE_ERROR_IF(param->dropOnto.src < 0 || param->dropOnto.src >= elem->fNumParams, kTreeErrorBadParam);
        sourceSlotNum = elem->GetParams()[param->dropOnto.src];
    }
    if (param->dropOnto.destInStackVar == 0)
    {
        destSlotNum = param->dropOnto.dest;
    }
    else
    {
        TREE_ERROR_IF(param->dropOnto.dest < 0 || param->dropOnto.dest >= elem->fNumParams, kTreeErrorBadParam);
        destSlotNum = elem->GetParams()[param->dropOnto.dest];
    }
    ObjectSlot* sourceSlot = GetObjectSlot(sourceSlotNum);
    TREE_ERROR_IF(sourceSlot == NULL, kTreeErrorBadSlot);
    if (sourceSlot == NULL)
    {
        return kFalseComplete;
    }
    cXObject* destObj = GetObjectFromID(elem->fObjectID);
    TREE_ERROR_IF(destObj == NULL, kTreeErrorBadStackObject);
    if (destObj == NULL)
    {
        return kFalseComplete;
    }
    if (sourceSlot->GetObjectID() == 0)
    {
        return kFalseComplete;
    }
    cXObject* moveObj = GetObjectFromID(sourceSlot->GetObjectID());
    FTilePt bogus;
    bogus.Set(-1, -1);
    if (moveObj->CanPlace(bogus, 1, destObj, destSlotNum))
    {
        moveObj->Place(bogus, 1, destObj, destSlotNum);
        return kTrueComplete;
    }
    return kFalseComplete;
}

TreeReturnCode cXObject::TrySnapObject(StackElem* elem, XPrimParam* param)
{
    SnapObjectParam* sp = &param->snapObjectParam;
    signed short sourceObjectID = -1;
    signed short destObjectID = -1;
    signed short slotID = -1;
    signed short slotData;
    signed short slotOwner;
    if (InterpValue(sp->sourceObjectOwner, sp->sourceObjectData, NULL, NULL, &sourceObjectID, NULL) == kError)
    {
        return kError;
    }
    if (InterpValue(sp->destObjectOwner, sp->destObjectData, NULL, NULL, &destObjectID, NULL) == kError)
    {
        return kError;
    }
    GetShortComboValue(sp->slotLoc, &slotOwner, &slotData);
    if (InterpValue(slotOwner, slotData, NULL, NULL, &slotID, NULL) == kError)
    {
        return kError;
    }
    cXObject* sourceObj = GetObjectFromID(sourceObjectID);
    TREE_ERROR_IF(sourceObj == NULL, kTreeErrorUnknown51);
    cXObject* destObj = GetObjectFromID(destObjectID);
    TREE_ERROR_IF(destObj == NULL, kTreeErrorUnknown12);
    ObjectSlot* destSlot = destObj->GetObjectSlot(slotID);
    TREE_ERROR_IF(destSlot == NULL, kTreeErrorBadSlot);
    FTilePt bogus;
    bogus.Set(-1, -1);
    TreeReturnCode result;
    bool bSkipPlaceTest = false;
    cXPerson* pDstPerson = destObj->GetPerson();
    if (pDstPerson && pDstPerson->GetObjectSlot(0)->GetObjectID() == 0)
    {
        bSkipPlaceTest = true;
    }
    if (bSkipPlaceTest || sourceObj->CanPlace(bogus, 1, destObj, slotID))
    {
        sourceObj->Place(bogus, 1, destObj, slotID);
        result = kTrueComplete;
    }
    else
    {
        result = kFalseComplete;
    }
    cXPerson* person = sourceObj->GetPerson();
    if (result == kTrueComplete && person)
    {
        FTilePt newloc(destObj->GetLocation());
        int level = destObj->GetLevel();
        int dir = (destSlot->GetFacingDirection() + destObj->GetData(kObjDataDirection) + kTileDirectionCount) %
                  kTileDirectionCount;
        newloc.x.whole += (int)destSlot->GetXOffset();
        newloc.y.whole += (int)destSlot->GetYOffset();
        person->SetLocation(newloc, level);
        person->SetData(kObjDataDirection, dir);
        person->GetSAnimator()->SnapToGrid();
        person->GetSAnimator()->setAnimationDirectionToPersonDirection();
    }
    return result;
}

TreeReturnCode cXObject::TryBudget(StackElem* elem, XPrimParam* param)
{
    signed short amount;
    if (InterpValue(param->budget.amountOwner, param->budget.amountData, NULL, NULL, &amount, NULL) == kError)
    {
        return kError;
    }
    int curAmount = 0;
    switch (param->budget.budgetType)
    {
        case kBudgetFunds:
            curAmount = GetSimulator()->GetFunds();
            break;
        case kBudgetPetPoints:
            curAmount = 0;
            break;
        case kBudgetAspirationPoints:
            curAmount = GetNeighborhood()->GetTotalAspirationPoints();
            break;
        case kBudgetUnknown3:
            curAmount = 0;
            break;
        case kBudgetUnknown4:
            curAmount = 0;
            break;
    }
    if (param->budget.GetSubtract())
    {
        amount = -amount;
    }
    if (amount > 0 || curAmount + amount >= 0)
    {
        if (!param->budget.GetJustTest())
        {
            switch (param->budget.budgetType)
            {
                case kBudgetFunds:
                    GetSimulator()->AddFunds(amount);
                    break;
                case kBudgetPetPoints:
                    break;
                case kBudgetAspirationPoints:
                    GetNeighborhood()->SetTotalAspirationPoints(curAmount + amount);
                    break;
                case kBudgetUnknown3:
                    break;
                case kBudgetUnknown4:
                    break;
            }
        }
        return kTrueComplete;
    }
    return kFalseComplete;
}

TreeReturnCode cXObject::TrySetToNext(StackElem* elem, XPrimParam* param)
{
    const signed short* dest;
    if (InterpValue(param->setToNext.GetTargetOwner(), param->setToNext.GetTargetData(), &dest, NULL, NULL, NULL) ==
        kError)
    {
        return kError;
    }
    TREE_ERROR_IF(dest == NULL, kTreeErrorNullVariable);
    signed short srchType = param->setToNext.GetSearchType();
    bool skipNonInteractionLeads = param->setToNext.GetSkipNonLeads();
    if (srchType == kNextObjectInWorld)
    {
        skipNonInteractionLeads = false;
    }
    cXObject* obj;
    switch (srchType)
    {
        case kNextUnknown10:
            return kFalseComplete;
        case kNextPartOfMultiTile:
        {
            obj = GetObjectFromID(*dest);
            if (obj)
            {
                if (obj->IsMultiTile())
                {
                    cXMTObject* mtobj = obj->GetMTObject();
                    if (skipNonInteractionLeads)
                    {
                        cXMTObject* mtobj_start = mtobj;
                        do
                        {
                            if (mtobj->fMultiNext)
                            {
                                mtobj = mtobj->fMultiNext;
                            }
                            else
                            {
                                mtobj = mtobj->fLeadObject;
                            }
                            if (mtobj == mtobj_start)
                            {
                                return kFalseComplete;
                            }
                        } while (mtobj != mtobj_start && !mtobj->IsInteractionTile(false));
                    }
                    else
                    {
                        mtobj = mtobj->fMultiNext ? mtobj->fMultiNext : mtobj->fLeadObject;
                    }
                    if (!mtobj)
                    {
                        InterpWriteValue(param->setToNext.GetTargetOwner(), param->setToNext.GetTargetData(), &dest, 0);
                        return kFalseComplete;
                    }
                    InterpWriteValue(param->setToNext.GetTargetOwner(), param->setToNext.GetTargetData(), &dest,
                                     mtobj->GetID());
                    return kTrueComplete;
                }
                InterpWriteValue(param->setToNext.GetTargetOwner(), param->setToNext.GetTargetData(), &dest,
                                 obj->GetID());
                return kTrueComplete;
            }
            InterpWriteValue(param->setToNext.GetTargetOwner(), param->setToNext.GetTargetData(), &dest, 0);
            return kFalseComplete;
        }
        case kNextNeighborID:
        {
            Neighborhood* n = GetNeighborhood();
            InterpWriteValue(param->setToNext.GetTargetOwner(), param->setToNext.GetTargetData(), &dest,
                             n->GetNextNeighborID(*dest));
            return (TreeReturnCode)(*dest != 0);
        }
        case kNextNeighborOfType:
        {
            Neighborhood* n = GetNeighborhood();
            InterpWriteValue(param->setToNext.GetTargetOwner(), param->setToNext.GetTargetData(), &dest,
                             n->GetNextNeighborID(*dest));
            while (*dest != 0)
            {
                Neighbor* nb = n->FindNeighborByID(*dest);
                if (nb)
                {
                    int guid = nb->GetSelector()->GetGUID();
                    if (param->setToNext.GetGuidFromTemps())
                    {
                        int guidFromTemps = fTemp[1];
                        guidFromTemps <<= 16;
                        guidFromTemps |= fTemp[2] & 0xFFFF;
                        if (guidFromTemps == param->setToNext.guid)
                        {
                            return kTrueComplete;
                        }
                    }
                    if (guid == param->setToNext.guid)
                    {
                        return kTrueComplete;
                    }
                }
                InterpWriteValue(param->setToNext.GetTargetOwner(), param->setToNext.GetTargetData(), &dest,
                                 n->GetNextNeighborID(*dest));
            }
            return kFalseComplete;
        }
        case kNextObjectOnSameTile:
        {
            if (*dest == 0)
            {
                return kFalseComplete;
            }
            obj = GetObjectFromID(*dest);
            TREE_ERROR_IF(!obj, kTreeErrorUnknown51);
            if (!obj || !obj->IsInWorld())
            {
                return kFalseComplete;
            }
            CTilePt pt(obj->fLocation, obj->fLevel);
            ObjectIterator begin(pt, ObjectIterator::kAll);
            ObjectIterator i(begin);
            bool found = false;
            for (; !i.finished(); ++i)
            {
                if (*dest == (*i)->GetID())
                {
                    found = true;
                    break;
                }
            }
            if (!found)
            {
                for (i = begin; !i.finished(); ++i)
                {
                    GetObjectFromID((*i)->GetID());
                }
                return kFalseComplete;
            }
            if (skipNonInteractionLeads)
            {
                do
                {
                    ++i;
                    if (i.finished())
                    {
                        i = begin;
                    }
                    if (*dest == (*i)->GetID())
                    {
                        return kFalseComplete;
                    }
                } while (!(*i)->IsInteractionTile(true));
            }
            else
            {
                ++i;
                if (i.finished())
                {
                    i = begin;
                }
            }
            InterpWriteValue(param->setToNext.GetTargetOwner(), param->setToNext.GetTargetData(), &dest, (*i)->GetID());
            return kTrueComplete;
        }
        case kNextObjectAdjacentToLocal:
        {
            obj = GetObjectFromID(*dest);
            int local = param->setToNext.local;
            TREE_ERROR_IF(local < 0 || local >= elem->fNumLocalVars, kTreeErrorBadParam);
            cXObject* center = GetObjectFromID(elem->GetLocals()[local]);
            TREE_ERROR_IF(!center, kTreeErrorUnknown10);
            CTilePt centerLoc = center->GetCTilePt();
            CTilePt relLoc;
            bool first;
            if (obj)
            {
                first = false;
                relLoc = obj->GetCTilePt() - centerLoc;
            }
            else
            {
                first = true;
                relLoc.Set(1, 0, centerLoc.GetLevel());
            }
            for (;;)
            {
                if (!first)
                {
                    if (relLoc.GetX() > 0)
                    {
                        relLoc.Set(0, 1);
                    }
                    else if (relLoc.GetX() < 0)
                    {
                        relLoc.Set(0, -1);
                    }
                    else if (relLoc.GetY() > 0)
                    {
                        relLoc.Set(-1, 0);
                    }
                    else if (relLoc.GetY() < 0)
                    {
                        break;
                    }
                    else
                    {
                        break;
                    }
                }
                first = false;
                CTilePt adjLoc(centerLoc);
                adjLoc += relLoc;
                if (!GetFixedWorld()->OutOfGrid(adjLoc))
                {
                    obj = GetObjectFromID(GetObjectModule()->GetTileObjectID(adjLoc));
                    bool ok;
                    if (skipNonInteractionLeads)
                    {
                        ok = obj && obj->GetRoom() == center->GetRoom() && obj->IsInteractionTile(true);
                    }
                    else
                    {
                        ok = obj && obj->GetRoom() == center->GetRoom();
                    }
                    if (ok)
                    {
                        InterpWriteValue(param->setToNext.GetTargetOwner(), param->setToNext.GetTargetData(), &dest,
                                         obj->GetID());
                        return kTrueComplete;
                    }
                }
            }
            return kFalseComplete;
        }
        case kNextPerson:
        {
            int iNumPeople = fModule->GetNumPeople();
            int i;
            if (*dest == 0)
            {
                i = 0;
            }
            else
            {
                for (i = 0; i < iNumPeople; i++)
                {
                    if (*dest == fModule->GetPeople(i)->GetID())
                    {
                        i++;
                        break;
                    }
                }
            }
            if (i == iNumPeople)
            {
                InterpWriteValue(param->setToNext.GetTargetOwner(), param->setToNext.GetTargetData(), &dest, 0);
            }
            else
            {
                InterpWriteValue(param->setToNext.GetTargetOwner(), param->setToNext.GetTargetData(), &dest,
                                 fModule->GetPeople(i)->GetID());
            }
            if (*dest == 0)
            {
                return kFalseComplete;
            }
            return kTrueComplete;
        }
        case kNextObjectOfType:
        {
            ObjSelector* sel;
            if (param->setToNext.GetGuidFromTemps())
            {
                int guidFromTemps = fTemp[1];
                guidFromTemps <<= 16;
                guidFromTemps |= fTemp[2] & 0xFFFF;
                sel = GetObjectFolder()->GetSelectorByGUID(guidFromTemps);
            }
            else
            {
                sel = GetObjectFolder()->GetSelectorByGUID(param->setToNext.guid);
            }
            int iNumObjects = fModule->GetNumObjects();
            int i = *dest - 1;
            if (i >= (unsigned int)iNumObjects)
            {
                i = 0;
            }
            else
            {
                i++;
            }
            for (; i < iNumObjects; i++)
            {
                cXObject* o = fModule->GetObject(i);
                if (skipNonInteractionLeads)
                {
                    if (o && o->GetSelector() == sel && o->IsInteractionTile(true))
                    {
                        break;
                    }
                }
                else
                {
                    if (o && o->GetSelector() == sel)
                    {
                        break;
                    }
                }
            }
            if (i >= iNumObjects)
            {
                InterpWriteValue(param->setToNext.GetTargetOwner(), param->setToNext.GetTargetData(), &dest, 0);
            }
            else
            {
                InterpWriteValue(param->setToNext.GetTargetOwner(), param->setToNext.GetTargetData(), &dest, i + 1);
            }
            if (*dest == 0)
            {
                return kFalseComplete;
            }
            return kTrueComplete;
        }
        case kNextNeighborHouse:
        {
            int iNumHouses = GetNeighborhood()->GetNumNeighborHouses();
            int i = 0;
            int iHouse = 0;
            if (*dest != 0)
            {
                for (; i < iNumHouses; i++)
                {
                    iHouse = GetNeighborhood()->GetNeighborHouseByIndex(i);
                    if (iHouse == *dest)
                    {
                        i++;
                        if (i >= iNumHouses)
                        {
                            i = 0;
                        }
                        iHouse = GetNeighborhood()->GetNeighborHouseByIndex(i);
                        break;
                    }
                }
            }
            else
            {
                iHouse = GetNeighborhood()->GetNeighborHouseByIndex(0);
            }
            if (i == iNumHouses)
            {
                return kFalseComplete;
            }
            InterpWriteValue(param->setToNext.GetTargetOwner(), param->setToNext.GetTargetData(), &dest, iHouse);
            return kTrueComplete;
        }
        default:
            if (*dest != 0)
            {
                obj = GetObjectFromID(*dest);
                if (obj)
                {
                    obj = obj->GetNext();
                }
            }
            else
            {
                obj = GetFirst();
            }
            if (obj)
            {
                if (skipNonInteractionLeads)
                {
                    switch (srchType)
                    {
                        case kNextObject:
                            while (obj && !obj->IsInteractionTile(true))
                            {
                                obj = obj->GetNext();
                            }
                            break;
                        case kNextNonPerson:
                            while (obj && (obj->GetType() == kObjTypePerson || !obj->IsInteractionTile(true)))
                            {
                                obj = obj->GetNext();
                            }
                            break;
                        case kNextObjectWithCategory:
                        {
                            signed short category = elem->GetParams()[0];
                            while (obj && (category != obj->GetData(kObjDataCategory) || !obj->IsInteractionTile(true)))
                            {
                                obj = obj->GetNext();
                            }
                            break;
                        }
                        default:
                            TREE_ERROR(kTreeErrorBadSearchType) return kError;
                    }
                }
                else
                {
                    switch (srchType)
                    {
                        case kNextObject:
                            break;
                        case kNextNonPerson:
                            while (obj && obj->GetType() == kObjTypePerson)
                            {
                                obj = obj->GetNext();
                            }
                            break;
                        case kNextObjectWithCategory:
                        {
                            signed short category = elem->GetParams()[0];
                            while (obj && category != obj->GetData(kObjDataCategory))
                            {
                                obj = obj->GetNext();
                            }
                            break;
                        }
                        case kNextObjectInWorld:
                            while (obj && !obj->IsInWorld())
                            {
                                obj = obj->GetNext();
                            }
                            break;
                        default:
                            TREE_ERROR(kTreeErrorBadSearchType) return kError;
                    }
                }
            }
            if (obj)
            {
                InterpWriteValue(param->setToNext.GetTargetOwner(), param->setToNext.GetTargetData(), &dest,
                                 obj->GetID());
                return kTrueComplete;
            }
            return kFalseComplete;
    }
}

TreeReturnCode cXObject::TryFindFunctionalObject(StackElem* elem, XPrimParam* param)
{
    int scoreField;
    ObjEntryPoint ep;
    switch (param->findFunctionalObject.whichFunction)
    {
        case kFunctionClean:
            scoreField = kObjDataDirtyLevel;
            ep = kOEP_clean;
            break;
        case kFunctionDispose:
            scoreField = kObjDataDisposeScore;
            ep = kOEP_dispose;
            break;
        case kFunctionEatingSurface:
            scoreField = kObjDataEatingSurfaceScore;
            ep = kOEP_eatingSurface;
            break;
        case kFunctionSit:
            scoreField = -1;
            ep = kOEP_sit;
            break;
        case kFunctionSurface:
            scoreField = kObjDataSurfaceScore;
            ep = kOEP_surface;
            break;
        case kFunctionWashDish:
            scoreField = kObjDataWashDishScore;
            ep = kOEP_washDish;
            break;
        case kFunctionServingSurface:
            scoreField = kObjDataServingSurfaceScore;
            ep = kOEP_servingSurface;
            break;
        case kFunctionPrep:
            scoreField = kObjDataPrepScore;
            ep = kOEP_prep;
            break;
        case kFunctionCook:
            scoreField = kObjDataCookScore;
            ep = kOEP_cook;
            break;
        case kFunctionRepair:
            scoreField = kObjDataRepairState;
            ep = kOEP_repair;
            break;
        case kFunctionGardening:
            scoreField = kObjDataGardeningScore;
            ep = kOEP_gardening;
            break;
        case kFunctionWeatherEffects:
            scoreField = -1;
            ep = kOEP_weatherEffects;
            break;
        default:
            return kFalseComplete;
    }
    cXObject* srch;
    cXObject* best = NULL;
    float bestScore = 0.0f;
    for (srch = GetFirst(); srch != NULL; srch = srch->GetNext())
    {
        if (srch->GetData(kObjDataLockoutCount) > 0)
        {
            continue;
        }
        if (srch->IsBurning())
        {
            continue;
        }
        ObjFnTable* fnTable = srch->GetFnTable();
        signed short fnTreeID = fnTable->GetTreeID(ep);
        if (fnTreeID == 0)
        {
            continue;
        }
        if (scoreField == -1)
        {
            SetData(kObjDataScore, 50);
        }
        else
        {
            signed short value = srch->GetData(scoreField);
            SetData(kObjDataScore, value);
            if (value == 0)
            {
                continue;
            }
        }
        signed short fnCheckTreeID = fnTable->GetCheckTreeID(ep);
        if (fnCheckTreeID != 0)
        {
            bool avail = RunCheckTree(srch->GetBehavior(), srch->GetID(), fnCheckTreeID, NULL);
            if (!avail)
            {
                continue;
            }
            if (GetData(kObjDataScore) == 0)
            {
                continue;
            }
        }
        float score = GetData(kObjDataScore);
        float dist = CalcShortDistance(srch);
        score -= dist * gFunctionalScoreDistanceAttenuation;
        if (score < 1.0f)
        {
            score = 1.0f;
        }
        if (score > bestScore)
        {
            best = srch;
            bestScore = score;
        }
    }
    if (best != NULL)
    {
        elem->fObjectID = best->GetID();
        return kTrueComplete;
    }
    return kFalseComplete;
}

TreeReturnCode cXObject::TryCallFunctionalTree(StackElem* elem, XPrimParam* param)
{
    cXObject* obj = GetObjectFromID(elem->fObjectID);
    TREE_ERROR_IF(obj == NULL, kTreeErrorBadStackObject);
    ObjEntryPoint ep;
    switch (param->callFunctionalTree.whichFunction)
    {
        case kFunctionGardening:
            ep = kOEP_gardening;
            break;
        case kFunctionPrep:
            ep = kOEP_prep;
            break;
        case kFunctionCook:
            ep = kOEP_cook;
            break;
        case kFunctionSurface:
            ep = kOEP_surface;
            break;
        case kFunctionDispose:
            ep = kOEP_dispose;
            break;
        case kFunctionFood:
            ep = kOEP_food;
            break;
        case kFunctionPickupFromSlot:
            ep = kOEP_pickupFromSlot;
            break;
        case kFunctionWashDish:
            ep = kOEP_washDish;
            break;
        case kFunctionEatingSurface:
            ep = kOEP_eatingSurface;
            break;
        case kFunctionSit:
            ep = kOEP_sit;
            break;
        case kFunctionStand:
            ep = kOEP_stand;
            break;
        case kFunctionServingSurface:
            ep = kOEP_servingSurface;
            break;
        case kFunctionClean:
            ep = kOEP_clean;
            break;
        case kFunctionRepair:
            ep = kOEP_repair;
            break;
        case kFunctionWeatherEffects:
            ep = kOEP_weatherEffects;
            break;
        case kFunctionListenForInput:
            ep = kOEP_listenForInput;
            break;
        default:
            return kFalseComplete;
    }
    signed short treeID = obj->GetTreeID(ep);
    signed short stackParams[8] = { fTemp[0], fTemp[1], fTemp[2], fTemp[3] };
    if (treeID != 0 && GosubObjectTree(obj, stackParams, treeID, param->callFunctionalTree.GetChangeIcon()))
    {
        return kStackLoaded;
    }
    return kFalseComplete;
}

TreeReturnCode cXObject::TryGenericSimCall(StackElem* elem, XPrimParam* param)
{
    TreeReturnCode result = kTrueComplete;
    switch (param->genericSimCall.call)
    {
        case kSimCallHurricane:
            GetWeatherManager()->SetWeatherState("hurricane", 2, false);
            break;
        case kSimCallSwapContainers:
        {
            cXPerson* PersonA = GetPerson();
            TREE_ERROR_IF(!PersonA, kTreeErrorNotAPerson);
            cXObject* PersonBObj = GetObjectFromID(elem->fObjectID);
            TREE_ERROR_IF(!PersonBObj, kTreeErrorBadStackObject);
            cXPerson* PersonB = PersonBObj->GetPerson();
            TREE_ERROR_IF(!PersonB, kTreeErrorNotAPerson);
            cXObject* objA = GetObjectFromID(GetData(kObjDataContainerID));
            TREE_ERROR_IF(!objA, kTreeErrorBadStackObject);
            cXObject* objB = GetObjectFromID(PersonBObj->GetData(kObjDataContainerID));
            // RETAIL BUG: tests objA again instead of objB; a null objB is passed on to CanPlace/GetObjectSlot.
            TREE_ERROR_IF(!objA, kTreeErrorBadStackObject);
            signed short d1 = PersonA->GetData(kObjDataDirection);
            signed short d2 = PersonB->GetData(kObjDataDirection);
            PersonA->Pickup();
            PersonB->Pickup();
            FTilePt bogus;
            bogus.Set(-1, -1);
            if (PersonA->CanPlace(bogus, 1, objB, 0))
            {
                PersonA->Place(bogus, 1, objB, 0);
            }
            if (PersonB->CanPlace(bogus, 1, objA, 0))
            {
                PersonB->Place(bogus, 1, objA, 0);
            }
            PersonA->SetData(kObjDataDirection, d2);
            PersonB->SetData(kObjDataDirection, d1);
            PersonA->GetSAnimator()->SnapToGrid();
            PersonB->GetSAnimator()->SnapToGrid();
            float xdisp = 0.0f;
            float ydisp = 0.0f;
            float dirDisp = 0.0f;
            ObjectSlot* slot = objB->GetObjectSlot(0);
            if (slot)
            {
                float slotx = slot->GetXOffset();
                float sloty = slot->GetYOffset();
                CardinalRotateCoords<float>(objB->GetData(kObjDataDirection), slotx, sloty);
                xdisp += slotx;
                ydisp += sloty;
                PersonA->GetSAnimator()->SetAnimDisplacements(xdisp, ydisp, dirDisp);
            }
            slot = objA->GetObjectSlot(0);
            if (slot)
            {
                float slotx = slot->GetXOffset();
                float sloty = slot->GetYOffset();
                CardinalRotateCoords<float>(objA->GetData(kObjDataDirection), slotx, sloty);
                xdisp += slotx;
                ydisp += sloty;
                PersonB->GetSAnimator()->SetAnimDisplacements(xdisp, ydisp, dirDisp);
            }
            break;
        }
        case kSimCallDeathTombstone:
        {
            cXObject* obj = GetObjectFromID(elem->fObjectID);
            cXPerson* pPerson = obj->GetPerson();
            if (pPerson)
            {
                if (pPerson == _globals.GetSelectedPerson())
                {
                    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_DEATH_TOMBSTONE_PLAYER1);
                    break;
                }
                TREE_ERROR(kTreeErrorUnknown20) return kError;
            }
            TREE_ERROR(kTreeErrorNotAPerson) return kError;
        }
        case kSimCallChangeActionIcon:
        {
            cXObject* obj = GetObjectFromID(elem->fObjectID);
            TREE_ERROR_IF(!obj, kTreeErrorUnknown10);
            cXPerson* person = GetPerson();
            TREE_ERROR_IF(!person, kTreeErrorNotAPerson);
            Interaction& action = person->GetCurrentAction();
            if (action.HasID())
            {
                action.SetIconObject(obj);
            }
            break;
        }
        case kSimCallAddToFamily:
        {
            result = kFalseComplete;
            Neighborhood* ng = GetNeighborhood();
            Neighbor* n = ng->FindNeighborByID(elem->fObjectID);
            TREE_ERROR_IF(!n, kTreeErrorBadNeighbor);
            signed short oldFamilyNum = n->GetNeighborPersonData(Neighbor::kNeighborDataFamilyNum);
            Family* f;
            if (fTemp[1] > 0)
            {
                f = ng->GetFamily(fTemp[1]);
                if (!f)
                {
                    f = ng->MakeNewFreePlayFamily(fTemp[1]);
                }
            }
            else
            {
                f = ng->GetFamily(_gd.GetSelectedFamily());
            }
            if (n->GetNeighborPersonData(Neighbor::kNeighborDataFamilyNum) != 0 && ng->RemoveFromFamily(n, true) != 0)
            {
                break;
            }
            if (ng->AddToFamily(n, f) != 0)
            {
                break;
            }
            n->SetNeighborPersonData(Neighbor::kNeighborDataOldFamilyNum, oldFamilyNum);
            Neighbor* dominantSpouse = ng->FindNeighborByID(fTemp[0]);
            cXPerson* person = n->GetPerson();
            if (dominantSpouse && person && person->GetSimType() == PersistentData::kAdult)
            {
                n->GetSelector()->SetUserLastName(dominantSpouse->GetSelector()->GetUserLastName());
                if (person)
                {
                    CasSimDescription* pSimDesc = person->GetNonCostumedSimDescription();
                    if (pSimDesc)
                    {
                        ewcsncpy(pSimDesc->m_lastName, dominantSpouse->GetSelector()->GetUserLastName().c_str(),
                                 CasSimDescription::kMaxNameLength);
                    }
                }
            }
            result = kTrueComplete;
            break;
        }
        case kSimCallMergeFamilyAssets:
        {
            result = kFalseComplete;
            Neighborhood* ng = GetNeighborhood();
            Family* oldFamily = ng->GetFamily(fTemp[0]);
            Family* playerFam = ng->GetFamily(_gd.GetSelectedFamily());
            if (playerFam && oldFamily)
            {
                GetSimulator()->AddFunds(oldFamily->GetNetWorth());
                playerFam->GetInventory()->MergeInventories(oldFamily->GetInventory());
                result = kTrueComplete;
            }
            break;
        }
        case kSimCallRemoveFromFamily:
        {
            result = kFalseComplete;
            Neighborhood* ng = GetNeighborhood();
            Neighbor* n = ng->FindNeighborByID(elem->fObjectID);
            TREE_ERROR_IF(!n, kTreeErrorBadNeighbor);
            if (ng->RemoveFromFamily(n, false) == 0)
            {
                result = kTrueComplete;
            }
            break;
        }
        case kSimCallStartLoadingScreen:
            if (fTemp[0] != 0)
            {
                LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode_to_lot);
                return kTrueComplete;
            }
            if (!LoadingScreenStateMachine::LoadInProgress())
            {
                LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode_to_lot);
                return kGlobalEngaged;
            }
            if (LoadingScreenStateMachine::GetSingleton()->IsIrisTransitionInComplete())
            {
                return kTrueComplete;
            }
            return kGlobalEngaged;
        case kSimCallFinishLoadingScreen:
            _gd.m_pLiveMode->m_waitTimer = 0.0f;
            LoadingScreenStateMachine::LoadFinishing();
            break;
        case kSimCallSetPauseMenuLockout:
            _globals.m_pauseMenuLockout = fTemp[0] != 0;
            break;
        case kSimCallDisableBuyAndBuild:
            fModule->DisableBuyAndBuild(this);
            break;
        case kSimCallEnableBuyAndBuild:
            fModule->EnableBuyAndBuild(this);
            break;
        case kSimCallCleanupPeople:
        {
            cXObject* obj = GetObjectFromID(elem->fObjectID);
            TREE_ERROR_IF(!obj, kTreeErrorUnknown10);
            fModule->CleanupPeople(obj);
            break;
        }
        case kSimCallSetRadioStation:
            GetSimulator()->SetGlobal(cSimulator::kSimGlobalRadioStation, fTemp[0]);
            break;
        case kSimCallSetFootprintMask:
        {
            cXPerson* person = GetPerson();
            TREE_ERROR_IF(!person, kTreeErrorNotAPerson);
            person->SetPersonData(cXPerson::kPersonDataFootprintMask, fTemp[0]);
            person->SetPersonData(cXPerson::kPersonDataFootprintExtensions, 0);
            if (fTemp[0] == 0)
            {
                person->ComputeRect(person->fLocation, &person->fRect);
            }
            break;
        }
        case kSimCallPlaySequence:
        {
            SequenceManager* sm = SequenceManager::GetSingleton();
            if (fTemp[0] == 0)
            {
                sm->StartSequence(SequenceManager::eSEQUENCE_CATAMARAN);
                fTemp[0] = -1;
                return kGlobalEngaged;
            }
            else if (fTemp[0] == 1)
            {
                sm->StartSequence(SequenceManager::eSEQUENCE_RADIORESCUE);
                fTemp[0] = -2;
                return kGlobalEngaged;
            }
            else if (fTemp[0] == -1)
            {
                if (sm->IsSequenceComplete(SequenceManager::eSEQUENCE_CATAMARAN))
                {
                    fTemp[0] = 0;
                    return kTrueComplete;
                }
                if (sm->IsSequenceStarted(SequenceManager::eSEQUENCE_CATAMARAN))
                {
                    return kGlobalEngaged;
                }
            }
            else if (fTemp[0] == -2)
            {
                if (sm->IsSequenceComplete(SequenceManager::eSEQUENCE_RADIORESCUE))
                {
                    fTemp[0] = 1;
                    return kTrueComplete;
                }
                if (sm->IsSequenceStarted(SequenceManager::eSEQUENCE_RADIORESCUE))
                {
                    return kGlobalEngaged;
                }
            }
            else if (fTemp[0] == 2)
            {
                _gd.m_pH2DTarget->TriggerGameOver();
            }
            return kTrueComplete;
        }
        case kSimCallSetFreeWillOverride:
            GetSimulator()->SetGlobal(cSimulator::kSimGlobalFreeWillOverride, fTemp[0]);
            break;
        case kSimCallSetDepreciation:
            GetSimulator()->SetGlobal(cSimulator::kSimGlobalDepreciationOff, fTemp[0] == 0);
            break;
        case kSimCallUnknown25:
            GetSimulator()->SetGlobal(cSimulator::kSimGlobalUnknown40, fTemp[0]);
            break;
        case kSimCallChangeSelectedSim:
            ChangeSelectedSimL();
            break;
        case kSimCallSetSelectedPerson:
        {
            cXObject* pObj = GetObjectModule()->GetObjectFromID(fTemp[0]);
            if (!pObj)
            {
                return kFalseComplete;
            }
            cXPerson* pPerson = pObj->GetPerson();
            if (pPerson)
            {
                GetEORGlobals()->SetSelectedPerson(pPerson);
                return (TreeReturnCode)(pPerson == GetEORGlobals()->_pSelectedSim);
            }
            return kFalseComplete;
        }
        case kSimCallShowAllObjectDialogs:
            return ShowAllObjectDialogs(elem, param);
        case kSimCallGotoWardrobe:
        {
            int enteringSimNeighborId = fTemp[2];
            result = kTrueComplete;
            int p1SelectedNeighborId = 0;
            if (_globals._pSelectedSim)
            {
                p1SelectedNeighborId = _globals._pSelectedSim->GetNeighborID();
            }
            if (_gd.m_pHUDTarget)
            {
                if (_gd.m_pHUDTarget->GetHudTransitionTarget() == HUDTarget::kHudTransitionUnknown3)
                {
                    result = kEngaged;
                }
                else
                {
                    UIDB::UIDBSetInt("CAS_mode", CasMediator::kCasModeInGame);
                    UIDB::UIDBSetInt("CAS_neighborID", enteringSimNeighborId);
                    int nGameTime = GetSimulator()->GetCurrentGameTime();
                    UIDB::UIDBSetInt("CAS_CurrentGameTime", nGameTime);
                    UIDB::UIDBSetInt("CAS_lotnumber", fTemp[1]);
                    UIDB::UIDBSetInt("PlayerNumber", 0);
                    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_WARDROBE);
                    _gd.SetInitialSimSelection(p1SelectedNeighborId);
                }
            }
            break;
        }
        case kSimCallIsObjectInWorld:
        {
            cXObject* obj = GetObjectModule()->GetObjectFromID(fTemp[0]);
            if (obj)
            {
                if (obj->IsInWorld())
                {
                    fTemp[1] = 1;
                }
                else
                {
                    fTemp[1] = 0;
                }
                result = kTrueComplete;
            }
            else
            {
                result = kFalseComplete;
            }
            break;
        }
        case kSimCallUnknown40:
            fTemp[0] = 0;
            result = kTrueComplete;
            break;
        case kSimCallUnknown41:
        {
            signed short playerNum = fTemp[0];
            TREE_ERROR_IF(playerNum != 0 && playerNum != 1, kTreeErrorUnknown20);
            cXPerson* pPerson = GetPerson();
            TREE_ERROR_IF(!pPerson, kTreeErrorUnknown76);
            result = kTrueComplete;
            break;
        }
        case kSimCallIsCameraDirectorIdle:
        {
            bool bControl = _globals.m_pCameraDirector->IsInControl();
            fTemp[0] = bControl != true;
            result = kTrueComplete;
            break;
        }
        case kSimCallCountModelessDialogs:
        {
            int numModelessDialogs = 0;
            if (_gd.m_pH2DTarget)
            {
                numModelessDialogs = _gd.m_pH2DTarget->CountModelessDialogs();
            }
            fTemp[0] = numModelessDialogs;
            result = kTrueComplete;
            break;
        }
        case kSimCallCleanupModelessDialogs:
            if (_gd.m_pH2DTarget)
            {
                _gd.m_pH2DTarget->CleanupModelessDialogs();
            }
            result = kTrueComplete;
            break;
        case kSimCallObjectActionMenu:
        {
            unsigned short id = elem->fObjectID;
            if (id != 0)
            {
                EGlobal& pGlobals = *GetEORGlobals();
                if (pGlobals._pSelectedSim && GetESimPerson() == pGlobals._pSelectedSim->GetESimPerson())
                {
                    InteractorModule::Interactor* pInteractor =
                        InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(
                            0, InteractorModule::INVALID_TYPE);
                    if (pInteractor)
                    {
                        if (fTemp[0] == -1)
                        {
                            pInteractor->StopInObjectMenu();
                        }
                        else
                        {
                            cXObject* pObj = GetObjectFromID(id);
                            if (pObj)
                            {
                                pInteractor->ExecuteObjectActionMenu(pObj);
                            }
                        }
                    }
                }
            }
            break;
        }
        case kSimCallAddAspirationPoints:
        {
            int totalPoints = GetNeighborhood()->GetTotalAspirationPoints();
            totalPoints += fTemp[0];
            GetNeighborhood()->SetTotalAspirationPoints(totalPoints);
            break;
        }
        case kSimCallIsMusicGenreEnabled:
            if (_globals.m_pOptionsRecon)
            {
                bool bEnabled = _globals.m_pOptionsRecon->GetIsMusicGenreEnabled(fTemp[7]);
                fTemp[7] = bEnabled;
            }
            result = kTrueComplete;
            break;
        case kSimCallSetTilesNonRoutable:
        {
            result = kFalseComplete;
            cXObject* obj = GetObjectModule()->GetObjectFromID(elem->fObjectID);
            TREE_ERROR_IF(!obj, kTreeErrorUnknown51);
            if (obj)
            {
                bool makeNonRouteAble = fTemp[0] != 0;
                int xSize = fTemp[1];
                int ySize = fTemp[2];
                TREE_ERROR_IF(xSize <= 0 || ySize <= 0, kTreeErrorUnknown20);
                if (xSize > 0 && ySize > 0)
                {
                    signed short direction = obj->GetData(kObjDataDirection);
                    CTilePt startTile(obj->GetLocation(), 0);
                    int minMaxX = 0;
                    int minMaxY = 0;
                    switch (direction)
                    {
                        case 0:
                            minMaxX = startTile.GetX() + (xSize - 1);
                            minMaxY = startTile.GetY() + (ySize - 1);
                            break;
                        case 2:
                            minMaxX = startTile.GetY() - (ySize - 1);
                            minMaxY = startTile.GetX() + (xSize - 1);
                            break;
                        case 4:
                            minMaxX = startTile.GetX() - (xSize - 1);
                            minMaxY = startTile.GetY() - (ySize - 1);
                            break;
                        case 6:
                            minMaxX = startTile.GetY() + (ySize - 1);
                            minMaxY = startTile.GetX() - (xSize - 1);
                            break;
                    }
                    bool inBounds = obj->IsInWorld() && minMaxX >= 0 && minMaxX <= GetFixedWorld()->GetXSize() &&
                                    minMaxY >= 0 && minMaxY <= GetFixedWorld()->GetYSize();
                    TREE_ERROR_IF(!inBounds, kTreeErrorOutOfWorldBounds);
                    if (inBounds)
                    {
                        for (int i = 0; i < xSize; i++)
                        {
                            for (int j = 0; j < ySize; j++)
                            {
                                int x = startTile.GetX();
                                int y = startTile.GetY();
                                switch (direction)
                                {
                                    case 0:
                                        x += i;
                                        y += j;
                                        break;
                                    case 2:
                                        x -= j;
                                        y += i;
                                        break;
                                    case 4:
                                        x -= i;
                                        y -= j;
                                        break;
                                    case 6:
                                        x += j;
                                        y -= i;
                                        break;
                                }
                                CTilePt tile(x, y, 0);
                                signed char flags = GetFixedWorld()->GetFlags(tile);
                                flags &= ~kTileFlagNotRoutable;
                                if (makeNonRouteAble)
                                {
                                    flags |= kTileFlagNotRoutable;
                                }
                                GetFixedWorld()->SetFlags(tile, flags);
                            }
                        }
                        result = kTrueComplete;
                    }
                }
            }
            break;
        }
        case kSimCallUnknown52:
            fTemp[2] = 0;
            break;
        case kSimCallGetGuid16:
        {
            cXObject* obj = GetObjectModule()->GetObjectFromID(elem->fObjectID);
            TREE_ERROR_IF(!obj, kTreeErrorUnknown51);
            fTemp[0] = GetObjectFolder()->GetGuid16FromGuid(obj->GetSelector()->GetGUID());
            break;
        }
        case kSimCallUnknown54:
            switch (fTemp[7])
            {
                case 0:
                    break;
                case 1:
                    return kFalseComplete;
            }
            return kFalseComplete;
        case kSimCallAddToFreeFamily:
        {
            result = kFalseComplete;
            Neighbor* n = GetNeighborhood()->FindNeighborByID(fTemp[0]);
            TREE_ERROR_IF(!n, kTreeErrorBadNeighbor);
            signed short familyNum = 1;
            signed short nMaxFamilyNum = NghResFile::GetNumModifiableFamilies();
            for (; familyNum <= nMaxFamilyNum; familyNum++)
            {
                Family* fam = GetNeighborhood()->GetFamily(familyNum);
                if (!fam || fam->CountMembers() == 0)
                {
                    break;
                }
            }
            if (familyNum <= nMaxFamilyNum)
            {
                Family* fam = GetNeighborhood()->GetFamily(familyNum);
                if (!fam)
                {
                    fam = GetNeighborhood()->MakeNewFreePlayFamily(familyNum);
                }
                GetNeighborhood()->AddToFamily(n, fam);
                fTemp[1] = familyNum;
                result = kTrueComplete;
            }
            break;
        }
        case kSimCallGetPetColor:
            result = kFalseComplete;
            break;
        case kSimCallClearCachedCatalogResource:
        {
            cXObject* obj = GetObjectModule()->GetObjectFromID(elem->fObjectID);
            CatalogResource* pObjCatRes = obj->GetCachedObjectCatalogResource();
            ObjSelector* master = obj->GetSelector()->GetMasterSelector();
            CatalogResource* pMasterCatRes = master->GetCachedSelectorCatalogResource();
            int count = GetObjectModule()->GetNumObjects();
            for (int i = 0; i < count; i++)
            {
                cXObject* pObj = GetObjectModule()->GetObject(i);
                if (pObj)
                {
                    CatalogResource* pCatRes = pObj->GetCachedObjectCatalogResource();
                    if (pCatRes && (pCatRes == pMasterCatRes || pCatRes == pObjCatRes))
                    {
                        pObj->ClearCachedObjectCatalogResource();
                    }
                }
            }
            master->ClearCachedSelectorCatalogResource();
            CatalogResource::DestroyInstance(pMasterCatRes);
            if (pObjCatRes != pMasterCatRes)
            {
                CatalogResource::DestroyInstance(pObjCatRes);
            }
            result = kTrueComplete;
            break;
        }
        case kSimCallSetWallBetweenObjects:
        {
            ObjectModule* om = GetObjectModule();
            cXObject* obj1 = om->GetObjectFromID(fTemp[0]);
            cXObject* obj2 = om->GetObjectFromID(fTemp[1]);
            if (!obj1 || !obj2)
            {
                TREE_ERROR(kTreeErrorUnknown51) return kError;
            }
            CTilePt tile1 = obj1->GetCTilePt();
            CTilePt tile2 = obj2->GetCTilePt();
            TileWallsSegment seg1;
            TileWallsSegment seg2;
            if (!TileWalls::GetWallSegsBetweenTiles(&tile1, &tile2, seg1, seg2))
            {
                TREE_ERROR(kTreeErrorNoWallBetweenTiles) return kError;
            }
            if (fTemp[2] == 1)
            {
                cFixedWorld* gWorld = GetFixedWorld();
                TileWalls theWalls = gWorld->GetWall(tile1);
                bool alreadyHasWall = theWalls.HasWall(seg1);
                if (!alreadyHasWall)
                {
                    theWalls.AddWall(seg1);
                    if (obj1->IsDoor())
                    {
                        theWalls.SetStyle(kDoorStyle, seg1);
                    }
                    else if (obj1->IsGate())
                    {
                        theWalls.SetStyle(kGateStyle1, seg1);
                    }
                    else
                    {
                        theWalls.SetStyle(kNormalStyle, seg1);
                    }
                    theWalls.SetPattern(kSheetRockPattern, seg1, kNotSpecified);
                    gWorld->SetWall(tile1, theWalls);
                    TileWalls adjWalls = gWorld->GetWall(tile2);
                    adjWalls.AddWall(seg2);
                    adjWalls.SetPattern(kSheetRockPattern, seg2, kNotSpecified);
                    gWorld->SetWall(tile2, adjWalls);
                    gWorld->CommitWallChanges();
                    result = kTrueComplete;
                }
                else
                {
                    result = kFalseComplete;
                }
            }
            else if (fTemp[2] == 0)
            {
                cFixedWorld* gWorld = GetFixedWorld();
                TileWalls theWalls = gWorld->GetWall(tile1);
                bool alreadyHasWall = theWalls.HasWall(seg1);
                if (alreadyHasWall)
                {
                    ERoom::DeleteWallAtTile(tile1, theWalls, seg1);
                    gWorld->CommitWallChanges();
                    result = kTrueComplete;
                }
                else
                {
                    result = kFalseComplete;
                }
            }
            else
            {
                TREE_ERROR(kTreeErrorUnknown97) return kError;
            }
            break;
        }
        case kSimCallIsBuildBuyMode:
            return (TreeReturnCode)(_gd.IsBuildBuyMode() != 0);
        case kSimCallToggleAllPlansInUI:
            PlanManager::GetInstance()->ToggleAllPlansInUI();
            break;
        case kSimCallToggleIgnoreRequirements:
            PlanManager::GetInstance()->ToggleIgnoreRequirements();
            break;
        case kSimCallForceAllPlansToUnlock:
            PlanManager::GetInstance()->ForceAllPlansToUnlock();
            break;
        case kSimCallGetPlanOfObject:
        {
            cXObject* obj = GetObjectFromID(elem->fObjectID);
            TREE_ERROR_IF(!obj, kTreeErrorUnknown23);
            const Plan* plan;
            if (obj->IsMultiTile())
            {
                plan = PlanManager::GetInstance()->GetPlanByGUID(obj->GetSelector()->GetMasterSelector()->GetGUID());
                if (!plan)
                {
                    plan = PlanManager::GetInstance()->GetPlanByGUID(
                        obj->GetInteractionLeader()->GetSelector()->GetGUID());
                    if (!plan)
                    {
                        cXMTObject* mt = obj->GetMTObject();
                        if (mt)
                        {
                            for (cXMTObject* srch = mt->GetFirstMultiTileObject(); srch && !plan;
                                 srch = srch->GetNextMultiTileObject())
                            {
                                plan = PlanManager::GetInstance()->GetPlanByGUID(srch->GetSelector()->GetGUID());
                            }
                        }
                    }
                }
            }
            else
            {
                plan = PlanManager::GetInstance()->GetPlanByGUID(obj->GetSelector()->GetGUID());
            }
            if (plan)
            {
                fTemp[1] = plan->ID;
            }
            else
            {
                fTemp[1] = 0;
            }
            break;
        }
        case kSimCallGetPlanOfToken:
        {
            const Plan* plan = PlanManager::GetInstance()->GetPlanByTokenID(fTemp[0]);
            TREE_ERROR_IF(!plan, kTreeErrorNoPlanForToken);
            if (plan)
            {
                fTemp[1] = plan->ID;
            }
            else
            {
                fTemp[1] = 0;
            }
            break;
        }
        case kSimCallGetLotTransitionForNeighbor:
        {
            signed short neighborID = fTemp[0];
            fTemp[1] = 0;
            Neighbor* neighbor = GetNeighborhood()->FindNeighborByID(neighborID);
            TREE_ERROR_IF(!neighbor, kTreeErrorBadNeighbor);
            float timeCost = 0.0f;
            signed short energyCost = 0;
            static const size_t kMaxTransitions = 30;
            unsigned char transitions[kMaxTransitions];
            memset(transitions, 0, sizeof(transitions));
            signed char sourceLot = neighbor->GetNeighborPersonData(Neighbor::kNeighborDataCurrentLot);
            signed char destLot = _globals._pCurHouse->GetLotNum();
            if (sourceLot == destLot)
            {
                fTemp[1] = 0;
                return kTrueComplete;
            }
            if (sourceLot == -1)
            {
                fTemp[1] = 0;
                return kTrueComplete;
            }
            if (LotManager::Instance()->CanSimGetToLot(neighborID, sourceLot, destLot, energyCost, timeCost,
                                                       transitions))
            {
                int i;
                for (i = 0; i < kMaxTransitions; i++)
                {
                    if (transitions[i] == 0)
                    {
                        break;
                    }
                }
                if (i == 30 || i == 0)
                {
                    return kFalseComplete;
                }
                fTemp[1] = transitions[i - 1];
                return kTrueComplete;
            }
            return kFalseComplete;
        }
        case kSimCallIsInventoryToken:
        {
            InventoryItems* pInventory = InventoryItems::GetTribeInventory();
            if (pInventory)
            {
                const InventoryTokens* token = InventoryItems::GetTokenFromID(fTemp[0]);
                if (token == NULL)
                {
                    result = kFalseComplete;
                }
                else
                {
                    result = kTrueComplete;
                }
            }
            else
            {
                result = kFalseComplete;
            }
            break;
        }
        case kSimCallTryEvaluateGoals:
        {
            signed short dialogID = GetNeighborhood()->GetGoalAndUnlockData()->TryEvaluateGoals(fTemp[0]);
            if (dialogID == IGoalUnlock::kDialogNone)
            {
                result = kFalseComplete;
            }
            else
            {
                fTemp[1] = dialogID;
                result = kTrueComplete;
            }
            break;
        }
        case kSimCallSetupHarvestCount:
            if (_gd.m_pH2DTarget && _gd.m_pH2DTarget->m_pActionMenu)
            {
                _gd.m_pH2DTarget->m_pActionMenu->SetupHarvestCount(fTemp[0]);
            }
            break;
        case kSimCallOpenAllBooksAndPages:
        {
            IGoalUnlock* unlocks = GetNeighborhood()->GetGoalAndUnlockData();
            if (unlocks)
            {
                unlocks->OpenAllBooksAndPages();
            }
            break;
        }
        case kSimCallGimmeAllFood:
        {
            InventoryItems* inventory = InventoryItems::GetTribeInventory();
            if (inventory)
            {
                inventory->GimmeAllFood(fTemp[0]);
            }
            break;
        }
        case kSimCallUnlockAllLots:
            if (LotManager::Instance())
            {
                LotManager::Instance()->UnlockEverything();
            }
            break;
        case kSimCallGimmeAllResources:
        {
            InventoryItems* inventory = InventoryItems::GetTribeInventory();
            if (inventory)
            {
                inventory->GimmeAllResources(fTemp[0]);
            }
            break;
        }
        case kSimCallGimmeAllTools:
        {
            InventoryItems* inventory = InventoryItems::GetTribeInventory();
            if (inventory)
            {
                inventory->GimmeAllTools();
            }
            break;
        }
        case kSimCallReplenishInventory:
        {
            InventoryItems* inventory = InventoryItems::GetTribeInventory();
            if (inventory)
            {
                inventory->Replenish(fTemp[0]);
            }
            break;
        }
        case kSimCallAutonomousFoodSelection:
        {
            signed short mode = fTemp[1];
            signed short foodId = fTemp[2];
            signed short level = fTemp[3];
            AutoFood autoFood;
            if (autoFood.AutonomousFoodSelection(mode, foodId, level))
            {
                return kTrueComplete;
            }
            return kFalseComplete;
        }
        case kSimCallTransitionHandoff:
        case kSimCallUnknown46:
        case kSimCallUnknown47:
        case kSimCallShuffleWants:
            break;
        default:
            TREE_ERROR(kTreeErrorBadSimCall) return kError;
    }
    return result;
}

TreeReturnCode cXObject::ShowAllObjectDialogs(StackElem* elem, XPrimParam*)
{
    static int curDialogDisplayed = 0;
    static eastl::vector<unsigned int, eastl::allocator> alreadyDisplayed;
    static int objIndex = 0;
    static bool doingModeless = false;
    if (objIndex >= GetObjectModule()->GetNumObjects())
    {
        if (!doingModeless)
        {
            doingModeless = true;
            curDialogDisplayed = 0;
            objIndex = 0;
            return kGlobalEngaged;
        }
        alreadyDisplayed.clear();
        return kTrueComplete;
    }
    cXObject* pObj = GetObjectModule()->GetObject(objIndex);
    if (pObj == NULL)
    {
        curDialogDisplayed = 0;
        objIndex += 1;
        return kGlobalEngaged;
    }
    ObjSelector* pSel = pObj->GetSelector();
    if (pSel == NULL)
    {
        return kTrueComplete;
    }
    eastl::vector<short, eastl::allocator> treeIDs;
    int treeIndex = 1;
    bool bDone = false;
    while (!bDone)
    {
        ConsoleAutoRefCount<ObjectDataBehaviorTree> tree;
        bDone = !pSel->GetBehavior()->GetTreeByIndex(treeIndex++, kTreeClassPrivate, tree.AsPPTypeParam());
        if (!bDone)
        {
            short id = tree->GetDataID().GetResourceID();
            treeIDs.push_back(id);
        }
    }
    treeIndex = 1;
    bDone = false;
    while (!bDone)
    {
        ConsoleAutoRefCount<ObjectDataBehaviorTree> tree;
        bDone = !pSel->GetBehavior()->GetTreeByIndex(treeIndex++, kTreeClassSemiGlobal, tree.AsPPTypeParam());
        if (!bDone)
        {
            short id = tree->GetDataID().GetResourceID();
            treeIDs.push_back(id);
        }
    }
    int dialogCount = 0;
    for (int vectorPos = 0; vectorPos < (int)treeIDs.size(); vectorPos++)
    {
        ConsoleAutoRefCount<ObjectDataBehaviorTree> tree;
        if (!pSel->GetBehavior()->GetTree(treeIDs[vectorPos], tree.AsPPTypeParam(), true))
        {
            continue;
        }
        int iNumNodes = tree->GetNumNodes();
        for (int n = 0; n < iNumNodes; n++)
        {
            const BehaviorNode* node = tree->GetNode(n);
            if (node->GetPrimCode() == kDialog && pSel->GetBehavior()->IsNodeReachable(treeIDs[vectorPos], n))
            {
                if (dialogCount != curDialogDisplayed)
                {
                    dialogCount++;
                    continue;
                }
                StackElem stackElem;
                stackElem.fTreeID = treeIDs[vectorPos];
                stackElem.fNodeNum = n;
                stackElem.fObjectID = elem->fObjectID;
                stackElem.fNumLocalVars = tree->GetNumLocals();
                stackElem.fNumParams = tree->GetNumParams();
                stackElem.fPrimState = elem->fPrimState;
                stackElem.fBehavior = pSel->GetBehavior();
                XPrimParam primParam = *(const XPrimParam*)&node->param;
                if (((primParam.dialog.type == kDialogTypeMessage || primParam.dialog.type == kDialogTypeOK ||
                      primParam.dialog.type == kDialogTypeYesNo) &&
                     !doingModeless) ||
                    ((primParam.dialog.type == kDialogTypeModeless ||
                      primParam.dialog.type == kDialogTypeModelessNoTimeout) &&
                     doingModeless))
                {
                    TreeReturnCode result;
                    bool skipThis = false;
                    int messageHash;
                    unsigned int fileID;
                    if (primParam.dialog.IsUsingSemiGlobalStrings())
                    {
                        fileID = stackElem.fBehavior->GetSemiGlobalNamespaceID();
                        messageHash = 0x10000;
                    }
                    else
                    {
                        fileID = stackElem.fBehavior->GetNamespaceID();
                        messageHash = 0x20000;
                    }
                    ConsoleAutoRefCount<StringSet> dialogStrings;
                    GetSmartDataFactory().CreateObject(kIID_StringSet, fileID, dialogStrings.AsPPVoidParam());
                    dialogStrings->LoadLocRes(fileID, kDialogStringsID);
                    int index = primParam.dialog.messageStr;
                    messageHash |= index << 8;
                    messageHash |= primParam.dialog.titleStr;
                    for (int usedPos = 0; usedPos < (int)alreadyDisplayed.size(); usedPos++)
                    {
                        if (messageHash == (int)alreadyDisplayed[usedPos])
                        {
                            skipThis = true;
                            break;
                        }
                    }
                    if (index <= 0 || index == DialogParam::kStringNone || index == DialogParam::kStringFromTemp)
                    {
                        skipThis = true;
                    }
                    if (!skipThis)
                    {
                        alreadyDisplayed.push_back(messageHash);
                        result = TryDialog(&stackElem, &primParam, true);
                        if (result == kGlobalEngaged)
                        {
                            return result;
                        }
                    }
                }
                dialogCount++;
                curDialogDisplayed += 1;
            }
        }
    }
    curDialogDisplayed = 0;
    objIndex += 1;
    return kGlobalEngaged;
}

void cXObject::TransitionToNewHouse(short TargetHouse, short TransMode, short)
{
    bool flag;
    if (TransMode == 2)
    {
        flag = true;
        GetEORGlobals()->m_bGotoStartMode = flag;
        _gd.m_pHUDTarget->GotoMainMenu();
    }
    else if (TransMode == 3)
    {
        flag = true;
        GetEORGlobals()->m_bGotoNeighborhoodMode = flag;
        if (GetNeighborhood()->GetNeighborhoodVar(Neighborhood::kNeighborhoodVarTutorialStage) == 1)
        {
            GetNeighborhood()->SetNeighborhoodVar(Neighborhood::kNeighborhoodVarTutorialStage, 0);
        }
    }
    else
    {
        flag = true;
        GetEORGlobals()->m_bStoryModeTransferHouses = flag;
        if (TransMode == 5)
        {
            GetEORGlobals()->m_StoryModeMoveIntoHouseNum = TargetHouse;
            GetEORGlobals()->m_bGotoNeighborhoodMode = flag;
        }
        else
        {
            GetEORGlobals()->m_StoryModeMoveIntoHouseNum = flag;
            GetEORGlobals()->m_bGotoTransportMode = flag;
        }
    }
}

void cXObject::TransitionToLot(short target, short mode, short transitionID)
{
    switch (mode)
    {
        case 5:
        {
            Neighborhood* neighborhood = GetNeighborhood();
            short nID = neighborhood->GetNextNeighborID(0);
            while (nID != 0)
            {
                Neighbor* neighbor = neighborhood->FindNeighborByID(nID);
                neighbor->SetNeighborPersonData(Neighbor::kNeighborDataTransitionLot, 0);
                nID = neighborhood->GetNextNeighborID(nID);
            }
            for (int i = 0; i < kMaxSimsPerFamily; i++)
            {
                if (fTemp != NULL && fTemp[i] > 0)
                {
                    Neighbor* neighbor = neighborhood->FindNeighborByID(fTemp[i]);
                    if (neighbor != NULL)
                    {
                        int lotNum = _globals._pCurHouse->GetLotNum();
                        neighbor->SetNeighborPersonData(Neighbor::kNeighborDataTransitionLot, lotNum);
                    }
                }
            }
            bool flag = true;
            GetEORGlobals()->m_bStoryModeTransferHouses = flag;
            GetEORGlobals()->m_StoryModeMoveIntoHouseNum = target;
            GetEORGlobals()->m_bGotoNeighborhoodMode = flag;
            GetEORGlobals()->SetTransitionID(transitionID);
            int selectedFamily = _gd.GetSelectedFamily();
            Family* pFamily = GetNeighborhood()->GetFamily(selectedFamily);
            if (pFamily != NULL)
            {
                pFamily->SetHouseNumber(GetEORGlobals()->m_StoryModeMoveIntoHouseNum);
            }
            break;
        }
    }
}

void cXObject::RewriteDialogParamIndices(DialogParam& dialogParam)
{
    if (dialogParam.messageStr == DialogParam::kStringFromTemp)
    {
        dialogParam.messageStr = (unsigned char)GetTemp(0) + 1;
    }
    if (dialogParam.yesStr == DialogParam::kStringFromTemp)
    {
        dialogParam.yesStr = (unsigned char)GetTemp(2) + 1;
    }
    if (dialogParam.noStr == DialogParam::kStringFromTemp)
    {
        dialogParam.noStr = (unsigned char)GetTemp(3) + 1;
    }
    if (dialogParam.titleStr == DialogParam::kStringFromTemp)
    {
        dialogParam.titleStr = (unsigned char)GetTemp(1) + 1;
    }
    if (dialogParam.cancelStr == DialogParam::kStringFromTemp)
    {
        dialogParam.cancelStr = (unsigned char)GetTemp(4) + 1;
    }
}

TreeReturnCode cXObject::TryDialog(StackElem* elem, XPrimParam* param, bool bParseUseDefaultReplace)
{
    EGlobal& pGlobals = *GetEORGlobals();
    if (param == NULL)
    {
        return kFalseComplete;
    }
    if (GetNeighborhood()->IsEndSlideShowUp())
    {
        return kGlobalEngaged;
    }
    DialogParam dlgParam = param->dialog;
    RewriteDialogParamIndices(dlgParam);
    if (overrideDialogReturnCode != kGlobalEngaged)
    {
        EdithDialogPrimitive& edithDlg = *_globals.m_pEdithDialogPrim;
        unsigned char tempIndex = dlgParam.GetResultTemp();
        fTemp[tempIndex] = edithDlg.GetModalDialogResult();
        TreeReturnCode code = (TreeReturnCode)overrideDialogReturnCode;
        overrideDialogReturnCode = kGlobalEngaged;
        return code;
    }
    if (StateMachineFlow::IsFlowRequestPending())
    {
        return kTrueComplete;
    }
    bool bInLetterBox = false;
    if (_globals.m_pCameraDirector != NULL)
    {
        if (_globals.m_pCameraDirector->IsInControl() && _globals.m_pCameraDirector->GetLetterBox())
        {
            bInLetterBox = true;
        }
    }
    bool bSimsSleeping = !GetObjectModule()->IsFamilyMemberAwakeAndVisible();
    bool bHasChoice = dlgParam.type == kDialogTypeYesNo;
    if (dlgParam.type == kDialogTypeMessage)
    {
        if (dlgParam.yesStr != DialogParam::kStringNone || dlgParam.cancelStr != DialogParam::kStringNone)
        {
            bHasChoice = true;
        }
    }
    if (bHasChoice)
    {
        if (bInLetterBox || bSimsSleeping)
        {
            SetTemp(0, 0);
            return kTrueComplete;
        }
    }
    else if (dlgParam.type == kDialogTypeModeless || dlgParam.type == kDialogTypeModelessNoTimeout)
    {
        if (bSimsSleeping)
        {
            return kTrueComplete;
        }
    }
    else if (dlgParam.type == kDialogTypeThoughtBalloon)
    {
        if (bSimsSleeping)
        {
            return kTrueComplete;
        }
    }
    else if (bInLetterBox || bSimsSleeping)
    {
        return kTrueComplete;
    }
    if (dlgParam.type != kDialogTypeMessage && dlgParam.type != kDialogTypeModeless &&
        dlgParam.type != kDialogTypeModelessNoTimeout && dlgParam.type != kDialogTypeOK &&
        dlgParam.type != kDialogTypeYesNo && dlgParam.type != kDialogTypeThoughtBalloon)
    {
        _globals.m_pEdithDialogPrim->SetDialog(elem, &param->dialog, this, false);
        return kTrueComplete;
    }
    if (pGlobals.Cheats.m_debugDisableEdithDialogs)
    {
        return kTrueComplete;
    }
    if (!_globals.m_pEdithDialogPrim->SetDialog(elem, &dlgParam, this, bParseUseDefaultReplace))
    {
        return kTrueComplete;
    }
    if (dlgParam.type == kDialogTypeMessage || dlgParam.type == kDialogTypeOK || dlgParam.type == kDialogTypeYesNo)
    {
        return kGlobalEngaged;
    }
    return kTrueComplete;
}

TreeReturnCode cXObject::TryKillObject(StackElem* elem, XPrimParam* param, short* pKillID)
{
    if (elem->fPrimState == 1)
    {
        return kTrueComplete;
    }
    TREE_ERROR_IF(param->killObject.who < 0 || param->killObject.who > 2, kTreeErrorBadOwner);
    switch (param->killObject.who)
    {
        case kKillMe:
            *pKillID = fID;
            break;
        case kKillStackObj:
            *pKillID = elem->fObjectID;
            break;
        case kKillUnknown2:
            *pKillID = 0;
            break;
    }
    cXObject* obj = GetObjectFromID(*pKillID);
    if (obj != NULL)
    {
        fModule->AddToKillQueue(*pKillID, param->killObject.GetCleanupAll());
        cXPerson* person = obj->GetPerson();
        if (person != NULL)
        {
            GetNeighborhood()->SavePersistentData(person);
        }
        bool killSelf = false;
        if (*pKillID == fID && TreeSim::IsExecutingInMainSim())
        {
            killSelf = true;
        }
        if (killSelf && !param->killObject.GetReturnImmediately())
        {
            elem->fPrimState = 1;
            return kEngaged;
        }
        return kTrueComplete;
    }
    return kFalseComplete;
}

TreeReturnCode cXObject::TryIdle(StackElem* elem, XPrimParam* param)
{
    TREE_ERROR_IF(param->idle.decStackVar < 0 || param->idle.decStackVar >= elem->fNumParams, kTreeErrorBadParam);
    signed short* var = &elem->GetParams()[param->idle.decStackVar];
    int idleStatus = GetIdleStatus();
    if (idleStatus == 0)
    {
        *var = 0;
        SetIdleStatus(-1);
    }
    if (*var < 0)
    {
        *var = 0;
    }
    if (*var == 0)
    {
        return kTrueComplete;
    }
    if (!AllowIdleOptimization())
    {
        *var = *var - 1;
        return kEngaged;
    }
    SetIdleStatus(*var - 1);
    return kEngaged;
}

TreeReturnCode cXObject::TryUpdate(StackElem* elem, XPrimParam* param)
{
    UpdateParam* p = &param->update;
    cXObject* obj;
    switch (p->who)
    {
        case 0:
            obj = this;
            break;
        case 1:
            obj = GetObjectFromID(elem->fObjectID);
            if (obj != NULL)
            {
                break;
            }
            TREE_ERROR_IF(obj == NULL, kTreeErrorBadStackObject);
            break;
        default:
            TREE_ERROR(kTreeErrorUnknown3) return kError;
    }
    TREE_ERROR_IF(obj == NULL, kTreeErrorUnknown3);
    switch (p->what)
    {
        case 0:
            break;
        case 1:
            GlobalDispatch(kCommandObjectLightingChanged, obj->fID);
            break;
        case 2:
            if (obj->GetRoom() != Room::kInvalidRoomID)
            {
                RoomManager::GetRoomManager()->RoomScoreChanged(obj->GetRoom());
            }
            break;
        case 3:
        {
            ISimInstance* pIObjectInstance = obj->GetISimInstance();
            if (pIObjectInstance != NULL)
            {
                pIObjectInstance->SetObjOrient();
            }
            break;
        }
        case 4:
            if (GetHouse() != NULL)
            {
                GetHouse()->ComputeAndStoreLotData();
            }
            break;
        default:
            TREE_ERROR(kTreeErrorUnknown3) return kError;
    }
    return kTrueComplete;
}

TreeReturnCode cXObject::TryGrab(StackElem* elem, XPrimParam* param)
{
    cXObject* grab = GetObjectFromID(elem->fObjectID);
    if (grab != NULL)
    {
        if (grab->CanPlace(fLocation, fLevel, this, 0))
        {
            grab->Place(fLocation, fLevel, this, 0);
            if (GetESimPerson() != NULL)
            {
                IBaseSimInstance* pISim = grab->GetBaseISimInstance();
                if (pISim != NULL)
                {
                    pISim->SetCursFlags(pISim->GetCursFlags() | kCursFlagHeld | kCursFlagFollowsContainer);
                    if (param->grab.IsInitialized() && param->grab.GetParentingPropBone())
                    {
                        pISim->SetCursFlags(pISim->GetCursFlags() | kCursFlagParentingPropBone);
                    }
                    pISim->SetObjOrient();
                    cXObject* pContained = grab->GetContainedObject(0);
                    while (pContained != NULL)
                    {
                        IBaseSimInstance* pISimContained = pContained->GetBaseISimInstance();
                        if (pISimContained != NULL)
                        {
                            pISimContained->SetCursFlags(pISim->GetCursFlags() | kCursFlagHeld |
                                                         kCursFlagFollowsContainer);
                            if (param->grab.IsInitialized() && param->grab.GetParentingPropBone())
                            {
                                pISimContained->SetCursFlags(pISim->GetCursFlags() | kCursFlagParentingPropBone);
                            }
                            pISimContained->SetObjOrient();
                        }
                        pContained = pContained->GetContainedObject(0);
                    }
                }
            }
            return kTrueComplete;
        }
    }
    return kFalseComplete;
}

TreeReturnCode cXObject::TryTreeBreak(StackElem*, XPrimParam* param)
{
    short check;
    if (InterpValue(param->treeBreak.checkOwner, param->treeBreak.checkData, NULL, NULL, &check, NULL) == kError)
    {
        return kError;
    }
    if (check != 0)
    {
        if (!param->treeBreak.GetLogOnly())
        {
            if (param->treeBreak.GetBreakAll())
            {
                TREE_ERROR_IF(check != 0, kTreeErrorTreeBreak);
            }
        }
    }
    return kTrueComplete;
}

TreeReturnCode cXObject::TryRandom(StackElem*, XPrimParam* param)
{
    RandomParam rand = param->random;
    const short* plhs;
    short range;
    float* pflhs;
    if (InterpValue(rand.destOwner, rand.destData, &plhs, &pflhs, NULL, NULL) == kError)
    {
        return kError;
    }
    if (InterpValue(rand.rangeOwner, rand.rangeData, NULL, NULL, &range, NULL) == kError)
    {
        return kError;
    }
    TREE_ERROR_IF(range == 0, kTreeErrorRandomRangeZero);
    if (plhs != NULL)
    {
        InterpWriteValue(rand.destOwner, rand.destData, &plhs, SRand(range));
    }
    else if (pflhs != NULL)
    {
        *pflhs = (short)SRand(range);
    }
    else if (plhs == NULL)
    {
        TREE_ERROR(kTreeErrorNullVariable) return kError;
    }
    return kTrueComplete;
}

TreeReturnCode cXObject::TryRoomEffect(StackElem* elem, XPrimParam* param)
{
    unsigned char roomEffect = param->roomEffect.GetRoomEffect();
    bool notRoomFlag = param->roomEffect.GetFlagNotRoom();
    bool useTargetRoomFlag = param->roomEffect.GetFlagUseTargetRoom();
    short data0 = 0;
    short data1 = 0;
    unsigned short roomId = GetRoom();
    cXObject* targetObject = GetObjectFromID(elem->fObjectID);
    if (targetObject != NULL && useTargetRoomFlag)
    {
        roomId = targetObject->GetRoom();
    }
    if (roomEffect == kRoomEffectSetIntensityScale || roomEffect == kRoomEffectSetIntensityColorScale ||
        roomEffect == kRoomEffectSetWeatherState || roomEffect == kRoomEffectSetRainLevel ||
        roomEffect == kRoomEffectSetWindLevel || roomEffect == kRoomEffectSetWindSpeed ||
        roomEffect == kRoomEffectSetWindDirection || roomEffect == kRoomEffectSetGloomLevel ||
        roomEffect == kRoomEffectSetFogIntensity || roomEffect == kRoomEffectSetCloudLevel ||
        roomEffect == kRoomEffectSetWeatherCanChange)
    {
        if (InterpValue(param->roomEffect.GetParm0Owner(), param->roomEffect.GetParm0Data(), NULL, NULL, &data0,
                        NULL) == kError)
        {
            return kError;
        }
    }
    if (roomEffect == kRoomEffectSetIntensityColorScale || roomEffect == kRoomEffectSetWeatherState)
    {
        if (InterpValue(param->roomEffect.GetParm1Owner(), param->roomEffect.GetParm1Data(), NULL, NULL, &data1,
                        NULL) == kError)
        {
            return kError;
        }
    }
    float fParm0 = data0;
    float fParm1 = data1;
    if ((short)roomId < 0)
    {
        return kFalseComplete;
    }
    Room* pRoom = RoomManager::GetRoomManager()->GetRoom(roomId);
    TREE_ERROR_IF(pRoom == NULL, kTreeErrorBadRoom);
    switch (roomEffect)
    {
        case kRoomEffectSetIntensityScale:
            fParm0 *= 1.0f / 512.0f;
            RoomManager::SetRoomIntensityScale(roomId, notRoomFlag, fParm0);
            return kTrueComplete;
        case kRoomEffectSetIntensityColorScale:
            TREE_ERROR_IF(!(fParm0 < 3.0f), kTreeErrorValueOutOfRange);
            fParm1 *= 1.0f / 512.0f;
            RoomManager::SetRoomIntensityColorScale(roomId, notRoomFlag, (int)fParm0, fParm1);
            return kTrueComplete;
        case kRoomEffectTriggerLightning:
            GetWeatherManager()->TriggerLightningEffect();
            return kTrueComplete;
        case kRoomEffectUnknown3:
            return kTrueComplete;
        case kRoomEffectUnknown4:
            return kTrueComplete;
        case kRoomEffectGetWeatherState:
            fTemp[0] = GetWeatherManager()->GetWeatherState();
            fTemp[1] = GetWeatherManager()->GetWeatherStateSequenceNumber();
            return kTrueComplete;
        case kRoomEffectSetWeatherState:
            TREE_ERROR_IF(!(fParm0 < 4.0f), kTreeErrorValueOutOfRange);
            TREE_ERROR_IF(!(fParm1 < (float)GetWeatherManager()->GetNumWeatherSequences(
                                         WeatherManager::ms_szWeatherStateNames[(short)fParm0])),
                          kTreeErrorValueOutOfRange);
            GetWeatherManager()->SetWeatherState(WeatherManager::ms_szWeatherStateNames[(short)fParm0], (int)fParm1,
                                                 false);
            return kTrueComplete;
        case kRoomEffectGetRainLevel:
            if (GetWeatherManager()->IsRaining())
            {
                fTemp[0] = GetWeatherManager()->GetRainLevel();
            }
            else
            {
                fTemp[0] = 0;
            }
            return kTrueComplete;
        case kRoomEffectSetRainLevel:
            TREE_ERROR_IF(!(fParm0 < 5.0f), kTreeErrorValueOutOfRange);
            GetWeatherManager()->SetRainLevel((Weather::RainLevel)(short)fParm0);
            return kTrueComplete;
        case kRoomEffectGetWindLevel:
            if (!GetWeatherManager()->IsWindDisabled())
            {
                fTemp[0] = GetWeatherManager()->GetWindLevel();
            }
            else
            {
                fTemp[0] = 0;
            }
            return kTrueComplete;
        case kRoomEffectSetWindLevel:
            TREE_ERROR_IF(!(fParm0 < 5.0f), kTreeErrorValueOutOfRange);
            GetWeatherManager()->SetWindLevel((Weather::WindLevel)(short)fParm0);
            return kTrueComplete;
        case kRoomEffectGetWindSpeed:
            fTemp[0] = (short)GetWeatherManager()->GetWindSpeed();
            return kTrueComplete;
        case kRoomEffectSetWindSpeed:
            TREE_ERROR_IF(!(fParm0 < WeatherManager::MAX_WIND_SPEED), kTreeErrorValueOutOfRange);
            GetWeatherManager()->SetWindSpeed(fParm0);
            return kTrueComplete;
        case kRoomEffectGetWindDirection:
            fTemp[0] = GetObjectDirectionFromWorldDirectionVector(GetWeatherManager()->GetWindDirection());
            return kTrueComplete;
        case kRoomEffectSetWindDirection:
            TREE_ERROR_IF((short)fParm0 >= kTileDirectionCount, kTreeErrorValueOutOfRange);
            {
                EVec3 v3WindDirection = GetWorldDirectionVectorFromObjectDirection((short)fParm0);
                GetWeatherManager()->SetWindDirection(v3WindDirection);
            }
            return kTrueComplete;
        case kRoomEffectGetGloomLevel:
            fTemp[0] = 1000.0f * GetWeatherManager()->GetGloomLevel();
            return kTrueComplete;
        case kRoomEffectSetGloomLevel:
            GetWeatherManager()->SetGloomLevel(fParm0 / 1000.0f);
            return kTrueComplete;
        case kRoomEffectGetFogIntensity:
            fTemp[0] = 1000.0f * GetWeatherManager()->GetFogIntensity();
            return kTrueComplete;
        case kRoomEffectSetFogIntensity:
            GetWeatherManager()->SetFogIntensity(fParm0 / 1000.0f);
            return kTrueComplete;
        case kRoomEffectGetCloudLevel:
            fTemp[0] = GetWeatherManager()->GetCloudLevel();
            return kTrueComplete;
        case kRoomEffectSetCloudLevel:
            TREE_ERROR_IF(!(fParm0 < 3.0f), kTreeErrorValueOutOfRange);
            GetWeatherManager()->SetCloudLevel((Weather::CloudLevel)(short)fParm0);
            return kTrueComplete;
        case kRoomEffectUnknown21:
            fTemp[0] = 1000;
            return kTrueComplete;
        case kRoomEffectUnknown22:
            return kTrueComplete;
        case kRoomEffectGetWeatherCanChange:
            fTemp[0] = GetWeatherManager()->GetWeatherCanChange();
            return kTrueComplete;
        case kRoomEffectSetWeatherCanChange:
            GetWeatherManager()->SetWeatherCanChange(fParm0 != 0.0f);
            return kTrueComplete;
        default:
            return kFalseComplete;
    }
}

TreeReturnCode cXObject::TryCheckObject(StackElem*, XPrimParam* param)
{
    short id = -1;
    CheckObjectParam* p = &param->checkObject;
    if (InterpValue(p->checkOwner, p->checkData, NULL, NULL, &id, NULL) == kError)
    {
        return kError;
    }
    switch (p->checkChoice)
    {
        case 0:
        {
            cXObject* pObj = GetObjectFromID(id);
            if (pObj == NULL)
            {
                return kFalseComplete;
            }
            cXPerson* person = pObj->GetPerson();
            if (person == NULL)
            {
                return kFalseComplete;
            }
            InteractorModule::InteractorManager* interactorManager =
                InteractorModule::InteractorManager::GetSingleton();
            if (_globals._pSelectedSim == person)
            {
                InteractorModule::DirectInteractor* dc_interactor =
                    (InteractorModule::DirectInteractor*)interactorManager->GetPlayerInteractor(
                        0, InteractorModule::DIRECT_INTERACTOR);
                if (dc_interactor != NULL && !dc_interactor->IsAutonomous())
                {
                    return kTrueComplete;
                }
            }
            break;
        }
        case 1:
        {
            cXObject* pObj = GetObjectFromID(id);
            if (pObj != NULL)
            {
                return kTrueComplete;
            }
            break;
        }
        case 2:
        {
            cXObject* pObj = GetObjectFromID(id);
            if (pObj != NULL && pObj->IsPerson())
            {
                return kTrueComplete;
            }
            break;
        }
        case 3:
            if (GetNeighborhood()->FindNeighborByID(id) != NULL)
            {
                return kTrueComplete;
            }
            break;
        case 4:
        {
            tRelationshipType relType = (tRelationshipType)fTemp[0];
            int numRelationsOfType = 0;
            TREE_ERROR_IF(relType <= 0 || relType >= Rel_NumTypes, kTreeErrorUnknown20);
            cXObject* pObj = GetObjectFromID(id);
            if (pObj != NULL)
            {
                cXPerson* person = pObj->GetPerson();
                if (person != NULL)
                {
                    Neighbor* neighbor = GetNeighborhood()->FindNeighborByID(person->GetNeighborID());
                    numRelationsOfType = neighbor->CountRelationshipsOfType(relType, false);
                }
            }
            fTemp[0] = numRelationsOfType;
            return kTrueComplete;
        }
        case 5:
        {
            cXObject* pObj = GetObjectFromID(id);
            if (pObj == NULL)
            {
                return kFalseComplete;
            }
            cXPerson* person = pObj->GetPerson();
            if (person == NULL)
            {
                return kFalseComplete;
            }
            InteractorModule::InteractorManager* interactorManager =
                InteractorModule::InteractorManager::GetSingleton();
            if (_globals._pSelectedSim == person)
            {
                InteractorModule::DirectInteractor* dc_interactor =
                    (InteractorModule::DirectInteractor*)interactorManager->GetPlayerInteractor(
                        0, InteractorModule::DIRECT_INTERACTOR);
                if (dc_interactor == NULL)
                {
                    return kTrueComplete;
                }
            }
            break;
        }
        default:
            break;
    }
    return kFalseComplete;
}

TreeReturnCode cXObject::TryAnimateObject(StackElem* elem, XPrimParam* param)
{
    AnimateObjectParam animateObject = param->animateObject;
    cXObject* pTargetObj;
    short graphicState;
    if (animateObject.GetUseStackObject())
    {
        pTargetObj = GetObjectFromID(elem->fObjectID);
        if (pTargetObj == NULL)
        {
            TREE_ERROR_IF(pTargetObj == NULL, kTreeErrorBadStackObject);
        }
    }
    else
    {
        pTargetObj = this;
    }
    ISimInstance* pIObjInstance = pTargetObj->GetISimInstance();
    ISimsObjectModel* pIObjModel = (ISimsObjectModel*)pIObjInstance->DynamicCast(&ISimsObjectModel::m_typeInfo);
    TREE_ERROR_IF(pIObjModel == NULL, kTreeErrorBadStackObject);
    if (animateObject.GetObjAnimTableUsed())
    {
        graphicState = pTargetObj->GetData(kObjDataGraphic);
        unsigned short animIndex = animateObject.GetAnimationIndex();
        if (animIndex == 0)
        {
            animIndex = GetTemp(0);
            if (pIObjModel->GetAnimRefByIndex(animIndex, false) == 0)
            {
                SetError(kTreeErrorMissingAnimation);
                Error(kTreeErrorMissingAnimation);
                return kError;
            }
        }
        pTargetObj->SetData(kObjDataAnimIndex, animIndex);
    }
    else
    {
        if (InterpValue(animateObject.GetGraphicStateOwner(), animateObject.GetGraphicStateData(), NULL, NULL,
                        &graphicState, NULL) == kError)
        {
            return kError;
        }
        pTargetObj->SetData(kObjDataAnimIndex, 0);
    }
    pTargetObj->SetObjAnimFlag(cXObject::kRunImmediate, animateObject.GetRunImmediate());
    pTargetObj->SetObjAnimFlag(cXObject::kUseObjAnimTable, animateObject.GetObjAnimTableUsed());
    if (!animateObject.GetRunImmediate())
    {
        if (!pTargetObj->GetObjAnimFlag(cXObject::kObjAnimEngaged))
        {
            pTargetObj->SetObjAnimFlag(cXObject::kObjAnimRestart, true);
            pTargetObj->SetObjAnimFlag(cXObject::kObjAnimEngaged, true);
        }
    }
    if (animateObject.GetPreloadOnly())
    {
        if (animateObject.GetSyncObjectLocUsed())
        {
            unsigned char loc = animateObject.GetSyncObjectLoc();
            if (pTargetObj != NULL)
            {
                pTargetObj->SetSyncObject(loc, this);
            }
        }
        else
        {
            ClearSyncObject();
        }
        return pIObjModel->PreloadAnimation(graphicState);
    }
    short* animTagTarget = elem->GetLocals() + animateObject.GetAnimTagTarget();
    if (animateObject.GetIgnoreAnimTags())
    {
        return pIObjModel->TryAnimateObject(graphicState, NULL);
    }
    return pIObjModel->TryAnimateObject(graphicState, animTagTarget);
}

TreeReturnCode cXObject::TryCompleteGoal(StackElem*, CompleteGoalParam& goalParam)
{
    IGoalUnlock* unlocks;
    short unlockID;
    if (goalParam.IsOldPrim())
    {
        return kTrueComplete;
    }
    unlocks = GetNeighborhood()->GetGoalAndUnlockData();
    IGoalUnlock::UnlockType type = (IGoalUnlock::UnlockType)goalParam.GetType();
    TREE_ERROR_IF(type != IGoalUnlock::kUnlockTypeTutorial && type != IGoalUnlock::kUnlockTypeBook &&
                      type != IGoalUnlock::kUnlockTypePage && type != IGoalUnlock::kUnlockTypeGoal,
                  kTreeErrorBadUnlockType);
    if (unlocks == NULL)
    {
        return kFalseComplete;
    }
    if (InterpValue(goalParam.GetGoalOwner(), goalParam.GetGoalData(), NULL, NULL, &unlockID, NULL) == kError)
    {
        return kError;
    }
    short op = goalParam.GetOperation();
    short status = unlocks->GetStatus(type, unlockID);
    if (status == IGoalUnlock::kUnlockStatusUnused)
    {
        return kFalseComplete;
    }
    if (op == 1)
    {
        if (type != IGoalUnlock::kUnlockTypeGoal)
        {
            if ((unsigned)type <= IGoalUnlock::kUnlockTypePage)
            {
                if (status == IGoalUnlock::kUnlockStatusLocked)
                {
                    unlocks->SetStatus(type, unlockID, IGoalUnlock::kUnlockStatusOpen);
                    status = unlocks->GetStatus(type, unlockID);
                }
            }
        }
    }
    else if (op == 2)
    {
        if (status <= IGoalUnlock::kUnlockStatusOpen && type == IGoalUnlock::kUnlockTypeGoal)
        {
            unlocks->SetStatus(type, unlockID, IGoalUnlock::kUnlockStatusSatisfied);
            status = unlocks->GetStatus(type, unlockID);
        }
        else if (type == IGoalUnlock::kUnlockTypeTutorial)
        {
            unlocks->GrantUnlock(type, unlockID);
            status = unlocks->GetStatus(type, unlockID);
        }
    }
    else if (op == 3)
    {
        if (type == IGoalUnlock::kUnlockTypeGoal)
        {
            if (status == IGoalUnlock::kUnlockStatusOpen || status == IGoalUnlock::kUnlockStatusSatisfied)
            {
                unlocks->SetStatus(type, unlockID, IGoalUnlock::kUnlockStatusCompleted);
                status = unlocks->GetStatus(type, unlockID);
            }
        }
        else if ((unsigned)type <= IGoalUnlock::kUnlockTypePage)
        {
            if (status == IGoalUnlock::kUnlockStatusOpen)
            {
                unlocks->SetStatus(type, unlockID, IGoalUnlock::kUnlockStatusCompleted);
                status = unlocks->GetStatus(type, unlockID);
            }
        }
        else
        {
            unlocks->GrantUnlock(type, unlockID);
            status = unlocks->GetStatus(type, unlockID);
        }
    }
    TreeReturnCode retcode = kFalseComplete;
    if (goalParam.GetPutStatusInTemp0())
    {
        fTemp[0] = status;
    }
    if (goalParam.GetReturnTrueIfCompleted())
    {
        if (type == IGoalUnlock::kUnlockTypeTutorial)
        {
            if (status == IGoalUnlock::kUnlockStatusOpen)
            {
                retcode = kTrueComplete;
            }
        }
        else if (type == IGoalUnlock::kUnlockTypeGoal)
        {
            if (status == IGoalUnlock::kUnlockStatusCompleted)
            {
                retcode = kTrueComplete;
            }
        }
        else if (status == IGoalUnlock::kUnlockStatusCompleted)
        {
            retcode = kTrueComplete;
        }
    }
    if (goalParam.GetReturnTrueIfLocked() && status == IGoalUnlock::kUnlockStatusLocked)
    {
        retcode = kTrueComplete;
    }
    if (goalParam.GetReturnTrueIfOpen())
    {
        if (type == IGoalUnlock::kUnlockTypeTutorial)
        {
            if (status == IGoalUnlock::kUnlockStatusLocked)
            {
                retcode = kTrueComplete;
            }
        }
        else if (status == IGoalUnlock::kUnlockStatusOpen)
        {
            retcode = kTrueComplete;
        }
    }
    if (goalParam.GetReturnTrueIfSatisfied())
    {
        if (type == IGoalUnlock::kUnlockTypeGoal && status == IGoalUnlock::kUnlockStatusSatisfied)
        {
            retcode = kTrueComplete;
        }
    }
    return retcode;
}

TreeReturnCode cXObject::TryCameraControl(StackElem* elem, XPrimParam* param)
{
    static ENDummy g_cameraDefaultDummy[2];
    static EMat4 g_cameraObjectMat[2];
    int player;
    bool npcCamera;
    ESimsCam* pCam;
    CameraDirector* pCameraDirector;
    const AnimRef* skillID;
    int animResId;
    float zOffset;
    if (_globals.Cheats.m_configSkipLotIntro)
    {
        elem->fPrimState = 0;
        return kFalseComplete;
    }
    cXPerson* aPerson = GetPerson();
    player = 0;
    npcCamera = false;
    if (aPerson != NULL)
    {
        if (_globals._pSelectedSim == aPerson)
        {
            player = 0;
        }
        if (((const EGlobal&)_globals)._pSelectedSim != aPerson)
        {
            npcCamera = true;
        }
    }
    if (sCameraAnimPending != 0)
    {
        if (_animman.GetRef(sCameraAnimPending) == NULL)
        {
            return kEngaged;
        }
        _animman.DelRef(sCameraAnimPending, EResourceManager::ENABLE_CACHING);
        sCameraAnimPending = 0;
    }
    pCam = CameraManager::GetSingleton()->GetCamera();
    pCameraDirector = _globals.m_pCameraDirector;
    if (param->cameraControl.flag & CameraControlParam::kFlagTestCameraFree)
    {
        if (!pCameraDirector->IsInControl() || _globals.m_pCameraDirector->IsHoldState())
        {
            elem->fPrimState = 0;
            return kTrueComplete;
        }
        return kFalseComplete;
    }
    skillID = NULL;
    animResId = 0;
    if (param->cameraControl.flag & CameraControlParam::kFlagEnableCancel)
    {
        pCameraDirector->CancelEnable();
    }
    signed short heightInFracTiles = -1;
    if (param->cameraControl.flag01 & CameraControlParam::kFlag01HeightFromTemp0)
    {
        heightInFracTiles = fTemp[0];
    }
    if (heightInFracTiles > 0)
    {
        zOffset = heightInFracTiles / 16.0f;
    }
    else
    {
        zOffset = -1.0f;
    }
    bool returnInfoInTemp1 = false;
    if (param->cameraControl.flag01 & CameraControlParam::kFlag01MirroredToTemp1)
    {
        returnInfoInTemp1 = true;
        fTemp[1] = 0;
    }
    if ((param->cameraControl.flag01 & CameraControlParam::kFlag01DisableCancel) ||
        (int)param->cameraControl.transType == CameraControlParam::kTransReleaseToGame ||
        (int)param->cameraControl.transType == CameraControlParam::kTransInterpToGame)
    {
        pCameraDirector->CancelDisable();
    }
    if (pCameraDirector->IsCancelTriggered())
    {
        return kFalseComplete;
    }
    unsigned char animId = param->cameraControl.animID;
    if (aPerson != NULL && !npcCamera && (param->cameraControl.flag & CameraControlParam::kFlagNoLetterBox) &&
        !(param->cameraControl.flag01 & CameraControlParam::kFlag01AllowRayInteractor))
    {
        if (InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(
                player, InteractorModule::RAY_INTERACTOR) != NULL)
        {
            return kFalseComplete;
        }
    }
    if (param->cameraControl.noiseType != 0)
    {
        pCam->SetActiveNoiseSetting((CameraNoiseSetting)(param->cameraControl.noiseType - 2));
    }
    unsigned int filePriID = elem->fBehavior->GetNamespaceID();
    unsigned int fileGlobID = elem->fBehavior->GetGlobNamespaceID();
    if (animId != 0)
    {
        AUTOPTR<AnimTable> table;
        table.CreateInstance();
        if (param->cameraControl.flag & CameraControlParam::kFlagGlobalAnimTable)
        {
            table->Load(fileGlobID, kCameraAnimTableID);
        }
        else
        {
            table->Load(filePriID, kCameraAnimTableID);
        }
        skillID = table->GetEntry(animId - 1);
        if (skillID != NULL)
        {
            animResId = skillID->id;
        }
    }
    if (elem->fPrimState == 0)
    {
        ENDummy* dummyNode = NULL;
        EMat4* offsetMat = NULL;
        cXObject* obj;
        if (param->cameraControl.transType != CameraControlParam::kTransReleaseToGame &&
            param->cameraControl.transType != CameraControlParam::kTransInterpToGame)
        {
            sCameraAnimPending = skillID != NULL ? skillID->id : animResId;
            if (sCameraAnimPending != 0 && !_animman.IsLoaded(sCameraAnimPending))
            {
                _animman.AddRefAsync(sCameraAnimPending);
                return kEngaged;
            }
            sCameraAnimPending = 0;
            bool isObject = false;
            if (param->cameraControl.flag & CameraControlParam::kFlagDummyOnStackObject)
            {
                cXObject* pObject = GetObjectFromID(elem->fObjectID);
                if (pObject != NULL)
                {
                    obj = pObject;
                }
                else
                {
                    TREE_ERROR(kTreeErrorBadStackObject) return kError;
                }
                isObject = true;
            }
            else
            {
                obj = this;
            }
            if (param->cameraControl.dummyType != CameraControlParam::kDummyNone)
            {
                if (param->cameraControl.dummyType >= CameraControlParam::kDummyNamed)
                {
                    ConsoleAutoRefCount<StringSet> dummyTable(NULL);
                    if (param->cameraControl.flag & CameraControlParam::kFlagGlobalDummyNames)
                    {
                        dummyTable =
                            GetObjectFolder()->GetNamespaceSelector(fileGlobID)->GetStringSet(kCameraDummyNamesID);
                    }
                    else
                    {
                        dummyTable =
                            GetObjectFolder()->GetNamespaceSelector(filePriID)->GetStringSet(kCameraDummyNamesID);
                    }
                    if (dummyTable)
                    {
                        dummyTable->GetString(param->cameraControl.dummyType - CameraControlParam::kDummyNamed, -1);
                    }
                    ESim* pSims = obj->GetESimPerson();
                    if (!isObject && pSims != NULL)
                    {
                        for (int i = Character::kSIM_BODY_PARTS_TSC6_BEGIN; i <= Character::kSIM_BODY_PARTS_TSC6_END;
                             i++)
                        {
                            if (pSims->GetModelPart(i) && pSims->GetModelPart(i)->GetModel())
                            {
                                dummyNode = pSims->GetModelPart(i)->GetModel()->GetDummy(i);
                                if (stricmp(dummyNode->m_szName, NULL) == 0)
                                {
                                    break;
                                }
                            }
                            dummyNode = NULL;
                        }
                        offsetMat = ((EIStaticModel*)pSims)->GetDrawMatrix();
                    }
                }
                else
                {
                    ESim* pSims = obj->GetESimPerson();
                    if (!isObject && pSims != NULL)
                    {
                        if (param->cameraControl.dummyType != CameraControlParam::kDummySimFrame)
                        {
                            bool initial = true;
                            EBound3 BBox;
                            for (int i = Character::kSIM_BODY_PARTS_TSC6_BEGIN;
                                 i <= Character::kSIM_BODY_PARTS_TSC6_END; i++)
                            {
                                if (pSims->GetModelPart(i) && pSims->GetModelPart(i)->GetModel())
                                {
                                    ERModel* pModel = pSims->GetModelPart(i)->GetModel();
                                    if (initial)
                                    {
                                        BBox = pModel->m_boundBox;
                                        initial = false;
                                    }
                                    else
                                    {
                                        BBox += pModel->m_boundBox;
                                    }
                                }
                            }
                            BBox *= 3.0f;
                            EVec3 target = BBox.Center();
                            EVec3 eye[8];
                            EVec3 up(0.0f, 0.0f, 1.0f);
                            BBox.GetCorners(eye);
                            dummyNode = &g_cameraDefaultDummy[player];
                            g_cameraDefaultDummy[player].m_dummyPointsArray.SetSize(1, 0);
                            g_cameraDefaultDummy[player].m_dummyPointsArray[0].m_orientation.LookAtPos(
                                eye[param->cameraControl.dummyType - CameraControlParam::kDummyBoundsCorner], target,
                                up);
                        }
                        else
                        {
                            dummyNode = &g_cameraDefaultDummy[player];
                            g_cameraDefaultDummy[player].m_dummyPointsArray.SetSize(1, 0);
                            g_cameraDefaultDummy[player].m_dummyPointsArray[0].m_orientation.Id();
                        }
                        offsetMat = ((EIStaticModel*)pSims)->GetDrawMatrix();
                    }
                }
                if (isObject)
                {
                    dummyNode = &g_cameraDefaultDummy[player];
                    g_cameraDefaultDummy[player].m_dummyPointsArray.SetSize(1, 0);
                    g_cameraDefaultDummy[player].m_dummyPointsArray[0].m_orientation.Id();
                    FTilePt dest;
                    dest = GetObjectFromID(elem->fObjectID)->GetAverageLocation();
                    int theta = obj->GetData(kObjDataDirection);
                    float ftheta = 0.25f * (PI * (float)theta);
                    float _xoff = _globals._pCurHouse->GetHouseOff().x;
                    float _yoff = _globals._pCurHouse->GetHouseOff().y;
                    CTilePt pt(dest.x.Integer(), dest.y.Integer(), obj->fLevel);
                    offsetMat = &g_cameraObjectMat[player];
                    offsetMat->Id();
                    offsetMat->RotateZ(ftheta);
                    ftheta = _yoff + pt.GetY();
                    offsetMat->PostTranslate(_xoff + pt.GetX(), ftheta, 0.0f);
                    offsetMat->SwapXY();
                    offsetMat->PreScale(-1.0f, 1.0f, 1.0f);
                }
            }
        }
        bool isCameraMirrored = false;
        switch (param->cameraControl.transType)
        {
            case CameraControlParam::kTransCut:
                pCameraDirector->RegisterCurrentCamera(pCam, false);
                if (dummyNode != NULL)
                {
                    pCameraDirector->AttachDummy(dummyNode, offsetMat);
                }
                else
                {
                    pCameraDirector->AttachDummy(NULL, NULL);
                }
                if (animResId != 0)
                {
                    pCameraDirector->SetCameraCutAnim(animResId);
                }
                else
                {
                    pCameraDirector->SetCameraCut(NULL);
                }
                if (dummyNode != NULL)
                {
                    elem->fPrimState = 3;
                }
                else
                {
                    elem->fPrimState = 1;
                }
                break;
            case CameraControlParam::kTransInterp:
                pCameraDirector->RegisterCurrentCamera(pCam, false);
                if (dummyNode != NULL)
                {
                    pCameraDirector->AttachDummy(dummyNode, offsetMat);
                }
                else
                {
                    pCameraDirector->AttachDummy(NULL, NULL);
                }
                if (animResId != 0)
                {
                    if (param->cameraControl.flag01 & CameraControlParam::kFlag01InterpByTime)
                    {
                        pCameraDirector->SetCameraInterpAnim(animResId, 0.25f * param->cameraControl.interpSpeed,
                                                             CAMDIR_INTERPTYPE_TIME, zOffset, &isCameraMirrored);
                    }
                    else
                    {
                        pCameraDirector->SetCameraInterpAnim(animResId, param->cameraControl.interpSpeed,
                                                             CAMDIR_INTERPTYPE_SPEED, zOffset, &isCameraMirrored);
                    }
                    if (returnInfoInTemp1)
                    {
                        fTemp[1] = isCameraMirrored ? 2 : 1;
                    }
                }
                else
                {
                    pCameraDirector->SetCameraInterp(NULL, 0.0f, CAMDIR_INTERPTYPE_SPEED);
                }
                if (dummyNode != NULL)
                {
                    elem->fPrimState = 3;
                }
                else
                {
                    elem->fPrimState = 1;
                }
                break;
            case CameraControlParam::kTransReleaseToGame:
                pCameraDirector->ReleaseToGameCamera();
                elem->fPrimState = 3;
                break;
            case CameraControlParam::kTransInterpToGame:
                if (param->cameraControl.flag01 & CameraControlParam::kFlag01InterpByTime)
                {
                    pCameraDirector->InterpToGameCamera(0.25f * param->cameraControl.interpSpeed,
                                                        CAMDIR_INTERPTYPE_TIME);
                }
                else
                {
                    pCameraDirector->InterpToGameCamera(param->cameraControl.interpSpeed, CAMDIR_INTERPTYPE_SPEED);
                }
                elem->fPrimState = 3;
                break;
            default:
                elem->fPrimState = 0;
                return kFalseComplete;
        }
        return kEngaged;
    }
    else if (elem->fPrimState == 3)
    {
        if (pCameraDirector->IsLockedState() || pCameraDirector->IsHoldState())
        {
            elem->fPrimState = 1;
        }
        else if (!pCameraDirector->IsInControl())
        {
            elem->fPrimState = 0;
            return kTrueComplete;
        }
        return kEngaged;
    }
    else if (elem->fPrimState == 1)
    {
        if (animResId != 0)
        {
            if (param->cameraControl.flag & CameraControlParam::kFlagNoLetterBox)
            {
                pCameraDirector->LetterBox(false);
            }
            else
            {
                pCameraDirector->LetterBox(true);
            }
            if (skillID != NULL)
            {
                pCameraDirector->StartAnim(skillID,
                                           (param->cameraControl.flag & CameraControlParam::kFlagRelativeAnim) != 0,
                                           (param->cameraControl.flag01 & CameraControlParam::kFlag01HoldAtEnd) != 0);
            }
            else
            {
                pCameraDirector->StartAnim(animResId,
                                           (param->cameraControl.flag & CameraControlParam::kFlagRelativeAnim) != 0,
                                           (param->cameraControl.flag01 & CameraControlParam::kFlag01HoldAtEnd) != 0);
            }
            elem->fPrimState = 2;
            if (param->cameraControl.flag & CameraControlParam::kFlagReturnAfterStart)
            {
                return kTrueComplete;
            }
            return kEngaged;
        }
        elem->fPrimState = 0;
        return kTrueComplete;
    }
    else if (elem->fPrimState == 2)
    {
        if (pCameraDirector->IsLockedState())
        {
            elem->fPrimState = 0;
            return kTrueComplete;
        }
        return kEngaged;
    }
    elem->fPrimState = 0;
    return kFalseComplete;
}

TreeReturnCode cXObject::TryDistanceTo(StackElem* elem, XPrimParam* param)
{
    DistanceToParam distanceTo = param->distanceTo;
    short fromID;
    TREE_ERROR_IF(distanceTo.destTemp < 0 || distanceTo.destTemp >= kNumTemps, kTreeErrorBadTemp);
    if (InterpValue(distanceTo.GetFromOwner(), distanceTo.GetFromData(), NULL, NULL, &fromID, NULL) == kError)
    {
        return kError;
    }
    cXObject* from = GetObjectFromID(fromID);
    if (from == NULL)
    {
        fTemp[distanceTo.destTemp] = -1;
        return kTrueComplete;
    }
    cXObject* to = GetObjectFromID(elem->fObjectID);
    if (to == NULL)
    {
        fTemp[distanceTo.destTemp] = -1;
        return kTrueComplete;
    }
    if (distanceTo.ReturnIn16thsOfTiles())
    {
        fTemp[distanceTo.destTemp] = from->CalcShortDistanceIn16thsOfTiles(to);
    }
    else
    {
        fTemp[distanceTo.destTemp] = from->CalcShortDistance(to);
    }
    return kTrueComplete;
}

TreeReturnCode cXObject::TryDirectionTo(StackElem* elem, XPrimParam* param)
{
    DirectionToParam directionTo = param->directionTo;
    const short* plhs;
    short fromID;
    if (InterpValue(directionTo.destOwner, directionTo.destData, &plhs, NULL, NULL, NULL) == kError)
    {
        return kError;
    }
    if (InterpValue(directionTo.GetFromOwner(), directionTo.GetFromData(), NULL, NULL, &fromID, NULL) == kError)
    {
        return kError;
    }
    cXObject* from = GetObjectFromID(fromID);
    TREE_ERROR_IF(from == NULL, kTreeErrorUnknown23);
    cXObject* to = GetObjectFromID(elem->fObjectID);
    TREE_ERROR_IF(to == NULL, kTreeErrorBadStackObject);
    short val = from->fLocation.GetApproximateDirection(to->fLocation);
    val += kTileDirectionCount;
    val %= kTileDirectionCount;
    InterpWriteValue(directionTo.destOwner, directionTo.destData, &plhs, val);
    return kTrueComplete;
}

TreeReturnCode cXObject::TryNotifyStackObject(StackElem* elem, XPrimParam*)
{
    cXObject* stackObj = GetObjectFromID(elem->fObjectID);
    TREE_ERROR_IF(stackObj == NULL, kTreeErrorBadStackObject);
    StackElem* objElem = stackObj->GetMainSimElem();
    if (objElem != NULL)
    {
        BehaviorNode node;
        bool nodeExists = objElem->fBehavior->GetNode(objElem->GetTreeID(), objElem->fNodeNum, &node);
        if (nodeExists)
        {
            XPrimParam* nodeParam = (XPrimParam*)&node.param;
            if (node.GetPrimCode() == kIdle)
            {
                TREE_ERROR_IF(nodeParam->idle.decStackVar < 0 || nodeParam->idle.decStackVar >= objElem->fNumParams,
                              kTreeErrorBadParam);
                objElem->GetParams()[nodeParam->idle.decStackVar] = 0;
                stackObj->SetIdleStatus(0);
            }
            else if (node.GetPrimCode() == kIdleForInput)
            {
                TREE_ERROR_IF(
                    nodeParam->idleForInput.decParam < 0 || nodeParam->idleForInput.decParam >= objElem->fNumParams,
                    kTreeErrorBadParam);
                objElem->GetParams()[nodeParam->idleForInput.decParam] = 0;
            }
            else if (node.GetPrimCode() == kIdleAnimate)
            {
                cXPerson* pPerson = stackObj->GetPerson();
                TREE_ERROR_IF(pPerson == NULL, kTreeErrorNotAPerson);
                if (pPerson != NULL)
                {
                    pPerson->SetIdleLoopCount(0);
                }
            }
        }
    }
    return kTrueComplete;
}

TreeReturnCode cXObject::TryParticleEffect(StackElem*, XPrimParam* param)
{
    ParticleEffectParam particleEffectParam = param->particleEffectParam;
    cXPerson* person = GetPerson();
    TREE_ERROR_IF(person == NULL, kTreeErrorNotAPerson);
    if (person != NULL)
    {
        if (person->GetSAnimator()->StartParticleEffectFromEdithPrimitive(particleEffectParam.guid,
                                                                          particleEffectParam.duration) == true)
        {
            return kTrueComplete;
        }
    }
    return kFalseComplete;
}

TreeReturnCode cXObject::TryMemory(StackElem* elem, XPrimParam* _param)
{
    cXObject* obj;
    cXObject* relObj;
    cXPerson* person;
    cXPerson* relPerson;
    int neighborId;
    int relNeighborId;
    const short* stackVar;
    short val;
    int memID;
    bool bWrite = (_param->memoryParam.command == kMemoryGet || _param->memoryParam.command == kMemoryGetDominant);
    person = NULL;
    relPerson = NULL;
    neighborId = 0;
    relNeighborId = 0;
    if (_param->memoryParam.GetUseNeighbors())
    {
        switch (_param->memoryParam.whichRel)
        {
            case kRelMeToStackObj:
                person = GetPerson();
                TREE_ERROR_IF(person == NULL, kTreeErrorNotAPerson);
                neighborId = person->GetNeighborID();
                relNeighborId = elem->fObjectID;
                break;
            case kRelStackObjToMe:
                relPerson = GetPerson();
                TREE_ERROR_IF(relPerson == NULL, kTreeErrorNotAPerson);
                neighborId = elem->fObjectID;
                relNeighborId = relPerson->GetNeighborID();
                break;
            case kRelStackObjToLocal:
                TREE_ERROR_IF(_param->memoryParam.localForObject >= elem->fNumLocalVars, kTreeErrorBadLocal);
                neighborId = elem->fObjectID;
                relNeighborId = elem->GetLocals()[_param->memoryParam.localForObject];
                break;
            case kRelLocalToStackObj:
                TREE_ERROR_IF(_param->memoryParam.localForObject >= elem->fNumLocalVars, kTreeErrorBadLocal);
                neighborId = elem->GetLocals()[_param->memoryParam.localForObject];
                relNeighborId = elem->fObjectID;
                break;
        }
    }
    else
    {
        switch (_param->memoryParam.whichRel)
        {
            case kRelMeToStackObj:
            {
                obj = GetObjectFromID(elem->fObjectID);
                TREE_ERROR_IF(obj == NULL, kTreeErrorBadStackObject);
                person = GetPerson();
                relPerson = obj->GetPerson();
                TREE_ERROR_IF(person == NULL || relPerson == NULL, kTreeErrorNotAPerson);
                break;
            }
            case kRelStackObjToMe:
            {
                obj = GetObjectFromID(elem->fObjectID);
                TREE_ERROR_IF(obj == NULL, kTreeErrorBadStackObject);
                relPerson = GetPerson();
                person = obj->GetPerson();
                TREE_ERROR_IF(person == NULL || relPerson == NULL, kTreeErrorNotAPerson);
                break;
            }
            case kRelStackObjToLocal:
            {
                TREE_ERROR_IF(_param->memoryParam.localForObject >= elem->fNumLocalVars, kTreeErrorBadLocal);
                relObj = GetObjectFromID(elem->GetLocals()[_param->memoryParam.localForObject]);
                TREE_ERROR_IF(relObj == NULL, kTreeErrorBadStackObject);
                obj = GetObjectFromID(elem->fObjectID);
                TREE_ERROR_IF(obj == NULL, kTreeErrorBadStackObject);
                relPerson = relObj->GetPerson();
                person = obj->GetPerson();
                TREE_ERROR_IF(person == NULL || relPerson == NULL, kTreeErrorNotAPerson);
                break;
            }
            case kRelLocalToStackObj:
            {
                TREE_ERROR_IF(_param->memoryParam.localForObject >= elem->fNumLocalVars, kTreeErrorBadLocal);
                relObj = GetObjectFromID(elem->GetLocals()[_param->memoryParam.localForObject]);
                TREE_ERROR_IF(relObj == NULL, kTreeErrorBadStackObject);
                obj = GetObjectFromID(elem->fObjectID);
                TREE_ERROR_IF(obj == NULL, kTreeErrorBadStackObject);
                person = relObj->GetPerson();
                relPerson = obj->GetPerson();
                TREE_ERROR_IF(person == NULL || relPerson == NULL, kTreeErrorNotAPerson);
                break;
            }
        }
    }
    if (InterpValue(_param->memoryParam.owner, _param->memoryParam.data, &stackVar, NULL, &val, NULL) == kError)
    {
        return kError;
    }
    if (bWrite)
    {
        TREE_ERROR_IF(stackVar == NULL, kTreeErrorNullVariable);
    }
    if (_param->memoryParam.GetUseTempForMemID())
    {
        TREE_ERROR_IF(_param->memoryParam.whichMem >= kNumTemps, kTreeErrorBadTemp);
        memID = fTemp[_param->memoryParam.whichMem];
    }
    else
    {
        memID = _param->memoryParam.whichMem;
    }
    if (_param->memoryParam.command != kMemoryGetDominant)
    {
        TREE_ERROR_IF(memID < 0 || memID >= ObjectModule::kSimMemoryCount, kTreeErrorUnknown20);
    }
    if (_param->memoryParam.GetUseNeighbors())
    {
        switch (_param->memoryParam.command)
        {
            case kMemoryGet:
            {
                int memValue = fModule->GetSimMemory(neighborId, relNeighborId, memID);
                val = memValue;
                break;
            }
            case kMemoryAdd:
            {
                int memValue = fModule->GetSimMemory(neighborId, relNeighborId, memID);
                memValue += val;
                fModule->SetSimMemory(
                    neighborId, relNeighborId, memID,
                    (memValue < 0) ?
                        0 :
                        ((memValue > ObjectModule::kMaxSimMemoryValue) ? ObjectModule::kMaxSimMemoryValue : memValue));
                break;
            }
            case kMemorySubtract:
            {
                int memValue = fModule->GetSimMemory(neighborId, relNeighborId, memID);
                memValue -= val;
                fModule->SetSimMemory(
                    neighborId, relNeighborId, memID,
                    (memValue < 0) ?
                        0 :
                        ((memValue > ObjectModule::kMaxSimMemoryValue) ? ObjectModule::kMaxSimMemoryValue : memValue));
                break;
            }
            case kMemoryGetDominant:
                val = fModule->GetDominantMemory(neighborId, relNeighborId, ObjectModule::kMaxSimMemoryValue);
                break;
            case kMemorySet:
            {
                TREE_ERROR_IF(val < 0 || val > ObjectModule::kMaxSimMemoryValue, kTreeErrorUnknown20);
                val =
                    (val < 0) ? 0 : ((val > ObjectModule::kMaxSimMemoryValue) ? ObjectModule::kMaxSimMemoryValue : val);
                fModule->SetSimMemory(neighborId, relNeighborId, memID, val);
                break;
            }
        }
    }
    else
    {
        switch (_param->memoryParam.command)
        {
            case kMemoryGet:
            {
                int memValue = person->GetSimMemory(relPerson, memID);
                val = memValue;
                break;
            }
            case kMemoryAdd:
            {
                int memValue = person->GetSimMemory(relPerson, memID);
                memValue += val;
                person->SetSimMemory(
                    relPerson, memID,
                    (memValue < 0) ?
                        0 :
                        ((memValue > ObjectModule::kMaxSimMemoryValue) ? ObjectModule::kMaxSimMemoryValue : memValue));
                break;
            }
            case kMemorySubtract:
            {
                int memValue = person->GetSimMemory(relPerson, memID);
                memValue -= val;
                person->SetSimMemory(
                    relPerson, memID,
                    (memValue < 0) ?
                        0 :
                        ((memValue > ObjectModule::kMaxSimMemoryValue) ? ObjectModule::kMaxSimMemoryValue : memValue));
                break;
            }
            case kMemoryGetDominant:
                val = person->GetDominantMemory(relPerson, ObjectModule::kMaxSimMemoryValue);
                break;
            case kMemorySet:
            {
                TREE_ERROR_IF(val < 0 || val > ObjectModule::kMaxSimMemoryValue, kTreeErrorUnknown20);
                val =
                    (val < 0) ? 0 : ((val > ObjectModule::kMaxSimMemoryValue) ? ObjectModule::kMaxSimMemoryValue : val);
                person->SetSimMemory(relPerson, memID, val);
                break;
            }
        }
    }
    if (bWrite)
    {
        InterpWriteValue(_param->memoryParam.owner, _param->memoryParam.data, &stackVar, val);
    }
    return kTrueComplete;
}

TreeReturnCode cXObject::TryPassiveInfluence(StackElem* elem, XPrimParam* param)
{
    short originID;
    cXObject* originObject;
    short areaSize;
    short owner;
    short data;
    if (InterpValue(param->passiveInfluence.targetOwner, param->passiveInfluence.targetData, NULL, NULL, &originID,
                    NULL) == kError)
    {
        elem->fObjectID = 0;
        return kError;
    }
    originObject = GetObjectModule()->GetObjectFromID(originID);
    if (param->passiveInfluence.targetArea == kPassiveInfluenceAreaRemove)
    {
        GetSimulator()->GetPassiveInfluenceSystem()->RemoveObjectFromMap(originObject);
    }
    else
    {
        areaSize = 0;
        GetShortComboValue(param->passiveInfluence.targetSizeLoc, &owner, &data);
        if (InterpValue(owner, data, NULL, NULL, &areaSize, NULL) == kError)
        {
            return kError;
        }
        if (areaSize > 32)
        {
            areaSize = 32;
        }
        short triggerDistance = 0;
        short lockoutObject = 0;
        if (param->passiveInfluence.GetTriggerTreeFlag())
        {
            triggerDistance = fTemp[0];
        }
        if (param->passiveInfluence.GetLockoutObjectFlag())
        {
            lockoutObject = fTemp[1];
        }
        GetSimulator()->GetPassiveInfluenceSystem()->AddObjectToMap(
            originObject, param->passiveInfluence.animType, param->passiveInfluence.targetArea, (unsigned char)areaSize,
            param->passiveInfluence.flags, triggerDistance, lockoutObject);
    }
    return kTrueComplete;
}

TreeReturnCode cXObject::TryWantsAndFearsNotify(StackElem*, XPrimParam*) { return kTrueComplete; }

TreeReturnCode cXObject::TryChangeWantFearTree(StackElem*, XPrimParam*) { return kTrueComplete; }

TreeReturnCode cXObject::TrySetMotiveDelta(StackElem* elem, XPrimParam* param)
{
    short incPerHour;
    short maxValue;
    if (!param->setMotiveDelta.IsInfluence())
    {
        return kError;
    }
    if (param->setMotiveDelta.GetClearAll())
    {
        cXObject* pObj = NULL;
        if (param->setMotiveDelta.IsInfluenceOnMe())
        {
            pObj = this;
        }
        else if (param->setMotiveDelta.IsInfluenceOnStackObject())
        {
            pObj = GetObjectModule()->GetObjectFromID(elem->fObjectID);
        }
        GetSimulator()->GetPassiveInfluenceSystem()->ClearInfluenceMotiveDeltas(pObj);
        return kTrueComplete;
    }
    switch (param->setMotiveDelta.motiveNum)
    {
        case kMotiveEnergy:
        case kMotiveComfort:
        case kMotiveHunger:
        case kMotiveHygiene:
        case kMotiveBladder:
        case kMotiveScratch:
        case kMotiveChew:
        case kMotiveSocial:
        case kMotiveFun:
            break;
        default:
            TREE_ERROR(kTreeErrorBadMotive) return kError;
    }
    if (InterpValue(param->setMotiveDelta.deltaOwner, param->setMotiveDelta.deltaData, NULL, NULL, &incPerHour, NULL) ==
        kError)
    {
        return kError;
    }
    if (InterpValue(param->setMotiveDelta.maxOwner, param->setMotiveDelta.maxData, NULL, NULL, &maxValue, NULL) ==
        kError)
    {
        return kError;
    }
    float incPerTick = incPerHour / 60.0f / 30.0f;
    {
        cXObject* pObj = NULL;
        if (param->setMotiveDelta.IsInfluenceOnMe())
        {
            pObj = this;
        }
        else if (param->setMotiveDelta.IsInfluenceOnStackObject())
        {
            pObj = GetObjectModule()->GetObjectFromID(elem->fObjectID);
        }
        signed char typeFlags = param->setMotiveDelta.GetFlagsInTypedMotiveIncFormat();
        if (typeFlags == 0)
        {
            typeFlags = 1;
        }
        GetSimulator()->GetPassiveInfluenceSystem()->SetInfluenceMotiveDelta(pObj, param->setMotiveDelta.motiveNum,
                                                                             incPerTick, maxValue, typeFlags);
    }
    return kTrueComplete;
}

TreeReturnCode cXObject::TryAnimate(StackElem* elem, const AnimateNewParam* param)
{
    const AnimRef* skill = NULL;
    int behavior = param->GetBehavior();
    cXObject* pObj;
    if (behavior == 7)
    {
        pObj = this;
    }
    else if (behavior == 8)
    {
        pObj = GetObjectModule()->GetObjectFromID(elem->fObjectID);
    }
    else
    {
        TREE_ERROR(kTreeErrorBadPrimitive) return kError;
    }
    bool scale = false;
    TreeReturnCode result = resolveSkillForPassiveInfluence(pObj, elem, param, skill, scale);
    if (pObj)
    {
        GetSimulator()->GetPassiveInfluenceSystem()->SetSkillNameID(pObj, skill);
    }
    return result;
}

bool cXObject::Simulate(int ticks)
{
    bool engaged = TreeSim::Simulate(ticks);
    if (engaged)
    {
        if (fData[kObjDataLockoutCount] != 0)
        {
            SetData(kObjDataLockoutCount, fData[kObjDataLockoutCount] - 1);
        }
        for (SpriteSlot* i = fSpriteSlots.begin(); i != fSpriteSlots.end(); ++i)
        {
            i->Tick();
        }
    }
    return engaged;
}

TreeReturnCode cXObject::TryElement(StackElem* elem, short prim, XPrimParam* param)
{
    TreeReturnCode result;
    switch (prim)
    {
        case kTestObjectType:
            result = TryTestObjectType(elem, param);
            return result;
        case kMakeNewCharacter:
            result = TryIsPersonInArea(elem, param);
            return result;
        case kFindGoodLocation:
        {
            TFGL_ACTIONS action;
            FTilePt start;
            int level;
            short relID;
            result = TryFindGoodLocation(elem, param, &action, &start, &level, &relID);
            return result;
        }
        case kRelationship2:
            result = TryRelationship2(elem, param);
            return result;
        case kSetBalloon:
            result = TrySetBalloon(elem, param);
            return result;
        case kCallNamedTree:
            result = TryCallNamedTree(elem, param);
            return result;
        case kMakeActionString:
            result = TryMakeActionString(elem, param);
            return result;
        case kGenericSimCall:
            result = TryGenericSimCall(elem, param);
            return result;
        case kDialog:
            result = TryDialog(elem, param, false);
            return result;
        case kSnap:
            result = TrySnap(elem, param);
            return result;
        case kNotifyStackObject:
            result = TryNotifyStackObject(elem, param);
            return result;
        case kFindFunctionalObject:
            result = TryFindFunctionalObject(elem, param);
            return result;
        case kCallFunctionalTree:
            result = TryCallFunctionalTree(elem, param);
            return result;
        case kPushAction:
            result = TryPushAction(elem, param);
            return result;
        case kDropOnto:
            result = TryDropOnto(elem, param);
            return result;
        case kSnapObject:
            result = TrySnapObject(elem, param);
            return result;
        case kBudget:
            result = TryBudget(elem, param);
            return result;
        case kRelationship:
            result = TryRelationship(elem, param);
            return result;
        case kCreateObject:
            result = TryCreateObject(elem, param);
            return result;
        case kPreloadObject:
            result = TryPreloadObject(elem, param);
            return result;
        case kKillObject:
        {
            short killID = -1;
            result = TryKillObject(elem, param, &killID);
            return result;
        }
        case kFind5WorstMotives:
            result = TryFind5WorstMotives(elem, param);
            return result;
        case kExpression:
            result = TryExpression(&param->expression);
            return result;
        case kIdle:
            result = TryIdle(elem, param);
            return result;
        case kUpdate:
            result = TryUpdate(elem, param);
            return result;
        case kDrop:
            result = TryDrop();
            return result;
        case kGrab:
            result = TryGrab(elem, param);
            return result;
        case kTreeBreak:
            result = TryTreeBreak(elem, param);
            return result;
        case kRandom:
            result = TryRandom(elem, param);
            return result;
        case kDistanceTo:
            result = TryDistanceTo(elem, param);
            return result;
        case kDirectionTo:
            result = TryDirectionTo(elem, param);
            return result;
        case kPlaySound:
            result = TryPlaySound(elem, &param->playSound);
            return result;
        case kKillSounds:
            result = TryKillSounds(elem, &param->killSounds);
            return result;
        case kSetToNext:
            result = TrySetToNext(elem, param);
            return result;
        case kBurn:
            result = TryBurn(elem, param);
            return result;
        case kTutorial:
            result = TryTutorial(elem, param);
            return result;
        case kUserEvent:
            result = TryUserEvent(elem, param);
            return result;
        case kRoomEffect:
            result = TryRoomEffect(elem, param);
            return result;
        case kCheckObject:
            result = TryCheckObject(elem, param);
            return result;
        case kAnimateObject:
            result = TryAnimateObject(elem, param);
            return result;
        case kCompleteGoal:
            result = TryCompleteGoal(elem, param->completeGoal);
            return result;
        case kInventoryCommand:
            result = TryListenForInput(elem, param);
            return result;
        case kCameraControl:
            result = TryCameraControl(elem, param);
            return result;
        case kHUDCreate:
            result = TryHUDCreate(elem, param);
            return result;
        case kHUDAddItem:
            result = TryHUDAddItem(elem, param);
            return result;
        case kHUDManage:
            result = TryHUDManage(elem, param);
            return result;
        case kHUDData:
            result = TryHUDData(elem, param);
            return result;
        case kStartParticleEffect:
            result = TryParticleEffect(elem, param);
            return result;
        case kMemory:
            result = TryMemory(elem, param);
            return result;
        case kPassiveInfluence:
            result = TryPassiveInfluence(elem, param);
            return result;
        case kWantsAndFearsNotify:
            result = TryWantsAndFearsNotify(elem, param);
            return result;
        case kSetMotiveDelta:
            result = TrySetMotiveDelta(elem, param);
            return result;
        case kAnimateNew:
            result = TryAnimate(elem, &param->animateNew);
            return result;
        case kChangeWantFearTree:
            result = TryChangeWantFearTree(elem, param);
            return result;
        case kCustomUI:
            result = TryCustomUI(elem, param);
            return result;
        case kLotTransition:
            result = TryLotTransition(elem, param);
            return result;
        case kFamilyInventory:
            result = TryFamilyInventory(elem, param);
            return result;
        case kSyncAudio:
            result = TrySyncAudio(elem, param);
            return result;
        case kNotifyPlans:
            result = TryNotifyPlans(elem, param);
            return result;
        case kManageClothing:
            result = TryManageClothing(elem, param);
            return result;
        default:
            TREE_ERROR(kTreeErrorBadPrimitive) return kError;
    }
}

TreeReturnCode cXObject::TryKillSounds(StackElem* elem, KillSoundsParam* param)
{
    short sourceID;
    if (param->useStackObject)
    {
        sourceID = elem->fObjectID;
    }
    else
    {
        sourceID = fID;
    }
    cSoundPlayer* sndPlayer = GetSoundPlayer();
    sndPlayer->QuietBySourceID(sourceID);
    return kTrueComplete;
}

TreeReturnCode cXObject::TryPlaySound(StackElem* elem, PlaySoundParam* param)
{
    short soundID = param->soundID;
    short sourceID;
    if (param->GetUseSoundInTemp0())
    {
        soundID = fTemp[0];
    }
    if (param->flags == 0xff)
    {
        sourceID = fID;
    }
    else
    {
        if (param->GetUseStackObjAsSource())
        {
            sourceID = elem->fObjectID;
        }
        else
        {
            sourceID = fID;
        }
        E_ASSERT(param->GetLooped());
    }
    unsigned int namespaceID = elem->fBehavior->GetNamespaceID();
    ConsoleAutoRefCount<SoundInfo> info;
    info = GetObjectFolder()->GetNamespaceSelector(namespaceID)->GetSoundInfo(soundID);
    if (!info)
    {
        namespaceID = elem->fBehavior->GetGlobNamespaceID();
        info = GetObjectFolder()->GetNamespaceSelector(namespaceID)->GetSoundInfo(soundID);
    }
    if (!info)
    {
        return kTrueComplete;
    }
    unsigned int sndEventID = info->GetSoundEventID();
    GetSoundPlayer()->PlayBySource(sndEventID, sourceID, -400, false);
    return kTrueComplete;
}

bool cXObject::GosubObjectTree(cXObject* other, short* stck, short treeID, bool)
{
    ClearIdleStatus();
    if (Gosub(other->GetBehavior(), stck, treeID))
    {
        GetCurElem()->fObjectID = other->GetID();
        return true;
    }
    return false;
}

bool cXObject::RunTree(Behavior* beh, short stackObjectID, const char* name, short* locals)
{
    short treeID = beh->GetTreeIDByName(name);
    if (treeID)
    {
        return RunCheckTree(beh, stackObjectID, treeID, locals);
    }
    return false;
}

bool OnEdithSetFlagField1(cXObject*, int flag, bool before, bool after)
{
    switch (flag)
    {
        case kObjFlagInFloor:
            if (before != after)
            {
                EIFloor::m_bRebuildFloors = true;
            }
            break;
    }
    return true;
}

TreeReturnCode cXObject::TryExpression(ExpressionParam* expression)
{
    TreeReturnCode result;
    const short* plhs;
    float* pflhs;
    short lhs;
    short rhs;
    bool writingToLHS = false;
    short* dataBreakRef = NULL;
    if (expression->rhsOwner == kOwnerLiteral)
    {
        rhs = expression->rhsData;
    }
    else if (InterpValue(expression->rhsOwner, expression->rhsData, NULL, NULL, &rhs, NULL) == kError)
    {
        return kError;
    }
    if (expression->lhsOwner == kOwnerLiteral)
    {
        lhs = expression->lhsData;
        plhs = NULL;
        pflhs = NULL;
    }
    else if (InterpValue(expression->lhsOwner, expression->lhsData, &plhs, &pflhs, &lhs, &dataBreakRef) == kError)
    {
        return kError;
    }
    switch (expression->opType)
    {
        case kExprOpDecrementAndGreaterThan:
            if (plhs)
            {
                InterpWriteValue(expression->lhsOwner, expression->lhsData, &plhs, *plhs - 1);
                lhs = *plhs;
            }
            else if (pflhs)
            {
                *pflhs -= 1.0f;
                lhs = *plhs;
            }
            else
            {
                TREE_ERROR(kTreeErrorNullVariable) return kError;
            }
            result = (TreeReturnCode)(lhs > rhs);
            writingToLHS = true;
            break;
        case kExprOpGreaterEqual:
            if (lhs >= rhs)
            {
                result = kTrueComplete;
            }
            else
            {
                result = kFalseComplete;
            }
            break;
        case kExprOpLessEqual:
            if (lhs <= rhs)
            {
                result = kTrueComplete;
            }
            else
            {
                result = kFalseComplete;
            }
            break;
        case kExprOpNotEqual:
            if (lhs != rhs)
            {
                result = kTrueComplete;
            }
            else
            {
                result = kFalseComplete;
            }
            break;
        case kExprOpAnd:
            TREE_ERROR_IF(!plhs, kTreeErrorNullVariable);
            InterpWriteValue(expression->lhsOwner, expression->lhsData, &plhs, *plhs & rhs);
            result = kTrueComplete;
            writingToLHS = true;
            break;
        case kExprOpOr:
            TREE_ERROR_IF(!plhs, kTreeErrorNullVariable);
            InterpWriteValue(expression->lhsOwner, expression->lhsData, &plhs, *plhs | rhs);
            result = kTrueComplete;
            writingToLHS = true;
            break;
        case kExprOpModulo:
            TREE_ERROR_IF(!plhs, kTreeErrorNullVariable);
            TREE_ERROR_IF(rhs == 0, kTreeErrorDivideByZero);
            if (*plhs < 0)
            {
                InterpWriteValue(expression->lhsOwner, expression->lhsData, &plhs, -*plhs);
            }
            if (rhs < 0)
            {
                rhs = -rhs;
            }
            InterpWriteValue(expression->lhsOwner, expression->lhsData, &plhs, *plhs % rhs);
            result = kTrueComplete;
            writingToLHS = true;
            break;
        case kExprOpIncrementAndLessThan:
            if (plhs)
            {
                InterpWriteValue(expression->lhsOwner, expression->lhsData, &plhs, *plhs + 1);
                lhs = *plhs;
            }
            else if (pflhs)
            {
                *pflhs += 1.0f;
                lhs = *plhs;
            }
            else
            {
                TREE_ERROR(kTreeErrorNullVariable) return kError;
            }
            result = (TreeReturnCode)(rhs > lhs);
            writingToLHS = true;
            break;
        case kExprOpLessThan:
            if (lhs < rhs)
            {
                result = kTrueComplete;
            }
            else
            {
                result = kFalseComplete;
            }
            break;
        case kExprOpGreaterThan:
            if (lhs > rhs)
            {
                result = kTrueComplete;
            }
            else
            {
                result = kFalseComplete;
            }
            break;
        case kExprOpEqual:
            if (lhs == rhs)
            {
                result = kTrueComplete;
            }
            else
            {
                result = kFalseComplete;
            }
            break;
        case kExprOpAssign:
            if (plhs)
            {
                InterpWriteValue(expression->lhsOwner, expression->lhsData, &plhs, rhs);
            }
            else if (pflhs)
            {
                *pflhs = rhs;
            }
            else
            {
                TREE_ERROR(kTreeErrorNullVariable) return kError;
            }
            result = kTrueComplete;
            writingToLHS = true;
            break;
        case kExprOpAdd:
            if (plhs)
            {
                InterpWriteValue(expression->lhsOwner, expression->lhsData, &plhs, *plhs + rhs);
            }
            else if (pflhs)
            {
                *pflhs += rhs;
            }
            else
            {
                TREE_ERROR(kTreeErrorNullVariable) return kError;
            }
            result = kTrueComplete;
            writingToLHS = true;
            break;
        case kExprOpSubtract:
            if (plhs)
            {
                InterpWriteValue(expression->lhsOwner, expression->lhsData, &plhs, *plhs - rhs);
            }
            else if (pflhs)
            {
                *pflhs -= rhs;
            }
            else
            {
                TREE_ERROR(kTreeErrorNullVariable) return kError;
            }
            result = kTrueComplete;
            writingToLHS = true;
            break;
        case kExprOpMultiply:
            if (plhs)
            {
                InterpWriteValue(expression->lhsOwner, expression->lhsData, &plhs, *plhs * rhs);
            }
            else if (pflhs)
            {
                *pflhs *= rhs;
            }
            else
            {
                TREE_ERROR(kTreeErrorNullVariable) return kError;
            }
            result = kTrueComplete;
            writingToLHS = true;
            break;
        case kExprOpDivide:
            TREE_ERROR_IF(rhs == 0, kTreeErrorDivideByZero);
            if (plhs)
            {
                InterpWriteValue(expression->lhsOwner, expression->lhsData, &plhs, *plhs / rhs);
            }
            else if (pflhs)
            {
                *pflhs /= rhs;
            }
            else
            {
                TREE_ERROR(kTreeErrorNullVariable) return kError;
            }
            result = kTrueComplete;
            writingToLHS = true;
            break;
        case kExprOpSetFlag:
            TREE_ERROR_IF(rhs > 16, kTreeErrorValueOutOfRange);
            if (plhs)
            {
                int flag = 1 << (rhs - 1);
                int prevval = *plhs;
                InterpWriteValue(expression->lhsOwner, expression->lhsData, &plhs, prevval | flag);
                switch (expression->lhsData)
                {
                    case kObjDataFlags:
                        OnEdithSetFlagField1(this, flag, prevval & flag, *plhs & flag);
                        break;
                }
            }
            else
            {
                TREE_ERROR(kTreeErrorNullVariable) return kError;
            }
            result = kTrueComplete;
            writingToLHS = true;
            break;
        case kExprOpClearFlag:
            TREE_ERROR_IF(rhs > 16, kTreeErrorValueOutOfRange);
            if (plhs)
            {
                int prevval = *plhs;
                int flag = 1 << (rhs - 1);
                InterpWriteValue(expression->lhsOwner, expression->lhsData, &plhs, prevval & ~flag);
                switch (expression->lhsData)
                {
                    case kObjDataFlags:
                        OnEdithSetFlagField1(this, flag, prevval & flag, *plhs & flag);
                        break;
                }
            }
            else
            {
                TREE_ERROR(kTreeErrorNullVariable) return kError;
            }
            result = kTrueComplete;
            break;
        case kExprOpTestFlag:
            TREE_ERROR_IF(rhs > 16, kTreeErrorValueOutOfRange);
            if (lhs & (1 << (rhs - 1)))
            {
                result = kTrueComplete;
            }
            else
            {
                result = kFalseComplete;
            }
            break;
        default:
            TREE_ERROR(kTreeErrorBadExpressionOperator) return kError;
    }
    if (writingToLHS)
    {
        switch (expression->lhsOwner)
        {
            case kOwnerMyMotive:
            case kOwnerStackObjMotive:
            case kOwnerStackObjMotiveByTemp:
                if (pflhs)
                {
                    if (*pflhs < -100.0f)
                    {
                        *pflhs = -100.0f;
                    }
                    else if (*pflhs > 100.0f)
                    {
                        *pflhs = 100.0f;
                    }
                }
                break;
        }
        if (EdithVariableSet::s_bTaggedGraphicField == true)
        {
            if (expression->lhsOwner == kOwnerStackObjData)
            {
                cXObject* obj = GetObjectFromID(GetCurElem()->fObjectID);
                obj->TagGraphicsField();
            }
            else if (expression->lhsOwner == kOwnerMyData)
            {
                TagGraphicsField();
            }
            EdithVariableSet::s_bTaggedGraphicField = false;
        }
    }
    return result;
}

static int fround(float f)
{
    if (f < 0.0f)
    {
        return f - 0.5;
    }
    return 0.5 + f;
}

void cXObject::GetShortComboValue(unsigned char combo, short* owner, short* data)
{
    if (combo == kComboMyObjectID)
    {
        *owner = kOwnerMyData;
        *data = kObjDataObjectID;
    }
    else if (combo == kComboStackObjID)
    {
        *owner = kOwnerStackObjID;
        *data = 0;
    }
    else if (combo >= kComboFirstTemp && combo <= kComboLastTemp)
    {
        *owner = kOwnerTemp;
        *data = combo - kComboFirstTemp;
    }
    else if (combo >= kComboFirstLocal && combo <= kComboLastLocal)
    {
        *owner = kOwnerLocal;
        *data = combo - kComboFirstLocal;
    }
    else if (combo >= kComboFirstParam && combo <= kComboLastParam)
    {
        *owner = kOwnerParam;
        *data = combo - kComboFirstParam;
    }
    else
    {
        *owner = kOwnerLiteral;
        *data = combo - kComboLiteralZero;
    }
}

signed short cXObject::GetValueFromShortOwnerCombo(unsigned char combo)
{
    short owner;
    short data;
    short value;
    GetShortComboValue(combo, &owner, &data);
    InterpValue(owner, data, NULL, NULL, &value, NULL);
    return value;
}

void cXObject::SetValueInShortOwnerCombo(unsigned char combo, short value)
{
    short owner;
    short data;
    const short* dataRef = NULL;
    GetShortComboValue(combo, &owner, &data);
    InterpValue(owner, data, &dataRef, NULL, NULL, NULL);
    InterpWriteValue(owner, data, &dataRef, value);
}

TreeReturnCode cXObject::InterpValue(short ownerField,
                                     short dataField,
                                     const short** dataRef,
                                     float** floatRef,
                                     short* pResultValue,
                                     short** dataRef2)
{
    const signed short* ptemp = NULL;
    bool isWrite = dataRef ? true : false;
    cXObject* obj;
    cXPerson* person;
    Neighbor* neighbor;
    signed short dataField2;

    if (!dataRef)
    {
        dataRef = &ptemp;
    }
    *dataRef = NULL;
    signed short data = 0;
    if (floatRef)
    {
        *floatRef = NULL;
    }
    if (dataRef2)
    {
        *dataRef2 = NULL;
    }

    switch (ownerField)
    {
        case kOwnerStackObjHasFunction:
            obj = GetObjectFromID(GetCurElem()->fObjectID);
            TREE_ERROR_IF(!obj, kTreeErrorUnknown10);
            if (obj->GetFnTable()->GetTreeID((ObjEntryPoint)dataField))
            {
                data = 1;
            }
            else
            {
                data = 0;
            }
            break;
        case kOwnerNeighborhoodVar:
            TREE_ERROR_IF(dataField <= 0 || dataField >= Neighborhood::kNeighborhoodVarCount, kTreeErrorUnknown60);
            *dataRef = &GetNeighborhood()->GetNeighborhoodVarRef(dataField);
            data = **dataRef;
            if (dataField != 7)
            {
                data = **dataRef;
            }
            break;
        case kOwnerJobData:
            TREE_ERROR(kTreeErrorUnknown58) return kError;
        case kOwnerStackObjDynSpriteFlagsByTemp:
            TREE_ERROR_IF(dataField < 0 || dataField >= kNumTemps, kTreeErrorBadTemp);
            obj = GetObjectFromID(GetCurElem()->fObjectID);
            if (obj)
            {
                signed short index = fTemp[dataField];
                TREE_ERROR_IF(index < 0 || index >= obj->fNumDynSprites, kTreeErrorBadDynSprite);
                *dataRef = &obj->fDynSpriteFlags[index];
                data = **dataRef;
                break;
            }
            TREE_ERROR(kTreeErrorUnknown10) return kError;
        case kOwnerConstant:
        case kOwnerConstantByTemps:
        {
            signed short id = 0;
            int index = 0;
            if (ownerField == kOwnerConstant)
            {
                if (!XObjLang::GetConstantsID(dataField, &id, &index))
                {
                    TREE_ERROR(kTreeErrorBadConstant) return kError;
                }
                if (index == XObjLang::kConstantIndexFromTemp)
                {
                    index = fTemp[0];
                }
            }
            else
            {
                id = GetTemp(0);
                index = dataField;
                if (dataField == XObjLang::kConstantIndexFromTemp)
                {
                    index = GetTemp(1);
                }
            }
            Behavior* pBehavior = GetCurElem()->fBehavior;
            ConsoleAutoRefCount<ObjectDataBehaviorConstants> bc;
            TREE_ERROR_IF(pBehavior->GetResFileID(id) == -1, kTreeErrorBadConstant);
            if (pBehavior->GetConstants(id, bc.AsPPTypeParam()))
            {
                TREE_ERROR_IF(index < 0 || index >= bc->CountValues(), kTreeErrorBadConstant);
                data = bc->GetValue(index);
            }
            else if (!(ObjectDataBehaviorConstants*)bc)
            {
                TREE_ERROR(kTreeErrorBadConstant) return kError;
            }
            break;
        }
        case kOwnerNeighborData:
            data = GetNeighborhood()->GetNeighborData(GetCurElem()->fObjectID, dataField, dataRef);
            break;
        case kOwnerRoomByTemp0:
        {
            unsigned short roomID = fTemp[0];
            Room* r;
            switch (dataField)
            {
                case kRoomDataAmbientLight:
                    if (roomID == Room::kInvalidRoomID)
                    {
                        data = 0;
                        break;
                    }
                    r = RoomManager::GetRoomManager()->GetRoom(roomID);
                    TREE_ERROR_IF(!r, kTreeErrorBadRoom);
                    data = 100.0f * r->GetAmbientLight();
                    break;
                case kRoomDataIsOutside:
                    if (roomID == Room::kInvalidRoomID)
                    {
                        data = 1;
                        break;
                    }
                    r = RoomManager::GetRoomManager()->GetRoom(roomID);
                    TREE_ERROR_IF(!r, kTreeErrorBadRoom);
                    data = r->IsOutside() ? 1 : 0;
                    break;
                case kRoomDataExists:
                    if (roomID == Room::kInvalidRoomID)
                    {
                        data = 0;
                        break;
                    }
                    r = RoomManager::GetRoomManager()->GetRoom(roomID);
                    TREE_ERROR_IF(!r, kTreeErrorBadRoom);
                    data = 1;
                    break;
                case kRoomDataArea:
                    if (roomID == Room::kInvalidRoomID)
                    {
                        data = 0;
                        break;
                    }
                    r = RoomManager::GetRoomManager()->GetRoom(roomID);
                    TREE_ERROR_IF(!r, kTreeErrorBadRoom);
                    data = r->GetArea();
                    break;
                case kRoomDataEnvironmentScore:
                    r = RoomManager::GetRoomManager()->GetRoom(roomID);
                    TREE_ERROR_IF(!r, kTreeErrorBadRoom);
                    data = RoomManager::GetRoomManager()->GetRoomEnvironmentScore(roomID);
                    break;
                default:
                    TREE_ERROR(kTreeErrorBadRoomDataField) return kError;
            }
            break;
        }
        case kOwnerStackObjAttributeByParam:
            TREE_ERROR_IF(dataField < 0 || dataField >= GetCurElem()->fNumParams, kTreeErrorBadParam);
            dataField = GetCurElem()->GetParams()[dataField];
            obj = GetObjectFromID(GetCurElem()->fObjectID);
            TREE_ERROR_IF(dataField >= obj->GetNumAttr(), kTreeErrorBadAttribute);
            TREE_ERROR_IF(!obj, kTreeErrorUnknown10);
            *dataRef = &obj->fAttrs[dataField];
            data = **dataRef;
            break;
        case kOwnerStackObjDefinition:
            TREE_ERROR_IF(dataField >= kNumDefinitionFields, kTreeErrorBadDefinitionField);
            obj = GetObjectFromID(GetCurElem()->fObjectID);
            if (obj)
            {
                data = ((const signed short*)obj->GetDef())[dataField];
                break;
            }
            TREE_ERROR(kTreeErrorUnknown10) return kError;
        case kOwnerMyPersonData:
        {
            bool valPData = cXPerson::isValidPersonDataField(dataField);
            bool valNData = Neighbor::isValidNeighborPersonDataField(dataField);
            TREE_ERROR_IF(GetType() != kObjTypePerson, kTreeErrorNotAPerson);
            TREE_ERROR_IF(dataField < 0 || (!valPData && !valNData), kTreeErrorBadPersonDataField);
            person = GetPerson();
            if (valPData)
            {
                dataField = cXPerson::TranslasteToNewPersonDataIndex(dataField, true);
                *dataRef = &person->GetPersonDataArray()[dataField];
                data = **dataRef;
            }
            else if (valNData)
            {
                dataField = Neighbor::TranslasteToNewNeighborPersonDataIndex(dataField, true);
                *dataRef = &person->GetNeighbor()->GetNeighborPersonDataArray()[dataField];
                data = **dataRef;
            }
            else
            {
                *dataRef = &person->GetPersonDataArray()[dataField];
                data = **dataRef;
            }
            if (PersistentData::IsPersonality(dataField))
            {
                fModule->PersonalityAccessed(person, dataField, isWrite);
            }
            else if (PersistentData::IsSkill(dataField))
            {
                fModule->SkillAccessed(person, dataField, isWrite);
            }
            break;
        }
        case kOwnerMyPersonDataByTemp:
        {
            TREE_ERROR_IF(GetType() != kObjTypePerson, kTreeErrorNotAPerson);
            TREE_ERROR_IF(dataField < 0 || dataField >= kNumTemps, kTreeErrorBadTemp);
            dataField2 = fTemp[dataField];
            bool valPData = cXPerson::isValidPersonDataField(dataField2);
            bool valNData = Neighbor::isValidNeighborPersonDataField(dataField2);
            TREE_ERROR_IF(dataField2 < 0 || (!valPData && !valNData), kTreeErrorBadPersonDataField);
            person = GetPerson();
            if (valPData)
            {
                dataField2 = cXPerson::TranslasteToNewPersonDataIndex(dataField2, true);
                *dataRef = &person->GetPersonDataArray()[dataField2];
                data = **dataRef;
            }
            else if (valNData)
            {
                dataField2 = Neighbor::TranslasteToNewNeighborPersonDataIndex(dataField2, true);
                *dataRef = &person->GetNeighbor()->GetNeighborPersonDataArray()[dataField2];
                data = **dataRef;
            }
            else
            {
                *dataRef = &person->GetPersonDataArray()[dataField2];
                data = **dataRef;
            }
            if (PersistentData::IsPersonality(dataField2))
            {
                fModule->PersonalityAccessed(person, dataField2, isWrite);
            }
            else if (PersistentData::IsSkill(dataField2))
            {
                fModule->SkillAccessed(person, dataField2, isWrite);
            }
            break;
        }
        case kOwnerStackObjPersonDataByTemp:
        {
            cXObject* obj = GetObjectFromID(GetCurElem()->fObjectID);
            TREE_ERROR_IF(!obj, kTreeErrorBadStackObject);
            TREE_ERROR_IF(obj->GetType() != kObjTypePerson, kTreeErrorNotAPerson);
            TREE_ERROR_IF(dataField < 0 || dataField >= kNumTemps, kTreeErrorBadTemp);
            dataField2 = fTemp[dataField];
            bool valPData = cXPerson::isValidPersonDataField(dataField2);
            bool valNData = Neighbor::isValidNeighborPersonDataField(dataField2);
            TREE_ERROR_IF(dataField2 < 0 || (!valPData && !valNData), kTreeErrorBadPersonDataField);
            person = obj->GetPerson();
            if (valPData)
            {
                dataField2 = cXPerson::TranslasteToNewPersonDataIndex(dataField2, true);
                *dataRef = &person->GetPersonDataArray()[dataField2];
                data = **dataRef;
            }
            else if (valNData)
            {
                dataField2 = Neighbor::TranslasteToNewNeighborPersonDataIndex(dataField2, true);
                *dataRef = &person->GetNeighbor()->GetNeighborPersonDataArray()[dataField2];
                data = **dataRef;
            }
            else
            {
                *dataRef = &person->GetPersonDataArray()[dataField2];
                data = **dataRef;
            }
            if (PersistentData::IsPersonality(dataField2))
            {
                fModule->PersonalityAccessed(person, dataField2, isWrite);
            }
            else if (PersistentData::IsSkill(dataField2))
            {
                fModule->SkillAccessed(person, dataField2, isWrite);
            }
            break;
        }
        case kOwnerNeighborPersonData:
        {
            Neighbor* n = GetNeighborhood()->FindNeighborByID(GetCurElem()->fObjectID);
            TREE_ERROR_IF(!n, kTreeErrorBadNeighbor);
            TREE_ERROR_IF(dataField < 0 || !Neighbor::isValidNeighborPersonDataField(dataField),
                          kTreeErrorBadPersonDataField);
            data = n->GetNeighborPersonData(Neighbor::TranslasteToNewNeighborPersonDataIndex(dataField, true));
            break;
        }
        case kOwnerStackObjPersonData:
        {
            bool valPData = cXPerson::isValidPersonDataField(dataField);
            bool valNData = Neighbor::isValidNeighborPersonDataField(dataField);
            TREE_ERROR_IF(dataField < 0 || (!valPData && !valNData), kTreeErrorBadPersonDataField);
            cXObject* obj = GetObjectFromID(GetCurElem()->fObjectID);
            TREE_ERROR_IF(!obj, kTreeErrorBadStackObject);
            TREE_ERROR_IF(obj->GetType() != kObjTypePerson, kTreeErrorNotAPerson);
            cXPerson* person = obj->GetPerson();
            if (valPData)
            {
                dataField = cXPerson::TranslasteToNewPersonDataIndex(dataField, true);
                *dataRef = &person->GetPersonDataArray()[dataField];
                data = **dataRef;
            }
            else if (valNData)
            {
                dataField = Neighbor::TranslasteToNewNeighborPersonDataIndex(dataField, true);
                *dataRef = &person->GetNeighbor()->GetNeighborPersonDataArray()[dataField];
                data = **dataRef;
            }
            else
            {
                *dataRef = &person->GetPersonDataArray()[dataField];
                data = **dataRef;
            }
            if (PersistentData::IsPersonality(dataField))
            {
                fModule->PersonalityAccessed(person, dataField, isWrite);
            }
            else if (PersistentData::IsSkill(dataField))
            {
                fModule->SkillAccessed(person, dataField, isWrite);
            }
            break;
        }
        case kOwnerStackObjFamilyStat:
        {
            Neighbor* pNeighbor = GetNeighborhood()->FindNeighborByID(GetCurElem()->fObjectID);
            TREE_ERROR_IF(!pNeighbor, kTreeErrorBadNeighbor);
            Family* pFamily = pNeighbor->GetFamily();
            if (pFamily && pFamily->GetStatRef(dataField, dataRef) && *dataRef)
            {
                data = **dataRef;
            }
            break;
        }
        case kOwnerCheckTreeAdRange:
            if (cXPerson::sbAllowingCheckTreeAds)
            {
                TTabScratchEntry* entry = ObjTestSim::GetCheckTreeAds();
                TREE_ERROR_IF(dataField < 0 || dataField >= entry->CountAds(), kTreeErrorBadMotive);
                *dataRef = entry->GetRangeRef(dataField);
                data = **dataRef;
            }
            else
            {
                tempDataPrim = 0;
                data = 0;
                *dataRef = &tempDataPrim;
            }
            break;
        case kOwnerCheckTreeAdPersonalityVar:
            if (cXPerson::sbAllowingCheckTreeAds)
            {
                TTabScratchEntry* entry = ObjTestSim::GetCheckTreeAds();
                TREE_ERROR_IF(dataField < 0 || dataField >= entry->CountAds(), kTreeErrorBadMotive);
                *dataRef = entry->GetPersonalityVarRef(dataField);
                data = **dataRef;
            }
            else
            {
                tempDataPrim = 0;
                data = 0;
                *dataRef = &tempDataPrim;
            }
            break;
        case kOwnerCheckTreeAdMin:
            if (cXPerson::sbAllowingCheckTreeAds)
            {
                TTabScratchEntry* entry = ObjTestSim::GetCheckTreeAds();
                TREE_ERROR_IF(dataField < 0 || dataField >= entry->CountAds(), kTreeErrorBadMotive);
                *dataRef = entry->GetMinRef(dataField);
                data = **dataRef;
            }
            else
            {
                tempDataPrim = 0;
                data = 0;
                *dataRef = &tempDataPrim;
            }
            break;
        case kOwnerMySlot:
        {
            ObjectSlot* slot = GetObjectSlot(dataField);
            if (slot)
            {
                data = slot->GetObjectID();
                break;
            }
            TREE_ERROR(kTreeErrorBadSlot) return kError;
        }
        case kOwnerStackObjSlot:
            obj = GetObjectFromID(GetCurElem()->fObjectID);
            if (obj)
            {
                ObjectSlot* slot = obj->GetObjectSlot(dataField);
                if (slot)
                {
                    data = slot->GetObjectID();
                    break;
                }
                TREE_ERROR(kTreeErrorBadSlot) return kError;
            }
            TREE_ERROR(kTreeErrorBadStackObject) return kError;
        case kOwnerStackObjMotive:
        {
            TREE_ERROR_IF(dataField < 0 || dataField >= kMotiveCount, kTreeErrorBadMotive);
            cXObject* obj = GetObjectFromID(GetCurElem()->fObjectID);
            TREE_ERROR_IF(!obj, kTreeErrorBadStackObject);
            TREE_ERROR_IF(obj->GetType() != kObjTypePerson, kTreeErrorNotAPerson);
            cXPerson* person = obj->GetPerson();
            float mot = person->GetMotive(dataField);
            data = fround(mot);
            if (floatRef)
            {
                *floatRef = person->GetMotiveRef(dataField);
            }
            fModule->MotiveAccessed(person, dataField, isWrite);
            break;
        }
        case kOwnerStackObjMotiveByTemp:
        {
            TREE_ERROR_IF(dataField < 0 || dataField >= kNumTemps, kTreeErrorBadTemp);
            TREE_ERROR_IF(fTemp[dataField] < 0 || fTemp[dataField] >= kMotiveCount, kTreeErrorBadMotive);
            cXObject* obj = GetObjectFromID(GetCurElem()->fObjectID);
            TREE_ERROR_IF(!obj, kTreeErrorBadStackObject);
            TREE_ERROR_IF(obj->GetType() != kObjTypePerson, kTreeErrorNotAPerson);
            cXPerson* person = obj->GetPerson();
            float mot = person->GetMotive(fTemp[dataField]);
            data = fround(mot);
            if (floatRef)
            {
                *floatRef = person->GetMotiveRef(fTemp[dataField]);
            }
            fModule->MotiveAccessed(person, dataField, isWrite);
            break;
        }
        case kOwnerMyMotive:
        {
            TREE_ERROR_IF(dataField < 0 || dataField >= kMotiveCount, kTreeErrorBadMotive);
            TREE_ERROR_IF(GetType() != kObjTypePerson, kTreeErrorNotAPerson);
            cXPerson* person = GetPerson();
            float mot = person->GetMotive(dataField);
            data = fround(mot);
            if (floatRef)
            {
                *floatRef = person->GetMotiveRef(dataField);
            }
            fModule->MotiveAccessed(person, dataField, isWrite);
            break;
        }
        case kOwnerMyAttribute:
            TREE_ERROR_IF(dataField < 0 || dataField >= GetNumAttr(), kTreeErrorBadAttribute);
            *dataRef = &fAttrs[dataField];
            data = **dataRef;
            break;
        case kOwnerMySemiAttribute:
            TREE_ERROR_IF(dataField < 0 || dataField >= GetNumSemiAttr(), kTreeErrorBadAttribute);
            *dataRef = &fSemiAttrs[dataField];
            data = **dataRef;
            break;
        case kOwnerMyStaticAttribute:
            TREE_ERROR_IF(dataField < 0 || dataField >= GetNumStaticAttr(), kTreeErrorBadAttribute);
            *dataRef = &fStaticAttrs[dataField];
            data = **dataRef;
            break;
        case kOwnerMyTypeAttribute:
            TREE_ERROR_IF(dataField < 0 || dataField >= GetSelector()->CountTypeAttributes(),
                          kTreeErrorBadTypeAttribute);
            *dataRef = &GetSelector()->GetTypeAttributes()[dataField];
            data = **dataRef;
            break;
        case kOwnerStackObjID:
            TREE_ERROR_IF(dataField != 0, kTreeErrorBadStackObjIDField);
            *dataRef = &GetNthElem(GetStackSize() - 1 - dataField)->fObjectID;
            data = **dataRef;
            break;
        case kOwnerStackObjAttribute:
            obj = GetObjectFromID(GetCurElem()->fObjectID);
            if (obj)
            {
                TREE_ERROR_IF(dataField < 0 || dataField >= obj->GetNumAttr(), kTreeErrorBadAttribute);
                *dataRef = &obj->fAttrs[dataField];
                data = **dataRef;
                break;
            }
            TREE_ERROR(kTreeErrorUnknown10) return kError;
        case kOwnerStackObjSemiAttribute:
            obj = GetObjectFromID(GetCurElem()->fObjectID);
            if (obj)
            {
                TREE_ERROR_IF(dataField < 0 || dataField >= obj->GetNumSemiAttr(), kTreeErrorBadAttribute);
                *dataRef = &obj->fSemiAttrs[dataField];
                data = **dataRef;
                break;
            }
            TREE_ERROR(kTreeErrorUnknown10) return kError;
        case kOwnerStackObjStaticAttribute:
            obj = GetObjectFromID(GetCurElem()->fObjectID);
            if (obj)
            {
                TREE_ERROR_IF(dataField < 0 || dataField >= obj->GetNumStaticAttr(), kTreeErrorBadAttribute);
                *dataRef = &obj->fStaticAttrs[dataField];
                data = **dataRef;
                break;
            }
            TREE_ERROR(kTreeErrorUnknown10) return kError;
        case kOwnerStackObjTypeAttribute:
            obj = GetObjectFromID(GetCurElem()->fObjectID);
            if (obj)
            {
                TREE_ERROR_IF(dataField < 0 || dataField >= obj->GetSelector()->CountTypeAttributes(),
                              kTreeErrorBadTypeAttribute);
                *dataRef = &obj->GetSelector()->GetTypeAttributes()[dataField];
                data = **dataRef;
                break;
            }
            TREE_ERROR(kTreeErrorUnknown10) return kError;
        case kOwnerMyData:
            TREE_ERROR_IF(!ContainsData(dataField), kTreeErrorBadDataField);
            *dataRef = &fData[dataField];
            data = **dataRef;
            if (dataField == kObjDataLockoutCount)
            {
                ClearIdleStatus();
            }
            break;
        case kOwnerStackObjData:
            obj = GetObjectFromID(GetCurElem()->fObjectID);
            if (obj)
            {
                *dataRef = &obj->fData[dataField];
                data = **dataRef;
            }
            else
            {
                TREE_ERROR(kTreeErrorUnknown10) return kError;
            }
            if (dataField == kObjDataLockoutCount)
            {
                obj->ClearIdleStatus();
            }
            break;
        case kOwnerGlobal:
            TREE_ERROR_IF(dataField < 0 || dataField >= cSimulator::kSimGlobalCount, kTreeErrorBadGlobal);
            if (GetSimulator()->GetGlobalRef(dataField, (short**)dataRef))
            {
                data = **dataRef;
            }
            else if (dataField == cSimulator::kSimGlobalCheatsLow)
            {
                unsigned int cheats = GetSimulator()->GetPlayerCheatsValue();
                data = (unsigned short)cheats;
            }
            else if (dataField == cSimulator::kSimGlobalCheatsHigh)
            {
                unsigned int cheats = GetSimulator()->GetPlayerCheatsValue();
                data = cheats >> 16;
            }
            else if (dataField == cSimulator::kSimGlobalHomeTikiLot)
            {
                data = LotManager::Instance()->WhereIsHomeTiki();
            }
            else
            {
                data = GetSimulator()->GetGlobal(dataField);
            }
            break;
        case kOwnerLiteral:
            data = dataField;
            break;
        case kOwnerTemp:
            TREE_ERROR_IF(dataField < 0 || dataField >= kNumTemps, kTreeErrorBadTemp);
            *dataRef = &fTemp[dataField];
            data = **dataRef;
            break;
        case kOwnerStackObjTemp:
            obj = GetObjectFromID(GetCurElem()->fObjectID);
            if (obj)
            {
                TREE_ERROR_IF(dataField < 0 || dataField >= kNumTemps, kTreeErrorBadTemp);
                *dataRef = &obj->fTemp[dataField];
                data = **dataRef;
                break;
            }
            TREE_ERROR(kTreeErrorUnknown10) return kError;
        case kOwnerTempByTemp:
            if (dataField < 0 || dataField >= kNumTemps)
            {
                TREE_ERROR(kTreeErrorBadTemp) return kError;
            }
            TREE_ERROR_IF(fTemp[dataField] < 0 || fTemp[dataField] >= kNumTemps, kTreeErrorBadTemp);
            *dataRef = &fTemp[fTemp[dataField]];
            data = **dataRef;
            break;
        case kOwnerParam:
            TREE_ERROR_IF(dataField < 0 || dataField >= GetCurElem()->fNumParams, kTreeErrorBadParam);
            *dataRef = &GetCurElem()->GetParams()[dataField];
            data = **dataRef;
            break;
        case kOwnerLocal:
            TREE_ERROR_IF(dataField < 0 || dataField >= GetCurElem()->fNumLocalVars, kTreeErrorBadParam);
            *dataRef = &GetCurElem()->GetLocals()[dataField];
            data = **dataRef;
            break;
        case kOwnerLotVisited:
            if (LotManager::Instance()->HasLotBeenVisited(dataField))
            {
                data = 1;
            }
            else
            {
                data = 0;
            }
            break;
        case kOwnerTutorialUnlocked:
        {
            IGoalUnlock* unlocks = GetNeighborhood()->GetGoalAndUnlockData();
            TREE_ERROR_IF(dataField < 0 || dataField >= unlocks->GetUnlockCount(IGoalUnlock::kUnlockTypeTutorial),
                          kTreeErrorUnknown60);
            bool isUnlocked = unlocks->IsUnlocked(IGoalUnlock::kUnlockTypeTutorial, dataField);
            data = isUnlocked ? 1 : 0;
            break;
        }
        case kOwnerNeighborDefinition:
        {
            Neighbor* n = GetNeighborhood()->FindNeighborByID(GetCurElem()->fObjectID);
            TREE_ERROR_IF(!n, kTreeErrorBadNeighbor);
            TREE_ERROR_IF(dataField < 0 || dataField >= kNumDefinitionFields, kTreeErrorBadDefinitionField);
            if (!n->GetSelector())
            {
                TREE_ERROR_IF(!n, kTreeErrorBadNeighbor);
            }
            data = ((const signed short*)n->GetSelector()->GetDefinition())[dataField];
            break;
        }
        case kOwnerUnknown43:
        case kOwnerUnknown44:
        {
            cXObject* pObject = GetObjectFromID(GetCurElem()->fObjectID);
            TREE_ERROR_IF(!pObject, kTreeErrorBadStackObject);
            TREE_ERROR_IF(pObject->GetType() != kObjTypePerson, kTreeErrorNotAPerson);
            cXPerson* pPerson = pObject->GetPerson();
            TREE_ERROR_IF(!pPerson, kTreeErrorNotAPerson);
            CasSimDescription* pSimDescription = pPerson->GetSimDescription();
            TREE_ERROR_IF(!pSimDescription, kTreeErrorNotAPerson);
            if (ownerField == kOwnerUnknown43)
            {
                data = 9;
            }
            else
            {
                data = 0;
            }
            break;
        }
        case kOwnerUnknown39:
            data = 0;
            break;
        case kOwnerIngredientByTemp0:
        {
            signed short fcsTokenID = fTemp[0];
            IngredientManager* pIngredientManager = GetIngredientManager();
            const IngredientToken* pToken = pIngredientManager->FindIngredientToken(fcsTokenID);
            TREE_ERROR_IF(!pToken, kTreeErrorTokenNotFound);
            if (!pToken)
            {
                data = 0;
            }
            else
            {
                switch (dataField)
                {
                    case kIngredientDataCost:
                        data = pToken->m_Cost;
                        break;
                    case kIngredientDataFoodColor:
                        data = pToken->m_FoodColor;
                        break;
                    case kIngredientDataHungerModifier:
                        data = pToken->m_HungerModifier;
                        break;
                    case kIngredientDataEnergyModifier:
                        data = pToken->m_EnergyModifier;
                        break;
                    case kIngredientDataFunModifier:
                        data = pToken->m_FunModifier;
                        break;
                    case kIngredientDataBladderModifier:
                        data = pToken->m_BladderModifier;
                        break;
                    case kIngredientDataUnlockLevel:
                        data = pToken->m_UnlockLevel;
                        break;
                }
            }
            break;
        }
        case kOwnerInventoryTokenByTemp0:
        {
            const InventoryTokens* pToken = InventoryItems::GetTokenFromID(fTemp[0]);
            TREE_ERROR_IF(!pToken, kTreeErrorTokenNotFound);
            if (!pToken)
            {
                data = 0;
            }
            else
            {
                switch (dataField)
                {
                    case kTokenDataToolClass:
                        data = pToken->toolClass;
                        break;
                    case kTokenDataToolLevel:
                        data = pToken->toolLevel;
                        break;
                    case kTokenDataHarvestHeight:
                        data = pToken->harvestHeight;
                        break;
                    case kTokenDataToolClassHarvest:
                        data = pToken->toolClassHarvest;
                        break;
                    case kTokenDataToolLevelHarvest:
                        data = pToken->toolLevelHarvest;
                        break;
                    case kTokenDataReplenishRate:
                        data = pToken->replenishRate;
                        break;
                    case 6:
                        data = 0;
                        break;
                    case kTokenDataFcsID:
                        data = pToken->FCS_ID;
                        break;
                    case kTokenDataFlagsLow:
                        data = (unsigned short)pToken->flags;
                        break;
                    case kTokenDataFlagsHigh:
                        data = (unsigned int)pToken->flags >> 16;
                        break;
                    case kTokenDataGuidLow:
                        data = (unsigned short)pToken->GUID;
                        break;
                    case kTokenDataGuidHigh:
                        data = (unsigned int)pToken->GUID >> 16;
                        break;
                    case kTokenDataInventoryIndex:
                    {
                        InventoryItems* pInventory = InventoryItems::GetTribeInventory();
                        if (pInventory)
                        {
                            data = pInventory->GetTokenItemIndex(fTemp[0]);
                        }
                        else
                        {
                            data = -1;
                        }
                        break;
                    }
                    case kTokenDataSeedSourceGuidLow:
                        data = (unsigned short)pToken->seedSourceGUID;
                        break;
                    case kTokenDataSeedSourceGuidHigh:
                        data = (unsigned int)pToken->seedSourceGUID >> 16;
                        break;
                    case kTokenDataHarvestTool:
                        data = (unsigned short)pToken->GetHarvestTool();
                        break;
                    case kTokenDataEverCollected:
                    {
                        data = 0;
                        InventoryItems* pInventory = InventoryItems::GetTribeInventory();
                        if (pInventory && pInventory->HasTokenEverBeenCollected(pToken->ID))
                        {
                            data = 1;
                        }
                        break;
                    }
                }
            }
            break;
        }
        case kOwnerPlanByTemp0:
        {
            signed short planID = fTemp[0];
            const Plan* pPlan = PlanManager::GetInstance()->GetPlanByID(planID);
            TREE_ERROR_IF(!pPlan, kTreeErrorTokenNotFound);
            if (!pPlan)
            {
                data = 0;
            }
            else
            {
                switch (dataField)
                {
                    case kPlanDataUnlocked:
                        if (PlanManager::GetInstance()->IsPlanUnlocked(planID))
                        {
                            data = 1;
                        }
                        else
                        {
                            data = 0;
                        }
                        break;
                    case kPlanDataType:
                        data = pPlan->type;
                        break;
                    case kPlanDataTokenID:
                        data = pPlan->tokenID;
                        break;
                    case kPlanDataGuidLow:
                        data = (unsigned short)pPlan->GUID;
                        break;
                    case kPlanDataGuidHigh:
                        data = (unsigned int)pPlan->GUID >> 16;
                        break;
                    case kPlanDataPutItemInHand:
                        if (pPlan->PutItemInHand())
                        {
                            data = 1;
                        }
                        else
                        {
                            data = 0;
                        }
                        break;
                    case kPlanDataPutItemOnGround:
                        if (pPlan->PutItemOnGround())
                        {
                            data = 1;
                        }
                        else
                        {
                            data = 0;
                        }
                        break;
                    case kPlanDataPutItemInInventory:
                        if (pPlan->PutItemInInventory())
                        {
                            data = 1;
                        }
                        else
                        {
                            data = 0;
                        }
                        break;
                    case kPlanDataAddTokenToInventory:
                        if (pPlan->AddTokenToInventory())
                        {
                            data = 1;
                        }
                        else
                        {
                            data = 0;
                        }
                        break;
                    case kPlanDataConstructionMotion:
                        data = pPlan->GetConstructionMotion();
                        break;
                    case kPlanDataToolToken:
                        data = pPlan->ResolveToolEnumToExistingToken(pPlan->GetToolUsed());
                        break;
                    case kPlanDataResourcePile:
                        data = pPlan->GetResourcePile();
                        break;
                    case kPlanDataToolUsed:
                        data = pPlan->GetToolUsed();
                        break;
                    case kPlanDataTimeToMake:
                        data = pPlan->GetTimeToMake();
                        break;
                    case kPlanDataBuildMotive0:
                        if (pPlan->GetNumberOfBuildMotives() > 0)
                        {
                            data = pPlan->buildMotive[0];
                        }
                        else
                        {
                            data = 0;
                        }
                        break;
                    case kPlanDataBuildMotiveDelta0:
                        if (pPlan->GetNumberOfBuildMotives() > 0)
                        {
                            data = pPlan->buildMotiveDelta[0];
                        }
                        else
                        {
                            data = 0;
                        }
                        break;
                    case kPlanDataBuildMotiveMax0:
                        if (pPlan->GetNumberOfBuildMotives() > 0)
                        {
                            data = pPlan->buildMotiveMax[0];
                        }
                        else
                        {
                            data = 0;
                        }
                        break;
                    case kPlanDataBuildMotive1:
                        if (pPlan->GetNumberOfBuildMotives() > 1)
                        {
                            data = pPlan->buildMotive[1];
                        }
                        else
                        {
                            data = 0;
                        }
                        break;
                    case kPlanDataBuildMotiveDelta1:
                        if (pPlan->GetNumberOfBuildMotives() > 1)
                        {
                            data = pPlan->buildMotiveDelta[1];
                        }
                        else
                        {
                            data = 0;
                        }
                        break;
                    case kPlanDataBuildMotiveMax1:
                        if (pPlan->GetNumberOfBuildMotives() > 1)
                        {
                            data = pPlan->buildMotiveMax[1];
                        }
                        else
                        {
                            data = 0;
                        }
                        break;
                    case kPlanDataBuildMotive2:
                        if (pPlan->GetNumberOfBuildMotives() > 2)
                        {
                            data = pPlan->buildMotive[2];
                        }
                        else
                        {
                            data = 0;
                        }
                        break;
                    case kPlanDataBuildMotiveDelta2:
                        if (pPlan->GetNumberOfBuildMotives() > 2)
                        {
                            data = pPlan->buildMotiveDelta[2];
                        }
                        else
                        {
                            data = 0;
                        }
                        break;
                    case kPlanDataBuildMotiveMax2:
                        if (pPlan->GetNumberOfBuildMotives() > 2)
                        {
                            data = pPlan->buildMotiveMax[2];
                        }
                        else
                        {
                            data = 0;
                        }
                        break;
                    case kPlanDataSkillToImprove:
                        data = pPlan->GetSkillToImprove();
                        break;
                    case kPlanDataSkillBump:
                        data = pPlan->skillBump;
                        break;
                }
            }
            break;
        }
        case kOwnerLotTransitionByTemp0:
        {
            signed short transitionID = fTemp[0];
            switch (dataField)
            {
                case kLotTransitionDataIsOpen:
                    if (LotManager::Instance()->IsTransitionOpen(transitionID, false))
                    {
                        data = 1;
                    }
                    else
                    {
                        data = 0;
                    }
                    break;
                case kLotTransitionDataIsOpenAndUnlocked:
                    if (LotManager::Instance()->IsTransitionOpen(transitionID, true))
                    {
                        data = 1;
                    }
                    else
                    {
                        data = 0;
                    }
                    break;
                case kLotTransitionDataHasBeenUsed:
                    if (LotManager::Instance()->HasTransitionBeenUsed(transitionID))
                    {
                        data = 1;
                    }
                    else
                    {
                        data = 0;
                    }
                    break;
            }
            break;
        }
        case kOwnerStackObjQueuedInteraction:
        {
            cXObject* pObj = GetObjectFromID(GetCurElem()->fObjectID);
            TREE_ERROR_IF(!pObj, kTreeErrorNotAPerson);
            cXPerson* p = pObj->GetPerson();
            TREE_ERROR_IF(!p, kTreeErrorNotAPerson);
            *dataRef = NULL;
            Interaction i;
            if (dataField >= 0 && dataField <= 3)
            {
                if (!p->GetActionQueue()->Peek(dataField / 2, i))
                {
                    data = -1;
                    break;
                }
            }
            switch (dataField)
            {
                case kQueuedInteractionDataFirstStackObjID:
                case kQueuedInteractionDataSecondStackObjID:
                    if (i.GetStackObject())
                    {
                        data = i.GetStackObject()->GetID();
                    }
                    else
                    {
                        data = 0;
                    }
                    break;
                case kQueuedInteractionDataFirstTreeTabEntryIndex:
                case kQueuedInteractionDataSecondTreeTabEntryIndex:
                    data = i.GetTreeTabEntryIndex();
                    break;
                default:
                    TREE_ERROR(kTreeErrorBadDataField) return kError;
            }
            break;
        }
        case kOwnerMyNewPersonData:
            TREE_ERROR_IF(GetType() != kObjTypePerson, kTreeErrorNotAPerson);
            TREE_ERROR_IF(dataField < 0 || dataField >= cXPerson::kPersonDataCount, kTreeErrorBadPersonDataField);
            *dataRef = &GetPerson()->GetPersonDataArray()[dataField];
            data = **dataRef;
            break;
        case kOwnerMyNewPersonDataByTemp:
            TREE_ERROR_IF(GetType() != kObjTypePerson, kTreeErrorNotAPerson);
            TREE_ERROR_IF(dataField < 0 || dataField >= kNumTemps, kTreeErrorBadTemp);
            dataField2 = fTemp[dataField];
            TREE_ERROR_IF(dataField2 < 0 || dataField2 >= cXPerson::kPersonDataCount, kTreeErrorBadPersonDataField);
            *dataRef = &GetPerson()->GetPersonDataArray()[dataField2];
            data = **dataRef;
            break;
        case kOwnerStackObjNewPersonData:
        {
            TREE_ERROR_IF(dataField < 0 || dataField >= cXPerson::kPersonDataCount, kTreeErrorBadPersonDataField);
            cXObject* obj = GetObjectFromID(GetCurElem()->fObjectID);
            TREE_ERROR_IF(!obj, kTreeErrorBadStackObject);
            TREE_ERROR_IF(obj->GetType() != kObjTypePerson, kTreeErrorNotAPerson);
            cXPerson* person = obj->GetPerson();
            *dataRef = &person->GetPersonDataArray()[dataField];
            data = **dataRef;
            break;
        }
        case kOwnerStackObjNewPersonDataByTemp:
        {
            TREE_ERROR_IF(dataField < 0 || dataField >= kNumTemps, kTreeErrorBadTemp);
            dataField2 = fTemp[dataField];
            TREE_ERROR_IF(dataField2 < 0 || dataField2 >= cXPerson::kPersonDataCount, kTreeErrorBadPersonDataField);
            cXObject* obj = GetObjectFromID(GetCurElem()->fObjectID);
            TREE_ERROR_IF(!obj, kTreeErrorBadStackObject);
            TREE_ERROR_IF(obj->GetType() != kObjTypePerson, kTreeErrorNotAPerson);
            cXPerson* person = obj->GetPerson();
            *dataRef = &person->GetPersonDataArray()[dataField2];
            data = **dataRef;
            break;
        }
        case kOwnerMyNeighborPersonData:
        case kOwnerUnknown58:
        {
            TREE_ERROR_IF(GetType() != kObjTypePerson, kTreeErrorNotAPerson);
            TREE_ERROR_IF(dataField < 0 || dataField >= Neighbor::kNeighborDataCount, kTreeErrorBadPersonDataField);
            cXPerson* person = GetPerson();
            neighbor = person->GetNeighbor();
            *dataRef = &neighbor->GetNeighborPersonDataArray()[dataField];
            data = **dataRef;
            if (PersistentData::IsPersonality(dataField))
            {
                fModule->PersonalityAccessed(person, dataField, isWrite);
            }
            else if (PersistentData::IsSkill(dataField))
            {
                fModule->SkillAccessed(person, dataField, isWrite);
            }
            break;
        }
        case kOwnerMyNeighborPersonDataByTemp:
        case kOwnerUnknown59:
        {
            TREE_ERROR_IF(dataField < 0 || dataField >= kNumTemps, kTreeErrorBadTemp);
            dataField = fTemp[dataField];
            TREE_ERROR_IF(GetType() != kObjTypePerson, kTreeErrorNotAPerson);
            TREE_ERROR_IF(dataField < 0 || dataField >= Neighbor::kNeighborDataCount, kTreeErrorBadPersonDataField);
            cXPerson* person = GetPerson();
            neighbor = person->GetNeighbor();
            *dataRef = &neighbor->GetNeighborPersonDataArray()[dataField];
            data = **dataRef;
            if (PersistentData::IsPersonality(dataField))
            {
                fModule->PersonalityAccessed(person, dataField, isWrite);
            }
            else if (PersistentData::IsSkill(dataField))
            {
                fModule->SkillAccessed(person, dataField, isWrite);
            }
            break;
        }
        case kOwnerStackObjNeighborPersonData:
        case kOwnerUnknown60:
        {
            TREE_ERROR_IF(dataField < 0 || dataField >= Neighbor::kNeighborDataCount, kTreeErrorBadPersonDataField);
            cXObject* obj = GetObjectFromID(GetCurElem()->fObjectID);
            TREE_ERROR_IF(!obj, kTreeErrorBadStackObject);
            TREE_ERROR_IF(obj->GetType() != kObjTypePerson, kTreeErrorNotAPerson);
            cXPerson* person = obj->GetPerson();
            neighbor = person->GetNeighbor();
            *dataRef = &neighbor->GetNeighborPersonDataArray()[dataField];
            data = **dataRef;
            if (PersistentData::IsPersonality(dataField))
            {
                fModule->PersonalityAccessed(person, dataField, isWrite);
            }
            else if (PersistentData::IsSkill(dataField))
            {
                fModule->SkillAccessed(person, dataField, isWrite);
            }
            break;
        }
        case kOwnerStackObjNeighborPersonDataByTemp:
        case kOwnerUnknown61:
        {
            TREE_ERROR_IF(dataField < 0 || dataField >= kNumTemps, kTreeErrorBadTemp);
            dataField = fTemp[dataField];
            TREE_ERROR_IF(dataField < 0 || dataField >= Neighbor::kNeighborDataCount, kTreeErrorBadPersonDataField);
            cXObject* obj = GetObjectFromID(GetCurElem()->fObjectID);
            TREE_ERROR_IF(!obj, kTreeErrorBadStackObject);
            TREE_ERROR_IF(obj->GetType() != kObjTypePerson, kTreeErrorNotAPerson);
            cXPerson* person = obj->GetPerson();
            neighbor = person->GetNeighbor();
            *dataRef = &neighbor->GetNeighborPersonDataArray()[dataField];
            data = **dataRef;
            if (PersistentData::IsPersonality(dataField))
            {
                fModule->PersonalityAccessed(person, dataField, isWrite);
            }
            else if (PersistentData::IsSkill(dataField))
            {
                fModule->SkillAccessed(person, dataField, isWrite);
            }
            break;
        }
        case kOwnerNeighborNewPersonData:
        case kOwnerUnknown62:
        {
            TREE_ERROR_IF(dataField < 0 || dataField >= Neighbor::kNeighborDataCount, kTreeErrorBadPersonDataField);
            Neighbor* neighbor = GetNeighborhood()->FindNeighborByID(GetCurElem()->fObjectID);
            TREE_ERROR_IF(!neighbor, kTreeErrorBadNeighbor);
            *dataRef = &neighbor->GetNeighborPersonDataArray()[dataField];
            data = **dataRef;
            break;
        }
        case kOwnerNeighborNewPersonDataByTemp:
        case kOwnerUnknown63:
        {
            TREE_ERROR_IF(dataField < 0 || dataField >= kNumTemps, kTreeErrorBadTemp);
            dataField2 = fTemp[dataField];
            TREE_ERROR_IF(dataField2 < 0 || dataField2 >= Neighbor::kNeighborDataCount, kTreeErrorBadPersonDataField);
            Neighbor* neighbor = GetNeighborhood()->FindNeighborByID(GetCurElem()->fObjectID);
            TREE_ERROR_IF(!neighbor, kTreeErrorBadNeighbor);
            *dataRef = &neighbor->GetNeighborPersonDataArray()[dataField2];
            data = **dataRef;
            break;
        }
        default:
            TREE_ERROR(kTreeErrorBadOwner) return kError;
    }
    if (pResultValue)
    {
        *pResultValue = data;
    }
    return kTrueComplete;
}

TreeReturnCode cXObject::InterpWriteValue(short ownerField, short dataField, const short** varToSet, short valueToWrite)
{
    switch (ownerField)
    {
        case kOwnerMyAttribute:
        case kOwnerStackObjAttribute:
        case kOwnerMySemiAttribute:
        case kOwnerStackObjSemiAttribute:
        case kOwnerGlobal:
        case kOwnerTemp:
        case kOwnerParam:
        case kOwnerStackObjID:
        case kOwnerTempByTemp:
        case kOwnerCheckTreeAdRange:
        case kOwnerStackObjTemp:
        case kOwnerMyPersonData:
        case kOwnerStackObjPersonData:
        case kOwnerStackObjAttributeByParam:
        case kOwnerNeighborData:
        case kOwnerLocal:
        case kOwnerStackObjDynSpriteFlagsByTemp:
        case kOwnerCheckTreeAdPersonalityVar:
        case kOwnerCheckTreeAdMin:
        case kOwnerMyPersonDataByTemp:
        case kOwnerStackObjPersonDataByTemp:
        case kOwnerNeighborhoodVar:
        case kOwnerMyTypeAttribute:
        case kOwnerStackObjTypeAttribute:
        case kOwnerStackObjFamilyStat:
        case kOwnerMyNewPersonData:
        case kOwnerMyNewPersonDataByTemp:
        case kOwnerStackObjNewPersonData:
        case kOwnerStackObjNewPersonDataByTemp:
        case kOwnerMyNeighborPersonData:
        case kOwnerMyNeighborPersonDataByTemp:
        case kOwnerStackObjNeighborPersonData:
        case kOwnerStackObjNeighborPersonDataByTemp:
        case kOwnerNeighborNewPersonData:
        case kOwnerNeighborNewPersonDataByTemp:
        case kOwnerUnknown58:
        case kOwnerUnknown59:
        case kOwnerUnknown60:
        case kOwnerUnknown61:
        case kOwnerUnknown62:
        case kOwnerUnknown63:
        case kOwnerMyStaticAttribute:
        case kOwnerStackObjStaticAttribute:
            *(short*)*varToSet = valueToWrite;
            break;
        case kOwnerMyData:
            TREE_ERROR_IF(!fData.Contains(dataField), kTreeErrorBadDataField);
            *varToSet = &fData.WriteVar(dataField, valueToWrite);
            break;
        case kOwnerStackObjData:
        {
            cXObject* obj = GetObjectFromID(GetCurElem()->fObjectID);
            if (obj)
            {
                TREE_ERROR_IF(!obj->fData.Contains(dataField), kTreeErrorBadDataField);
                *varToSet = &obj->fData.WriteVar(dataField, valueToWrite);
            }
            else
            {
                TREE_ERROR(kTreeErrorUnknown10) return kError;
            }
            break;
        }
        default:
            TREE_ERROR(kTreeErrorBadOwner) return kError;
    }
    return kTrueComplete;
}

TreeReturnCode cXObject::TryDrop()
{
    cXObject* obj = GetContainedObject(0);
    if (!obj)
        return kFalseComplete;
    FTilePt dropLoc;
    int level = fLevel;
    dropLoc = fLocation;
    dropLoc += FTilePt(fData[kObjDataDirection]);
    if (obj && obj->CanPlace(dropLoc, level, NULL, 0))
    {
        obj->Place(dropLoc, level, NULL, 0);
        return kTrueComplete;
    }
    return kFalseComplete;
}

TreeReturnCode cXObject::TrySnap(StackElem* elem, XPrimParam* param)
{
    cXObject* obj = GetObjectFromID(elem->fObjectID);
    TREE_ERROR_IF(obj == NULL, kTreeErrorBadStackObject);
    FTilePt dest;
    int level;
    cXObject* container;
    bool ignoreRooms;
    int slotNum;
    int direction;
    if (param->snap.howToSnap == kSnapInFrontOfStackObj)
    {
        dest = obj->GetLocation();
        level = obj->GetLevel();
        container = NULL;
        slotNum = 0;
        ignoreRooms = false;
        direction = GetData(kObjDataDirection);
        dest += FTilePt(obj->fData[kObjDataDirection]);
    }
    else if (param->snap.howToSnap == kSnapOnStackObj)
    {
        dest = obj->fLocation;
        level = obj->GetLevel();
        container = obj;
        slotNum = 0;
        ignoreRooms = false;
        direction = GetData(kObjDataDirection);
    }
    else
    {
        RoutingSlot* routingSlot;
        if (param->snap.howToSnap == kSnapRoutingSlotByParam)
        {
            TREE_ERROR_IF(
                param->snap.stackVarOfRoutingSlot < 0 || param->snap.stackVarOfRoutingSlot >= elem->fNumParams,
                kTreeErrorBadParam);
            slotNum = elem->GetParams()[param->snap.stackVarOfRoutingSlot];
            TREE_ERROR_IF(slotNum < 0 || (unsigned int)slotNum >= obj->fRoutingSlots.size(), kTreeErrorBadSlot);
            routingSlot = &obj->fRoutingSlots[slotNum];
        }
        else if (param->snap.howToSnap == kSnapRoutingSlot)
        {
            slotNum = param->snap.stackVarOfRoutingSlot;
            TREE_ERROR_IF(slotNum < 0 || (unsigned int)slotNum >= obj->fRoutingSlots.size(), kTreeErrorBadSlot);
            routingSlot = &obj->fRoutingSlots[slotNum];
        }
        else
        {
            TREE_ERROR_IF(param->snap.howToSnap != kSnapGlobalRoutingSlot, kTreeErrorBadSnapType);
            slotNum = param->snap.stackVarOfRoutingSlot;
            TREE_ERROR_IF(slotNum < 0 || (unsigned int)slotNum >= obj->fModule->GetNumGlobalRoutingSlots(),
                          kTreeErrorBadSlot);
            routingSlot = &obj->fModule->GetGlobalRoutingSlot(slotNum);
        }
        TREE_ERROR_IF(routingSlot == NULL, kTreeErrorBadSlot);
        if (routingSlot->SnapsToDirection())
        {
            direction = obj->GetData(kObjDataDirection) + routingSlot->GetSnapDirection();
            direction &= 7;
        }
        else
        {
            direction = GetData(kObjDataDirection);
        }
        if (routingSlot->GetSnapTargetSlot() >= 0)
        {
            ObjectSlot* objSlot = obj->GetObjectSlot(routingSlot->GetSnapTargetSlot());
            TREE_ERROR_IF(objSlot == NULL, kTreeErrorBadContainerSlot);
            dest = obj->fLocation;
            if (objSlot->IsTS2ObjectSlot() && GetPerson())
            {
                EMat4 rotate = ObjectRotationTf(obj->fData[kObjDataDirection]);
                EVec3 vec = rotate * IsoFracsToWorld(objSlot->GetXOffset(), objSlot->GetYOffset());
                dest += WorldToIso(vec);
            }
            level = obj->fLevel;
            container = obj;
            slotNum = routingSlot->GetSnapTargetSlot();
            ignoreRooms = routingSlot->GetIgnoreRooms();
        }
        else
        {
            if (routingSlot && routingSlot->IsTS2RoutingSlot())
            {
                cXMTObject* mtobj = obj->GetMTObject();
                if (mtobj)
                {
                    cXObject* tempObj = mtobj->GetAnchorTile();
                    if (tempObj)
                    {
                        obj = tempObj;
                    }
                }
            }
            obj->GetLocation(&dest);
            level = obj->GetLevel();
            EMat4 rotate = ObjectRotationTf(obj->fData[kObjDataDirection]);
            EVec3 worldDest = IsoToWorld(dest);
            int simType = PersistentData::kAdult;
            if (GetPerson())
            {
                simType = GetPerson()->GetSimType();
            }
            EVec3 slotOffset = IsoFracsToWorld(routingSlot->GetXOffset(simType), routingSlot->GetYOffset(simType));
            slotOffset = slotOffset * rotate;
            worldDest += slotOffset;
            dest = WorldToIso(worldDest);
            container = NULL;
            slotNum = 0;
            ignoreRooms = routingSlot->GetIgnoreRooms();
            if (routingSlot->GetFacingDirection() >= 0)
            {
                direction = obj->GetData(kObjDataDirection) + routingSlot->GetFacingDirection();
                direction &= 7;
            }
        }
    }
    TreeReturnCode result;
    int xdisp = 0;
    int ydisp = 0;
    int dirDisp = 0;
    if (param->snap.GetOriginOnly())
    {
        xdisp = fLocation.x.whole - dest.x.whole;
        ydisp = fLocation.y.whole - dest.y.whole;
        dirDisp = GetData(kObjDataDirection) - direction;
    }
    if (container)
    {
        ObjectSlot* slot = container->GetObjectSlot(slotNum);
        if (slot)
        {
            float slotx = slot->GetXOffset();
            float sloty = slot->GetYOffset();
            CardinalRotateCoords<float>(container->GetData(kObjDataDirection), slotx, sloty);
            xdisp += (int)slotx;
            ydisp += (int)sloty;
        }
    }
    gPlacementError = kPlacementErrorNone;
    gPlacementConflict = NULL;
    bool useFp = param->snap.GetUseFootprint();
    result = TrySnap(dest, level, container, slotNum, ignoreRooms, direction, useFp);
    cXPerson* person = GetPerson();
    SetData(kObjDataSnapResult, 0);
    if (result == kTrueComplete)
    {
        if (person)
        {
            person->GetSAnimator()->SetAnimDisplacements(xdisp, ydisp, dirDisp);
        }
    }
    else
    {
        if (person)
        {
            if (param->snap.GetAskPersonToMove() && gPlacementError == kPlacementErrorObjectInTheWay)
            {
                cXObject* conflict = gPlacementConflict;
                if (conflict && conflict->GetType() == kObjTypePerson)
                {
                    cXPerson* move = conflict->GetPerson();
                    if (move)
                    {
                        if (move->MoveOutOfWay(person->GetCurrentAction().GetPriority()))
                        {
                            SetData(kObjDataSnapResult, 1);
                        }
                    }
                }
            }
        }
        if (fData[kObjDataSnapResult] == 0 && gPlacementError == kPlacementErrorOutOfBounds)
        {
            SetData(kObjDataSnapResult, 2);
        }
        if (gPlacementConflict)
        {
            SetData(kObjDataPlacementConflictID, gPlacementConflict->GetID());
        }
        else
        {
            SetData(kObjDataPlacementConflictID, 0);
        }
    }
    return result;
}

TreeReturnCode cXObject::TrySnap(const FTilePt& loc,
                                 int level,
                                 cXObject* container,
                                 int slotNum,
                                 bool ignoreRooms,
                                 int snapDirection,
                                 bool useFootprint)
{
    CTilePt pt(loc, level);
    if (!ignoreRooms)
    {
        if (GetFixedWorld()->OutOfBounds(pt))
        {
            gPlacementError = kPlacementErrorOutOfBounds;
            return kFalseComplete;
        }
        if (GetFixedWorld()->GetRoom(pt) != GetRoom())
        {
            return kFalseComplete;
        }
        if (!GetFixedWorld()->OutOfBounds(CTilePt(fLocation, 0)))
        {
            CTilePt tileDelta(pt);
            tileDelta -= GetCTilePt();
            if (tileDelta != CTilePt(0, 0, 0))
            {
                FTilePt delta(loc);
                delta -= fLocation;
                int direction = delta.GetApproximateDirection();
                int wallBlockFlags = GetWallBlockFlagsAtTile(GetCTilePt(), direction);
                if (wallBlockFlags & (1 << kTileDirectionNorth))
                {
                    return kFalseComplete;
                }
                wallBlockFlags = GetWallBlockFlagsAtTile(CTilePt(loc, fLevel), (direction + 4) % kTileDirectionCount);
                if (wallBlockFlags & (1 << kTileDirectionNorth))
                {
                    return kFalseComplete;
                }
            }
        }
    }
    if (!CanPlace(loc, level, container, slotNum))
    {
        return kFalseComplete;
    }
    if (container != NULL && useFootprint)
    {
        signed short stashDir = GetData(kObjDataDirection);
        SetData(kObjDataDirection, snapDirection);
        FTileRect wallTest;
        ComputeRect(container->fLocation, &wallTest);
        if (SectWall(&wallTest, container->fLevel))
        {
            SetData(kObjDataDirection, stashDir);
            SetData(kObjDataPlacementConflictID, 0);
            return kFalseComplete;
        }
        SetData(kObjDataDirection, stashDir);
    }
    E_ASSERT(container == NULL || container->fData[kObjDataRoom] == fData[kObjDataRoom]);
    Place(loc, level, container, slotNum);
    SetData(kObjDataDirection, snapDirection);
    bool freePlacement = false;
    if (slotNum != 0)
    {
        ObjectSlot* objSlot = container->GetObjectSlot(slotNum);
        TREE_ERROR_IF(objSlot == NULL, kTreeErrorBadContainerSlot);
        freePlacement = objSlot->IsFreePos();
    }
    if (GetType() == kObjTypePerson && !freePlacement)
    {
        cXPerson* person = GetPerson();
        if (person != NULL)
        {
            person->GetSAnimator()->SnapToGrid();
            person->GetSAnimator()->setAnimationDirectionToPersonDirection();
        }
    }
    return kTrueComplete;
}

TreeReturnCode cXObject::TryHUDCreate(StackElem* elem, XPrimParam* param)
{
    short hudJobLevel;
    const short* hudPtr;
    if (!_gd.m_pHUDTarget)
        return kFalseComplete;
    short hudRequested = param->hudCreateParam.GetHUDType();
    if (!hudRequested)
    {
        TREE_ERROR_IF(!hudRequested, kTreeErrorBadHUDRequest);
    }
    if (InterpValue(param->hudCreateParam.GetHUDJobLevelOwner(), param->hudCreateParam.GetHUDJobLevel(), NULL, NULL,
                    &hudJobLevel, NULL) == kError)
        return kFalseComplete;
    if (InterpValue(param->hudCreateParam.GetHUDInstanceOwner(), param->hudCreateParam.GetHUDInstanceData(), &hudPtr,
                    NULL, NULL, NULL) == kError)
        return kFalseComplete;
    TREE_ERROR_IF(!hudPtr, kTreeErrorNullVariable);
    if (!IsPerson())
    {
        TREE_ERROR_IF(!IsPerson(), kTreeErrorNotAPerson);
        return kFalseComplete;
    }
    if (!m_pPerson->IsPrimarySim(0))
        return kFalseComplete;
    if (!_gd.m_pHUDTarget->RequestHUD(hudRequested, hudJobLevel, 0))
        return kFalseComplete;
    InterpWriteValue(param->hudCreateParam.GetHUDInstanceOwner(), param->hudCreateParam.GetHUDInstanceData(), &hudPtr,
                     0);
    return kTrueComplete;
}

TreeReturnCode cXObject::TryHUDAddItem(StackElem* elem, XPrimParam* param)
{
    short hudID;
    const short* controlPtr;
    if (!_gd.m_pHUDTarget)
        return kFalseComplete;
    if (InterpValue(param->hudAddRemoveItemParam.GetHUDInstanceOwner(),
                    param->hudAddRemoveItemParam.GetHUDInstanceData(), NULL, NULL, &hudID, NULL) == kError)
        return kFalseComplete;
    short controlID = 0;
    if (InterpValue(param->hudAddRemoveItemParam.GetControlInstanceOwner(),
                    param->hudAddRemoveItemParam.GetControlInstanceData(), &controlPtr, NULL, &controlID,
                    NULL) == kError)
        return kFalseComplete;
    switch (param->hudAddRemoveItemParam.GetAction())
    {
        case kHUDItemAdd:
            TREE_ERROR_IF(!controlPtr, kTreeErrorNullVariable);
            if (!_gd.m_pHUDTarget->AddHUDControl(param->hudAddRemoveItemParam.GetControlType(), hudID, controlID))
                return kFalseComplete;
            if (controlPtr)
            {
                InterpWriteValue(param->hudAddRemoveItemParam.GetControlInstanceOwner(),
                                 param->hudAddRemoveItemParam.GetControlInstanceData(), &controlPtr, controlID);
            }
            break;
        case kHUDItemRemove:
            if (!_gd.m_pHUDTarget->RemoveHUDControl(hudID, controlID))
                return kFalseComplete;
            break;
        case kHUDItemUnknown2:
        case kHUDItemUnknown4:
        case kHUDItemUnknown5:
        case kHUDItemUnknown6:
        case kHUDItemUnknown7:
            break;
        case kHUDItemApplyMotiveCurveArray:
        {
            if (controlID != 5)
            {
                TREE_ERROR(kTreeErrorBadHUDRequest) return kError;
            }
            cXObject* pObject = GetObjectFromID(elem->fObjectID);
            TREE_ERROR_IF(!pObject, kTreeErrorBadStackObject);
            int namespaceID = pObject->GetBehavior()->GetNamespaceID();
            short motiveTableResID = GetTemp(0);
            if (!_gd.m_pHUDTarget->ApplyMotiveCurveArray(namespaceID, motiveTableResID))
                return kFalseComplete;
            break;
        }
        default:
            TREE_ERROR(kTreeErrorUnknown20) return kError;
    }
    return kTrueComplete;
}

TreeReturnCode cXObject::TryHUDManage(StackElem* elem, XPrimParam* param)
{
    short hudID;
    short playerID;
    if (!_gd.m_pHUDTarget)
        return kFalseComplete;
    if (InterpValue(param->hudManageParam.GetHUDInstanceOwner(), param->hudManageParam.GetHUDInstanceData(), NULL, NULL,
                    &hudID, NULL) == kError)
        return kFalseComplete;
    if (InterpValue(param->hudManageParam.GetPlayerOwner(), param->hudManageParam.GetPlayerData(), NULL, NULL,
                    &playerID, NULL) == kError)
        return kFalseComplete;
    short operation = param->hudManageParam.GetOperation();
    return _gd.m_pHUDTarget->ManageHUD(hudID, operation, playerID) ? kTrueComplete : kFalseComplete;
}

TreeReturnCode cXObject::TryHUDData(StackElem*, XPrimParam*) { return kTrueComplete; }

TreeReturnCode cXObject::TryCustomUI(StackElem* elem, XPrimParam* param)
{
    static bool sbModalDialogDisplayed;
    TreeReturnCode result = kTrueComplete;
    if (overrideDialogReturnCode == kGlobalEngaged)
    {
        if (sbModalDialogDisplayed)
            return kGlobalEngaged;
        bool runCustomUI = false;
        switch (param->customUIParam.uiToDisplay)
        {
            case kCustomUIXamMode:
            {
                short hudMode = fTemp[1];
                short lotNum = fTemp[2];
                short fridgeLevel = fTemp[3];
                TREE_ERROR_IF(hudMode < 0 || hudMode >= kXamModeCount, kTreeErrorUnknown20);
                if (!_gd.GotoXamMode(hudMode, lotNum, fridgeLevel))
                {
                    sbModalDialogDisplayed = false;
                    return kFalseComplete;
                }
                sbModalDialogDisplayed = true;
                result = kGlobalEngaged;
                break;
            }
            case kCustomUILeaveLot:
            case kCustomUIGiveSocialInventory:
            case kCustomUICultivatableInventory:
                runCustomUI = true;
                break;
            case kCustomUIKeyboard:
            {
                Neighbor* n = GetNeighborhood()->FindNeighborByID(fTemp[0]);
                KBXTarget::SetNeighborToBeNamed(n);
                runCustomUI = true;
                break;
            }
            case kCustomUICrafting:
            {
                KFTTarget::eKFTType mode = KFTTarget::eKFTType_none;
                switch (fTemp[0])
                {
                    case kBenchTypeForge:
                        mode = KFTTarget::eKFTType_forge;
                        break;
                    case kBenchTypeRockWorkbench:
                        mode = KFTTarget::eKFTType_benchRock;
                        break;
                    case kBenchTypeBambooWorkbench:
                        mode = KFTTarget::eKFTType_bench1;
                        break;
                    case kBenchTypeWoodWorkbench:
                        mode = KFTTarget::eKFTType_bench2;
                        break;
                    case kBenchTypeHitchingPostRaft:
                        mode = KFTTarget::eKFTType_hitchingPostRaft;
                        break;
                    case kBenchTypeHitchingPostCanoe:
                        mode = KFTTarget::eKFTType_hitchingPostCanoe;
                        break;
                    case kBenchTypeHitchingPostCatamaran:
                        mode = KFTTarget::eKFTType_hitchingPostCatamaran;
                        break;
                    case kBenchTypeRopeBridge:
                        mode = KFTTarget::eKFTType_ropeBridge;
                        break;
                }
                if (mode != KFTTarget::eKFTType_none)
                {
                    if (!_gd.m_pH2DTarget->AutolaunchCrafting(mode))
                    {
                        sbModalDialogDisplayed = false;
                        return kFalseComplete;
                    }
                    sbModalDialogDisplayed = true;
                    result = kGlobalEngaged;
                }
                break;
            }
        }
        if (runCustomUI)
        {
            if (!_gd.CustomUiMode(param->customUIParam.uiToDisplay))
            {
                sbModalDialogDisplayed = false;
                return kTrueComplete;
            }
            sbModalDialogDisplayed = true;
            result = kGlobalEngaged;
        }
    }
    else
    {
        sbModalDialogDisplayed = false;
        result = (TreeReturnCode)(overrideDialogReturnCode == kTrueComplete);
        switch (param->customUIParam.uiToDisplay)
        {
            case kCustomUILeaveLot:
                break;
            case kCustomUIGiveSocialInventory:
                fTemp[0] = CreateOOWObjectByGuid(NV5Target::GetChosenItem());
                fTemp[1] = NV5Target::GetItemInventoryIndex();
                result = kTrueComplete;
                break;
            case kCustomUICultivatableInventory:
                fTemp[0] = NV5Target::GetInventoryTokenId();
                result = kTrueComplete;
                break;
            case kCustomUIKeyboard:
                result = kTrueComplete;
                break;
            case kCustomUICrafting:
                fTemp[0] = _gd.m_pH2DTarget->GetCraftingResult();
                result = (TreeReturnCode)(fTemp[0] != 0);
                break;
        }
        overrideDialogReturnCode = kGlobalEngaged;
    }
    return result;
}

TreeReturnCode cXObject::TryLotTransition(StackElem* elem, XPrimParam* param)
{
    if (param->lotTransitionParam.getTransitioners)
    {
        Neighborhood* neighborhood = GetNeighborhood();
        short nID = neighborhood->GetNextNeighborID(0);
        short pdCount = 0;
        fTemp[0] = 0;
        fTemp[1] = 0;
        fTemp[2] = 0;
        fTemp[3] = 0;
        fTemp[4] = 0;
        fTemp[5] = 0;
        if (_globals.GetTransitionType() == Globs::kTTViaMap)
        {
            fTemp[0] = _globals.GetTransitioningNeighborID();
        }
        else
        {
            while (nID && pdCount < kMaxSimsPerFamily)
            {
                Neighbor* neighbor = neighborhood->FindNeighborByID(nID);
                short pdValue = neighbor->GetNeighborPersonData(Neighbor::kNeighborDataTransitionLot);
                if (pdValue)
                {
                    fTemp[pdCount++] = nID;
                }
                nID = neighborhood->GetNextNeighborID(nID);
            }
        }
        if (_globals._pSelectedSim)
        {
            _gd.SetInitialSimSelection(_globals._pSelectedSim->GetNeighbor()->GetID());
        }
    }
    else
    {
        Neighborhood* neighborhood = GetNeighborhood();
        short nID = neighborhood->GetNextNeighborID(0);
        short targetLot = 0;
        short transitionMode = 0;
        short owner;
        short data;
        GetShortComboValue(param->lotTransitionParam.houseLoc, &owner, &data);
        if (InterpValue(owner, data, NULL, NULL, &targetLot, NULL) == kError)
            return kError;
        Neighborhood* ngh = GetNeighborhood();
        Neighbor* pNeighbor = ngh->FindNeighborByID(fTemp[0]);
        if (!pNeighbor)
        {
            if (_globals._pSelectedSim)
            {
                pNeighbor = _globals._pSelectedSim->GetNeighbor();
                _gd.SetInitialSimSelection(pNeighbor->GetID());
            }
            else
            {
                E_ASSERT(_gd.GetPlayer()->GetPrimaryNeighbor());
            }
        }
        while (nID)
        {
            Neighbor* neighbor = neighborhood->FindNeighborByID(nID);
            if (neighbor != pNeighbor)
            {
                neighbor->SetNeighborPersonData(Neighbor::kNeighborDataTransitionLot, 0);
            }
            nID = neighborhood->GetNextNeighborID(nID);
        }
        short transitionID = pNeighbor->GetNeighborPersonData(Neighbor::kNeighborDataLastTransition);
        GetShortComboValue(param->lotTransitionParam.modeLoc, &owner, &data);
        if (InterpValue(owner, data, NULL, NULL, &transitionMode, NULL) == kError)
            return kError;
        cSimulator* sim = GetSimulator();
        ngh->SetNeighborhoodVar(Neighborhood::kNeighborhoodVarLastTransitionHour,
                                sim->GetGlobal(cSimulator::kSimGlobalHour));
        ngh->SetNeighborhoodVar(Neighborhood::kNeighborhoodVarLastTransitionDay,
                                sim->GetGlobal(cSimulator::kSimGlobalDay));
        ngh->SetNeighborhoodVar(Neighborhood::kNeighborhoodVarLastTransitionMinute,
                                sim->GetGlobal(cSimulator::kSimGlobalMinute));
        ngh->SetNeighborhoodVar(Neighborhood::kNeighborhoodVarLastTransitionMonth,
                                sim->GetGlobal(cSimulator::kSimGlobalMonth));
        ngh->SetNeighborhoodVar(Neighborhood::kNeighborhoodVarLastTransitionYear,
                                sim->GetGlobal(cSimulator::kSimGlobalYear));
        _globals.SetTransitionType(Globs::kTTViaPortal);
        _globals.SetPreviousLot(_globals._pCurHouse->GetLotNum());
        TransitionToLot(targetLot, transitionMode, transitionID);
    }
    return kTrueComplete;
}

TreeReturnCode cXObject::TryFamilyInventory(StackElem* elem, XPrimParam* param)
{
    TreeReturnCode retval = kTrueComplete;
    Neighbor* nbr;
    if (param->familyInventoryParam.GetUseNeigborIDsInventory())
    {
        nbr = GetNeighborhood()->FindNeighborByID(elem->fObjectID);
        TREE_ERROR_IF(!nbr, kTreeErrorBadNeighbor);
    }
    else
    {
        cXObject* obj = GetObjectModule()->GetObjectFromID(elem->fObjectID);
        TREE_ERROR_IF(!obj, kTreeErrorBadStackObject);
        cXPerson* person = obj->GetPerson();
        TREE_ERROR_IF(!person, kTreeErrorNotAPerson);
        nbr = person->GetNeighbor();
    }
    Family* fam = nbr->GetFamily();
    InventoryItems* inv = fam->GetInventory();
    switch (param->familyInventoryParam.actionSelection)
    {
        case kFamilyInventoryAddItem:
        {
            short id = GetValueFromShortOwnerCombo(param->familyInventoryParam.indexLocation);
            switch (param->familyInventoryParam.GetItemCategory())
            {
                case InventoryItem::kCategoryObject:
                    if (param->familyInventoryParam.GetFromInstanceID())
                    {
                        cXObject* objToAdd = GetObjectModule()->GetObjectFromID(id);
                        TREE_ERROR_IF(!objToAdd, kTreeErrorUnknown51);
                        retval = inv->AddObjectItem(objToAdd) ? kTrueComplete : kFalseComplete;
                    }
                    else
                    {
                        retval = inv->AddObjectItem(param->familyInventoryParam.guid) ? kTrueComplete : kFalseComplete;
                    }
                    break;
                case InventoryItem::kCategoryOwnable:
                    if (param->familyInventoryParam.GetFromInstanceID())
                    {
                        cXObject* objToAdd = GetObjectModule()->GetObjectFromID(id);
                        TREE_ERROR_IF(!objToAdd, kTreeErrorUnknown51);
                        retval = inv->AddOwnableItem(objToAdd) ? kTrueComplete : kFalseComplete;
                    }
                    else
                    {
                        retval = inv->AddOwnableItem(param->familyInventoryParam.guid) ? kTrueComplete : kFalseComplete;
                    }
                    break;
                case InventoryItem::kCategoryToken:
                {
                    short numToAdd = GetValueFromShortOwnerCombo(param->familyInventoryParam.valueLocation);
                    if (param->familyInventoryParam.GetFromInstanceID())
                    {
                        inv->AddTokenItem(id, numToAdd);
                    }
                    else
                    {
                        inv->AddTokenItem(param->familyInventoryParam.guid, numToAdd);
                    }
                    break;
                }
                case InventoryItem::kCategoryClothing:
                    if (param->familyInventoryParam.GetFromInstanceID())
                    {
                        inv->AddClothingItem(id);
                    }
                    else
                    {
                        inv->AddClothingItem(param->familyInventoryParam.guid);
                    }
                    break;
            }
            break;
        }
        case kFamilyInventoryRemoveItem:
        {
            short index = GetValueFromShortOwnerCombo(param->familyInventoryParam.indexLocation);
            switch (param->familyInventoryParam.GetItemCategory())
            {
                case InventoryItem::kCategoryObject:
                    if (param->familyInventoryParam.GetFromInstanceID())
                    {
                        inv->RemoveItem(index, 1);
                    }
                    else if (param->familyInventoryParam.GetFromObjectID())
                    {
                        cXObject* obj = GetObjectModule()->GetObjectFromID(index);
                        InventoryItems* pInventory = InventoryItems::GetTribeInventory();
                        if (obj && pInventory)
                        {
                            int invIndex = pInventory->GetObjectItemIndex(obj->GetDef()->guid);
                            if (invIndex >= 0)
                            {
                                inv->RemoveItem(invIndex, 1);
                            }
                            else
                            {
                                retval = kFalseComplete;
                            }
                        }
                        else
                        {
                            retval = kFalseComplete;
                        }
                    }
                    else
                    {
                        retval =
                            inv->RemoveObjectItem(param->familyInventoryParam.guid) ? kTrueComplete : kFalseComplete;
                    }
                    break;
                case InventoryItem::kCategoryOwnable:
                    if (param->familyInventoryParam.GetFromInstanceID())
                    {
                        inv->RemoveItem(index, 1);
                    }
                    else
                    {
                        short ownerID = GetValueFromShortOwnerCombo(param->familyInventoryParam.valueLocation);
                        retval = inv->RemoveOwnableItem(ownerID, param->familyInventoryParam.guid) ? kTrueComplete :
                                                                                                     kFalseComplete;
                    }
                    break;
                case InventoryItem::kCategoryToken:
                {
                    short numToRemove = GetValueFromShortOwnerCombo(param->familyInventoryParam.valueLocation);
                    if (param->familyInventoryParam.GetFromInstanceID())
                    {
                        inv->RemoveItem(index, numToRemove);
                    }
                    else
                    {
                        retval = inv->RemoveTokenItem(param->familyInventoryParam.guid, numToRemove) ? kTrueComplete :
                                                                                                       kFalseComplete;
                    }
                    break;
                }
                case InventoryItem::kCategoryClothing:
                    if (param->familyInventoryParam.GetFromInstanceID())
                    {
                        inv->RemoveItem(index, 1);
                    }
                    else
                    {
                        retval =
                            inv->RemoveClothingItem(param->familyInventoryParam.guid) ? kTrueComplete : kFalseComplete;
                    }
                    break;
            }
            break;
        }
        case kFamilyInventoryGetItemIndex:
        {
            short index;
            switch (param->familyInventoryParam.GetItemCategory())
            {
                case InventoryItem::kCategoryObject:
                    index = inv->GetObjectItemIndex(param->familyInventoryParam.guid);
                    break;
                case InventoryItem::kCategoryOwnable:
                {
                    short ownerId = GetValueFromShortOwnerCombo(param->familyInventoryParam.valueLocation);
                    index = inv->GetOwnableItemIndex(ownerId, param->familyInventoryParam.guid);
                    break;
                }
                case InventoryItem::kCategoryToken:
                    index = inv->GetTokenItemIndex(param->familyInventoryParam.guid);
                    break;
                case InventoryItem::kCategoryClothing:
                    index = inv->GetClothingItemIndex(param->familyInventoryParam.guid);
                    break;
                default:
                    index = -1;
                    break;
            }
            SetValueInShortOwnerCombo(param->familyInventoryParam.indexLocation, index);
            retval = (index >= 0) ? kTrueComplete : kFalseComplete;
            break;
        }
        case kFamilyInventoryCountItems:
        {
            short count = inv->CountItems();
            SetValueInShortOwnerCombo(param->familyInventoryParam.indexLocation, count);
            break;
        }
        case kFamilyInventoryAddAttribute:
        {
            short index = GetValueFromShortOwnerCombo(param->familyInventoryParam.indexLocation);
            InventoryItem* item = inv->GetItem(index);
            short attributeValue = GetValueFromShortOwnerCombo(param->familyInventoryParam.valueLocation);
            item->AddAtribute(attributeValue);
            break;
        }
        case kFamilyInventoryGetAttribute:
        {
            int attrIndex = fTemp[0];
            short index = GetValueFromShortOwnerCombo(param->familyInventoryParam.indexLocation);
            InventoryItem* item = inv->GetItem(index);
            short attrVal = item->GetAttribute(attrIndex);
            SetValueInShortOwnerCombo(param->familyInventoryParam.valueLocation, attrVal);
            break;
        }
        case kFamilyInventoryGetNumAttributes:
        {
            short index = GetValueFromShortOwnerCombo(param->familyInventoryParam.indexLocation);
            InventoryItem* item = inv->GetItem(index);
            short numAttr = item->GetNumAttributes();
            SetValueInShortOwnerCombo(param->familyInventoryParam.valueLocation, numAttr);
            break;
        }
        case kFamilyInventoryGetOwnerID:
        {
            short index = GetValueFromShortOwnerCombo(param->familyInventoryParam.indexLocation);
            InventoryItem* item = inv->GetItem(index);
            // RETAIL BUG: calls through item before the null check below
            short ownerID = item->GetOwnerID();
            TREE_ERROR_IF(!item, kTreeErrorNoInventoryItem);
            SetValueInShortOwnerCombo(param->familyInventoryParam.valueLocation, ownerID);
            break;
        }
        case kFamilyInventoryGetCategory:
        {
            short index = GetValueFromShortOwnerCombo(param->familyInventoryParam.indexLocation);
            InventoryItem* item = inv->GetItem(index);
            TREE_ERROR_IF(!item, kTreeErrorNoInventoryItem);
            short category = item->GetCategory();
            SetValueInShortOwnerCombo(param->familyInventoryParam.valueLocation, category);
            break;
        }
        case kFamilyInventoryGetCount:
        {
            short index = GetValueFromShortOwnerCombo(param->familyInventoryParam.indexLocation);
            InventoryItem* item = inv->GetItem(index);
            TREE_ERROR_IF(!item, kTreeErrorNoInventoryItem);
            short count = item->GetCount();
            SetValueInShortOwnerCombo(param->familyInventoryParam.valueLocation, count);
            break;
        }
        case kFamilyInventorySetStatusText:
        {
            short index = GetValueFromShortOwnerCombo(param->familyInventoryParam.indexLocation);
            InventoryItem* item = inv->GetItem(index);
            TREE_ERROR_IF(!item, kTreeErrorNoInventoryItem);
            item->SetStatusText(param->familyInventoryParam.guid);
            break;
        }
        case kFamilyInventoryGetNonTokenCount:
        {
            short count = inv->GetNonTokenCount();
            SetValueInShortOwnerCombo(param->familyInventoryParam.indexLocation, count);
            break;
        }
        case kFamilyInventorySetAttribute:
        {
            short attrIndex = fTemp[0];
            short itemIndex = GetValueFromShortOwnerCombo(param->familyInventoryParam.indexLocation);
            short value = GetValueFromShortOwnerCombo(param->familyInventoryParam.valueLocation);
            InventoryItem* item = inv->GetItem(itemIndex);
            item->SetAttribute(attrIndex, value);
            break;
        }
        case kFamilyInventoryGetItemID:
        {
            short ID;
            switch (param->familyInventoryParam.GetItemCategory())
            {
                case InventoryItem::kCategoryObject:
                case InventoryItem::kCategoryOwnable:
                    ID = 0;
                    break;
                case InventoryItem::kCategoryToken:
                case InventoryItem::kCategoryClothing:
                    ID = param->familyInventoryParam.guid;
                    break;
                default:
                    TREE_ERROR(kTreeErrorBadInventoryCategory) return kError;
            }
            SetValueInShortOwnerCombo(param->familyInventoryParam.indexLocation, ID);
            break;
        }
    }
    return retval;
}

TreeReturnCode cXObject::TryListenForInput(StackElem* elem, XPrimParam* param)
{
    const short* pObjectID = NULL;
    TreeReturnCode retval = kTrueComplete;
    if (InterpValue(param->listenForInputParam.GetListenerOwner(), param->listenForInputParam.GetListenerData(),
                    &pObjectID, NULL, NULL, NULL) == kError)
    {
        TREE_ERROR(kTreeErrorUnknown23) return kError;
    }
    short listenerID = *pObjectID;
    cXObject* obj = GetObjectFromID(listenerID);
    if (!obj)
    {
        TREE_ERROR(kTreeErrorUnknown23) return kError;
    }
    unsigned short listenFuncTreeID = obj->GetFnTable()->GetTreeID(kOEP_listenForInput);
    if (!listenFuncTreeID)
    {
        TREE_ERROR_IF(!listenFuncTreeID, kTreeErrorNoListenForInputTree);
        return kFalseComplete;
    }
    short simID = 0;
    if (!param->listenForInputParam.GetFlagTurnOffAllEvents())
    {
        if (InterpValue(param->listenForInputParam.GetSimOwner(), param->listenForInputParam.GetSimData(), &pObjectID,
                        NULL, NULL, NULL) == kError)
        {
            TREE_ERROR(kTreeErrorNotAPerson) return kError;
        }
        TREE_ERROR_IF(!pObjectID, kTreeErrorNotAPerson);
        simID = *pObjectID;
        obj = GetObjectFromID(simID);
        if (!obj || !obj->GetPerson())
        {
            TREE_ERROR(kTreeErrorNotAPerson) return kError;
        }
    }
    if (param->listenForInputParam.GetFlagTurnOffThisEvent())
    {
        GetSimulator()->RemoveListener(listenerID, simID, param->listenForInputParam.GetCommand(),
                                       param->listenForInputParam.GetInputIndex());
    }
    else if (param->listenForInputParam.GetFlagTurnOffAllEvents())
    {
        GetSimulator()->RemoveAllForListener(listenerID);
    }
    else
    {
        if (!GetSimulator()->AddListener(listenerID, simID, param->listenForInputParam.GetCommand(),
                                         param->listenForInputParam.GetInputIndex()))
            retval = kFalseComplete;
    }
    return retval;
}

TreeReturnCode cXObject::TrySyncAudio(StackElem* elem, XPrimParam* param)
{
    TreeReturnCode retval;
    signed short command = param->syncAudioParam.command;
    int sampleID = param->syncAudioParam.sampleID;
    signed short objectID = GetValueFromShortOwnerCombo(param->syncAudioParam.object);
    signed short channel = GetValueFromShortOwnerCombo(param->syncAudioParam.channel);
    if (param->syncAudioParam.GetUseSampleFromTemps())
    {
        sampleID = fTemp[0];
        sampleID <<= 16;
        sampleID |= fTemp[1] & 0xFFFF;
    }
    SyncAudio* syncAudio = SyncAudio::Instance();
    retval = syncAudio->TrySyncAudio(command, sampleID, objectID, channel);
    if (retval == kError)
    {
        TREE_ERROR(syncAudio->GetErrorCode()) return retval;
    }
    if (param->syncAudioParam.command == 0 && retval == kTrueComplete)
    {
        SetValueInShortOwnerCombo(param->syncAudioParam.channel, channel);
    }
    return retval;
}

TreeReturnCode cXObject::TryNotifyPlans(StackElem* elem, XPrimParam* param)
{
    cXPerson* person;
    if (param->notifyPlansParam.GetUseSimFromTemp())
    {
        cXObject* object = GetObjectFromID(fTemp[0]);
        if (object && object->IsPerson())
        {
            if (!object->IsPerson())
            {
                return kTrueComplete;
            }
            person = object->GetPerson();
        }
        else
        {
            TREE_ERROR(kTreeErrorNotAPerson) return kError;
        }
    }
    else
    {
        person = GetPerson();
        if (!person)
        {
            return kTrueComplete;
        }
    }
    if (!person)
    {
        return kTrueComplete;
    }
    signed short data;
    if (InterpValue(param->notifyPlansParam.GetLocationOwner(), param->notifyPlansParam.GetLocationData(), NULL, NULL,
                    &data, NULL) == kError)
    {
        TREE_ERROR(kTreeErrorBadOwner) return kError;
    }
    if (param->notifyPlansParam.notification == 0)
    {
        TREE_ERROR(kTreeErrorBadPlanNotification) return kError;
    }
    PlanManager::GetInstance()->SendNotification(param->notifyPlansParam.notification, data, person);
    return kTrueComplete;
}

TreeReturnCode cXObject::TryManageClothing(StackElem* elem, XPrimParam* param)
{
    TreeReturnCode retval = kTrueComplete;
    Character::eBodyPart CASParts[kClothingBodyPartCount] = {
        Character::kSIM_TORSO_TSC6,        Character::kSIM_LOWERBODY_TSC6,     Character::kSIM_SHOES_TSC6,
        Character::kSIM_HAT_TSC6,          Character::kSIM_GLASSES_TSC6,       Character::kSIM_NECKLACE_EARRING_TSC6,
        Character::kSIM_BELT_TSC6,         Character::kSIM_ARM_ACCESSORY_TSC6, Character::kSIM_HAIR_TSC6,
        Character::kSIM_FACIALFEATURE_TSC6
    };
    cXObject* obj = GetObjectFromID(elem->fObjectID);
    TREE_ERROR_IF(obj == NULL, kTreeErrorBadStackObject);
    cXPerson* person = obj->GetPerson();
    TREE_ERROR_IF(person == NULL, kTreeErrorNotAPerson);
    signed short neighborID = person->GetNeighborID();
    InventoryItems* inventory = person->GetNeighbor()->GetFamily()->GetInventory();
    signed short location = 0;
    signed short value = 0;
    signed short operation = param->manageClothingParam.GetOperation();
    if (InterpValue(param->manageClothingParam.GetLocationOwner(), param->manageClothingParam.GetLocationData(), NULL,
                    NULL, &location, NULL) == kError)
    {
        TREE_ERROR(kTreeErrorBadOwner) return kError;
    }
    const signed short* valuePtr = NULL;
    switch (operation)
    {
        case kClothingOpGetItem:
        {
            TREE_ERROR_IF(location < 0 || location >= kClothingBodyPartCount, kTreeErrorBadClothingLocation);
            ClothingItem* piece = inventory->GetClothingItem(neighborID, CASParts[location]);
            signed short result;
            if (InterpValue(param->manageClothingParam.GetValueOwner(), param->manageClothingParam.GetValueData(),
                            &valuePtr, NULL, &value, NULL) == kError)
            {
                TREE_ERROR(kTreeErrorBadOwner) return kError;
            }
            TREE_ERROR_IF(valuePtr == NULL, kTreeErrorNullVariable);
            if (piece == NULL)
            {
                result = 0;
            }
            else
            {
                result = piece->GetID();
            }
            InterpWriteValue(param->manageClothingParam.GetValueOwner(), param->manageClothingParam.GetValueData(),
                             &valuePtr, result);
            break;
        }
        case kClothingOpDamage:
        {
            if (InterpValue(param->manageClothingParam.GetValueOwner(), param->manageClothingParam.GetValueData(), NULL,
                            NULL, &value, NULL) == kError)
            {
                TREE_ERROR(kTreeErrorBadOwner) return kError;
            }
            Weather::DamageEvent damage;
            damage.nAmount[1] = location;
            damage.nAmount[0] = value;
            person->ApplyDamage(damage, 1);
            break;
        }
        case kClothingOpRepair:
            if (location == kClothingBodyPartInInventory)
            {
                inventory->RepairAllClothingItemsToFull();
                return kTrueComplete;
            }
            TREE_ERROR_IF(location < 0 || location >= kClothingBodyPartCount, kTreeErrorBadClothingLocation);
            inventory->RepairClothingItem(neighborID, CASParts[location]);
            break;
        case kClothingOpUnknown4:
            TREE_ERROR_IF(location < 0 || location >= kClothingBodyPartCount, kTreeErrorBadClothingLocation);
            inventory->GetClothingItem(neighborID, CASParts[location]);
            if (InterpValue(param->manageClothingParam.GetValueOwner(), param->manageClothingParam.GetValueData(),
                            &valuePtr, NULL, &value, NULL) == kError)
            {
                TREE_ERROR(kTreeErrorBadOwner) return kError;
            }
            InterpWriteValue(param->manageClothingParam.GetValueOwner(), param->manageClothingParam.GetValueData(),
                             &valuePtr, 0);
            break;
        case kClothingOpIsDamaged:
            TREE_ERROR_IF(location < 0 || location >= kClothingBodyPartCount, kTreeErrorBadClothingLocation);
            if (inventory->IsClothingDamaged(neighborID, CASParts[location]) == true)
            {
                retval = kTrueComplete;
            }
            else
            {
                retval = kFalseComplete;
            }
            break;
        case kClothingOpPutOn:
        {
            signed short result = location;
            TREE_ERROR_IF(result <= 0, kTreeErrorUnknown112);
            ClothingItem* pItem = inventory->GetChoosableClothingItemByID(result, neighborID, person->IsMale());
            if (pItem == NULL)
            {
                return kFalseComplete;
            }
            if (neighborID == pItem->GetNeighborID())
            {
                return kTrueComplete;
            }
            return (TreeReturnCode)(inventory->PutOnClothingItem(neighborID, pItem) != 0);
        }
        case kClothingOpGetCount:
        {
            signed short result = location;
            TREE_ERROR_IF(result <= 0, kTreeErrorUnknown112);
            if (InterpValue(param->manageClothingParam.GetValueOwner(), param->manageClothingParam.GetValueData(),
                            &valuePtr, NULL, &value, NULL) == kError)
            {
                TREE_ERROR(kTreeErrorBadOwner) return kError;
            }
            InterpWriteValue(param->manageClothingParam.GetValueOwner(), param->manageClothingParam.GetValueData(),
                             &valuePtr, inventory->GetClothingCount(result));
            break;
        }
    }
    return retval;
}

eastl::vector<StackString<64>, eastl::allocator> JobNameList;
eastl::vector<StackString<64>, eastl::allocator> JobControlNameList;

char* GetJobHUDControlName(short index)
{
    if (JobControlNameList.size() == 0)
    {
        StackString<64> text("bar0");
        JobControlNameList.push_back(text);
        text.erase();
        text.append("bar1", -1);
        JobControlNameList.push_back(text);
        text.erase();
        text.append("bar2", -1);
        JobControlNameList.push_back(text);
        text.erase();
        text.append("bar3", -1);
        JobControlNameList.push_back(text);
        text.erase();
        text.append("bar4", -1);
        JobControlNameList.push_back(text);
        text.erase();
        text.append("mood/job score", -1);
        JobControlNameList.push_back(text);
        text.erase();
    }
    if (index >= (int)JobControlNameList.size())
    {
        return NULL;
    }
    return JobControlNameList[index].c_str();
}

void cXObject::ChangeSelectedSimL()
{
    _globals.ReverseSelectedPerson();
    if (_gd.GetPlayerCamera())
    {
        _gd.GetPlayerCamera()->CenterOnSelectedSim();
    }
}

signed short cXObject::CreateOOWObjectByGuid(int guid)
{
    if (guid != 0)
    {
        ObjSelector* selector = GetObjectFolder()->GetSelectorByGUID(guid);
        if (selector)
        {
            return fModule->MakeNewOutOfWorldObject(selector, NULL);
        }
    }
    return 0;
}
