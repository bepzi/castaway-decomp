#ifndef TARGET_GAME_INTERACTOR_WALLPAINTER_H
#define TARGET_GAME_INTERACTOR_WALLPAINTER_H

#include "target/game/interactor/interactor.h"
#include "target/game/interactor/interactortypes.h"
#include <limits.h>
#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "target/game/interactor/wallpainter_enums.h"
#include "common/base/core/e_vec3.h"
#include "target/game/interactor/interactorinputmanager.h"
#include "target/game/interactor/raymanipulator.h"

class EVec2;
class EVec3;
namespace InteractorModule
{
    class InteractorVisualizer;
}
struct WallTile;

struct WallPaperData
{
    const WallTile* wallTile;
    int id;
};

namespace InteractorModule
{
    class WallPainter : public InteractorModule::RayManipulator
    {
    public:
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
            kStateFlagStickMoving = 1 << 8,
            kStateFlagStickMoveStarted = 1 << 9,
            kStateFlagSaveHoldPos = 1 << 10,
            kStateFlagRestoreHoldPos = 1 << 11,
            kStateFlagHoldPosSaved = 1 << 12,
            kStateFlagSwapRequested = 1 << 13,
        };

        static const int UNLIMITED_STOCK = INT_MAX;
        static const float m_paperToolHeight;
        static const float m_wallHeight;

    public:
        struct WallPainterParams;
        struct CallbackData;
        struct CallbackData : public InteractorModule::Interactor::CallbackData
        {
            unsigned int m_itemID;
            bool m_IsArmed;
            int m_numChangeInNumSegments;
            eastl::vector<InteractorModule::PatternSellCount, eastl::allocator> m_returnedSellList;
            WallPaperData* m_pWallPaperData;
        };
        struct WallPainterParams : public InteractorModule::Interactor::InteractorParams
        {
            WallPainterParams();

            bool m_inRemoveMode;
            WallPaperData m_paperData;
            int m_segmentsThatCanBeBuilt;
        };

        virtual ~WallPainter();
        virtual void OnCreate();
        virtual void OnDestroy();
        virtual void OnStart(const InteractorModule::Interactor::InteractorParams* pParams);
        virtual void OnStop();
        virtual void Update(float delta);
        virtual void OnCommandPressed(InteractorModule::InteractorInputManager::InteractorCommand cmd, float value);
        virtual void OnCommandReleased(InteractorModule::InteractorInputManager::InteractorCommand cmd);
        virtual void OnCommandUpdate(InteractorModule::InteractorInputManager::InteractorCommand cmd, float value);
        virtual void PreDraw(InteractorModule::InteractorVisualizer& visualizer);
        virtual void Draw(InteractorModule::InteractorVisualizer& visualizer);
        bool IsAnchored() const { return (m_StateFlags & kStateFlagAnchored) ? true : false; }
        bool IsValidWallSegment() const { return (m_StateFlags & kStateFlagValidWallSegment) ? true : false; }
        bool IsRoomPreview() const { return (m_StateFlags & kStateFlagRoomPreview) ? true : false; }
        bool IsSellMode() const { return (m_StateFlags & kStateFlagSellMode) ? true : false; }
        float GetCursorRotationAdjustment() const { return m_cursorRotationAdjustment; }
        void SetAnchorPoint(EVec3& v) { m_anchorPoint = v; }
        void SetAnchorPointDrawPos(EVec3& v) { m_anchorPointDrawPos = v; }
        WallPainter();
        void CommitTransaction(InteractorModule::Interactor::ClientNotificationState stateMessage);
        void HandleFinalizeRequest();
        void HandleSwapRequest();
        void HandleExitRequest();
        void AdjustCursorPosition();
        void ValidateWallSegment();
        void UpdateStickState();
        void CountWallsInRoomSelection();
        bool FinalizePaperForRoom();
        bool FinalizePaperForLine();
        bool FinalizeSellPaperForLine();
        bool SubmitPaperLine(const EVec2& v0, const EVec2& v1, WallPattern pattern, int whichSide);
        int GetShaderID();
        void SendBuildItemCountChangeEvent(int segementsLeft);
        bool GetIsAnchorDrawingOn() const;
        EVec3& GetAnchorPos();
        EVec3& GetAnchorDrawPos();
        float GetPaperToolHeight() const;
        float GetWallHeight() const;
        void SaveInHoldPos(const EVec3& v);
        void RestoreFromHoldPos(EVec3& vToRestore);
        int calc_paper_price(const eastl::vector<InteractorModule::PatternSellCount, eastl::allocator>&) const;
        bool OnUndoButton();
        static int CalculateAvailableItemCount(int priceperitem);

    private:
        EVec3 m_anchorPoint;
        EVec3 m_anchorPointDrawPos;
        EVec3 m_holdPos;
        float m_cursorRotationAdjustment;
        unsigned int m_StateFlags;
        const WallTile* m_paperTileType;
        int m_segmentsThatRemainToBeBuilt;
        int m_affectedWalls;
        eastl::vector<InteractorModule::PatternSellCount, eastl::allocator> m_patternSellList;
        InteractorModule::WallPainter::WallPainterParams m_params;
        bool m_IsAnchorDrawingOn;
        bool m_IsValidAnchorPoint;
        InteractorModule::UndoRedoCommand m_UndoRedoCommand;
    };
} // namespace InteractorModule

#endif
