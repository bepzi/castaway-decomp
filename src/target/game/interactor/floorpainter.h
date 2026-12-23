#ifndef TARGET_GAME_INTERACTOR_FLOORPAINTER_H
#define TARGET_GAME_INTERACTOR_FLOORPAINTER_H

#include <limits.h>
#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "target/game/interactor/interactor.h"
#include "target/game/interactor/interactortypes.h"
#include "target/game/eroom_enums.h"
#include "target/game/simulator/core/world_enums.h"
#include "common/base/core/e_vec3.h"
#include "target/game/interactor/interactorinputmanager.h"
#include "target/game/interactor/raymanipulator.h"
#include "common/base/core/e_vector.h"
#include "target/game/interactor/floortile.h"

class CTilePt;
class EVec3;
struct FloorData;
struct FloorTile;
namespace InteractorModule
{
    class InteractorVisualizer;
}
class Room;
class TileWalls;

struct FloorData
{
    const FloorTile* floorTile;
    int id;
};

namespace InteractorModule
{
    class FloorPainter : public InteractorModule::RayManipulator
    {
    public:
        enum StateFlag
        {
            kStateFlagAnchor = 1 << 0,
            kStateFlagFill = 1 << 1,
            kStateFlagBuild = 1 << 2,
            kStateFlagRemove = 1 << 3,
            kStateFlagCommitting = 1 << 4,
            kStateFlagInvalid = 1 << 5,
            kStateFlagStickMoving = 1 << 6,
            kStateFlagStickMoveStarted = 1 << 7,
        };

        static const int UNLIMITED_STOCK;

    public:
        struct FloorPainterParams;
        struct CallbackData : public InteractorModule::Interactor::CallbackData
        {
            bool m_IsRemoveMode;
            bool m_IsArmed;
            int m_TileCount;
            eastl::vector<InteractorModule::InvStock, eastl::allocator>* m_pInvStockList;
            FloorData* m_pFloorData;
        };
        struct FloorPainterParams : public InteractorModule::Interactor::InteractorParams
        {
            FloorPainterParams();

            FloorData floorData;
            int tileCount;
            eastl::vector<InteractorModule::InvStock, eastl::allocator>* pInvStockChanges;
            bool bIsPlaceMode;
        };

        virtual ~FloorPainter();
        virtual void OnCreate();
        virtual void OnDestroy();
        virtual void OnStart(const InteractorModule::Interactor::InteractorParams* pParams);
        virtual void OnStop();
        virtual void Update(float delta);
        virtual void OnCommandPressed(InteractorModule::InteractorInputManager::InteractorCommand cmd, float value);
        virtual void OnCommandReleased(InteractorModule::InteractorInputManager::InteractorCommand cmd);
        virtual void OnCommandUpdate(InteractorModule::InteractorInputManager::InteractorCommand cmd, float value);
        virtual void OnCommandRepeated(InteractorModule::InteractorInputManager::InteractorCommand cmd, float);
        virtual void PreDraw(InteractorModule::InteractorVisualizer& visualizer);
        virtual void Draw(InteractorModule::InteractorVisualizer& visualizer);
        static int CalculateAvailableItemCount(int priceperitem);
        FloorPainter();
        void UpdateStickState();
        void SendBuildItemCountChangeEvent(int tilesLeft);
        void SendSuccessEvent(int tilecount);
        bool IsInRemoveMode();
        bool IsArmed();
        void HandleActionCmdInRemoveMode();
        void UpdateStockChanges(int* floorList, int floorPatternCount);
        void HandleActionCmdInPlaceMode();
        bool IsInPlaceMode();
        bool IsValidFloorPlacement(const CTilePt& point, FloorPattern floorpat);
        bool SetFloorTile(CTilePt* pCTilePt, FloorPattern floorTileId, int* replacedFloorPatternCounts);
        bool SetFloorTile(const CTilePt& cTilePt,
                          FloorPattern floorTileId,
                          Room* pRoom,
                          int* pReplacedFloorPatternCounts);
        void RemoveFloorTile(CTilePt* pCTilePt, int* floorPatternCounts);
        void GetSelectedRectPoints(int& a, int& b, int& c, int& d);
        int PaintFloor(int* replacedFloorPatternCounts);
        bool RemoveFloor(int* floorPatternCounts);
        int PaintRoom(int* pReplacedFloorPatternCounts);
        bool RemoveRoom(int* replacedFloorPatternCounts);
        void CheckDiagForRoomContainment(Room* pRoom,
                                         const CTilePt& cTilePt,
                                         TileWalls& walls,
                                         DiagonalSideSelector& A,
                                         DiagonalSideSelector& B);
        void SwapTools();
        bool CurrentSelectionIsValid(int& tilesSelected);
        bool GetIsAnchorDrawingOn() const;
        bool OnUndoButton();
        bool IsInAnchorState() const { return (m_StateFlags & kStateFlagAnchor) == kStateFlagAnchor; }
        bool IsInFreeState() const { return m_StateFlags == 0; }
        bool IsInBuildState() const { return (m_StateFlags & kStateFlagBuild) == kStateFlagBuild; }
        bool IsInRemoveState() const { return (m_StateFlags & kStateFlagRemove) == kStateFlagRemove; }
        bool IsInFillState() const { return (m_StateFlags & kStateFlagFill) == kStateFlagFill; }
        bool IsInInvalidState() const { return (m_StateFlags & kStateFlagInvalid) == kStateFlagInvalid; }
        const EVec3& GetAnchorPos() const { return m_AnchorPos; }

        const FloorData& GetSelectedFloorData() const { return m_params.floorData; }

    private:
        unsigned char m_StateFlags;
        EVec3 m_AnchorPos;
        EVec3 m_previewSortPos;
        int m_tilesAvailable;
        InteractorModule::FloorPainter::FloorPainterParams m_params;
        eastl::vector<InteractorModule::InvStock, eastl::allocator> m_InvStockList;
        int* m_removedTiles;
        bool m_IsAnchorDrawingOn;
        InteractorModule::UndoRedoCommand m_UndoRedoCommand;
    };
} // namespace InteractorModule

#endif
