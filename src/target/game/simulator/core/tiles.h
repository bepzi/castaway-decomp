#ifndef TARGET_GAME_SIMULATOR_CORE_TILES_H
#define TARGET_GAME_SIMULATOR_CORE_TILES_H

#include "common/base/core/e_vec2.h"
#include "common/base/core/e_vec3.h"
#include "target/game/simulator/utility/irect.h"

struct FInt;
class FTilePt;
class IPoint;
class IRect;
enum TileDirection
{
    kTileDirectionNorth,
    kTileDirectionNorthEast,
    kTileDirectionEast,
    kTileDirectionSouthEast,
    kTileDirectionSouth,
    kTileDirectionSouthWest,
    kTileDirectionWest,
    kTileDirectionNorthWest,

    kTileDirectionCount
};

#define TILE_DIRECTION_MASK 7

static const int kTileFracBits = 4;
static const int kFracsPerTile = 1 << kTileFracBits;
static const int kTileFracMask = kFracsPerTile - 1;
static const int kHalfTileFracs = kFracsPerTile / 2;
static const int kFracsPerTileSquared = kFracsPerTile * kFracsPerTile;

struct FInt
{
    FInt() {}

    int Frac() const { return whole & kTileFracMask; }

    int Integer() const { return whole >> kTileFracBits; }

    void SetFrac(int frac)
    {
        whole &= ~kTileFracMask;
        whole |= frac & kTileFracMask;
    }
    void SetInteger(int i) { whole = (i << kTileFracBits) | (whole & kTileFracMask); }
    float ToFloat() const
    {
        float f = whole;
        f *= 1.0f / kFracsPerTile;
        return f;
    }
    void SetFromFloat(const float& f) { whole = kFracsPerTile * f; }
    bool operator==(const FInt& o) const { return whole == o.whole; }

    int whole;
};

class FTilePt
{
public:
    FTilePt() {}

    bool operator!=(const FTilePt& inPt) const { return !(*this == inPt); }

    void SetWholePoint(const IPoint& p)
    {
        x.whole = p.x;
        y.whole = p.y;
    }

    FTilePt(int inX, int inY) { Set(inX, inY); }
    FTilePt(const FTilePt& pt1, const FTilePt& pt2, float t)
    {
        // t is NaN when TileList::FindNearestPoint meets a zero-length segment
        x.whole = 0.5f + (pt1.x.whole + t * (pt2.x.whole - pt1.x.whole));
        y.whole = 0.5f + (pt1.y.whole + t * (pt2.y.whole - pt1.y.whole));
    }
    bool operator==(const FTilePt& inPt) const { return x == inPt.x && y == inPt.y; }
    void Set(const FInt& _x, const FInt& y)
    {
        x = _x;
        this->y = y;
    }
    void Set(const FTilePt& other)
    {
        x = other.x;
        y = other.y;
    }
    void Set(int _x, int _y)
    {
        x.SetInteger(_x);
        x.SetFrac(0);
        y.SetInteger(_y);
        y.SetFrac(0);
    }

    FTilePt(int direction);
    int SquareDist(const FTilePt& p) const
    {
        int xs = p.x.whole - x.whole;
        xs *= xs;
        int ys = p.y.whole - y.whole;
        ys *= ys;
        return xs + ys;
    }

    FTilePt& operator+=(const FTilePt& o)
    {
        x.whole += o.x.whole;
        y.whole += o.y.whole;
        return *this;
    }

    FTilePt& operator-=(const FTilePt& o)
    {
        x.whole -= o.x.whole;
        y.whole -= o.y.whole;
        return *this;
    }

    FTilePt& operator*=(int n)
    {
        x.whole *= n;
        y.whole *= n;
        return *this;
    }

    void CenterOnTile()
    {
        x.SetFrac(kHalfTileFracs);
        y.SetFrac(kHalfTileFracs);
    }

    EVec2 ToWorldSpace2() const { return EVec2(y.ToFloat(), x.ToFloat()); }

    EVec3 ToWorldSpace3() const { return EVec3(y.ToFloat(), x.ToFloat(), 0.0f); }

    int GetWholeXDelta(const FTilePt& o) const
    {
        int xdel = x.whole - o.x.whole;
        if (xdel >= 0)
        {
            return xdel;
        }
        return -xdel;
    }
    int GetWholeYDelta(const FTilePt& o) const
    {
        int ydel = y.whole - o.y.whole;
        if (ydel >= 0)
        {
            return ydel;
        }
        return -ydel;
    }
    void GetWholePoint(IPoint* p) const
    {
        p->x = x.whole;
        p->y = y.whole;
    }
    int GetApproximateDirection(const FTilePt& o) const
    {
        int xinc = o.x.whole - x.whole;
        int yinc = o.y.whole - y.whole;
        int dir;
        int x;
        if (xinc < 0)
        {
            x = -xinc;
        }
        else
        {
            x = xinc;
        }

        int y;
        if (yinc < 0)
        {
            y = -yinc;
        }
        else
        {
            y = yinc;
        }

        if (y > x * 2)
        {
            dir = kTileDirectionSouth;
        }
        else if (x > y * 2)
        {
            dir = kTileDirectionEast;
        }
        else
        {
            dir = kTileDirectionSouthEast;
        }

        if (xinc < 0)
        {
            switch (dir)
            {
                case kTileDirectionEast:
                    dir = kTileDirectionWest;
                    break;
                case kTileDirectionSouthEast:
                    dir = kTileDirectionSouthWest;
                    break;
            }
        }

        if (yinc < 0)
        {
            switch (dir)
            {
                case kTileDirectionSouthEast:
                    dir = kTileDirectionNorthEast;
                    break;
                case kTileDirectionSouth:
                    dir = kTileDirectionNorth;
                    break;
                case kTileDirectionSouthWest:
                    dir = kTileDirectionNorthWest;
                    break;
            }
        }

        return dir;
    }
    int GetApproximateDirection() const
    {
        FTilePt origin(0, 0);
        return origin.GetApproximateDirection(*this);
    }

    FInt x;
    FInt y;
};

class FTileRect
{
public:
    FTileRect() {}
    void SetWhole(int a, int b, int c, int d)
    {
        left.whole = a;
        top.whole = b;
        right.whole = c;
        bottom.whole = d;
    }
    void Set(int l, int t, int r, int b)
    {
        left.whole = l << kTileFracBits;
        top.whole = t << kTileFracBits;
        right.whole = r << kTileFracBits;
        bottom.whole = b << kTileFracBits;
    }
    bool Sect(const FTileRect& o) const
    {
        if (top.whole >= o.bottom.whole)
            return false;
        if (bottom.whole <= o.top.whole)
            return false;
        if (left.whole >= o.right.whole)
            return false;
        return right.whole > o.left.whole;
    }
    bool ContainsPt(const FTilePt& pt) const
    {
        if (pt.x.whole < right.whole && pt.x.whole >= left.whole && pt.y.whole < bottom.whole &&
            pt.y.whole >= top.whole)
        {
            return true;
        }
        return false;
    }
    void GetWholeRect(IRect* r) const
    {
        r->top = top.whole;
        r->left = left.whole;
        r->bottom = bottom.whole;
        r->right = right.whole;
    }
    void Rotate(int dir)
    {
        switch (dir)
        {
            case kTileDirectionEast:
            {
                FInt oldLeft = left;
                left.whole = -bottom.whole;
                bottom.whole = right.whole;
                right.whole = -top.whole;
                top.whole = oldLeft.whole;
                break;
            }

            case kTileDirectionSouth:
            {
                FInt temp = left;
                left.whole = -right.whole;
                right.whole = -temp.whole;
                temp = bottom;
                bottom.whole = -top.whole;
                top.whole = -temp.whole;
                break;
            }

            case kTileDirectionWest:
            {
                FInt oldLeft = left;
                left.whole = top.whole;
                top.whole = -right.whole;
                right.whole = bottom.whole;
                bottom.whole = -oldLeft.whole;
                break;
            }

            case kTileDirectionNorth:
                break;
        }
    }
    FTileRect& operator+=(const FTilePt& o)
    {
        left.whole += o.x.whole;
        top.whole += o.y.whole;
        right.whole += o.x.whole;
        bottom.whole += o.y.whole;
        return *this;
    }

    FInt bottom;
    FInt right;
    FInt top;
    FInt left;
};

struct TilePt
{
    TilePt(int p0, int p1)
    {
        x = p0;
        y = p1;
    }

    int x;
    int y;
};

inline void OffsetCoordsInDirection(int dir, int& x, int& y)
{
    switch (dir & TILE_DIRECTION_MASK)
    {
        case kTileDirectionNorthEast:
            x++;
        case kTileDirectionNorth:
            y--;
            break;
        case kTileDirectionSouthEast:
            y++;
        case kTileDirectionEast:
            x++;
            break;
        case kTileDirectionSouthWest:
            x--;
        case kTileDirectionSouth:
            y++;
            break;
        case kTileDirectionNorthWest:
            y--;
        case kTileDirectionWest:
            x--;
            break;
    }
}

inline void OffsetCoordsInDirection(int dir, int& x, int& y, int n)
{
    switch (dir & TILE_DIRECTION_MASK)
    {
        case kTileDirectionNorthEast:
            x += n;
        case kTileDirectionNorth:
            y -= n;
            break;
        case kTileDirectionSouthEast:
            y += n;
        case kTileDirectionEast:
            x += n;
            break;
        case kTileDirectionSouthWest:
            x -= n;
        case kTileDirectionSouth:
            y += n;
            break;
        case kTileDirectionNorthWest:
            y -= n;
        case kTileDirectionWest:
            x -= n;
            break;
    }
}

template <class T>
inline void CardinalRotateCoords(int direction, T& xo, T& yo)
{
    T x0 = xo;
    T y0 = yo;
    yo = 0;
    xo = 0;

    switch (direction & TILE_DIRECTION_MASK)
    {
        case kTileDirectionNorth:
            xo = x0;
            yo = y0;
            break;
        case kTileDirectionEast:
            yo = x0;
            xo = -y0;
            break;
        case kTileDirectionSouth:
            xo = -x0;
            yo = -y0;
            break;
        case kTileDirectionWest:
            xo = y0;
            yo = -x0;
            break;
    }
}

inline FTilePt::FTilePt(int direction)
{
    x.whole = 0;
    y.whole = 0;
    OffsetCoordsInDirection(direction, x.whole, y.whole);
    x.whole <<= kTileFracBits;
    y.whole <<= kTileFracBits;
}

#endif
