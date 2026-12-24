#ifndef TARGET_GAME_EROOM_H
#define TARGET_GAME_EROOM_H

#include <stddef.h>
#include "common/base/e_standard_heap.h"

#include "common/base/core/e_nodelist.h"
#include "target/game/eroom_enums.h"
#include "target/game/level/e_rlevel_enums.h"
#include "target/game/simulator/core/ctilept.h"
#include "common/base/core/e_vec3.h"
#include "target/game/simulator/core/wallstyles_enums.h"
#include "target/game/level/e_istaticmodel.h"
#include "common/base/core/e_vec2.h"
#include "common/base/core/e_redblacktree.h"
#include "common/base/core/e_typeinfo.h"
#include <new>

class CTilePt;
class E3DWindow;
class EIWallPart;
class EInstance;
struct ELevelDrawData;
class EMat4;
class ERC;
class ERModel;
class ERShader;
struct ERoomOcclude
{
    float shortDistToCam[2];
    float alpha[2];
    bool isOpaque[2];
    bool isRoofOpaque[2];
};
class ERoomWall;
class ERoomWallPtr;
class ESubModelShader;
class ETypeInfo;
class EVec2;
class EVec3;
class TileWalls;
class TrapezoidFade;
class WallFadeParms;

enum ERoomWallBuildReturnCode
{
    kERoomWallBuild_Success = 0,
    kERoomWallBuild_TooManyRooms = 1,
    kERoomWallBuild_TooManyFences = 2,
    kERoomWallBuild_TooManyWalls = 3,

    kERoomWallBuild_Count
};

enum WallEndCapFlag
{
    WALL_END_CAP_FLAG_RIGHT_EXTENSION = 1 << 0,
    WALL_END_CAP_FLAG_LEFT_EXTENSION = 1 << 1,
    WALL_END_CAP_FLAG_RIGHT_CAP = 1 << 2,
    WALL_END_CAP_FLAG_LEFT_CAP = 1 << 3
};
typedef unsigned char WallEndCapFlags;

class WallFadeParms
{
public:
    virtual ~WallFadeParms() {}
    WallFadeParms(char*, float nearDist, float farDist, bool b3d);
    void Validate();

    bool m_fade;
    float m_fadeDistFarSideOfFadeLine;
    float m_fadeDistNearSideOfFadeLine;
    float m_fadeMinAlpha;
    float m_fadeMaxAlpha;
    float m_fadeLowAlpha;
    float m_trapWidthAtCursor;
    float m_trapWidthAtEye;
    float m_fadeRange;
    float m_fadeRecipricalRange;
    bool m_3d;
};

class EIWallPart : public EIStaticModel
{
public:
    static const int kMaxWallShaders = 5;

    enum WallMode
    {
        NO_STATE = 255,
        kUp = 27,
        kDown = 21,
        kFade = 31
    };

public:
    E_DECLARE_INSTANCE_TYPE(EIWallPart, EIStaticModel)
    void* operator new(size_t, void* p) { return p; }
    virtual ~EIWallPart();
    virtual unsigned int VisibilityTest(E3DWindow& win);
    virtual void Draw(ELevelDrawData&);
    virtual void DrawShadow(ELevelDrawData& renderParam);
    virtual void SetOrient(const EMat4& mat);
    static bool isDiagonal(TileWallsSegment s) { return (s & (kHorizDiag | kVertDiag)) != 0; }
    virtual void RealizeShaderTuning() {}
    virtual bool IsOpaque();
    bool IsDiagonal() const { return (m_seg & (kHorizDiag | kVertDiag)) != 0; }
    bool IsDown() { return m_mode[GetContext()] == kDown; }
    void SetForceFadeOff(bool b) { m_forceFadeOff = b; }
    bool IsWindow() { return m_bIsWindow; }
    static WallTypes GetWallType(WallEndCapFlags capFlags);
    void* operator new(size_t size);
    void operator delete(void* p);
    void GetShadowModel();
    EIWallPart();
    void OptimizeOrderTable();
    EIWallPart(TileWalls& walls, TileWallsSegment seg, DiagonalSideSelector side, const CTilePt& point);
    static void DrawOutsideShadows(const TNodeList<EInstance*>& list, const EVec3& light, ELevelDrawData& renderParam);
    signed short GetAdjacentRoom() const;
    void GetPoint(CTilePt& outPt, bool offsetDiagonals);
    void GetPoints(CTilePt& outPt, CTilePt& outPtOther, bool offsetDiagonals);
    void GetPoints(EVec2& pt1, EVec2& pt2);
    void GetNormal(EVec2& n);
    void GetWallModelId(const CTilePt& point,
                        const TileWalls& walls,
                        TileWallsSegment seg,
                        DiagonalSideSelector side,
                        float& rotAngle);
    void ChangeWallpaper(unsigned int id);
    ERShader* GetWallpaperShader();
    void SetVisible(bool vis);
    bool GetVisible(int i) const;
    void SetWallState(EWallUpDownStateType state, bool bSkipSame);
    static bool DoFadeCollisonWallList(TrapezoidFade&, EVec3&, TNodeList<EIWallPart*>& list);
    static void DoFadeCollisonForList(TrapezoidFade& interestFade, TNodeList<ERoomWall*>& list);

protected:
    TileWallsSegment m_seg;
    DiagonalSideSelector m_side;
    CTilePt m_point;
    EIWallPart::WallMode m_mode[2];
    ESubModelShader* m_pSortedShaders[kMaxWallShaders];
    signed char m_shaderIdx[kMaxWallShaders];
    unsigned int m_stripCount;
    unsigned int m_wallModelId;
    signed short m_thisRoom;
    signed short m_otherRoom;
    EVec2 m_normalLocal;
    EVec2 m_positionLocal;
    EVec2 m_w0Local;
    EVec2 m_w1Local;
    EVec2 m_normal;
    float m_positionDotNormal;
    EVec3 m_w0;
    EVec3 m_w1;
    ERShader* m_pPaperShader;
    float m_upperAlpha[2];
    ERModel* m_shadowModel;
    bool m_forceFadeOff;
    bool m_bIsWindow;
};

class EIFenceWall : public EIWallPart
{
public:
    E_DECLARE_ALIGNED_TYPE(EIFenceWall, EIWallPart);
    EIFenceWall() { m_nInstances++; }
    virtual ~EIFenceWall();
    virtual unsigned int VisibilityTest(E3DWindow& win);
    virtual void Draw(ELevelDrawData&);
    virtual bool IsOpaque() { return false; }
    static float GetFenceMeterValue();
    EIFenceWall(TileWallsSegment& seg, CTilePt& tile, WallStyle style);

    static int m_nInstances;
};

class ERoomWall
{
public:
    virtual ~ERoomWall();
    virtual void SafeDelete() { delete this; }
    virtual bool IsWallsOpaque(int player);
    virtual bool CalWallsOpaque(int player);
    virtual float CalShortDistToCam(int player);
    static float GetWallMeterValue(int& totalRooms);
    void* operator new(size_t size);
    void operator delete(void* ptr);
    ERoomWall(TileWallsSegment theSeg, DiagonalSideSelector side, CTilePt& thePt, bool doAlloc);
    static void GetWallDims(TileWallsSegment seg, DiagonalSideSelector side, EVec3& v0, EVec3& v1);
    void SetWallUpDownMode(EWallUpDownStateType mode, bool bForceUpdate);
    void AddTile(const CTilePt& tilePt,
                 TileWalls& walls,
                 TileWallsSegment seg,
                 DiagonalSideSelector side,
                 bool doAlloc);
    void DrawWall(ERC* prc);
    static void getWallNormalOnSideOfCursor(const EVec3& v0, const EVec3& v1, const EVec2&, EVec2& vNorm);
    float GetDistToCursor(const EVec2& vCursorPos);
    int DrawWallpaperPreview(ERC* prc, const EVec2& vCursorPos);
    int CountWalls();
    bool HasSegment(TileWallsSegment seg, CTilePt& c0, CTilePt& c1) const;
    int DeleteWallAtTile(CTilePt& tile);
    void RemoveWallsFromWorld();
    EIWallPart* GetWallAtTile(CTilePt& tile);
    ERoomWall() : m_wallInstances(true)
    {
        m_isWallsOpaque[0] = false;
        m_isWallsOpaque[1] = false;
        m_shortDistToCam[0] = 0.0f;
        m_shortDistToCam[1] = 0.0f;
    }

    CTilePt m_c0;
    CTilePt m_c1;
    EVec3 m_vNormal;
    TNodeList<EIWallPart*> m_wallInstances;
    TileWallsSegment m_seg;
    DiagonalSideSelector m_side;
    unsigned short m_roomId;
    bool m_isWallsOpaque[2];
    float m_shortDistToCam[2];

    static unsigned int m_wallCount;
    static unsigned int m_tileCount;
};

class EFenceWall : public ERoomWall
{
public:
    virtual void SafeDelete() { delete this; }
    virtual bool IsWallsOpaque(int) { return false; }
    virtual bool CalWallsOpaque(int p) { return m_isWallsOpaque[p]; }
    EFenceWall(TileWallsSegment& theSeg, CTilePt& thePt, WallStyle style);
};

class ERoom
{
public:
    enum WallListIndex
    {
        kWallListBottomLeft = 0,
        kWallListBottomRight = 1,
        kWallListTopRight = 2,
        kWallListTopLeft = 3,
        kWallListHorizDiagTop = 4,
        kWallListHorizDiagBottom = 5,
        kWallListVertDiagLeft = 6,
        kWallListVertDiagRight = 7,
        kWallListFences = 8
    };

    static const int kNumWallDirections = 8;
    static const int kNumWallLists = kNumWallDirections + 1;
    static const int kMaxInsideRooms = 20;

public:
    ERoom();
    ~ERoom();
    void InitRoomLookupTab();
    int GetNumWalls(unsigned short room);
    int DrawWallpaperPreview(ERC* prc, unsigned short room, const EVec2& vCursorPos);
    TNodeList<ERoomWall*>* GetWallListByDirection(int dir);
    bool IsRoomWallsOpaque(int room, int player);
    float GetRoomShortDistToCam(int room, int player);
    float GetRoomAlpha(int room, int player);
    void CalAllRoomOpaque(int player);
    bool IsRoomRoofOpaque(int room, int player);
    void CalRoofOpaque(int player);
    void CalShortDistToCam(int player);
    void SetWallState(EWallUpDownStateType state);
    void UpdateWallFade(int player);
    void Init();
    void ProcStandardWalls(bool row, int& wallcount, int& tilecount, bool doAlloc);
    void ProcDiagonalWalls(int& wallcount, int& tilecount, bool doAlloc);
    void ProcessCell(TNodeList<ERoomWall*>& curList,
                     ERoomWallPtr& curEWall,
                     CTilePt& thePt,
                     TileWallsSegment theSeg,
                     DiagonalSideSelector side,
                     TileWalls& walls,
                     int segidx,
                     int& wallcount,
                     int& tilecount,
                     bool doAlloc);
    ERoomWallBuildReturnCode PreviewWallBuild(bool testFences);
    ERoomWall* FindWallContainingSegment(TNodeList<ERoomWall*>& list,
                                         TileWallsSegment seg,
                                         CTilePt& c0,
                                         CTilePt& c1) const;
    EIWallPart* GetWallFromTileAndSegment(TileWallsSegment seg, CTilePt& c0) const;
    void DeleteERoomWallContainingSegment(TileWallsSegment seg, CTilePt& c0, CTilePt& c1);
    static int DeleteWallAtTile(const CTilePt& inTile, TileWalls& theWalls, TileWallsSegment theSeg);
    static bool KillArchitecturalObject(const CTilePt& pt, TileWallsSegment seg, int& ObjectId, bool doKill);

    bool m_bInit;

    static WallFadeParms* s_wallFadeParms;
    static WallFadeParms s_wallFadeParmsDC;
    static WallFadeParms s_wallFadeParmsClassic;

protected:
    TNodeList<ERoomWall*> m_kBottomLeftWalls;
    TNodeList<ERoomWall*> m_kBottomRightWalls;
    TNodeList<ERoomWall*> m_kTopRightWalls;
    TNodeList<ERoomWall*> m_kTopLeftWalls;
    TNodeList<ERoomWall*> m_kHorizDiagWallskTop;
    TNodeList<ERoomWall*> m_kHorizDiagWallskBottom;
    TNodeList<ERoomWall*> m_kVertDiagWallskLeft;
    TNodeList<ERoomWall*> m_kVertDiagWallskRight;
    TNodeList<ERoomWall*> m_fenceWalls;
    TNodeList<ERoomWall*>* m_listTab[kNumWallLists];
    TRedBlackTree<int, TNodeList<ERoomWall*>*> m_roomLookup;
    TRedBlackTree<int, ERoomOcclude*> m_roomOcclude;
    float m_occlusionFadeBeginDist;
    float m_occlusionFadeEndDist;
};

class ERoomWallPtr
{
public:
    ERoomWallPtr() { pCurEWall = NULL; }
    ~ERoomWallPtr() { pCurEWall = NULL; }
    void Delete()
    {
        if (pCurEWall)
            pCurEWall->SafeDelete();
        pCurEWall = NULL;
    }
    ERoomWall* GetPtr() const { return pCurEWall; }

    void SetPtr(ERoomWall* p) { pCurEWall = p; }

private:
    ERoomWall* pCurEWall;
};

WallTypes _kBottomLeftWallsEndCapTest(const CTilePt& point,
                                      const TileWalls& thisTile,
                                      TileWallsSegment,
                                      DiagonalSideSelector);
WallTypes _kTopRightWallsEndCapTest(const CTilePt& point,
                                    const TileWalls& thisTile,
                                    TileWallsSegment,
                                    DiagonalSideSelector);
WallTypes _kBottomRightWallsEndCapTest(const CTilePt& point,
                                       const TileWalls& thisTile,
                                       TileWallsSegment,
                                       DiagonalSideSelector);
WallTypes _kTopLeftWallsEndCapTest(const CTilePt& point,
                                   const TileWalls& thisTile,
                                   TileWallsSegment,
                                   DiagonalSideSelector);
WallTypes _kHorizDiagWallskTopEndCapTest(const CTilePt& point,
                                         const TileWalls& thisTile,
                                         TileWallsSegment,
                                         DiagonalSideSelector);
WallTypes _kHorizDiagWallskBottomEndCapTest(const CTilePt& point,
                                            const TileWalls& thisTile,
                                            TileWallsSegment,
                                            DiagonalSideSelector);
WallTypes _kVertDiagWallskRightEndCapTest(const CTilePt& point,
                                          const TileWalls& thisTile,
                                          TileWallsSegment,
                                          DiagonalSideSelector);
WallTypes _kVertDiagWallskLeftEndCapTest(const CTilePt& point,
                                         const TileWalls& thisTile,
                                         TileWallsSegment,
                                         DiagonalSideSelector);
void WallLocation(unsigned int id, bool, short& loc, short& lightLoc);
extern WallTypes (*_wallEndCapFnTab[ERoom::kNumWallDirections])(const CTilePt&,
                                                                const TileWalls&,
                                                                TileWallsSegment,
                                                                DiagonalSideSelector);
extern bool (*_WallSplitTestFnTab[kNumTileWallsSegments])(TileWalls&, CTilePt&);
extern TileWallsSegment _segTab[kNumTileWallsSegments];
#endif
