#ifndef TARGET_GAME_SIMULATOR_CORE_CTILEPT_H
#define TARGET_GAME_SIMULATOR_CORE_CTILEPT_H

#include "target/game/simulator/core/ctilept_enums.h"
#include "common/base/core/e_vec3.h"
#include "target/game/simulator/core/tiles.h"

class EVec3;
class FTilePt;

class CTilePt
{
public:
    CTilePt(const EVec3& v);
    EVec3 GetEVec3() const;
    EVec3 GetEVec3M() const;
    float GetXf() const;
    float GetYf() const;
    CTilePt();
    CTilePt(const CTilePt& pt);
    CTilePt(const FTilePt& in, int inLevel);
    CTilePt(int x, int y, int level);
    CTilePt(float x, float y, int level);
    CTilePt(eCTilePtDir dir, int inLevel);
    ~CTilePt();

    CTilePt& operator=(const CTilePt& pt);
    bool operator==(const CTilePt& pt) const;
    bool operator!=(const CTilePt& pt) const;

    bool operator<(const CTilePt& pt) const;

    CTilePt& operator+=(const CTilePt& pt);
    CTilePt& operator-=(const CTilePt& pt);

    CTilePt operator+(const CTilePt& pt) const;
    CTilePt operator-(const CTilePt& pt) const;
    int GetRow() const;
    int GetColumn() const;
    FTilePt ToFTilePt() const;
    int GetX() const;
    int GetY() const;
    void Get(int* x, int* y) const;
    int SetX(int x);
    int SetY(int y);
    void Set(int x, int y);
    void Set(int x, int y, int level);
    void Set(float x, float y, int level);
    int GetLevel() const;
    void SetLevel(int level);
    static eCTilePtDir GetTileDirection(const CTilePt& origin, const CTilePt& end);

    signed char mX;
    signed char mY;
    signed char mLevel;

    static CTilePt sDirections[];
};

#endif
