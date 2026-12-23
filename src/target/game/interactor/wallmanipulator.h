#ifndef TARGET_GAME_INTERACTOR_WALLMANIPULATOR_H
#define TARGET_GAME_INTERACTOR_WALLMANIPULATOR_H

#include "target/game/interactor/interactor.h"
#include "target/game/interactor/interactortypes.h"
#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "target/game/eroom_enums.h"
#include "target/game/simulator/core/ctilept_enums.h"
#include "target/game/simulator/core/wallstyles_enums.h"
#include "common/base/core/e_vec3.h"
#include "target/game/ui/core/helpdialog.h"
#include "target/game/interactor/interactorinputmanager.h"
#include "target/game/interactor/raymanipulator.h"

class CTilePt;
struct FenceData;
class CWallArray;
class EIWallPart;
class EVec3;
namespace InteractorModule
{
    class InteractorVisualizer;
}
class TileWalls;
namespace UISimulatorSupport
{
    class FireMarshall;
}

namespace InteractorModule
{
    struct WallData
    {
        const FenceData* fenceData;
        int id;
    };
    struct FenceSellCount
    {
        WallStyle fenceStyle;
        unsigned int sellCount;
    };
    class WallManipulator : public InteractorModule::RayManipulator
    {
    public:
        static const int kNumRoomCorners = 4;
        static const int kInvalidWallCount = -1;

        enum StateFlag
        {
            kStateFlagAnchored = 1 << 0,
            kStateFlagSetAnchor = 1 << 1,
            kStateFlagBuyMode = 1 << 2,
            kStateFlagSellMode = 1 << 3,
            kStateFlagRoomPreview = 1 << 4,
            kStateFlagFinalizeRequested = 1 << 5,
            kStateFlagExitRequested = 1 << 6,
            kStateFlagValidWallSegment = 1 << 7,
            kStateFlagFenceMode = 1 << 8,
            kStateFlagDestructMode = 1 << 9,
            kStateFlagStickMoving = 1 << 10,
            kStateFlagStickMoveStarted = 1 << 11,
            kStateFlagSwapRequested = 1 << 12,
        };

        static const int UNLIMITED_STOCK;
        static const float m_wallToolHeight;
        static const float m_affectedWallToolHeight;
        static const float m_affectedWallToolFenceHeight;
        static const int m_textGetModeValid = kTexGenModeAlongT;
        static const int m_textGetModeValidFence = kTexGenModeAlongT;
        static const int m_textGetModeSellValid = kTexGenModeConstant;
        static const int m_textGetModeInvalid = kTexGenModeConstant;

    public:
        struct CallbackData;
        struct WallManipulatorParams;
        struct CallbackData : public InteractorModule::Interactor::CallbackData
        {
            InteractorModule::WallData* m_pWallData;
            int m_numChangeInNumSegments;
            bool m_IsArmed;
            eastl::vector<InteractorModule::FenceSellCount, eastl::allocator> m_returnedFenceSellList;
            eastl::vector<InteractorModule::PatternSellCount, eastl::allocator> m_returnedPaperSellList;
            eastl::vector<InteractorModule::InvStock, eastl::allocator> m_returnedDoorWindowSellList;
        };

        struct WallManipulatorParams : public InteractorModule::Interactor::InteractorParams
        {
            WallManipulatorParams();

            bool m_inFenceMode;
            bool m_inSellMode;
            InteractorModule::WallData m_fenceData;
            int m_segmentsThatCanBeBuilt;
            UISimulatorSupport::FireMarshall* m_pFireMarshall;
        };

        virtual ~WallManipulator();
        virtual void OnCreate();
        virtual void OnDestroy();
        virtual void OnStart(const InteractorModule::Interactor::InteractorParams* pParams);
        virtual void OnStop();
        virtual void Update(float delta);
        virtual void OnCommandPressed(InteractorModule::InteractorInputManager::InteractorCommand cmd, float);
        virtual void OnCommandReleased(InteractorModule::InteractorInputManager::InteractorCommand cmd);
        virtual void OnCommandUpdate(InteractorModule::InteractorInputManager::InteractorCommand cmd, float value);
        virtual void OnCommandRepeated(InteractorModule::InteractorInputManager::InteractorCommand cmd, float);
        virtual void PreDraw(InteractorModule::InteractorVisualizer& visualizer);
        virtual void Draw(InteractorModule::InteractorVisualizer& visualizer);
        bool IsAnchored() const { return (m_StateFlags & kStateFlagAnchored) ? true : false; }
        bool IsValidWallSegment() const { return (m_StateFlags & kStateFlagValidWallSegment) ? true : false; }
        bool IsRoomPreview() const { return (m_StateFlags & kStateFlagRoomPreview) ? true : false; }
        bool IsBuyMode() const { return true; }
        bool IsSellMode() const { return (m_StateFlags & kStateFlagSellMode) ? true : false; }
        bool IsFenceMode() const { return (m_StateFlags & kStateFlagFenceMode) ? true : false; }
        bool IsDestructMode() const { return (m_StateFlags & kStateFlagDestructMode) ? true : false; }
        void SetAnchorPoint(EVec3& p) { m_anchorPoint = p; }
        void SetAnchorPointDrawPos(EVec3& p) { m_anchorPointDrawPos = p; }
        static int CalculateAvailableItemCount(int priceperitem);
        WallManipulator();
        void CommitTransaction(InteractorModule::Interactor::ClientNotificationState stateMessage);
        bool FinalizePlacement();
        bool FinalizeWallDel(const EVec3& v0, const EVec3& v1, int& count);
        bool FillRoomEndpointsArray(EVec3* outputArray);
        int CountWallsInRoomSelection();
        bool FinalizeRoom();
        void HandleFinalizeRequest();
        void HandleSwapRequest();
        void HandleExitRequest();
        void AdjustCursorPosition();
        void ValidateWallSegment();
        void UpdateStickState();
        void ClearWallFadeOffList();
        int GetTexGenMode();
        int GetWallLineCost(const EVec3& v0, const EVec3& v1, bool& bFoundAnAffectedWall, bool bIsSellMode);
        bool SubmitLine(const EVec3& v0, const EVec3& v1, int& changeInNumberOfWalls, bool, bool bDeleteWall);
        bool DoesNotConflictWithExistingArchitecture(const CTilePt& inTile, TileWallsSegment theSeg);
        bool CanChangeTileAdd(const CTilePt& inTile, TileWallsSegment inSeg);
        bool CanChangeTileDelete(const CTilePt& inTile, TileWallsSegment inSeg);
        int HandleDeleteLine(const CTilePt& startTile, const CTilePt& endTile, const eCTilePtDir& tileDir, int);
        int HandleAddLine(const CTilePt& startTile, const CTilePt& endTile, const eCTilePtDir& tileDir, int);
        bool LegalWallTile(const CTilePt& in, TileWallsSegment inSeg);
        bool AddWallAtTile(const CTilePt& inTile, TileWalls& theWalls, TileWallsSegment theSeg);
        bool PreviewNRooms();
        void IncrementSellCountForStyle(WallStyle fenceStyle);
        int CheckForAffectedWalls(const EVec3& vStart, const EVec3& vEnd);
        void SendBuildItemCountChangeEvent(int nSelectionLength);
        bool GetIsDrawingEnabled() const;
        EVec3& GetAnchorPos();
        EVec3& GetAnchorDrawPos();
        float GetWallHeight() const;
        float GetAffectedWallHeight() const;
        bool OnUndoButton();

    protected:
        EVec3 m_anchorPoint;
        EVec3 m_anchorPointDrawPos;
        eastl::vector<InteractorModule::FenceSellCount, eastl::allocator> m_fenceSellList;
        eastl::vector<InteractorModule::PatternSellCount, eastl::allocator> m_paperSellList;
        eastl::vector<InteractorModule::InvStock, eastl::allocator> m_doorWindowSellList;
        eastl::vector<EIWallPart*, eastl::allocator> m_WallFadeOffList;
        EVec3 m_vOff;

    private:
        unsigned int m_StateFlags;
        int m_segmentsThatCanBeBuilt;
        int m_affectedWalls;
        int m_selectionLength;
        WallStyle m_style;
        InteractorModule::WallData m_fenceData;
        InteractorModule::WallManipulator::WallManipulatorParams m_params;
        bool m_IsDrawingEnabled;
        CWallArray* m_pWallArray;
        InteractorModule::UndoRedoCommand m_UndoRedoCommand;
        HelpDialog m_HelpDialog;
    };
} // namespace InteractorModule

#endif
