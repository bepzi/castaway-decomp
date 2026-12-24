#pragma once

#include "common/engine/graphics/e_lights.h"
#include "common/base/core/e_vec3.h"
#include "target/game/interactor/interactorresourceset.h"
#include "target/game/eorhouse.h"

class ESimsCam;
class WallPostInstance;
class EHouse;
struct ELevelDrawData;
class EMat4;
class EOrderTableData;
class ERC;
class ERShader;
class EVec2;
class EVec3;
namespace InteractorModule
{
    class DirectInteractor;
}
namespace InteractorModule
{
    class FloorPainter;
}
namespace InteractorModule
{
    class Interactor;
}
namespace InteractorModule
{
    class InteractorResourceSet;
}
namespace InteractorModule
{
    class ObjectManipulator;
}
namespace InteractorModule
{
    class PlacementObject;
}
namespace InteractorModule
{
    class RayInteractor;
}
namespace InteractorModule
{
    class SimInteractor;
}
namespace InteractorModule
{
    class SocialModeInteractor;
}
namespace InteractorModule
{
    class WallManipulator;
}
namespace InteractorModule
{
    class WallPainter;
}

namespace InteractorModule
{
    class InteractorVisualizer
    {
    public:
        static const int kNumDefaultDrawOrderTables = 2;

        static const int kNormalOne = 0x7f;
#if defined(EA_PLATFORM_PS2)
        static const int kNormalW = 0x80;
#else
        static const int kNormalW = 0xff;
#endif

    public:
        InteractorVisualizer();
        ~InteractorVisualizer();
        void Initialize();
        void Shutdown();
        bool CreateResources(InteractorModule::FloorPainter& interactor);
        bool DestroyResources(InteractorModule::FloorPainter& interactor);
        void PreDraw(InteractorModule::FloorPainter& interactor);
        void Draw(InteractorModule::FloorPainter& interactor);
        void DrawFloorRectPreview(ERC* rc, const EVec3& v0, const EVec3& v3);
        void DrawFloorRoomPreview(ERC* prc, const EVec3& pos);
        bool CreateResources(InteractorModule::WallPainter& interactor);
        bool DestroyResources(InteractorModule::WallPainter& interactor);
        void PreDraw(InteractorModule::WallPainter& interactor);
        void Draw(InteractorModule::WallPainter& interactor);
        void DrawWallpaperRoomPreview(InteractorModule::WallPainter& interactor);
        int DrawWallpaperPreviewOnAffectedWalls(InteractorModule::WallPainter& interactor);
        bool CreateResources(InteractorModule::WallManipulator& interactor);
        int DrawWallpaperRectPreview(ERShader* pShader, const EVec2& v0, const EVec2& v1, float wallH);
        bool DestroyResources(InteractorModule::WallManipulator& interactor);
        void PreDraw(InteractorModule::WallManipulator& interactor);
        void Draw(InteractorModule::WallManipulator& interactor);
        void DrawWallRectPreview(InteractorModule::WallManipulator& interactor);
        void DrawVerticalRect(ERShader* pShader,
                              const EVec2& v0,
                              const EVec2& v1,
                              float height,
                              int texGenMode,
                              float rep);
        void DrawRoomPreview(InteractorModule::WallManipulator& interactor);
        int DrawPreviewOnAffectedWalls(InteractorModule::WallManipulator& interactor, EVec3 vStart, EVec3 vEnd);
        bool CreateResources(InteractorModule::ObjectManipulator& interactor);
        bool DestroyResources(InteractorModule::ObjectManipulator& interactor);
        void PreDraw(InteractorModule::ObjectManipulator& interactor);
        void DrawBPVisuals(ERC* rc, InteractorModule::Interactor& interactor);
        void DrawBPWallCaps(ERC*, InteractorModule::Interactor& interactor);
        void DrawWallCapQuad(ERShader* pShader, EVec2& v0, EVec2& v1, EVec2& n, float height);
        void DrawBPGrid(ERC* rc, InteractorModule::Interactor& interactor);
        void Draw(InteractorModule::ObjectManipulator& interactor);
        bool CreateResources(InteractorModule::SimInteractor& interactor);
        bool DestroyResources(InteractorModule::SimInteractor& interactor);
        void PreDraw(InteractorModule::SimInteractor& interactor);
        void Draw(InteractorModule::SimInteractor& interactor);
        bool CreateResources(InteractorModule::RayInteractor& interactor);
        bool DestroyResources(InteractorModule::RayInteractor& interactor);
        void PreDraw(InteractorModule::RayInteractor& interactor);
        void Draw(InteractorModule::RayInteractor&);
        bool CreateResources(InteractorModule::DirectInteractor&);
        bool DestroyResources(InteractorModule::DirectInteractor&);
        void PreDraw(InteractorModule::DirectInteractor& interactor);
        void Draw(InteractorModule::DirectInteractor&);
        bool CreateResources(InteractorModule::SocialModeInteractor&);
        bool DestroyResources(InteractorModule::SocialModeInteractor&);
        void PreDraw(InteractorModule::SocialModeInteractor& interactor);
        void Draw(InteractorModule::SocialModeInteractor&);
        static void InteractorOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* otd);
        void SetupDrawCallback(EHouse*, int playerId);
        void Draw(ERC* prc, int playerId);
        void DrawResource(InteractorModule::Interactor& interactor, int modelId, const EVec3& color, const EVec3& pos);
        bool SelectShader(InteractorModule::Interactor& interactor, int shaderId);
        void Draw(InteractorModule::PlacementObject& placementObject, EVec3& pos);
        void DrawResource(InteractorModule::Interactor& interactor, int modelId, const EVec3& color, EMat4* pOrientMat);
        InteractorModule::InteractorResourceSet* CreateResourceSet(InteractorModule::Interactor& interactor);
        bool AddOrderTableData(InteractorModule::Interactor& interactor, const EOrderTableData& data);
        bool DestroyResourceSet(InteractorModule::Interactor& interactor);
        InteractorModule::InteractorResourceSet* GetInteractorResourceSet(InteractorModule::Interactor* pInteractor);
        void SetDefaultLights();

        static float s_gridDrawOffset[kLotCount - 1];

    private:
        friend class BluePrintGrid;
        friend class ::ESimsCam;
        friend class ::WallPostInstance;

        EOrderTableData* m_pDefaultDrawOrderTableData[kNumDefaultDrawOrderTables];
        simstd::compact_map<InteractorModule::Interactor*,
                            InteractorModule::InteractorResourceSet,
                            eastl::less<InteractorModule::Interactor*>,
                            eastl::allocator>
            m_InteractorResourcesMap;
        ELights m_Lights;

        static ERC* s_pERC;
    };
} // namespace InteractorModule
