#include "target/game/interactor/interactorutils.h"
#include "target/game/simulator/core/mtobject.h"
#include "target/game/simulator/core/treesim.h"
#include "target/game/simulator/qdata/objdefinition.h"
#include "common/base/core/e_vec3.h"
#include "target/game/eroom_enums.h"
#include "target/game/simulator/core/ctilept_enums.h"
#include "interactormanager.h"
#include "target/game/cameramanager.h"
#include "target/game/camera.h"
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec2.h"
#include "target/game/simulator/core/tiles.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/world.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/core/house.h"
#include "target/game/global.h"
#include "target/game/simulator/core/person.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/core/ctilept.h"
#include "common/engine/core/e_engine.h"
#include "common/base/e_standard_macros.h"
#include "target/game/simulator/core/objectiterator.h"
#include "target/game/simulator/core/slots.h"
#include "common/base/core/e_nodelist.h"

namespace InteractorModule
{
    bool CanObjectBeDestroyed(cXObject* pObject);
}

namespace InteractorModule
{
    struct PlacementData
    {
        PlacementData();

        signed short m_ContainerID;
        signed short m_SlotNum;
        bool m_bPlacedInSlot;
        bool m_bOrientToContainer;
    };
} // namespace InteractorModule

#include "target/game/interactor/interactortypes.h"
#include "target/game/interactor/wallmanipulator.h"
namespace InteractorModule
{
    void UpdateAllObjectsInWorldAfterFirstPickupOrFinalPlace(cXObject* pObject);
} // namespace InteractorModule
namespace InteractorModule
{
    static EVec3 white(1.0f, 1.0f, 1.0f);
}
namespace InteractorModule
{
    static EVec3 green(0.0f, 1.0f, 0.0f);
}
namespace InteractorModule
{
    static EVec3 red(1.0f, 0.0f, 0.0f);
}
namespace InteractorModule
{
    static EVec3 brown(0.5f, 0.25f, 0.25f);
}

InteractorModule::PlacementData::PlacementData()
{
    m_ContainerID = 0;
    m_SlotNum = 0;
    m_bPlacedInSlot = false;
    m_bOrientToContainer = false;
}

namespace InteractorModule
{
    void InitializeInteractorModule()
    {
        InteractorManager::InteractorParams params;
        params.m_ActivePlayerCount = 1;
        params.m_MaxPlayerCount = 2;
        InteractorManager::GetSingleton()->Initialize(params);
        Interactor::InteractorParams simparams;
        if (_globals._playerInteractorType[0] == 1)
        {
            simparams.type = RAY_INTERACTOR;
        }
        else
        {
            simparams.type = DIRECT_INTERACTOR;
        }
        simparams.iPlayerID = 0;
        simparams.fnNotificationCallBack = NULL;
        simparams.uiCallbackUserData = 0;
        InteractorManager::GetSingleton()->ChangeActiveInteractor(&simparams);
        if (params.m_ActivePlayerCount == 2)
        {
            if (_globals._playerInteractorType[1] == 1)
            {
                simparams.type = SIM_INTERACTOR;
            }
            else
            {
                simparams.type = DIRECT_INTERACTOR;
            }
            simparams.iPlayerID = 1;
            InteractorManager::GetSingleton()->ChangeActiveInteractor(&simparams);
        }
    }
} // namespace InteractorModule

namespace InteractorModule
{
    void ShutdownInteractorModule()
    {
        CameraManager::GetSingleton()->SetCamera(NULL);
        CameraManager::GetSingleton()->SetCamera(NULL);
        InteractorManager::GetSingleton()->Shutdown();
    }
} // namespace InteractorModule

namespace InteractorModule
{
    void GetPersonPosition(EVec3* pos, const cXPerson* person, bool bIn2d, bool bUseMaxZ)
    {
        if (person)
        {
            SAnimator2* anim = person->GetSAnimator();
            if (anim)
            {
                anim->GetBonePos(SAnimator::kHeadBoneID, *pos);
                if (bIn2d)
                {
                    pos->z = 0.0f;
                }
                else
                {
                    EVec3 pelvisPos;
                    anim->GetBonePos(SAnimator::kPelvisBoneID, pelvisPos);
                    if (bUseMaxZ && pelvisPos.z > pos->z)
                    {
                        pos->z = pelvisPos.z;
                    }
                }
            }
            if (!anim || pos->MagSq() < 0.5f)
            {
                *pos = person->GetCTilePt().GetEVec3M();
                if (bIn2d)
                {
                    pos->z = 0.0f;
                }
                else
                {
                    EVec3 headPos;
                    anim->GetBonePos(SAnimator::kHeadBoneID, headPos);
                    pos->z = headPos.z;
                }
            }
        }
    }
} // namespace InteractorModule

namespace InteractorModule
{
    void SnapPositionToTile(const EVec3& inputPos, EVec3& outputPos, InteractorModule::IMSnapType TileSnapType)
    {
        if (TileSnapType)
        {
            FTilePt testPos(inputPos.x, inputPos.y);
            switch (TileSnapType)
            {
                case IM_SNAP_NONE:
                    break;
                case IM_SNAP_CENTER:
                    testPos.CenterOnTile();
                    break;
                case IM_SNAP_X_EDGE:
                    testPos.y.SetFrac(8);
                    break;
                case IM_SNAP_Y_EDGE:
                    testPos.x.SetFrac(8);
                    break;
                case IM_SNAP_CORNER:
                    testPos.Set(0.5f + inputPos.x, 0.5f + inputPos.y);
                    break;
            }
            outputPos.x = testPos.x.ToFloat();
            outputPos.y = testPos.y.ToFloat();
        }
        else
        {
            outputPos.x = inputPos.x;
            outputPos.y = inputPos.y;
        }
        outputPos.z = inputPos.z;
    }
} // namespace InteractorModule

namespace InteractorModule
{
    float GetCameraRelativeStickAngle(EVec2& stickValueRead, ESimsCam* pCamera, float* pfRawStickAngle)
    {
        EVec3 vStick(stickValueRead[0], stickValueRead[1], 0.0f);
        EVec3 veye(pCamera->GetEye());
        EVec3 vtarget(pCamera->GetTarget());
        EVec3 vEyeToTarg = vtarget - veye;
        vEyeToTarg.z = 0.0f;
        vEyeToTarg.Normalize();
        float fCamTheta = atan2f(vEyeToTarg[1], vEyeToTarg[0]);
        vStick.Normalize();
        float fStickAngle = atan2f(-vStick[1], -vStick[0]);
        if (pfRawStickAngle)
        {
            *pfRawStickAngle = fStickAngle;
        }
        fStickAngle += fCamTheta;
        while (fStickAngle < -PI)
        {
            fStickAngle += TWO_PI;
        }
        while (fStickAngle > PI)
        {
            fStickAngle -= TWO_PI;
        }
        return fStickAngle;
    }
} // namespace InteractorModule

namespace InteractorModule
{
    void MoveCursorAlongCameraTargetVector(EVec3& posToUpdate, EVec2& stickValueRead, ESimsCam* pCamera, float velocity)
    {
        if (pCamera)
        {
            bool blueprintMode = pCamera->GetMode() == ESimsCam::CAM_MODE_BLUEPRINT_MODE;
            if (!blueprintMode)
            {
                stickValueRead[0] *= EFABS(stickValueRead[0]);
                stickValueRead[1] *= EFABS(stickValueRead[1]);
            }
            float timePassed = _dt;
            if (timePassed > 0.1f)
            {
                timePassed = 0.1f;
            }
            EVec3 vStick(timePassed * (velocity * stickValueRead[0]), timePassed * (velocity * stickValueRead[1]),
                         0.0f);
            float threshold =
                pCamera->m_params->m_translateSpeed1Threshold * pCamera->m_params->m_translateSpeed1Threshold;
            if (stickValueRead[0] > threshold || stickValueRead[0] < -threshold)
            {
                vStick.x *= pCamera->m_params->m_translateSpeed1;
            }
            if (stickValueRead[1] > threshold || stickValueRead[1] < -threshold)
            {
                vStick.y *= pCamera->m_params->m_translateSpeed1;
            }
            if (vStick.x != 0.0f || vStick.y != 0.0f)
            {
                EMat4 mRot;
                float theta;
                if (blueprintMode)
                {
                    theta = ANGLE_DTOR(pCamera->GetRotAng() - 90.0f);
                    mRot.RotateZ(theta);
                }
                else
                {
                    EVec3 veye(pCamera->GetEye());
                    EVec3 vtarget(pCamera->GetTarget());
                    EVec3 vEyeToTarg(((vtarget - veye)).Normalize());
                    theta = -atan2f(vEyeToTarg[0], vEyeToTarg[1]);
                    mRot.RotateZ(theta);
                }
                vStick = vStick * mRot;
                posToUpdate += vStick;
            }
            pCamera->ValidateCursorPosition(&posToUpdate);
        }
    }
} // namespace InteractorModule

namespace InteractorModule
{
    void MoveCursorOneTileAlongCameraTargetVector(EVec3& posToUpdate,
                                                  EVec2& stickValueRead,
                                                  ESimsCam* pCamera,
                                                  InteractorModule::IMSnapType snapType)
    {
        if (pCamera)
        {
            bool blueprintMode = pCamera->GetMode() == ESimsCam::CAM_MODE_BLUEPRINT_MODE;
            EVec3 vStick(stickValueRead[0], stickValueRead[1], 0.0f);
            SnapPositionToTile(posToUpdate, posToUpdate, snapType);
            vStick.Normalize();
            if (vStick.x != 0.0f || vStick.y != 0.0f)
            {
                EMat4 mRot;
                float theta;
                if (blueprintMode)
                {
                    theta = ANGLE_DTOR(pCamera->GetRotAng() - 90.0f);
                    mRot.RotateZ(theta);
                }
                else
                {
                    EVec3 veye(pCamera->GetEye());
                    EVec3 vtarget(pCamera->GetTarget());
                    EVec3 vEyeToTarg(((vtarget - veye)).Normalize());
                    theta = -atan2f(vEyeToTarg[0], vEyeToTarg[1]);
                    mRot.RotateZ(theta);
                }
                vStick = vStick * mRot;
                if (snapType == IM_SNAP_CORNER)
                {
                    if (vStick.x > 0.3827f)
                    {
                        posToUpdate.x += 1.0f;
                    }
                    else if (vStick.x < -0.3827f)
                    {
                        posToUpdate.x -= 1.0f;
                    }
                    if (vStick.y > 0.3827f)
                    {
                        posToUpdate.y += 1.0f;
                    }
                    else if (vStick.y < -0.3827f)
                    {
                        posToUpdate.y -= 1.0f;
                    }
                }
                else if (snapType == IM_SNAP_CENTER)
                {
                    vStick *= 1.42f;
                    posToUpdate += vStick;
                    SnapPositionToTile(posToUpdate, posToUpdate, IM_SNAP_CENTER);
                }
            }
            pCamera->ValidateCursorPosition(&posToUpdate);
        }
    }
} // namespace InteractorModule

namespace InteractorModule
{
    void ClampPosToWorld(EVec3& posToUpdate)
    {
        float xSize = Globs::pFixedWorld->GetYSize() - 1.0f;
        float ySize = Globs::pFixedWorld->GetXSize() - 1.0f;
        posToUpdate[0] = (posToUpdate[0] < 1.0f) ? 1.0f : ((posToUpdate[0] > xSize) ? xSize : posToUpdate[0]);
        posToUpdate[1] = (posToUpdate[1] < 1.0f) ? 1.0f : ((posToUpdate[1] > ySize) ? ySize : posToUpdate[1]);
    }
} // namespace InteractorModule

namespace InteractorModule
{
    bool IsPosOutsideWorld(const EVec2& posToCheck)
    {
        float xSize = (float)Globs::pFixedWorld->GetYSize() - 1.0f;
        float ySize = (float)Globs::pFixedWorld->GetXSize() - 1.0f;
        if (posToCheck[0] < 1.0f || posToCheck[0] > xSize || posToCheck[1] < 1.0f || posToCheck[1] > ySize)
        {
            return true;
        }
        return false;
    }
} // namespace InteractorModule

namespace InteractorModule
{
    bool IsPosOutsideWorld(const EVec3& posToCheck)
    {
        float xSize = Globs::pFixedWorld->GetYSize() - 1.0f;
        float ySize = Globs::pFixedWorld->GetXSize() - 1.0f;
        if (posToCheck[0] < 1.0f || posToCheck[0] > xSize)
        {
            return true;
        }
        if (posToCheck[1] < 1.0f || posToCheck[1] > ySize)
        {
            return true;
        }
        return false;
    }
} // namespace InteractorModule

namespace InteractorModule
{
    void AddObjectTreeID(cXObject* pObj, short treeID, eastl::vector<short, eastl::allocator>& treeIDs)
    {
        if (pObj->GetBehavior())
        {
            treeIDs.push_back(treeID);
        }
    }

    void ClearObjectTreeIDs(eastl::vector<short, eastl::allocator>& treeIDs) { treeIDs.clear(); }

    void EraseObjectTreeIDs(eastl::vector<short, eastl::allocator>& treeIDs, short* first, short* last)
    {
        treeIDs.erase(first, last);
        treeIDs.reserve(last - first);
    }
} // namespace InteractorModule

namespace InteractorModule
{
    cXObject* CreateObjectFromGUID(unsigned int GUID)
    {
        ObjSelector* pSelector = GetObjectFolder()->GetSelectorByGUID(GUID);
        if (pSelector)
        {
            short id = GetObjectModule()->MakeNewOutOfWorldObject(pSelector->GetMasterSelector(), NULL);
            return GetObjectModule()->GetObjectFromID(id);
        }
        return NULL;
    }
} // namespace InteractorModule

namespace InteractorModule
{
    bool DestroyObject(cXObject* pObj)
    {
        bool usingPlaceInteractor = false;
        InteractorManager* interactorManager = InteractorManager::GetSingleton();
        bool interactorInitialized = interactorManager->IsInitialized();
        if (interactorInitialized)
        {
            PlaceManipulator* place_interactor =
                (PlaceManipulator*)interactorManager->GetPlayerInteractor(0, PLACE_MANIPULATOR);
            if (place_interactor)
            {
                usingPlaceInteractor = true;
            }
        }
        if (CanObjectBeDestroyed(pObj) || usingPlaceInteractor)
        {
            GetObjectModule()->KillObject(pObj->GetID());
            GetHouse()->ComputeAndStoreLotData();
            GetObjectFolder()->FreeUnusedData();
        }
        else
        {
            return false;
        }
        return true;
    }
} // namespace InteractorModule

namespace InteractorModule
{
    bool CanObjectBeDestroyed(cXObject* pObject)
    {
        short movementFlags = pObject->GetData(cXObject::kObjDataMovementFlags);
        bool bCanBeDeleted = (movementFlags >> 3) & 1;
        if (bCanBeDeleted)
        {
            if (!pObject->IsMultiTile())
            {
                cXObject* pContained = pObject->GetContainedObject(0);
                if (pContained)
                {
                    bCanBeDeleted = false;
                }
            }
            else
            {
                cXMTObject* mtobj = pObject->GetMTObject();
                if (!mtobj->IsDynamic())
                {
                    for (mtobj = mtobj->GetFirstMultiTileObject(); mtobj; mtobj = mtobj->GetNextMultiTileObject())
                    {
                        cXObject* pContained = mtobj->GetContainedObject(0);
                        if (pContained)
                        {
                            bCanBeDeleted = false;
                            break;
                        }
                    }
                }
            }
        }
        return bCanBeDeleted;
    }
} // namespace InteractorModule

namespace InteractorModule
{
    cXObject* GetObjectFromInt16(short objectId) { return GetObjectModule()->GetObjectFromID(objectId); }
} // namespace InteractorModule

namespace InteractorModule
{
    cXObject* GetLeadObjectImpl(cXObject* pObject)
    {
        if (pObject)
        {
            if (pObject->IsMultiTile())
            {
                cXMTObject* pMTObject = pObject->GetMTObject()->GetFirstMultiTileObject();
                if (pMTObject)
                {
                    return pMTObject;
                }
                return pObject;
            }
            return pObject;
        }
        return NULL;
    }
} // namespace InteractorModule

namespace InteractorModule
{
    bool IsObjectInRange(cXObject* pObject)
    {
        if (pObject)
        {
            CTilePt pt = pObject->GetCTilePt();
            return pt.GetX() >= 0 && pt.GetX() <= GetFixedWorld()->GetXSize() - 1 && pt.GetY() >= 0 &&
                   pt.GetY() <= GetFixedWorld()->GetYSize() - 1;
        }
        return false;
    }
} // namespace InteractorModule

namespace InteractorModule
{
    static bool CoreIsLegalToPlace(cXObject* pObj, FTilePt& tileLoc, int& inLevel)
    {
        if (pObj)
        {
            tileLoc.CenterOnTile();
            inLevel = pObj->GetLevel();
            if (pObj->CanPlace(tileLoc, inLevel, NULL, 0))
            {
                if (pObj->UserCanPlace(tileLoc, inLevel, NULL, 0))
                {
                    return true;
                }
            }
        }
        return false;
    }
} // namespace InteractorModule

namespace InteractorModule
{
    static bool IsLegalToPlaceMultiTileAtLocation(cXObject* pObject, FTilePt& tileLoc)
    {
        int inLevel;
        return CoreIsLegalToPlace(GetLeadObjectImpl(pObject), tileLoc, inLevel);
    }
} // namespace InteractorModule

namespace InteractorModule
{
    static bool IsLegalToPlaceSingleTileAtLocation(cXObject* pObject,
                                                   FTilePt& tileLoc,
                                                   InteractorModule::PlacementData* pPlaceDataResult)
    {
        int inLevel;
        if (CoreIsLegalToPlace(pObject, tileLoc, inLevel))
        {
            return true;
        }
        if (gPlacementError != kPlacementErrorObjectInTheWay || pObject->IsMultiTile())
        {
            return false;
        }
        int savePlacementError = gPlacementError;
        short allowedHeightFlags = pObject->GetData(cXObject::kObjDataAllowedHeightFlags);
        CTilePt tile(tileLoc, inLevel);
        ObjectIterator oi(tile, ObjectIterator::kAll);
        for (; !oi.finished(); ++oi)
        {
            int slotCnt = (*oi)->CountObjectSlots();
            for (int slotIter = 0; slotIter < slotCnt; slotIter++)
            {
                ObjectSlot* slot = (*oi)->GetObjectSlot(slotIter);
                if (slot)
                {
                    short heightMask = ObjectSlot::GetHeightMask(slot->GetHeight());
                    if (allowedHeightFlags & heightMask)
                    {
                        if (pObject->UserCanPlace(tileLoc, inLevel, *oi, slotIter))
                        {
                            if (pPlaceDataResult)
                            {
                                pPlaceDataResult->m_ContainerID = (*oi)->GetID();
                                pPlaceDataResult->m_SlotNum = slotIter;
                                pPlaceDataResult->m_bPlacedInSlot = true;
                            }
                            int desiredDirection = (*oi)->GetData(cXObject::kObjDataDirection);
                            if ((*oi)->IsMultiTile())
                            {
                                int cnt = 0;
                                do
                                {
                                    FTilePt testLoc((*oi)->GetLocation());
                                    testLoc += FTilePt(desiredDirection);
                                    if (!pObject->GetObstacleAtLocation(testLoc, inLevel, false))
                                    {
                                        break;
                                    }
                                    cnt++;
                                    desiredDirection += 2;
                                } while (cnt < 4);
                                if (cnt == 4)
                                {
                                    desiredDirection = pObject->GetData(cXObject::kObjDataDirection);
                                }
                            }
                            int turn = desiredDirection - pObject->GetData(cXObject::kObjDataDirection);
                            if (pPlaceDataResult && pPlaceDataResult->m_bOrientToContainer)
                            {
                                pObject->Turn(turn / pObject->GetData(cXObject::kObjDataTurnIncrement));
                            }
                            return true;
                        }
                    }
                }
            }
        }
        gPlacementError = savePlacementError;
        if (allowedHeightFlags && !(allowedHeightFlags & ~ObjectSlot::GetHeightMask(kHeightCounter)))
        {
            gPlacementError = kPlacementErrorMustBeOnCounter;
        }
        return false;
    }
} // namespace InteractorModule

namespace InteractorModule
{
    bool IsLegalToPlaceAtLocation(cXObject* pObject,
                                  FTilePt& tileLoc,
                                  InteractorModule::PlacementData* pPlaceDataResult)
    {
        if (!pObject)
        {
            return false;
        }
        bool bObjInWorld = pObject->IsInWorld();
        if (bObjInWorld)
        {
            return false;
        }
        if (pObject->IsMultiTile())
        {
            return IsLegalToPlaceMultiTileAtLocation(pObject, tileLoc);
        }
        return IsLegalToPlaceSingleTileAtLocation(pObject, tileLoc, pPlaceDataResult);
    }
} // namespace InteractorModule

namespace InteractorModule
{
    bool FinalUserPlaceObject(cXObject* pObject, InteractorModule::PlacementData* pPlaceDataResult)
    {
        if (!pObject)
        {
            return false;
        }
        FTilePt oldLoc(pObject->GetLocation());
        bool bIsObjectInRange = IsObjectInRange(pObject);
        if (pObject->IsInWorld())
        {
            Globs::s_handlingPlacementObject = true;
            pObject->Pickup();
            Globs::s_handlingPlacementObject = false;
        }
        FTilePt newLoc(oldLoc);
        newLoc.CenterOnTile();
        PlacementData psData;
        PlacementData& placeData = psData;
        if (pPlaceDataResult)
        {
            placeData = *pPlaceDataResult;
        }
        bool bIsValidLocation = IsLegalToPlaceAtLocation(pObject, newLoc, &placeData);
        if (bIsValidLocation && bIsObjectInRange)
        {
            if (!placeData.m_bPlacedInSlot)
            {
                pObject->UserPlace(newLoc, 1, NULL, 0);
            }
            else
            {
                pObject->UserPlace(newLoc, 1, pObject->GetObjectFromID(placeData.m_ContainerID), placeData.m_SlotNum);
            }
            ShadeModelToShowValidState(pObject, true);
            UpdateAllObjectsInWorldAfterFirstPickupOrFinalPlace(pObject);
            return true;
        }
        return false;
    }
} // namespace InteractorModule

namespace InteractorModule
{
    void UpdateAllObjectsInWorldAfterFirstPickupOrFinalPlace(cXObject* pObject)
    {
        GetFixedWorld()->ComputeRooms(0);
        EHouse& house = *_globals._pCurHouse;
        if (house.m_pObjectMan)
        {
            house.m_pObjectMan->ReOrientHouse(false);
        }
        cXPortal* myPortal = pObject->GetPortal();
        if (myPortal || pObject->GetObjectLightSource() == kOLS_Lamp || _globals.CheckForZeroExtentOverride(pObject))
        {
            house.ReCalcHouse();
        }
    }
} // namespace InteractorModule

namespace InteractorModule
{
    void RecomputeLightingGrid(cXObject*) {}
} // namespace InteractorModule

namespace InteractorModule
{
    void SetDirection(int dir, cXObject* pObject)
    {
        if (pObject && dir != pObject->GetData(cXObject::kObjDataDirection))
        {
            FTilePt loc(pObject->GetLocation());
            if (pObject->IsInWorld())
            {
                pObject->Pickup();
            }
            for (int rotCount = 0; rotCount < kTileDirectionCount; rotCount++)
            {
                if (dir == pObject->GetData(cXObject::kObjDataDirection))
                {
                    break;
                }
                pObject->Turn(1);
            }
            if (pObject->CanPlace(loc, pObject->GetLevel(), NULL, 0))
            {
                pObject->Place(loc, pObject->GetLevel(), NULL, 0);
            }
        }
    }
} // namespace InteractorModule

void InteractorModule::GetObjectInstancesList(cXObject* pXObj, TNodeList<ISimInstance*>& instances)
{
    instances.RemoveAll();
    if (pXObj)
    {
        if (pXObj->IsMultiTile())
        {
            cXMTObject* mtobj = pXObj->GetMTObject();
            if (mtobj->IsDynamic())
            {
                ISimInstance* pInstance = pXObj->GetISimInstance();
                if (pInstance)
                {
                    instances.AddTail(pInstance);
                }
            }
            else
            {
                mtobj = mtobj->GetFirstMultiTileObject();
                while (mtobj)
                {
                    ISimInstance* pInstance = mtobj->GetISimInstance();
                    NLIteratorPtrType* itrFound = instances.Search(pInstance);
                    if (pInstance && !itrFound)
                    {
                        instances.AddTail(pInstance);
                    }
                    mtobj = mtobj->GetNextMultiTileObject();
                }
            }
        }
        else
        {
            ISimInstance* pInstance = pXObj->GetISimInstance();
            if (pInstance)
            {
                instances.AddTail(pInstance);
            }
        }
    }
}

namespace InteractorModule
{
    void ShadeModelToShowValidState(cXObject* pObj, bool bIsValid)
    {
        ISimInstance* pinst = GetObjectInstance(pObj);
        if (pinst && !pinst->IsMultiTilePart())
        {
            pinst->SetPlacementError(!bIsValid);
            if (!pObj->IsMultiTile())
            {
                cXObject* pContained = pObj->GetContainedObject(0);
                while (pContained)
                {
                    ISimInstance* pISimContained = pContained->GetISimInstance();
                    if (pISimContained)
                    {
                        pISimContained->SetObjOrient();
                        pISimContained->SetPlacementError(!bIsValid);
                    }
                    pContained = pContained->GetContainedObject(0);
                }
            }
            else
            {
                cXMTObject* mtobj = pObj->GetMTObject();
                if (!mtobj->IsDynamic())
                {
                    for (mtobj = mtobj->GetFirstMultiTileObject(); mtobj; mtobj = mtobj->GetNextMultiTileObject())
                    {
                        cXObject* pContained = mtobj->GetContainedObject(0);
                        while (pContained)
                        {
                            ISimInstance* pISimContained = pContained->GetISimInstance();
                            if (pISimContained)
                            {
                                pISimContained->SetObjOrient();
                                pISimContained->SetPlacementError(!bIsValid);
                            }
                            pContained = pContained->GetContainedObject(0);
                        }
                    }
                }
            }
        }
        else if (pinst)
        {
            TNodeList<ISimInstance*> list(true);
            GetObjectInstancesList(pObj, list);
            for (NLIteratorPtrType* i = list.Head(); i; i = ENodeList::Next(i))
            {
                ISimInstance* pData = TNodeList<ISimInstance*>::GetData(i);
                pData->SetObjOrient();
                pData->SetPlacementError(!bIsValid);
            }
        }
    }
} // namespace InteractorModule

namespace InteractorModule
{
    int GetVisibleSideOfWall(ESimsCam* cam, const EVec3& v0, const EVec3& v1, EVec3* vOut)
    {
        EVec2 v0P;
        EVec2 v1P;
        v0P.x = v0.x;
        v0P.y = v0.y;
        v1P.x = v1.x;
        v1P.y = v1.y;
        if (v0P.x == v1P.x)
        {
            float minY = v0P.y < v1P.y ? v0P.y : v1P.y;
            float maxY = v0P.y > v1P.y ? v0P.y : v1P.y;
            v0P.y = minY;
            v1P.y = maxY;
        }
        else if (v0P.y == v1P.y)
        {
            float minX = v0P.x < v1P.x ? v0P.x : v1P.x;
            float maxX = v0P.x > v1P.x ? v0P.x : v1P.x;
            v0P.x = minX;
            v1P.x = maxX;
        }
        else
        {
            float slope = (v1P.y - v0P.y) / (v1P.x - v0P.x);
            if (slope > 0.0f)
            {
                if (v0P.x > v1P.x)
                {
                    EVec2 vt(v0P);
                    v0P = v1P;
                    v1P = vt;
                }
            }
            else if (v0P.y > v1P.y)
            {
                EVec2 vt(v0P);
                v0P = v1P;
                v1P = vt;
            }
        }
        EVec2 vdir = v1P - v0P;
        EVec2 vnorm(vdir[1], -vdir[0]);
        vnorm.Normalize();
        EVec2 eyedir((cam->GetEye() - cam->GetTarget()).Normalize());
        int side = (eyedir.x * vnorm.x + eyedir.y * vnorm.y) > 0.0f;
        vnorm *= -0.25f;
        if (vOut)
        {
            vOut->Set(vnorm[0], vnorm[1], 0.0f);
            *vOut = side ? -*vOut : *vOut;
        }
        return side;
    }
} // namespace InteractorModule

namespace InteractorModule
{
    void ConvertVertsToTiles(const EVec3& va, const EVec3& vb, CTilePt& c0, CTilePt& c1)
    {
        EVec2 v0(va);
        EVec2 v1(vb);
        v0.x = va.x;
        v0.y = va.y;
        v1.x = vb.x;
        v1.y = vb.y;
        EVec2 vUL(v0[0] - 0.5f, 0.5f + v0[1]);
        v0 = vUL;
        vUL.Set(v1[0] - 0.5f, 0.5f + v1[1]);
        v1 = vUL;
        EVec2 v0v1((vb - va));
        int sx = v0v1[0] < 0.0f ? -1 : 1;
        int sy = v0v1[1] < 0.0f ? -1 : 1;
        if (v0v1[0] == 0.0f || v0v1[1] == 0.0f)
        {
            if (v0v1[0] == 0.0f)
            {
                if (sy > 0)
                {
                    v0[1] += 1.0f;
                    v1[1] += 1.0f;
                }
                v0[0] += 1.0f;
                v1[0] += 1.0f;
                v0[1] -= 1.0f;
                v1[1] -= 1.0f;
            }
            else
            {
                v0v1[1];
                if (sx <= 0)
                {
                    v0[0] -= 1.0f;
                    v1[0] -= 1.0f;
                }
                v0[0] += 1.0f;
                v1[0] += 1.0f;
            }
        }
        else if (sx < 0 && sy < 0)
        {
            v0[1] -= 1.0f;
            v1[1] -= 1.0f;
        }
        else if (sx > 0 && sy < 0)
        {
            v0[0] += 1.0f;
            v1[0] += 1.0f;
            v0[1] -= 1.0f;
            v1[1] -= 1.0f;
        }
        else if (sx > 0 && sy > 0)
        {
            v0[0] += 1.0f;
            v1[0] += 1.0f;
        }
        c0.Set(v0[1], v0[0], 0);
        c1.Set(v1[1], v1[0], 0);
    }
} // namespace InteractorModule

namespace InteractorModule
{
    void GetAdjacentTileCoordinates(eCTilePtDir dir, int n, EVec3& pos)
    {
        switch (dir)
        {
            case kNE:
                pos.x -= n;
                break;
            case kSW:
                pos.x += n;
                break;
            case kNW:
                pos.y -= n;
                break;
            case kSE:
                pos.y += n;
                break;
            case kN:
                pos.x -= n;
                pos.y -= n;
                break;
            case kS:
                pos.x += n;
                pos.y += n;
                break;
            case kE:
                pos.x -= n;
                pos.y += n;
                break;
            case kW:
                pos.x += n;
                pos.y -= n;
                break;
        }
        pos.z = 0.0f;
    }
} // namespace InteractorModule

namespace InteractorModule
{
    unsigned short GetRoomIdFromPoint(CTilePt& wherePt)
    {
        cFixedWorld* gWorld = GetFixedWorld();
        unsigned short room = gWorld->GetRoom(wherePt);
        RoomManager* room_mgr = GetRoomManager();
        if (!room_mgr)
        {
            return 0;
        }
        if (room == Room::kInvalidRoomID)
        {
            Room* r1;
            Room* r2;
            Room::Sides s1;
            Room::Sides s2;
            room_mgr->ResolveDiagonal(wherePt, &r1, &r2, &s1, &s2);
            TileWalls walls = gWorld->GetWall(wherePt);
            if (walls.HasWall(kVertDiag))
            {
                room = r1->GetRoomID();
            }
            else
            {
                walls.HasWall(kHorizDiag);
                room = r1->GetRoomID();
            }
        }
        return room;
    }
} // namespace InteractorModule

namespace InteractorModule
{
    void ForcePointDir(CTilePt& c0, CTilePt& c1)
    {
        CTilePt c0P(c0);
        CTilePt c1P(c1);
        if (c0P.mX == c1P.mX)
        {
            signed char lo = c0P.mY < c1P.mY ? c0P.mY : c1P.mY;
            signed char hi = c0P.mY > c1P.mY ? c0P.mY : c1P.mY;
            c0P.mY = lo;
            c1P.mY = hi;
            if (c0P != c0)
            {
                c0P.mY += 1;
                c1P.mY += 1;
            }
        }
        else if (c0P.mY == c1P.mY)
        {
            signed char lo = c0P.mX < c1P.mX ? c0P.mX : c1P.mX;
            signed char hi = c0P.mX > c1P.mX ? c0P.mX : c1P.mX;
            c0P.mX = lo;
            c1P.mX = hi;
            if (c0P != c0)
            {
                c0P.mX += 1;
                c1P.mX += 1;
            }
        }
        else
        {
            float slope = (c1P.mY - c0P.mY) / (float)(c1P.mX - c0P.mX);
            if (slope > 0.0f)
            {
                if (c0P.mX > c1P.mX)
                {
                    CTilePt vt(c0P);
                    c0P = c1P;
                    c1P = vt;
                }
                if (c0P != c0)
                {
                    c0P.mY += 1;
                    c0P.mX += 1;
                    c1P.mY += 1;
                    c1P.mX += 1;
                }
            }
            else
            {
                if (c0P.mY > c1P.mY)
                {
                    CTilePt vt(c0P);
                    c0P = c1P;
                    c1P = vt;
                }
                if (c0P != c0)
                {
                    c0P.mY += 1;
                    c0P.mX -= 1;
                    c1P.mY += 1;
                    c1P.mX -= 1;
                }
            }
        }
        c0 = c0P;
        c1 = c1P;
    }
} // namespace InteractorModule

namespace InteractorModule
{
    void EorGetAdjacentTile(TileWallsSegment& theSeg,
                            int whichSide,
                            DiagonalSideSelector& sel,
                            CTilePt& out0,
                            CTilePt& out1)
    {
        static const eCTilePtDir _PerpTilePointTab[9] = { kNW, kSE, kSW, kNE, kW, kE, kN, kS, kNone };
        if (theSeg == kHorizDiag)
        {
            sel = whichSide != 0 ? kTop : kBottom;
        }
        else if (theSeg == kVertDiag)
        {
            sel = whichSide == 0 ? kRight : kLeft;
        }
        else
        {
            eCTilePtDir tileDir = CTilePt::GetTileDirection(out0, out1);
            eCTilePtDir perpDir = _PerpTilePointTab[tileDir];
            if (theSeg == kTopLeft && whichSide == 0)
            {
                theSeg = TileWalls::GetOppositeSegment(theSeg);
                out0 -= CTilePt::sDirections[perpDir];
                out1 -= CTilePt::sDirections[perpDir];
            }
            else if (theSeg == kTopRight && whichSide == 1)
            {
                theSeg = TileWalls::GetOppositeSegment(theSeg);
                out0 += CTilePt::sDirections[perpDir];
                out1 += CTilePt::sDirections[perpDir];
            }
        }
    }
} // namespace InteractorModule

namespace InteractorModule
{
    bool IsCameraDirectorInControl()
    {
        if (_globals.m_pCameraDirector && _globals.m_pCameraDirector->IsInControl())
        {
            return true;
        }
        return false;
    }
} // namespace InteractorModule

namespace InteractorModule
{
    bool SetCameraFilter(int playerId)
    {
        InteractorInputManager::InstanceData* pInstanceData =
            InteractorManager::GetSingleton()->GetInputManager()->GetSessionData(playerId);
        if (!pInstanceData)
        {
            return false;
        }
        ESimsCam* pCamera = CameraManager::GetSingleton()->GetCamera();
        if (!pCamera)
        {
            return false;
        }
        pCamera->SetControllerFilterId(pInstanceData->GetControllerFilterId());
        return true;
    }
} // namespace InteractorModule

namespace InteractorModule
{
    bool ClearCameraFilter(int playerId)
    {
        InteractorInputManager::InstanceData* pInstanceData =
            InteractorManager::GetSingleton()->GetInputManager()->GetSessionData(playerId);
        if (!pInstanceData)
        {
            return false;
        }
        ESimsCam* pCamera = CameraManager::GetSingleton()->GetCamera();
        if (!pCamera)
        {
            return false;
        }
        pCamera->ClearControllerFilterId();
        return true;
    }
} // namespace InteractorModule

void InteractorModule::IncrementSellCountForPattern(
    int pattern,
    eastl::vector<InteractorModule::PatternSellCount, eastl::allocator>& sellList)
{
    bool bFoundit = false;
    for (int i = 0; i < (int)sellList.size(); i++)
    {
        if (pattern == sellList[i].pattern)
        {
            sellList[i].sellCount++;
            bFoundit = true;
            break;
        }
    }
    if (!bFoundit)
    {
        InteractorModule::PatternSellCount patternSellCount;
        patternSellCount.pattern = (WallPattern)pattern;
        patternSellCount.sellCount = 1;
        sellList.push_back(patternSellCount);
    }
}

void InteractorModule::IncrementSellCountForDoorWindow(
    int guid,
    eastl::vector<InteractorModule::InvStock, eastl::allocator>& sellList)
{
    bool bFoundit = false;
    for (int i = 0; i < (int)sellList.size(); i++)
    {
        if (guid == sellList[i].guid)
        {
            sellList[i].count++;
            bFoundit = true;
            break;
        }
    }
    if (!bFoundit)
    {
        InteractorModule::InvStock invStock;
        invStock.guid = guid;
        invStock.count = 1;
        sellList.push_back(invStock);
    }
}
