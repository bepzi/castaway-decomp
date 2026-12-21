#include "target/game/interactor/floorpainter.h"
#include "common/base/core/e_debug.h"
#include "common/engine/core/e_ordertabledata.h"
#include "target/game/interactor/wallpainter.h"
#include "common/engine/resource/e_rshader.h"
#include "common/engine/graphics/e_shader.h"
#include "target/game/interactor/wallmanipulator.h"
#include "target/game/simulator/core/wallstyles.h"
#include "target/game/interactor/siminteractor.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "common/engine/resource/e_rmodel.h"
#include <EASTL/memory.h>
#include <EASTL/internal/generic_iterator.h>

#include "common/engine/graphics/e_lights.h"
#include "target/game/interactor/interactorvisualizer.h"
#include "floortile.h"
#include "common/engine/graphics/egevert.h"
#include "blueprintgrid.h"
#include "rayinteractor.h"
#include "directinteractor.h"
#include "interactormanager.h"
#include "objectmanipulator.h"
#include "socialmodeinteractor.h"
#include "common/base/e_standard_macros.h"
#include "target/game/assets/models.h"
#include "target/game/assets/shaders.h"

float InteractorModule::InteractorVisualizer::s_gridDrawOffset[kLotCount - 1] = {
    0.306f, 0.0f,   0.378f, 0.388f, 0.88f,  1.42f,  0.47f,  -0.42f,  0.692f, 0.195f, 9.072f, 6.892f, 1.0f,  0.489f,
    0.771f, 0.974f, 0.55f,  0.214f, 0.385f, 1.265f, 6.885f, 12.608f, 0.541f, 7.952f, 1.644f, 0.807f, 9.466f
};
ERC* InteractorModule::InteractorVisualizer::s_pERC;

InteractorModule::InteractorVisualizer::InteractorVisualizer()
{
    m_pDefaultDrawOrderTableData[1] = NULL;
    m_pDefaultDrawOrderTableData[0] = NULL;
}

InteractorModule::InteractorVisualizer::~InteractorVisualizer() {}

void InteractorModule::InteractorVisualizer::Initialize()
{
    for (int i = 0; i < kNumDefaultDrawOrderTables; i++)
    {
        if (m_pDefaultDrawOrderTableData[i] == NULL)
        {
            m_pDefaultDrawOrderTableData[i] = new EOrderTableData;
        }
        m_pDefaultDrawOrderTableData[i]->pmOrient = NULL;
        m_pDefaultDrawOrderTableData[i]->pLights = NULL;
        m_pDefaultDrawOrderTableData[i]->pInstance = NULL;
        m_pDefaultDrawOrderTableData[i]->callbackParam1 = 0;
        m_pDefaultDrawOrderTableData[i]->callbackParam2 = 0;
        m_pDefaultDrawOrderTableData[i]->pvPos = NULL;
        m_pDefaultDrawOrderTableData[i]->pfnCallback = InteractorOrderTableCallback;
    }
}

void InteractorModule::InteractorVisualizer::Shutdown()
{
    SAFE_DELETE(m_pDefaultDrawOrderTableData[0]);
    SAFE_DELETE(m_pDefaultDrawOrderTableData[1]);
}

bool InteractorModule::InteractorVisualizer::CreateResources(InteractorModule::FloorPainter& interactor)
{
    InteractorResourceSet* pResourceSet = CreateResourceSet(interactor);
    if (!pResourceSet)
    {
        return false;
    }
    pResourceSet->AddModel(kModel_cursor_floorpainter_base_anchored);
    pResourceSet->AddModel(kModel_cursor_floorpainter_pointer_anchored);
    pResourceSet->AddShader(kShader_sims_floor_sell);
    pResourceSet->AddShader(kShader_sims_floor_grid);
    pResourceSet->AddShader(kShader_blueprintmode_wall);
    pResourceSet->AddShader(kShader_blueprintmode_door);
    pResourceSet->AddShader(kShader_blueprintmode_window);
    pResourceSet->AddShader(kShader_blueprintmode_door_sweep);
    EOrderTableData tableData;
    tableData.SetDefaults();
    tableData.sortMode = E_SHADER_SORT_UNKNOWN12;
    tableData.pfnCallback = InteractorOrderTableCallback;
    tableData.callbackParam1 = interactor.GetPlayerId();
    static EVec3 previewPos(-1000.0f);
    tableData.callbackParam2 = 1;
    tableData.pvPos = &previewPos;
    pResourceSet->AddOrderTableData(tableData);
    return true;
}

bool InteractorModule::InteractorVisualizer::DestroyResources(InteractorModule::FloorPainter& interactor)
{ return DestroyResourceSet(interactor); }

void InteractorModule::InteractorVisualizer::PreDraw(InteractorModule::FloorPainter& interactor)
{
    InteractorResourceSet* pResourceSet = GetInteractorResourceSet(&interactor);
    if (pResourceSet)
    {
        EOrderTableData* pTableData = pResourceSet->GetOrderTableData(0);
        if (pTableData)
        {
            pTableData->callbackParam1 = interactor.GetPlayerId();
            _globals._pCurHouse->InsertHouseObject(pTableData);
        }
    }
}

void InteractorModule::InteractorVisualizer::Draw(InteractorModule::FloorPainter& interactor)
{
    if (interactor.GetDrawState())
    {
        if (interactor.GetIsBlueprintModeEnabled())
        {
            DrawBPVisuals(s_pERC, interactor);
        }
        const EVec3& snappedPos = interactor.GetSnappedPos();
        const EVec3& anchorPos = interactor.GetAnchorPos();
        EMat4 cursorMat;
        cursorMat.Translate(snappedPos.x, snappedPos.y, 0.0f);
        if (!interactor.IsInAnchorState())
        {
            EVec3& playerColor = _gd.GetPlayer()->GetInteractorColor();
            if (interactor.GetIsAnchorDrawingOn())
            {
                DrawResource(interactor, kModel_cursor_floorpainter_base_anchored, playerColor, &cursorMat);
                DrawResource(interactor, kModel_cursor_floorpainter_pointer_anchored, playerColor, &cursorMat);
            }
            if (interactor.IsInFillState())
            {
                m_Lights.numDir = 0;
                m_Lights.numPoint = 0;
                m_Lights.amb.vColor = interactor.IsInInvalidState() ? InteractorModule::red : InteractorModule::white;
                s_pERC->Lights(&m_Lights);
                FloorData floorData = interactor.GetSelectedFloorData();
                if (SelectShader(interactor,
                                 interactor.IsInPlaceMode() ? floorData.floorTile->shaderID : kShader_sims_floor_sell))
                {
                    s_pERC->EnableGeometryModes(E_GEOMETRY_LIGHTING);
                    DrawFloorRoomPreview(s_pERC, interactor.GetSnappedPos());
                }
            }
        }
        else if (interactor.IsInAnchorState())
        {
            float angleToRotateTo = 0.0f;
            EVec3 offset(0.125f, 0.125f, 0.1f);
            EMat4 anchorMat;
            anchorMat.Id();
            EMat4 snappedMat;
            snappedMat.Id();
            EVec3 pointerCenter;
            EVec3 anchorCenter;
            SnapPositionToTile(snappedPos, pointerCenter, IM_SNAP_CENTER);
            SnapPositionToTile(anchorPos, anchorCenter, IM_SNAP_CENTER);
            EVec3 dir = pointerCenter - anchorCenter;
            dir.Normalize();
            if (dir.x != 0.0f || dir.y != 0.0f)
            {
                if (dir.x >= 0.0f && dir.y > 0.0f)
                {
                    anchorMat.Translate(anchorPos.x - offset.x, anchorPos.y - offset.y, offset.z);
                    snappedMat.Translate(snappedPos.x + offset.x, snappedPos.y + offset.y, offset.z);
                }
                else if (dir.x < 0.0f && dir.y >= 0.0f)
                {
                    anchorMat.Translate(anchorPos.x + offset.x, anchorPos.y - offset.y, offset.z);
                    snappedMat.Translate(snappedPos.x - offset.x, snappedPos.y + offset.y, offset.z);
                    angleToRotateTo = HALF_PI;
                }
                else if (dir.x <= 0.0f && dir.y < 0.0f)
                {
                    anchorMat.Translate(anchorPos.x + offset.x, anchorPos.y + offset.y, offset.z);
                    snappedMat.Translate(snappedPos.x - offset.x, snappedPos.y - offset.y, offset.z);
                    angleToRotateTo = PI;
                }
                else if (dir.x > 0.0f && dir.y <= 0.0f)
                {
                    anchorMat.Translate(anchorPos.x - offset.x, anchorPos.y + offset.y, offset.z);
                    snappedMat.Translate(snappedPos.x + offset.x, snappedPos.y - offset.y, offset.z);
                    angleToRotateTo = 3.0f * PI / 2.0f;
                }
            }
            else
            {
                anchorMat.Translate(anchorPos.x - offset.x, anchorPos.y - offset.y, offset.z);
                snappedMat.Translate(snappedPos.x + offset.x, snappedPos.y + offset.y, offset.z);
            }
            if (angleToRotateTo != 0.0f)
            {
                anchorMat.PreRotateZ(angleToRotateTo);
                snappedMat.PreRotateZ(angleToRotateTo);
            }
            EVec3& playerColor = _gd.GetPlayer()->GetInteractorColor();
            DrawResource(interactor, kModel_cursor_floorpainter_base_anchored, playerColor, &anchorMat);
            DrawResource(interactor, kModel_cursor_floorpainter_pointer_anchored, InteractorModule::green, &snappedMat);
            m_Lights.numDir = 0;
            m_Lights.numPoint = 0;
            m_Lights.amb.vColor = interactor.IsInInvalidState() ? InteractorModule::red : InteractorModule::white;
            s_pERC->Lights(&m_Lights);
            if (interactor.IsInBuildState())
            {
                FloorData floorData = interactor.GetSelectedFloorData();
                if (!SelectShader(interactor, floorData.floorTile->shaderID))
                {
                    return;
                }
            }
            else if (interactor.IsInRemoveState())
            {
                if (!SelectShader(interactor, kShader_sims_floor_sell))
                {
                    return;
                }
            }
            DrawFloorRectPreview(s_pERC, interactor.GetAnchorPos(), interactor.GetSnappedPos());
        }
        else
        {
            E_ASSERT(interactor.IsInFreeState());
        }
    }
}

void InteractorModule::InteractorVisualizer::DrawFloorRectPreview(ERC* rc, const EVec3& v0, const EVec3& v3)
{
    float h;
    const EVec2& voff = _globals._pCurHouse->GetHouseOff();
    int x0 = v0.x - voff.x;
    int y0 = v0.y - voff.y;
    int x1 = v3.x;
    int y1 = v3.y;
    float l = (x1 < x0 ? x1 : x0) - 0.5f;
    float r = 0.5f + (x1 > x0 ? x1 : x0);
    float t = (y1 < y0 ? y1 : y0) - 0.5f;
    float b = 0.5f + (y1 > y0 ? y1 : y0);
    l += voff[0];
    r += voff[0];
    b += voff[1];
    t += voff[1];
    rc->ModelMatrixId();
    float w = r - l;
    w = w > 1.0f ? w : 1.0f;
    h = b - t;
    h = h > 1.0f ? h : 1.0f;
    EGEVert v[4];
    v[0].color[0] = 0x80;
    v[0].color[1] = 0x80;
    v[0].color[2] = 0x80;
    v[0].color[3] = 0x80;
    v[0].normal[0] = 0;
    v[0].normal[1] = 0;
    v[0].normal[2] = 0x7f;
    v[0].normal[3] = 0xff;
    v[0].tc = EVec2(w, 0.0f);
    v[0].vModel.Set(r, t, 0.05f, 1.0f);
    v[1] = v[0];
    v[1].tc = EVec2(0.0f, 0.0f);
    v[1].vModel.Set(l, t, 0.05f, 1.0f);
    v[2] = v[0];
    v[2].tc = EVec2(w, h);
    v[2].vModel.Set(r, b, 0.05f, 1.0f);
    v[3] = v[0];
    v[3].tc = EVec2(0.0f, h);
    v[3].vModel.Set(l, b, 0.05f, 1.0f);
    rc->TriStrip(v, 4);
}

void InteractorModule::InteractorVisualizer::DrawFloorRoomPreview(ERC* prc, const EVec3& pos)
{
    int x = pos.y;
    int y = pos.x;
    CTilePt ctpt(x, y, 1);
    unsigned short roomID = GetFixedWorld()->GetRoom(ctpt);
    RoomManager* pRoomman = GetRoomManager();
    if (roomID == Room::kInvalidRoomID)
    {
        Room* r1;
        Room* r2;
        Room::Sides s1;
        Room::Sides s2;
        GetRoomManager()->ResolveDiagonal(ctpt, &r1, &r2, &s1, &s2);
        roomID = r1->GetRoomID();
    }
    Room* room = pRoomman ? pRoomman->GetRoom(roomID) : NULL;
    if (room && roomID)
    {
        const eastl::vector<CTilePt, eastl::allocator>& tiles = room->GetTileList();
        const CTilePt* it = tiles.begin();
        if (tiles.begin() != tiles.end())
        {
            prc->SetMipMap(0.2f, 0);
            prc->ModelMatrixId();
            const EVec2& voff = _globals._pCurHouse->GetHouseOff();
            for (; it != tiles.end(); ++it)
            {
                float x = it->GetY();
                float y = it->GetX();
                float l = x - 0.5f;
                float r = 0.5f + x;
                float t = y - 0.5f;
                float b = 0.5f + y;
                l += voff[0];
                r += voff[0];
                b += voff[1];
                t += voff[1];
                EGEVert v[4];
                v[0].color[0] = 0x80;
                v[0].color[1] = 0x80;
                v[0].color[2] = 0x80;
                v[0].color[3] = 0x80;
                v[0].normal[0] = 0;
                v[0].normal[1] = 0;
                v[0].normal[2] = 0x7f;
                v[0].normal[3] = 0xff;
                v[0].tc = EVec2(1.0f, 0.0f);
                v[0].vModel.Set(r, t, 0.05f, 1.0f);
                v[1] = v[0];
                v[1].tc = EVec2(0.0f, 0.0f);
                v[1].vModel.Set(l, t, 0.05f, 1.0f);
                v[2] = v[0];
                v[2].tc = EVec2(1.0f, 1.0f);
                v[2].vModel.Set(r, b, 0.05f, 1.0f);
                v[3] = v[0];
                v[3].tc = EVec2(0.0f, 1.0f);
                v[3].vModel.Set(l, b, 0.05f, 1.0f);
                prc->TriStrip(v, 4);
            }
        }
    }
}

bool InteractorModule::InteractorVisualizer::CreateResources(InteractorModule::WallPainter& interactor)
{
    InteractorResourceSet* pResourceSet = CreateResourceSet(interactor);
    if (!pResourceSet)
    {
        return false;
    }
    pResourceSet->AddModel(kModel_cursor_wallpainter_base_anchored);
    pResourceSet->AddModel(kModel_cursor_wallpainter_pointer_unanchored);
    pResourceSet->AddModel(kModel_cursor_wallpainter_pointer_anchored);
    pResourceSet->AddShader(kShader_sims_wall_paper_sell);
    pResourceSet->AddShader(kShader_systemdepth);
    pResourceSet->AddShader(kShader_lightcone_gradient_red);
    EOrderTableData tableData;
    tableData.SetDefaults();
    tableData.sortMode = E_SHADER_SORT_DEFAULT;
    tableData.pfnCallback = InteractorOrderTableCallback;
    tableData.callbackParam1 = interactor.GetPlayerId();
    tableData.pvPos = &interactor.GetPos();
    tableData.callbackParam2 = 1;
    pResourceSet->AddOrderTableData(tableData);
    return true;
}

bool InteractorModule::InteractorVisualizer::DestroyResources(InteractorModule::WallPainter& interactor)
{ return DestroyResourceSet(interactor); }

void InteractorModule::InteractorVisualizer::PreDraw(InteractorModule::WallPainter& interactor)
{
    InteractorResourceSet* pResourceSet = GetInteractorResourceSet(&interactor);
    if (pResourceSet)
    {
        EOrderTableData* pTableData = pResourceSet->GetOrderTableData(0);
        if (pTableData)
        {
            pTableData->callbackParam1 = interactor.GetPlayerId();
            _globals._pCurHouse->InsertHouseObject(pTableData);
        }
    }
}

void InteractorModule::InteractorVisualizer::Draw(InteractorModule::WallPainter& interactor)
{
    InteractorResourceSet* pResourceSet = GetInteractorResourceSet(&interactor);
    if (pResourceSet)
    {
        const EVec3& playerColor = _gd.GetPlayer()->GetInteractorColor();
        bool bIsAnchorDrawingOn = interactor.GetIsAnchorDrawingOn();
        if (interactor.GetIsBlueprintModeEnabled())
        {
            DrawBPVisuals(s_pERC, interactor);
        }
        EMat4 orientation;
        if (bIsAnchorDrawingOn)
        {
            orientation.Translate(interactor.GetAnchorDrawPos());
            DrawResource(interactor, kModel_cursor_wallpainter_base_anchored, playerColor, &orientation);
        }
        orientation.Translate(interactor.GetSnappedPos());
        if (interactor.IsRoomPreview())
        {
            DrawWallpaperRoomPreview(interactor);
            EVec3 color(interactor.IsValidWallSegment() ? InteractorModule::green : InteractorModule::red);
            DrawResource(interactor, kModel_cursor_wallpainter_pointer_unanchored, color, &orientation);
        }
        else if (interactor.IsAnchored())
        {
            bool bIsDrawableSegment = interactor.GetSnappedPos() != interactor.GetAnchorPos();
            if (bIsDrawableSegment)
            {
                EVec3 dir = interactor.GetSnappedPos() - interactor.GetAnchorDrawPos();
                float theta = atan2f(dir.y, dir.x);
                orientation.PreRotateZ(theta + interactor.GetCursorRotationAdjustment());
            }
            if (interactor.IsValidWallSegment())
            {
                if (bIsDrawableSegment)
                {
                    DrawWallpaperPreviewOnAffectedWalls(interactor);
                }
                DrawResource(interactor, kModel_cursor_wallpainter_pointer_anchored, InteractorModule::green,
                             &orientation);
            }
            else if (bIsDrawableSegment)
            {
                ERShader* pShader = pResourceSet->GetShader(kShader_lightcone_gradient_red);
                if (pShader)
                {
                    DrawVerticalRect(pShader, interactor.GetAnchorPos(), interactor.GetSnappedPos(),
                                     interactor.GetPaperToolHeight(), 0, 0.0f);
                }
                DrawResource(interactor, kModel_cursor_wallpainter_pointer_anchored, InteractorModule::red,
                             &orientation);
            }
        }
        else if (bIsAnchorDrawingOn)
        {
            DrawResource(interactor, kModel_cursor_wallpainter_pointer_unanchored, playerColor, &orientation);
        }
    }
}

void InteractorModule::InteractorVisualizer::DrawWallpaperRoomPreview(InteractorModule::WallPainter& interactor)
{
    InteractorResourceSet* pResourceSet = GetInteractorResourceSet(&interactor);
    if (pResourceSet)
    {
        EHouse* pEhouse = _globals._pCurHouse;
        ERoom* pRoom = pEhouse ? pEhouse->m_pWallMan : NULL;
        CTilePt endTile;
        if (pRoom)
        {
            EVec3 tilePos;
            EVec3 anchorPos;
            ERShader* pShader = pResourceSet->GetShader(interactor.GetShaderID());
            if (!pShader)
            {
                return;
            }
            pShader->Select(s_pERC, 0);
            s_pERC->EnableGeometryModes(E_GEOMETRY_LIGHTING);
            m_Lights.numDir = 0;
            m_Lights.numPoint = 0;
            m_Lights.amb.vColor = InteractorModule::white;
            s_pERC->Lights(&m_Lights);
            anchorPos = interactor.GetAnchorPos();
            tilePos[0] = anchorPos[1];
            tilePos[1] = anchorPos[0];
            tilePos[2] = anchorPos[2];
            endTile = CTilePt(tilePos);
            unsigned short roomid = GetRoomIdFromPoint(endTile);
            EVec2 vRoomPos;
            vRoomPos[0] = interactor.GetPos()[0];
            vRoomPos[1] = interactor.GetPos()[1];
            pRoom->DrawWallpaperPreview(s_pERC, roomid, vRoomPos);
        }
    }
}

int InteractorModule::InteractorVisualizer::DrawWallpaperPreviewOnAffectedWalls(
    InteractorModule::WallPainter& interactor)
{
    InteractorResourceSet* pResourceSet = GetInteractorResourceSet(&interactor);
    if (!pResourceSet)
    {
        return 0;
    }
    ERShader* pShader;
    if (interactor.IsSellMode())
    {
        pShader = pResourceSet->GetShader(kShader_sims_wall_paper_sell);
    }
    else
    {
        pShader = pResourceSet->GetShader(interactor.GetShaderID());
    }
    if (!pShader)
    {
        return 0;
    }
    pShader->Select(s_pERC, 0);
    EVec3 vStart(interactor.GetAnchorPos());
    EVec3 vEnd(interactor.GetSnappedPos());
    EVec3 vOff;
    GetVisibleSideOfWall(CameraManager::GetSingleton()->GetCamera(), vStart, vEnd, &vOff);
    vStart += vOff;
    vEnd += vOff;
    int wallsAffected = DrawWallpaperRectPreview(pShader, vStart, vEnd, interactor.GetWallHeight());
    ERShader* pShader2;
    if (wallsAffected)
    {
        pShader2 = pResourceSet->GetShader(kShader_systemdepth);
    }
    else
    {
        pShader2 = pResourceSet->GetShader(kShader_lightcone_gradient_red);
    }
    DrawVerticalRect(pShader2, interactor.GetAnchorPos(), interactor.GetSnappedPos(), interactor.GetPaperToolHeight(),
                     0, 0.0f);
    return wallsAffected;
}

bool InteractorModule::InteractorVisualizer::CreateResources(InteractorModule::WallManipulator& interactor)
{
    InteractorResourceSet* pResourceSet = CreateResourceSet(interactor);
    if (!pResourceSet)
    {
        return false;
    }
    pResourceSet->AddModel(kModel_cursor_wall_base_anchored);
    pResourceSet->AddModel(kModel_cursor_wall_pointer_unanchored);
    pResourceSet->AddModel(kModel_cursor_wall_pointer_anchored);
    pResourceSet->AddShader(kShader_wallconstructionshd);
    pResourceSet->AddShader(kShader_systemdepth);
    pResourceSet->AddShader(kShader_sims_wall_paper_sell);
    pResourceSet->AddShader(kShader_picket_fence_01_preview);
    pResourceSet->AddShader(kShader_build_wall_red);
    pResourceSet->AddShader(kShader_sims_floor_grid);
    pResourceSet->AddShader(kShader_blueprintmode_wall);
    pResourceSet->AddShader(kShader_blueprintmode_door);
    pResourceSet->AddShader(kShader_blueprintmode_window);
    pResourceSet->AddShader(kShader_blueprintmode_door_sweep);
    EOrderTableData tableData;
    tableData.SetDefaults();
    tableData.sortMode = E_SHADER_SORT_DEFAULT;
    tableData.pfnCallback = InteractorOrderTableCallback;
    tableData.callbackParam1 = interactor.GetPlayerId();
    static EVec3 previewPos(-1000.0f);
    tableData.callbackParam2 = 1;
    tableData.pvPos = &previewPos;
    pResourceSet->AddOrderTableData(tableData);
    return true;
}

int InteractorModule::InteractorVisualizer::DrawWallpaperRectPreview(ERShader* pShader,
                                                                     const EVec2& v0,
                                                                     const EVec2& v1,
                                                                     float wallH)
{
    CTilePt startTile;
    CTilePt endTile;
    ConvertVertsToTiles(EVec3(v0), EVec3(v1), startTile, endTile);
    eCTilePtDir tileDir = CTilePt::GetTileDirection(startTile, endTile);
    if (tileDir == kNone)
    {
        return 0;
    }
    TileWallsSegment segment = TileWalls::DirToWallSeg(tileDir);
    cFixedWorld* gWorld = GetFixedWorld();
    TileWalls walls;
    EVec3 curPos(v0);
    EVec3 nextPos(curPos);
    GetAdjacentTileCoordinates(tileDir, 1, nextPos);
    CTilePt curTile(startTile);
    CTilePt nextTile = curTile + CTilePt::sDirections[tileDir];
    SetDefaultLights();
    EGEVert* vBuf;
    int wallsAffected = 0;
    while (!gWorld->OutOfBounds(curTile) && curTile != endTile)
    {
        walls = gWorld->GetWall(curTile);
        if (walls.HasWallNotFence(segment))
        {
            vBuf = (EGEVert*)s_pERC->Alloc(4 * sizeof(*vBuf), 0x20);
            vBuf[0].color[0] = 0x80;
            vBuf[0].color[1] = 0x80;
            vBuf[0].color[2] = 0x80;
            vBuf[0].color[3] = 0x80;
            vBuf[0].normal[0] = 0;
            vBuf[0].normal[1] = 0x7f;
            vBuf[0].normal[2] = 0;
            vBuf[0].normal[3] = 0xff;
            vBuf[0].tc = EVec2(1, 1);
            vBuf[0].vModel.Set(curPos.x, curPos.y, wallH, 1.0f);
            vBuf[1] = vBuf[0];
            vBuf[1].tc = EVec2(1, 0);
            vBuf[1].vModel.Set(nextPos.x, nextPos.y, wallH, 1.0f);
            vBuf[2] = vBuf[0];
            vBuf[2].tc = EVec2(0, 1);
            vBuf[2].vModel.Set(curPos.x, curPos.y, 0.05f, 1.0f);
            vBuf[3] = vBuf[0];
            vBuf[3].tc = EVec2(0, 0);
            vBuf[3].vModel.Set(nextPos.x, nextPos.y, 0.05f, 1.0f);
            s_pERC->ZTest(true, E_ZTEST_LEQUAL, 0, 0);
            s_pERC->ModelMatrixId();
            s_pERC->TriStrip(vBuf, 4);
            wallsAffected++;
        }
        curTile = nextTile;
        nextTile += CTilePt::sDirections[tileDir];
        nextTile.mLevel = 1;
        curPos = nextPos;
        GetAdjacentTileCoordinates(tileDir, 1, nextPos);
    }
    return wallsAffected;
}

bool InteractorModule::InteractorVisualizer::DestroyResources(InteractorModule::WallManipulator& interactor)
{ return DestroyResourceSet(interactor); }

void InteractorModule::InteractorVisualizer::PreDraw(InteractorModule::WallManipulator& interactor)
{
    int pid = interactor.GetPlayerId();
    m_pDefaultDrawOrderTableData[pid]->callbackParam1 = pid;
    m_pDefaultDrawOrderTableData[pid]->pvPos = &interactor.GetAnchorDrawPos();
    _globals._pCurHouse->InsertHouseObject(m_pDefaultDrawOrderTableData[pid]);
}

void InteractorModule::InteractorVisualizer::Draw(InteractorModule::WallManipulator& interactor)
{
    if (interactor.GetIsDrawingEnabled())
    {
        if (interactor.GetIsBlueprintModeEnabled())
        {
            DrawBPVisuals(s_pERC, interactor);
        }
        EMat4 orientation;
        orientation.Translate(interactor.GetAnchorDrawPos());
        EVec3& playerColor = _gd.GetPlayer()->GetInteractorColor();
        float theta = 0.0f;
        if (interactor.IsAnchored() || interactor.IsRoomPreview())
        {
            EVec3 dir = interactor.GetSnappedPos() - interactor.GetAnchorDrawPos();
            theta = atan2f(dir.y, dir.x);
            if (theta != 0.0f)
            {
                orientation.PreRotateZ(theta);
            }
        }
        DrawResource(interactor, kModel_cursor_wall_base_anchored, playerColor, &orientation);
        orientation.Translate(interactor.GetSnappedPos());
        if (interactor.IsAnchored() || interactor.IsRoomPreview())
        {
            if (theta != 0.0f)
            {
                orientation.PreRotateZ(theta);
            }
            if (interactor.IsValidWallSegment())
            {
                DrawResource(interactor, kModel_cursor_wall_pointer_anchored, InteractorModule::green, &orientation);
                E_ASSERT(interactor.GetIsBlueprintModeEnabled());
                if (interactor.IsSellMode() && !interactor.IsRoomPreview())
                {
                    DrawPreviewOnAffectedWalls(interactor, interactor.GetAnchorPos(), interactor.GetSnappedPos());
                }
            }
            else
            {
                DrawResource(interactor, kModel_cursor_wall_pointer_anchored, InteractorModule::red, &orientation);
            }
            if (interactor.GetSnappedPos() != interactor.GetAnchorPos())
            {
                if (interactor.IsRoomPreview())
                {
                    DrawRoomPreview(interactor);
                }
                else
                {
                    DrawWallRectPreview(interactor);
                }
            }
        }
        else
        {
            EVec3& playerColor = _gd.GetPlayer()->GetInteractorColor();
            DrawResource(interactor, kModel_cursor_wall_pointer_unanchored, playerColor, &orientation);
        }
    }
}

void InteractorModule::InteractorVisualizer::DrawWallRectPreview(InteractorModule::WallManipulator& interactor)
{
    float height;
    int texGenMode;
    float rep = 1.0f;
    ERShader* pShader;
    InteractorResourceSet* pResourceSet = GetInteractorResourceSet(&interactor);
    if (pResourceSet)
    {
        if (interactor.IsValidWallSegment())
        {
            if (interactor.IsBuyMode())
            {
                if (interactor.IsFenceMode())
                {
                    pShader = pResourceSet->GetShader(kShader_build_wall_green);
                }
                else
                {
                    pShader = pResourceSet->GetShader(kShader_wallconstructionshd);
                }
            }
            else
            {
                pShader = pResourceSet->GetShader(kShader_systemdepth);
            }
        }
        else
        {
            pShader = pResourceSet->GetShader(kShader_build_wall_red);
        }
        if (pShader)
        {
            texGenMode = interactor.GetTexGenMode();
            height = interactor.GetWallHeight();
            DrawVerticalRect(pShader, interactor.GetAnchorPos(), interactor.GetSnappedPos(), height, texGenMode, rep);
            if (interactor.GetIsBlueprintModeEnabled())
            {
                EVec2 delta(interactor.GetSnappedPos() - interactor.GetAnchorPos());
                delta.Normalize();
                delta *= 0.05f;
                EVec2 normal(-delta[1], delta[0]);
                DrawWallCapQuad(pShader, interactor.GetAnchorPos(), interactor.GetSnappedPos(), normal,
                                interactor.GetWallHeight());
            }
        }
    }
}

void InteractorModule::InteractorVisualizer::DrawVerticalRect(ERShader* pShader,
                                                              const EVec2& v0,
                                                              const EVec2& v1,
                                                              float height,
                                                              int texGenMode,
                                                              float rep)
{
    if (pShader)
    {
        pShader->Select(s_pERC, 0);
        s_pERC->ZTest(true, E_ZTEST_LEQUAL, 1, 0);
        ELights lights;
        lights.numPoint = 0;
        lights.numDir = 0;
        lights.amb.vColor = EVec3(1.0f);
        s_pERC->Lights(&lights);
        s_pERC->EnableGeometryModes(E_GEOMETRY_LIGHTING);
        s_pERC->ModelMatrixId();
        int num_x = 0.5f + EABS(v1.x - v0.x);
        int num_y = 0.5f + EABS(v1.y - v0.y);
        if (num_x > num_y)
        {
            num_y = num_x;
        }
        if (num_y != 0)
        {
            int numBars = num_y + 1;
            int xyzwBufferSize;
            int stBufferSize;
            void* vertexData =
                s_pERC->Alloc((xyzwBufferSize = numBars * 32) + (stBufferSize = numBars * 16) + numBars * 8, 0x20);
            if (vertexData)
            {
                float* xyzwBuffer = (float*)vertexData;
                float* stBuffer = (float*)((char*)xyzwBuffer + xyzwBufferSize);
                float* xyzw = xyzwBuffer;
                float* st = stBuffer;
                signed char* avNormals = (signed char*)vertexData + xyzwBufferSize + stBufferSize;
                signed char* pNormal = avNormals;
                float x = v0.x;
                float y = v0.y;
                EVec2 delta = (v1 - v0) / num_y;
                EVec2 stUp;
                EVec2 stRight;
                float s;
                float t;
                if (texGenMode == 2)
                {
                    s = 0.0f;
                    t = -num_y / 2;
                    stUp.Set(1.0f, 0.0f);
                    stRight.Set(0.0f, rep);
                }
                else if (texGenMode == 1)
                {
                    t = 0.0f;
                    s = -num_y / 2;
                    stUp.Set(0.0f, 1.0f);
                    stRight.Set(rep, 0.0f);
                }
                else
                {
                    stUp = EVec2(0.0f);
                    stRight = EVec2(0.0f);
                    s = t = 0.5f;
                }
                for (int i = numBars; i--;)
                {
                    xyzw[0] = x;
                    xyzw[1] = y;
                    xyzw[2] = 0.0f;
                    xyzw[3] = 0.0f;
                    st[0] = s;
                    st[1] = t;
                    pNormal[0] = 0;
                    pNormal[1] = 0x7f;
                    pNormal[2] = 0;
                    pNormal[3] = 0x7f;
                    xyzw[4] = x;
                    xyzw[5] = y;
                    xyzw[6] = height;
                    xyzw[7] = 0.0f;
                    st[2] = s + stUp[0];
                    st[3] = t + stUp[1];
                    xyzw += 8;
                    st += 4;
                    pNormal[4] = 0;
                    pNormal[5] = 0x7f;
                    pNormal[6] = 0;
                    pNormal[7] = 0x7f;
                    pNormal += 8;
                    x += delta.x;
                    y += delta.y;
                    s += stRight.x;
                    t += stRight.y;
                }
                s_pERC->TriStrip(numBars * 2, xyzwBuffer, stBuffer, NULL, avNormals, NULL, NULL, false);
            }
        }
    }
}

void InteractorModule::InteractorVisualizer::DrawRoomPreview(InteractorModule::WallManipulator& interactor)
{
    EVec3 anchorPos;
    EVec3 pos;
    ERShader* pShader;
    InteractorResourceSet* pResourceSet = GetInteractorResourceSet(&interactor);
    if (pResourceSet)
    {
        EVec3 corners[WallManipulator::kNumRoomCorners];
        interactor.FillRoomEndpointsArray(corners);
        bool drawWithWallPreview = false;
        if (interactor.IsValidWallSegment())
        {
            if (interactor.IsSellMode())
            {
                drawWithWallPreview = true;
                pShader = pResourceSet->GetShader(kShader_wallconstructionshd);
            }
            else
            {
                pShader = pResourceSet->GetShader(kShader_wallconstructionshd);
            }
        }
        else
        {
            pShader = pResourceSet->GetShader(kShader_build_wall_red);
        }
        if (pShader)
        {
            if (drawWithWallPreview)
            {
                for (int i = 0; i < WallManipulator::kNumRoomCorners; i++)
                {
                    DrawPreviewOnAffectedWalls(interactor, corners[i],
                                               corners[(i + 1) % WallManipulator::kNumRoomCorners]);
                }
            }
            float rep = 1.0f;
            float wallheight = interactor.GetWallHeight();
            int texgenmode = interactor.GetTexGenMode();
            pos = interactor.GetSnappedPos();
            anchorPos = interactor.GetAnchorPos();
            for (int i = 0; i < WallManipulator::kNumRoomCorners; i++)
            {
                DrawVerticalRect(pShader, corners[i], corners[(i + 1) % WallManipulator::kNumRoomCorners], wallheight,
                                 texgenmode, rep);
            }
        }
    }
}

int InteractorModule::InteractorVisualizer::DrawPreviewOnAffectedWalls(InteractorModule::WallManipulator& interactor,
                                                                       EVec3 vStart,
                                                                       EVec3 vEnd)
{
    CTilePt startTile;
    CTilePt endTile;
    EVec3 vOff;
    InteractorResourceSet* pResourceSet = GetInteractorResourceSet(&interactor);
    if (!pResourceSet)
    {
        return 0;
    }
    ERShader* pShader = pResourceSet->GetShader(kShader_sims_wall_paper_sell);
    if (!pShader)
    {
        return 0;
    }
    SetDefaultLights();
    GetVisibleSideOfWall(CameraManager::GetSingleton()->GetCamera(), vStart, vEnd, &vOff);
    vStart += vOff;
    vEnd += vOff;
    ConvertVertsToTiles(vStart, vEnd, startTile, endTile);
    eCTilePtDir tileDir = CTilePt::GetTileDirection(startTile, endTile);
    if (tileDir == kNone)
    {
        return 0;
    }
    TileWallsSegment segment = TileWalls::DirToWallSeg(tileDir);
    cFixedWorld* gWorld = GetFixedWorld();
    TileWalls walls;
    EGEVert* vBuf;
    EVec3 curPos(vStart);
    EVec3 nextPos(curPos);
    GetAdjacentTileCoordinates(tileDir, 1, nextPos);
    CTilePt curTile(startTile);
    CTilePt nextTile = curTile + CTilePt::sDirections[tileDir];
    int wallsAffected = 0;
    pShader->Select(s_pERC, 0);
    while (!gWorld->OutOfBounds(curTile) && curTile != endTile)
    {
        walls = gWorld->GetWall(curTile);
        bool pieceFound;
        if (interactor.IsDestructMode())
        {
            pieceFound = walls.HasWall(segment);
        }
        else if (interactor.IsFenceMode())
        {
            pieceFound = walls.HasFenceNotWall(segment);
        }
        else
        {
            pieceFound = walls.HasWallNotFence(segment);
        }
        if (pieceFound)
        {
            vBuf = (EGEVert*)s_pERC->Alloc(4 * sizeof(*vBuf), 0x20);
            vBuf[0].color[0] = 0x80;
            vBuf[0].color[1] = 0x80;
            vBuf[0].color[2] = 0x80;
            vBuf[0].color[3] = 0x80;
            vBuf[0].normal[0] = 0;
            vBuf[0].normal[1] = 0x7f;
            vBuf[0].normal[2] = 0;
            vBuf[0].normal[3] = 0;
            vBuf[0].tc = EVec2(1, 1);
            vBuf[0].vModel.Set(curPos.x, curPos.y, interactor.GetAffectedWallHeight(), 1.0f);
            vBuf[1] = vBuf[0];
            vBuf[1].tc = EVec2(1, 0);
            vBuf[1].vModel.Set(nextPos.x, nextPos.y, interactor.GetAffectedWallHeight(), 1.0f);
            vBuf[2] = vBuf[0];
            vBuf[2].tc = EVec2(0, 1);
            vBuf[2].vModel.Set(curPos.x, curPos.y, 0.05f, 1.0f);
            vBuf[3] = vBuf[0];
            vBuf[3].tc = EVec2(0, 0);
            vBuf[3].vModel.Set(nextPos.x, nextPos.y, 0.05f, 1.0f);
            s_pERC->ZTest(true, E_ZTEST_LEQUAL, 0, 0);
            s_pERC->ModelMatrixId();
            s_pERC->TriStrip(vBuf, 4);
            wallsAffected++;
        }
        curTile = nextTile;
        nextTile += CTilePt::sDirections[tileDir];
        nextTile.mLevel = 1;
        curPos = nextPos;
        GetAdjacentTileCoordinates(tileDir, 1, nextPos);
    }
    return wallsAffected;
}

bool InteractorModule::InteractorVisualizer::CreateResources(InteractorModule::ObjectManipulator& interactor)
{
    InteractorResourceSet* pResourceSet = CreateResourceSet(interactor);
    if (pResourceSet)
    {
        pResourceSet->AddModel(kModel_cursor_diamond_shadow);
        pResourceSet->AddShader(kShader_sims_floor_grid);
        pResourceSet->AddShader(kShader_blueprintmode_wall);
        pResourceSet->AddShader(kShader_blueprintmode_door);
        pResourceSet->AddShader(kShader_blueprintmode_window);
        pResourceSet->AddShader(kShader_blueprintmode_door_sweep);
        EOrderTableData tableData;
        tableData.SetDefaults();
        tableData.sortMode = E_SHADER_SORT_UNKNOWN12;
        tableData.pfnCallback = InteractorOrderTableCallback;
        tableData.callbackParam1 = interactor.GetPlayerId();
        tableData.pvPos = &interactor.GetPos();
        tableData.callbackParam2 = 1;
        pResourceSet->AddOrderTableData(tableData);
        return true;
    }
    return false;
}

bool InteractorModule::InteractorVisualizer::DestroyResources(InteractorModule::ObjectManipulator& interactor)
{ return DestroyResourceSet(interactor); }

void InteractorModule::InteractorVisualizer::PreDraw(InteractorModule::ObjectManipulator& interactor)
{
    InteractorResourceSet* pResourceSet = GetInteractorResourceSet(&interactor);
    EOrderTableData* pTableData = pResourceSet->GetOrderTableData(0);
    pTableData->callbackParam1 = interactor.GetPlayerId();
    _globals._pCurHouse->InsertHouseObject(pTableData);
}

void InteractorModule::InteractorVisualizer::DrawBPVisuals(ERC* rc, InteractorModule::Interactor& interactor)
{
    DrawBPGrid(rc, interactor);
    DrawBPWallCaps(rc, interactor);
}

void InteractorModule::InteractorVisualizer::DrawBPWallCaps(ERC*, InteractorModule::Interactor& interactor)
{
    int directionLookup[4];
    directionLookup[0] = 0;
    directionLookup[1] = 1;
    directionLookup[2] = 5;
    directionLookup[3] = 6;
    EHouse* pEhouse = _globals._pCurHouse;
    ERoom* pEroom = pEhouse ? pEhouse->m_pWallMan : NULL;
    cFixedWorld* gWorld = GetFixedWorld();
    InteractorResourceSet* pResourceSet = GetInteractorResourceSet(&interactor);
    ERShader* pWallShader = pResourceSet->GetShader(kShader_blueprintmode_wall);
    ERShader* pDoorShader = pResourceSet->GetShader(kShader_blueprintmode_door);
    ERShader* pWindowShader = pResourceSet->GetShader(kShader_blueprintmode_window);
    ERShader* pDoorSweepShader = pResourceSet->GetShader(kShader_blueprintmode_door_sweep);
    for (int i = 0; i < 4; i++)
    {
        TNodeList<ERoomWall*>* pRoomList = pEroom->GetWallListByDirection(directionLookup[i]);
        for (NLIteratorPtrType* ri = pRoomList->Head(); ri; ri = ENodeList::Next(ri))
        {
            ERoomWall* pData = TNodeList<ERoomWall*>::GetData(ri);
            NLIteratorPtrType* wi = pData->m_wallInstances.Head();
            while (wi)
            {
                EIWallPart* pPart = TNodeList<EIWallPart*>::GetData(wi);
                CTilePt wallTile1;
                CTilePt wallTile2;
                pPart->GetPoints(wallTile1, wallTile2, false);
                TileWalls theWalls = gWorld->GetWall(wallTile1);
                if (theWalls.HasWall())
                {
                    eCTilePtDir tileDir = CTilePt::GetTileDirection(wallTile1, wallTile2);
                    TileWallsSegment wallSeg = TileWalls::GetWallBetween(tileDir);
                    if (theWalls.HasWall(wallSeg))
                    {
                        WallStyle style = theWalls.GetStyle(wallSeg);
                        ERShader* pShader;
                        bool isDoor = false;
                        if (IsDoorlikeStyle(style))
                        {
                            pShader = pDoorShader;
                            isDoor = true;
                        }
                        else if (IsWindowStyle(style))
                        {
                            pShader = pWindowShader;
                        }
                        else
                        {
                            pShader = pWallShader;
                        }
                        EVec2 pos1;
                        EVec2 pos2;
                        EVec2 normal;
                        pPart->GetPoints(pos1, pos2);
                        pPart->GetNormal(normal);
                        EVec2 pos1Draw;
                        EVec2 pos2Draw;
                        if (pPart->IsDiagonal())
                        {
                            pos1Draw = pos1 + (pos1 - pos2) * 0.035f + normal * 0.015f;
                            pos2Draw = pos2 + (pos2 - pos1) * 0.035f + normal * 0.015f;
                            normal *= 0.035f;
                        }
                        else
                        {
                            pos1Draw = pos1;
                            pos2Draw = pos2;
                            normal *= 0.05f;
                        }
                        DrawWallCapQuad(pShader, pos1Draw, pos2Draw, normal, 3.025f);
                        if (isDoor)
                        {
                            pPart->GetNormal(normal);
                            normal *= 0.5f;
                            pos1Draw = pos1 + normal;
                            pos2Draw = pos2 + normal;
                            DrawWallCapQuad(pDoorSweepShader, pos1Draw, pos2Draw, normal, 0.1f);
                            normal *= -1.0f;
                            pos1Draw = pos1 + normal;
                            pos2Draw = pos2 + normal;
                            DrawWallCapQuad(pDoorSweepShader, pos1Draw, pos2Draw, normal, 0.1f);
                        }
                    }
                }
                wi = ENodeList::Next(wi);
            }
        }
    }
}

void InteractorModule::InteractorVisualizer::DrawWallCapQuad(ERShader* pShader,
                                                             EVec2& v0,
                                                             EVec2& v1,
                                                             EVec2& n,
                                                             float height)
{
    if (pShader)
    {
        pShader->Select(s_pERC, 0);
        s_pERC->ZTest(true, E_ZTEST_LEQUAL, 1, 0);
        ELights lights;
        lights.numPoint = 0;
        lights.numDir = 0;
        lights.amb.vColor = EVec3(1.0f);
        s_pERC->Lights(&lights);
        s_pERC->EnableGeometryModes(E_GEOMETRY_LIGHTING);
        s_pERC->ModelMatrixId();
        void* vertexData = s_pERC->Alloc(0x70, 0x20);
        if (vertexData)
        {
            float* xyzwBuffer = (float*)vertexData;
            float* stBuffer = xyzwBuffer + 16;
            signed char* avNormals = (signed char*)vertexData + 0x60;
            for (int i = 0; i < 4; i++)
            {
                avNormals[i * 4 + 0] = 0;
                avNormals[i * 4 + 1] = 0x7f;
                avNormals[i * 4 + 2] = 0;
                avNormals[i * 4 + 3] = 0x7f;
                xyzwBuffer[i * 4 + 2] = height;
                xyzwBuffer[i * 4 + 3] = 0.0f;
            }
            xyzwBuffer[0] = v0[0] + n[0];
            xyzwBuffer[1] = v0[1] + n[1];
            stBuffer[0] = 0.0f;
            stBuffer[1] = 1.0f;
            xyzwBuffer[4] = v1[0] + n[0];
            xyzwBuffer[5] = v1[1] + n[1];
            stBuffer[2] = 1.0f;
            stBuffer[3] = 1.0f;
            xyzwBuffer[8] = v0[0] - n[0];
            xyzwBuffer[9] = v0[1] - n[1];
            stBuffer[4] = 0.0f;
            stBuffer[5] = 0.0f;
            xyzwBuffer[12] = v1[0] - n[0];
            xyzwBuffer[13] = v1[1] - n[1];
            stBuffer[6] = 1.0f;
            stBuffer[7] = 0.0f;
            s_pERC->TriStrip(4, xyzwBuffer, stBuffer, NULL, avNormals, NULL, NULL, false);
        }
    }
}

void InteractorModule::InteractorVisualizer::DrawBPGrid(ERC* rc, InteractorModule::Interactor& interactor)
{
    float h;
    float k_z;
    float l;
    float r;
    float t;

    rc->ModelMatrixId();
    m_Lights.numDir = 0;
    m_Lights.numPoint = 0;
    m_Lights.amb.vColor = EVec3(1.0f);
    s_pERC->EnableGeometryModes(E_GEOMETRY_LIGHTING);
    s_pERC->Lights(&m_Lights);
    if (SelectShader(interactor, kShader_sims_floor_grid))
    {
        cFixedWorld* world = GetFixedWorld();
        int x1 = world->GetYSize() - 1;
        int y1 = world->GetXSize() - 1;
        l = x1 < 1 ? x1 : 1;
        r = x1 > 1 ? x1 : 1;
        t = y1 < 1 ? y1 : 1;
        float b = y1 > 1 ? y1 : 1;
        int lotId = _globals._pCurHouse->GetLotNum();
        float w = r - l;
        k_z = s_gridDrawOffset[lotId - 1];
        w = w > 1.0f ? w : 1.0f;
        h = b - t;
        h = h > 1.0f ? h : 1.0f;
        EGEVert v[4];
        v[0].color[0] = 0xFF;
        v[0].color[1] = 0xFF;
        v[0].color[2] = 0xFF;
        v[0].color[3] = 0x80;
        v[0].normal[0] = 0;
        v[0].normal[1] = 0;
        v[0].normal[2] = 0x7F;
        v[0].normal[3] = 0xFF;
        v[0].tc = EVec2(w, 0.0f);
        v[0].vModel.Set(r, t, k_z, 1.0f);
        v[1] = v[0];
        v[1].tc = EVec2(0.0f, 0.0f);
        v[1].vModel.Set(l, t, k_z, 1.0f);
        v[2] = v[0];
        v[2].tc = EVec2(w, h);
        v[2].vModel.Set(r, b, k_z, 1.0f);
        v[3] = v[0];
        v[3].tc = EVec2(0.0f, h);
        v[3].vModel.Set(l, b, k_z, 1.0f);
        rc->TriStrip(v, 4);
        BluePrintGrid* pBPG = interactor.GetBluePrintGrid();
        if (pBPG)
        {
            pBPG->Draw(rc);
        }
    }
}

void InteractorModule::InteractorVisualizer::Draw(InteractorModule::ObjectManipulator& interactor)
{
    if (interactor.GetDrawState())
    {
        if (interactor.GetIsBlueprintModeEnabled())
        {
            DrawBPVisuals(s_pERC, interactor);
            if (interactor.GetIsCursorModelEnabled())
            {
                const EVec3& playerColor = _gd.GetPlayer()->GetInteractorColor();
                const EVec3& pos = interactor.GetSnappedPos();
                EMat4 cursorMat;
                int lotId = _globals._pCurHouse->GetLotNum();
                float elevation = s_gridDrawOffset[lotId - 1];
                cursorMat.Translate(pos.x, pos.y, elevation);
                DrawResource(interactor, kModel_cursor_diamond_shadow, playerColor, &cursorMat);
            }
        }
        InteractorModule::PlacementObject& placementObject = interactor.GetPlacementObject();
        if (placementObject.GetDrawOverrideFlag())
        {
            Draw(placementObject, interactor.GetSnappedPos());
        }
    }
}

bool InteractorModule::InteractorVisualizer::CreateResources(InteractorModule::SimInteractor& interactor)
{
    InteractorResourceSet* pResourceSet = CreateResourceSet(interactor);
    if (!pResourceSet)
    {
        return false;
    }
    pResourceSet->AddModel(kModel_cursor_beam);
    return true;
}

bool InteractorModule::InteractorVisualizer::DestroyResources(InteractorModule::SimInteractor& interactor)
{ return DestroyResourceSet(interactor); }

void InteractorModule::InteractorVisualizer::PreDraw(InteractorModule::SimInteractor& interactor)
{
    m_pDefaultDrawOrderTableData[interactor.GetPlayerId()]->callbackParam1 = interactor.GetPlayerId();
    m_pDefaultDrawOrderTableData[interactor.GetPlayerId()]->pvPos = &interactor.GetPos();
    _globals._pCurHouse->InsertHouseObject(m_pDefaultDrawOrderTableData[interactor.GetPlayerId()]);
}

void InteractorModule::InteractorVisualizer::Draw(InteractorModule::SimInteractor& interactor)
{
    PlumbBob* pPlumbBob = PlumbBob::GetPlumbob();
    if (pPlumbBob)
    {
        cXPerson* sim = _globals.GetSelectedPerson();
        pPlumbBob->SetPlayerColor();
        if (sim && sim->IsInWorld() && sim->GetData(cXObject::kObjDataHidden) == 0)
        {
            pPlumbBob->Draw(s_pERC);
        }
    }
    EVec3& playerColor = PlumbBob::s_plumbBobParms.m_playerColor;
    for (int i = 0; i < SimInteractor::kNumFadeSquares; i++)
    {
        FadeSquare* square = interactor.GetFadeSquare(i);
        if (square->ShouldDraw())
        {
            square->Draw(s_pERC, playerColor);
        }
    }
    s_pERC->SetAlpha(1.0f);
    EVec3& cursorPos = interactor.GetPos();
    float scale = interactor.GetBeamScale();
    EMat4 cursorMat;
    cursorMat.Translate(cursorPos.x, cursorPos.y, 0.0f);
    cursorMat.PreScale(1.0f, 1.0f, scale);
    DrawResource(interactor, kModel_cursor_beam, playerColor, &cursorMat);
}

bool InteractorModule::InteractorVisualizer::CreateResources(InteractorModule::RayInteractor& interactor)
{
    InteractorResourceSet* pResourceSet = CreateResourceSet(interactor);
    if (!pResourceSet)
    {
        return false;
    }
    pResourceSet->AddModel(kModel_cursor_beam);
    return true;
}

bool InteractorModule::InteractorVisualizer::DestroyResources(InteractorModule::RayInteractor& interactor)
{ return DestroyResourceSet(interactor); }

void InteractorModule::InteractorVisualizer::PreDraw(InteractorModule::RayInteractor& interactor)
{
    m_pDefaultDrawOrderTableData[interactor.GetPlayerId()]->callbackParam1 = interactor.GetPlayerId();
    m_pDefaultDrawOrderTableData[interactor.GetPlayerId()]->pvPos = &interactor.GetPos();
    _globals._pCurHouse->InsertHouseObject(m_pDefaultDrawOrderTableData[interactor.GetPlayerId()]);
}

void InteractorModule::InteractorVisualizer::Draw(InteractorModule::RayInteractor&)
{
    PlumbBob* pPlumbBob = PlumbBob::GetPlumbob();
    cXPerson* pSim = _globals.GetSelectedPerson();
    if (pPlumbBob)
    {
        pPlumbBob->SetPlayerColor();
        if (pSim && pSim->IsInWorld() && pSim->GetData(cXObject::kObjDataHidden) == 0 &&
            !_globals.m_pCameraDirector->IsInSocialModePlayerControlledCameraMode())
        {
            pPlumbBob->Draw(s_pERC);
        }
    }
}

bool InteractorModule::InteractorVisualizer::CreateResources(InteractorModule::DirectInteractor&) { return true; }

bool InteractorModule::InteractorVisualizer::DestroyResources(InteractorModule::DirectInteractor&) { return true; }

void InteractorModule::InteractorVisualizer::PreDraw(InteractorModule::DirectInteractor& interactor)
{
    m_pDefaultDrawOrderTableData[interactor.GetPlayerId()]->callbackParam1 = interactor.GetPlayerId();
    m_pDefaultDrawOrderTableData[interactor.GetPlayerId()]->pvPos = &interactor.GetPos();
    _globals._pCurHouse->InsertHouseObject(m_pDefaultDrawOrderTableData[interactor.GetPlayerId()]);
}

void InteractorModule::InteractorVisualizer::Draw(InteractorModule::DirectInteractor&)
{
    PlumbBob* pPlumbBob = PlumbBob::GetPlumbob();
    cXPerson* pSim = _globals.GetSelectedPerson();
    if (pPlumbBob)
    {
        pPlumbBob->SetPlayerColor();
        if (pSim && pSim->IsInWorld() && pSim->GetData(cXObject::kObjDataHidden) == 0 &&
            !_globals.m_pCameraDirector->IsInSocialModePlayerControlledCameraMode())
        {
            pPlumbBob->Draw(s_pERC);
        }
    }
}

bool InteractorModule::InteractorVisualizer::CreateResources(InteractorModule::SocialModeInteractor&) { return true; }

bool InteractorModule::InteractorVisualizer::DestroyResources(InteractorModule::SocialModeInteractor&) { return true; }

void InteractorModule::InteractorVisualizer::PreDraw(InteractorModule::SocialModeInteractor& interactor)
{
    m_pDefaultDrawOrderTableData[interactor.GetPlayerId()]->callbackParam1 = interactor.GetPlayerId();
    m_pDefaultDrawOrderTableData[interactor.GetPlayerId()]->pvPos = &interactor.GetPos();
    _globals._pCurHouse->InsertHouseObject(m_pDefaultDrawOrderTableData[interactor.GetPlayerId()]);
}

void InteractorModule::InteractorVisualizer::Draw(InteractorModule::SocialModeInteractor&) {}

void InteractorModule::InteractorVisualizer::InteractorOrderTableCallback(ELevelDrawData& renderParam,
                                                                          EOrderTableData* otd)
{
    s_pERC = renderParam.prc;
    Interactor* pInteractor = InteractorManager::GetSingleton()->GetPlayerInteractor(otd->callbackParam1, INVALID_TYPE);
    if (pInteractor)
    {
        InteractorVisualizer* pVisualizer = InteractorManager::GetSingleton()->GetVisualizer();
        pInteractor->SetDrawState(otd->callbackParam2);
        pInteractor->Draw(*pVisualizer);
        renderParam.DirtyModelMatrix();
        renderParam.DirtyShader();
        renderParam.DirtyViewMatrix();
        renderParam.DirtyLights();
    }
}

void InteractorModule::InteractorVisualizer::SetupDrawCallback(EHouse*, int playerId)
{
    Interactor* pInteractor = InteractorManager::GetSingleton()->GetPlayerInteractor(playerId, INVALID_TYPE);
    if (pInteractor)
    {
        pInteractor->PreDraw(*this);
    }
}

bool InteractorModule::InteractorVisualizer::SelectShader(InteractorModule::Interactor& interactor, int shaderId)
{
    InteractorResourceSet* pResourceSet = GetInteractorResourceSet(&interactor);
    if (!pResourceSet)
    {
        return false;
    }
    ERShader* pShader = pResourceSet->GetShader(shaderId);
    if (!pShader)
    {
        return false;
    }
    pShader->Select(s_pERC, 0);
    return true;
}

void InteractorModule::InteractorVisualizer::Draw(InteractorModule::PlacementObject& placementObject, EVec3& pos)
{
    cXMTObject* pGridObject = placementObject.GetGridObject();
    cXObject* pObjectInHand = placementObject.GetObjectInHand();
    if (pGridObject == 0 || pObjectInHand == 0)
    {
        return;
    }
    ISimInstance* pGridInstance = pGridObject->GetISimInstance();
    ISimInstance* pObjectInHandInstance = pObjectInHand->GetISimInstance();
    if (pGridInstance == 0 || pObjectInHandInstance == 0)
    {
        return;
    }
    ERModel* pGridModel = pGridInstance->GetModel();
    ERModel* pObjectModel = pObjectInHandInstance->GetModel();
    if (pGridModel == 0 || pObjectModel == 0)
    {
        return;
    }
    m_Lights.numDir = 0;
    m_Lights.numPoint = 0;
    if (pObjectInHandInstance->GetCursFlags() & kCursFlagPlacementError)
    {
        m_Lights.amb.vColor = EVec3(2.0f, 0.0f, 0.0f);
    }
    else
    {
        m_Lights.amb.vColor = EVec3(1.0f, 1.0f, 1.0f);
    }
    static const float xOffset = _globals._pCurHouse->GetHouseOff()[0];
    static const float yOffset = _globals._pCurHouse->GetHouseOff()[1];
    EMat4 mat44;
    cXMTObject* mtobj = pGridObject->GetMTObject();
    s_pERC->Lights(&m_Lights);
    for (mtobj = mtobj->GetFirstMultiTileObject(); mtobj; mtobj = mtobj->GetNextMultiTileObject())
    {
        ISimInstance* pGridTileInstance = mtobj->GetISimInstance();
        if (!pGridInstance)
        {
            break;
        }
        mat44.Id();
        pGridTileInstance->SetObjOrient();
        mat44 = pGridTileInstance->GetOrient();
        cXMTObject* mtobjimpl = mtobj->GetMTObject();
        if (!mtobjimpl)
        {
            break;
        }
        mat44.PostTranslate(mtobjimpl->fYOff + (pos.x + xOffset), mtobjimpl->fXOff + (pos.y + yOffset), 0.0f);
        mat44.PreScale(pGridModel->m_scaler);
        s_pERC->ModelMatrix(&mat44);
        pGridModel->Draw(s_pERC);
    }
    mat44.Id();
    pObjectInHandInstance->SetObjOrient();
    mat44 = pObjectInHandInstance->GetOrient();
    mat44.PostTranslate(pos.x + xOffset, pos.y + yOffset, 0.0f);
    s_pERC->Lights(&m_Lights);
    if (pObjectModel->IsHierarchical())
    {
        EAnimController* pAnimController = pObjectInHandInstance->GetAnimController();
        if (pAnimController)
        {
            pAnimController->SetDrawOverrideFlag(true);
            pAnimController->Draw(s_pERC, pObjectModel, mat44);
            pAnimController->SetDrawOverrideFlag(false);
        }
    }
    else
    {
        mat44.PreScale(pObjectModel->m_scaler);
        s_pERC->ModelMatrix(&mat44);
        pObjectModel->Draw(s_pERC);
    }
}

void InteractorModule::InteractorVisualizer::DrawResource(InteractorModule::Interactor& interactor,
                                                          int modelId,
                                                          const EVec3& color,
                                                          EMat4* pOrientMat)
{
    InteractorResourceSet* pResourceSet = GetInteractorResourceSet(&interactor);
    if (pResourceSet)
    {
        ERModel* pModel = pResourceSet->GetModel(modelId);
        if (pModel)
        {
            m_Lights.numDir = 1;
            m_Lights.numPoint = 0;
            ESimsCam* pCam = _globals.GetCam();
            m_Lights.dir[0].vDir = pCam->GetTarget() - pCam->GetEye();
            float swapTmp = m_Lights.dir[0].vDir.x;
            m_Lights.dir[0].vDir.x = -m_Lights.dir[0].vDir.y;
            m_Lights.dir[0].vDir.y = swapTmp;
            m_Lights.dir[0].vDir.Normalize();
            m_Lights.dir[0].vColor = color;
            m_Lights.amb.vColor = color * PlumbBob::s_plumbBobParms.m_ambScale;
            pOrientMat->PreScale(pModel->m_scaler);
            s_pERC->Lights(&m_Lights);
            s_pERC->ModelMatrix(pOrientMat);
            pModel->Draw(s_pERC);
        }
    }
}

InteractorModule::InteractorResourceSet* InteractorModule::InteractorVisualizer::CreateResourceSet(
    InteractorModule::Interactor& interactor)
{
    eastl::pair<InteractorModule::Interactor*, InteractorModule::InteractorResourceSet>* iter =
        m_InteractorResourcesMap.find(&interactor);
    if (iter != m_InteractorResourcesMap.end())
    {
        return 0;
    }
    InteractorModule::InteractorResourceSet insertSet;
    eastl::pair<eastl::pair<InteractorModule::Interactor*, InteractorModule::InteractorResourceSet>*, bool> result;
    result = m_InteractorResourcesMap.insert(eastl::make_pair(&interactor, insertSet));
    return &result.first->second;
}

bool InteractorModule::InteractorVisualizer::DestroyResourceSet(InteractorModule::Interactor& interactor)
{
    eastl::pair<InteractorModule::Interactor*, InteractorModule::InteractorResourceSet>* iter =
        m_InteractorResourcesMap.find(&interactor);
    if (iter == m_InteractorResourcesMap.end())
    {
        return false;
    }
    iter->second.ClearSet();
    m_InteractorResourcesMap.erase(iter);
    return true;
}

InteractorModule::InteractorResourceSet* InteractorModule::InteractorVisualizer::GetInteractorResourceSet(
    InteractorModule::Interactor* pInteractor)
{
    if (pInteractor == 0)
    {
        return 0;
    }
    eastl::pair<InteractorModule::Interactor*, InteractorModule::InteractorResourceSet>* iter =
        m_InteractorResourcesMap.find(pInteractor);
    if (iter == m_InteractorResourcesMap.end())
    {
        return 0;
    }
    return &iter->second;
}

void InteractorModule::InteractorVisualizer::SetDefaultLights()
{
    m_Lights.numDir = 0;
    m_Lights.numPoint = 0;
    m_Lights.amb.vColor = InteractorModule::white;
    s_pERC->Lights(&m_Lights);
}
