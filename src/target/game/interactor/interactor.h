#ifndef TARGET_GAME_INTERACTOR_INTERACTOR_H
#define TARGET_GAME_INTERACTOR_INTERACTOR_H

#include "common/base/core/e_vec2.h"
#include "common/base/core/e_vec4.h"
#include "target/game/interactor/interactormanager_enums.h"
#include "target/game/ui/core/uisupport.h"
#include "common/base/core/e_vec3.h"
#include "target/game/interactor/interactorinputmanager.h"
#include "common/engine/utility/e_ctrl.h"
#include "target/game/interactor/interactorutils.h"
#include "common/engine/utility/interestfade.h"
#include "target/game/simulator/core/tiles.h"

class EBound3;
class EController;
class EIObjectMan;
class ESimsCam;
class EVec2;
class EVec3;
class Interaction;
namespace InteractorModule
{
    class BluePrintGrid;
}
namespace InteractorModule
{
    class CursorMovementTracker;
}
namespace InteractorModule
{
    class GridInteractorResponseHandler
    {
    public:
        virtual void OnSelectionChanged(int row, int column) = 0;
    };
} // namespace InteractorModule
namespace InteractorModule
{
    struct InteractorInfo;
}
namespace InteractorModule
{
    class InteractorVisualizer;
}
class cXObject;

static const float kMaxInteractorTime = 1000.0f;
static const float kSimPickHalfSize = 0.5f;
static const float kCursorBoundHeight = 10.0f;
static const float kMaxGravityWellDist2 = 3.4e38f;

#if defined(EA_PLATFORM_REVOLUTION)
namespace InteractorModule
{
    class WiiMoteToMenuInteractor
    {
    public:
        bool UsingValidBoundingBox()
        { return m_vBoundingBox.x != m_vBoundingBox.z && m_vBoundingBox.y != m_vBoundingBox.w; }
        bool InBoundingBox(EVec2 v)
        {
            return v.x >= m_vBoundingBox.x && v.x <= m_vBoundingBox.z && v.y >= m_vBoundingBox.y &&
                   v.y <= m_vBoundingBox.w;
        }
        void SetBoundingBox(float a, float b, float c, float d)
        {
            m_vBoundingBox.x = a;
            m_vBoundingBox.y = b;
            m_vBoundingBox.z = c;
            m_vBoundingBox.w = d;
        }
        WiiMoteToMenuInteractor();
        bool CheckForNunchukDpadEmulation(EController* pCtrl,
                                          unsigned int menuItemCount,
                                          unsigned int* outNewSelectedItem,
                                          bool bReverseOrder);
        bool IsCursorInBoundingBox(EController* pCtrl);
        bool IsCursorInScrollBar(EController* pCtrl, float scrollWidth, float barFraction, bool& bUp);
        void SetBoundingBox_Int(InteractorModule::CursorMovementTracker* pTracker, int x1, int y1, int x2, int y2);
        bool CheckForWiiMoteDpadEmulation(EController* pCtrl,
                                          unsigned int menuItemCount,
                                          unsigned int* outNewSelectedItem,
                                          bool bReverseOrder,
                                          bool bAllowUnselected);
        bool DoWiiMoteDpadEmulation(EController* pCtrl,
                                    unsigned int menuItemCount,
                                    unsigned int currentSelectedItem,
                                    unsigned int controllerNum);
        void ResetBoundingBox()
        {
            m_vBoundingBox.x = 0.0f;
            m_vBoundingBox.y = 0.0f;
            m_vBoundingBox.z = 0.0f;
            m_vBoundingBox.w = 0.0f;
        }

        void SetSelectedItem(unsigned int i) { m_nWiiMoteMenuSelect = i; }

        static float m_TopCursorLimit;
        static float m_BottomCursorLimit;

    private:
        unsigned int m_nWiiMoteMenuSelect;
        EVec4 m_vBoundingBox;
    };
} // namespace InteractorModule
#endif

namespace InteractorModule
{
    class CursorMovementTracker
    {
    public:
        CursorMovementTracker(int left, int right, int top, int bottom);
        void SetEdgeFuzziness(int fuzzyEdgeWidth);
        void SetCursor(int xpos, int ypos);
        void Reset();
        float GetTotalBorderInfluence(int xpos, int ypos, EVec2* outVec);
        float GetEdgeInfluence(int fuzzyStart, int edge, int pos);
        void UpdateCursorPositionFromJoystick();
        void UpdateCurrentFuzzyEdgeInfluence(int screen_dx, int screen_dy);
        void UpdateCursorPositionFromControllerCursor();
        bool UseControllerCursorPosInsteadOfJoystick();
        void UpdateCursorAlpha();
        void Update(const EVec2& stickInput,
                    EVec2& clearOutput,
                    EVec2& edgeOutput,
                    bool forceEdge,
                    const EVec2& controllerCursorPosition);
        void SetCutoffs(int left, int right, int top, int bottom)
        {
            m_ScreenLeftCursorCutoff = left;
            m_ScreenRightCursorCutoff = right;
            m_ScreenTopCursorCutoff = top;
            m_ScreenBottomCursorCutoff = bottom;
        }

        void GetCutoffs(int& left, int& right, int& top, int& bottom)
        {
            left = m_ScreenLeftCursorCutoff;
            right = m_ScreenRightCursorCutoff;
            top = m_ScreenTopCursorCutoff;
            bottom = m_ScreenBottomCursorCutoff;
        }

    private:
        float m_MaxCursorSpeed;
        float m_CurrentFuzzyEdgeInfluence;
        float m_CurrentCursorSpeed;
        int m_FuzzyEdgeWidth;
        int m_ScreenLeftCursorCutoff;
        int m_ScreenRightCursorCutoff;
        int m_ScreenTopCursorCutoff;
        int m_ScreenBottomCursorCutoff;
#if defined(EA_PLATFORM_REVOLUTION)
        int m_MiddleScreenWidth;
        int m_MiddleScreenHeight;
#endif
        int m_CurrentPixelX;
        int m_CurrentPixelY;
        bool m_ForcingEdge;
        EVec2 m_StickInput;
#if defined(EA_PLATFORM_REVOLUTION)
        EVec2 m_ControllerCursorPosition;
        EVec2 m_LastControllerCursorPosition;
        int m_ControllerCursorSameSpotCount;
#endif
    };
} // namespace InteractorModule

#if defined(EA_PLATFORM_REVOLUTION)
namespace InteractorModule
{
    class WiiMoteToGridInteractor
    {
    public:
        class MenuItemPosition;
        class MenuItemPosition
        {
        public:
            static const int kNumKeyData = 6;

        public:
            MenuItemPosition();
            ~MenuItemPosition();

            union
            {
                int keyData[kNumKeyData];
                struct
                {
                    int x;
                    int y;
                    int row;
                    int column;
                    int width;
                    int height;
                };
            };

            bool bValid;
        };

        void SetMaxItems(int max);
        WiiMoteToGridInteractor(int maxItems,
                                char* selectFunction,
                                InteractorModule::GridInteractorResponseHandler* handler,
                                char* deselectAllFunction);
        ~WiiMoteToGridInteractor();
        void ValidateRow(int row, bool bValid);
        void FindKeyByCursorIntersection(EVec2& cursor);
        void AddKey(const char* keyData);
        void SetXOffset(int v) { m_xOffset = v; }
        void SetYOffset(int v) { m_yOffset = v; }
        void SetSizeX(int v) { m_SizeX = v; }
        void SetSizeY(int v) { m_SizeY = v; }
        void SetSelectFunction(char* name) { m_AptFunctionName_Select = name; }

        void ResetSelectedRowCol()
        {
            m_selectedRow = 0;
            m_selectedColumn = 0;
        }

        InteractorModule::WiiMoteToGridInteractor::MenuItemPosition* m_KeyPositions;
        int m_keyAddIndex;
        int m_selectedRow;
        int m_selectedColumn;
        int m_xOffset;
        int m_yOffset;
        int m_SizeX;
        int m_SizeY;

    private:
        int m_MAX_NUM_ITEMS;
        char* m_AptFunctionName_Select;
        InteractorModule::GridInteractorResponseHandler* m_ResponseHandler;
        char* m_AptFunctionName_DeSelectAll;
    };
} // namespace InteractorModule
#endif

namespace InteractorModule
{
    static const float kStickOneTile = 20.0f;

#if defined(EA_PLATFORM_REVOLUTION)
    static const bool kHasControllerCursor = true;
#else
    static const bool kHasControllerCursor = false;
#endif

    class Interactor
    {
    public:
        static const int kNumSticks = 2;
        static const int kSimSwitcherPressFrames = 30;
        static const int kSimSwitcherRepeatFrames = 10;

        enum StickIndex
        {
            kMoveStick = E_STICK_LEFT,
            kCameraStick = E_STICK_RIGHT
        };

        enum ClientNotificationState
        {
            CNS_OPERATION_STATE_INVALID = -1,
            CNS_OPERATION_STATE_SUCCESS = 0,
            CNS_OPERATION_STATE_CANCEL = 1,
            CNS_OPERATION_STATE_GRAB_REMOVE_FROM_WORLD = 2,
            CNS_OPERATION_STATE_GRAB_PICKUP = 3,
            CNS_SESSION_CANCEL = 4,
            CNS_SESSION_SWAP_TOOLS = 5,
            CNS_EVENT_AVAILABLE_BUILD_ITEM_COUNT_CHANGED = 6,
            CNS_SHOW_CATALOG = 7,
            CNS_EXIT_TOOL = 8,
            CNS_EVENT_EYEDROPPER_ACTIVATED = 9,
            CNS_EVENT_UNDO = 10,

            CNS_OPERATION_STATE_COUNT
        };

    public:
        struct CallbackData;
        struct InteractorParams;
        struct OverlapData;
        struct CallbackData
        {
            virtual ~CallbackData() {}

            InteractorModule::Interactor::ClientNotificationState state;
            unsigned int uiUserData;
        };
        struct InteractorParams
        {
            virtual ~InteractorParams() {}

            InteractorModule::InteractorType type;
            int iPlayerID;
            int uiCallbackUserData;
            void (*fnNotificationCallBack)(InteractorModule::Interactor::CallbackData*);
        };
        struct OverlapData
        {
            OverlapData(const EBound3* p0, const cXObject* p1)
            {
                m_pBound = p0;
                m_pObject = p1;
            }

            const EBound3* m_pBound;
            const cXObject* m_pObject;
        };

        static void NotifyClient(InteractorModule::Interactor::ClientNotificationState s,
                                 InteractorModule::Interactor::CallbackData& d,
                                 const InteractorModule::Interactor::InteractorParams& p)
        {
            d.state = s;
            d.uiUserData = p.uiCallbackUserData;
            p.fnNotificationCallBack(&d);
        }
        virtual ~Interactor() {}
        virtual void OnCreate() = 0;
        virtual void OnDestroy() = 0;
        virtual void OnStart(const InteractorModule::Interactor::InteractorParams*) = 0;
        virtual void OnStop() = 0;
        virtual void Update(float) = 0;
        virtual void AttachCamera(ESimsCam* camera);
        virtual ESimsCam* GetAttachedCamera();
        virtual void GetInteractorInfo(InteractorModule::InteractorInfo& info);
        virtual void SetExtents(const EVec2& extents);
        virtual void UpdateObjectHighlights(EIObjectMan* pObjMan);
        virtual void OnCommandPressed(InteractorModule::InteractorInputManager::InteractorCommand, float) {}
        virtual void OnCommandReleased(InteractorModule::InteractorInputManager::InteractorCommand cmd);
        virtual void OnCommandUpdate(InteractorModule::InteractorInputManager::InteractorCommand cmd, float value);
        virtual void OnCommandRepeated(InteractorModule::InteractorInputManager::InteractorCommand, float) {}
        virtual void ResetInputState();
        virtual void ResetIdleTime() { m_idleTime = 0.0f; }
        virtual float GetSelectionRadius();
        virtual void UpdateOverlapIntersection(InteractorModule::Interactor::OverlapData*) {}
        virtual void ExecuteObjectActionMenu(cXObject*) {}
        virtual void StopInObjectMenu() {}
        virtual bool ChooseAction(Interaction*) { return false; }
        virtual void PreDraw(InteractorModule::InteractorVisualizer&) = 0;
        virtual void Draw(InteractorModule::InteractorVisualizer&) = 0;
        virtual void SnapToPos(const EVec3& pos);
        void AddIdleTime(float t) { m_idleTime += t; }
        InteractorModule::BluePrintGrid* GetBluePrintGrid() { return s_pBPG; }
        Interactor();
        EVec3& GetPos();
        EVec3& GetSnappedPos();
        bool EitherStickCentered() const;
        bool HasMoved() const;
        int GetPlayerId() const;
        void SetDrawState(int drawState);
        int GetDrawState() const;
        void SetBaseCursorState(CURTarget::CursorState baseCursorState);
        void SetBaseCursorStateAndHighlight(CURTarget::CursorState state, bool highlight);
        static bool BlockInteractorUpdate();

        static InteractorModule::BluePrintGrid* s_pBPG;

    protected:
        int m_playerId;
        ESimsCam* m_pCamera;
        EVec3 m_pos;
        EVec3 m_lastPos;
        EVec3 m_snapPos;
        bool m_bSnapTo;
        bool m_bAction;
        EVec2 m_StickInputValueRead[kNumSticks];
#if defined(EA_PLATFORM_REVOLUTION)
        EVec2 m_ControllerCursorPosition;
#endif
        bool m_bStickCentered[kNumSticks];
        int m_DrawState;
        EVec2 m_extents;
        float m_idleTime;
        PyramidFade::InterestFadeType m_interestFade;
        CURTarget::CursorState m_BaseCursorState;
        int m_CURRefID;
    };
} // namespace InteractorModule

namespace InteractorModule
{
    enum UndoRedoCommandID
    {
        kUndoRedoNone = 0,
        kUndoRedoMoveObject = 100,
        kUndoRedoDeleteObject = 101,
        kUndoRedoCreateObject = 102,
        kUndoRedoSellObject = 103,
        kUndoRedoBuyObject = 104,
        kUndoRedoPlaceInventoryObject = 105,
        kUndoRedoStoreObject = 106,
        kUndoRedoRemoveFloor = 200,
        kUndoRedoPaintFloor = 201,
        kUndoRedoRemoveWall = 300,
        kUndoRedoBuildWall = 301,
        kUndoRedoRemoveWallpaper = 400,
        kUndoRedoPaintWallpaper = 401
    };

    struct UndoRedoCommand
    {
        UndoRedoCommand();
        void Erase();

        int m_CommandID;
        int m_ObjectGUID;
        signed short m_ObjectID;
        signed short m_ObjectDir;
        FTilePt m_ObjectPos;
        int m_Price;
    };
} // namespace InteractorModule

#endif
