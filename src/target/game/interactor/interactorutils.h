#ifndef TARGET_GAME_INTERACTOR_INTERACTORUTILS_H
#define TARGET_GAME_INTERACTOR_INTERACTORUTILS_H

#include <EASTL/vector.h>
#include "target/game/interactor/interactortypes.h"
#include "common/base/core/e_nodelist.h"

class ESimsCam;
class EVec2;
class EVec3;
class cXObject;
class cXPerson;
class ISimInstance;

namespace InteractorModule
{
    static const int kPlacementRotationCount = 4;

    struct InvStock;
    struct FenceSellCount;
    struct PatternSellCount;

    void CollectGUIDs(eastl::vector<unsigned int, eastl::allocator>&);
    void IncrementSellCountForDoorWindow(int guid, eastl::vector<InvStock, eastl::allocator>& sellList);
    void IncrementSellCountForFence(int, eastl::vector<FenceSellCount, eastl::allocator>&);
    void IncrementSellCountForPattern(int pattern, eastl::vector<PatternSellCount, eastl::allocator>& sellList);
    void GetPersonPosition(EVec3* pos, const cXPerson* person, bool bIn2d, bool bUseMaxZ);
    float GetCameraRelativeStickAngle(EVec2& stickValueRead, ESimsCam* pCamera, float* pfRawStickAngle);
    bool IsPosOutsideWorld(const EVec3& posToCheck);
    bool IsCameraDirectorInControl();
    bool SetCameraFilter(int playerId);
    bool ClearCameraFilter(int playerId);
    void ClampPosToWorld(EVec3& posToUpdate);
    void SnapPositionToTile(const EVec3& inputPos, EVec3& outputPos, IMSnapType TileSnapType);
    void MoveCursorOneTileAlongCameraTargetVector(EVec3& posToUpdate,
                                                  EVec2& stickValueRead,
                                                  ESimsCam* pCamera,
                                                  IMSnapType snapType);
    void MoveCursorAlongCameraTargetVector(EVec3& posToUpdate,
                                           EVec2& stickValueRead,
                                           ESimsCam* pCamera,
                                           float velocity);
    void InitializeInteractorModule();
    void ShutdownInteractorModule();
    cXObject* CreateObjectFromGUID(unsigned int GUID);
    void ShadeModelToShowValidState(cXObject* pObj, bool bIsValid);
    void RecomputeLightingGrid(cXObject*);
    void GetObjectInstancesList(cXObject* pXObj, TNodeList<ISimInstance*>& instances);
} // namespace InteractorModule

#endif
