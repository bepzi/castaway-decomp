#include "target/game/simulator/core/ctilept.h"

CTilePt CTilePt::sDirections[kMaxDir + 1] = {
    CTilePt(0, -1, 0),  CTilePt(0, 1, 0), CTilePt(-1, 0, 0), CTilePt(1, 0, 0),
    CTilePt(-1, -1, 0), CTilePt(1, 1, 0), CTilePt(1, -1, 0), CTilePt(-1, 1, 0),
};

CTilePt::CTilePt(const EVec3& v)
{
    mX = v.x;
    mY = v.y;
    mLevel = 1;
}

EVec3 CTilePt::GetEVec3() const { return EVec3(mX, mY, mLevel); }

EVec3 CTilePt::GetEVec3M() const { return EVec3(mY, mX, mLevel); }

float CTilePt::GetXf() const { return mX; }

float CTilePt::GetYf() const { return mY; }

CTilePt::CTilePt() { mLevel = 0; }

CTilePt::CTilePt(const CTilePt& pt)
{
    mX = pt.mX;
    mY = pt.mY;
    mLevel = pt.mLevel;
}

CTilePt::CTilePt(const FTilePt& in, int inLevel)
{
    mX = in.x.Integer();
    mY = in.y.Integer();
    mLevel = inLevel;
}

CTilePt::CTilePt(const CTilePt& pt, int inLevel)
{
    mX = pt.mX;
    mY = pt.mY;
    mLevel = inLevel;
}

CTilePt::CTilePt(int x, int y, int level)
{
    mX = x;
    mY = y;
    if (mX != x)
    {
        mX = 0;
    }
    if (mY != y)
    {
        mY = 0;
    }

    mLevel = level;
}

CTilePt::CTilePt(float x, float y, int level)
{
    mX = x;
    mY = y;
    if (mX != (int)x)
    {
        mX = 0;
    }
    if (mY != (int)y)
    {
        mY = 0;
    }

    mLevel = level;
}

CTilePt::CTilePt(eCTilePtDir dir, int inLevel)
{
    *this = sDirections[dir];
    mLevel = inLevel;
}

CTilePt::~CTilePt() {}

CTilePt& CTilePt::operator=(const CTilePt& pt)
{
    mX = pt.mX;
    mY = pt.mY;
    mLevel = pt.mLevel;
    return *this;
}

bool CTilePt::operator==(const CTilePt& pt) const { return pt.mX == mX && pt.mY == mY; }

bool CTilePt::operator!=(const CTilePt& pt) const { return pt.mX != mX || pt.mY != mY; }

bool CTilePt::operator<(const CTilePt& pt) const { return mX < pt.mX || (mX == pt.mX && mY < pt.mY); }

CTilePt& CTilePt::operator+=(const CTilePt& pt)
{
    mX += pt.mX;
    mY += pt.mY;
    return *this;
}

CTilePt& CTilePt::operator-=(const CTilePt& pt)
{
    mX -= pt.mX;
    mY -= pt.mY;
    return *this;
}

CTilePt CTilePt::operator+(const CTilePt& pt) const { return CTilePt(mX + pt.mX, mY + pt.mY, mLevel); }

CTilePt CTilePt::operator-(const CTilePt& pt) const { return CTilePt(mX - pt.mX, mY - pt.mY, mLevel); }

int CTilePt::GetRow() const { return mX + mY; }

int CTilePt::GetColumn() const { return mX - mY; }

bool CTilePt::operator>(const CTilePt& pt) const
{
    if (pt.mX == mX)
    {
        return pt.mY < mY;
    }
    return pt.mX < mX;
}

bool CTilePt::operator<=(const CTilePt& pt) const { return !(*this > pt); }

bool CTilePt::operator>=(const CTilePt& pt) const { return !(pt > *this); }

FTilePt CTilePt::ToFTilePt() const
{
    FTilePt aPt;
    aPt.x.SetInteger(mX);
    aPt.x.SetFrac(kHalfTileFracs);
    aPt.y.SetInteger(mY);
    aPt.y.SetFrac(kHalfTileFracs);
    return aPt;
}

int CTilePt::GetX() const { return mX; }

int CTilePt::GetY() const { return mY; }

void CTilePt::Get(int* x, int* y) const
{
    *x = mX;
    *y = mY;
}

void CTilePt::Get(int* x, int* y, int* level) const
{
    *x = mX;
    *y = mY;
    *level = mLevel;
}

int CTilePt::SetX(int x) { return mX = x; }

int CTilePt::SetY(int y) { return mY = y; }

void CTilePt::Set(int x, int y)
{
    mX = x;
    mY = y;
}

void CTilePt::Set(int x, int y, int level)
{
    mX = x;
    mY = y;
    mLevel = level;
}

void CTilePt::Set(const FTilePt& in)
{
    mX = in.x.Integer();
    mY = in.y.Integer();
}

void CTilePt::Set(float x, float y, int level)
{
    mLevel = level;
    mX = x;
    mY = y;
}

int CTilePt::GetLevel() const { return mLevel; }

void CTilePt::SetLevel(int level) { mLevel = level; }

void CTilePt::SetLevel(const CTilePt& pt) { mLevel = pt.mLevel; }

eCTilePtDir CTilePt::GetExactDirection(const CTilePt& origin, const CTilePt& end)
{
    int delta_row = end.GetRow() - origin.GetRow();
    int delta_column = end.GetColumn() - origin.GetColumn();
    int delta_x = end.GetX() - origin.GetX();
    int delta_y = end.GetY() - origin.GetY();

    if (delta_x == 0)
    {
        if (delta_y < 0)
        {
            return kNE;
        }
        if (delta_y > 0)
        {
            return kSW;
        }
    }
    else if (delta_y == 0)
    {
        return delta_x < 0 ? kNW : kSE;
    }
    else if (delta_column == 0)
    {
        return delta_row < 0 ? kN : kS;
    }
    else if (delta_row == 0)
    {
        return delta_column < 0 ? kW : kE;
    }
    return kNone;
}

eCTilePtDir CTilePt::GetTileDirection(const CTilePt& origin, const CTilePt& end)
{
    eCTilePtDir dir;
    if (origin == end)
    {
        return kNone;
    }

    int o_x = origin.GetX();
    int o_y = origin.GetY();
    int e_x = end.GetX();
    int e_y = end.GetY();
    int delta_x = e_x - o_x;
    int delta_y = e_y - o_y;
    int end_row = end.GetRow();
    int end_column = end.GetColumn();
    int orig_row = origin.GetRow();
    int orig_column = origin.GetColumn();

    int abs_x = EABS(delta_x);
    int abs_y = EABS(delta_y);
    int diff_cols = EABS(end_column - orig_column) / 2;
    int diff_rows = EABS(end_row - orig_row) / 2;

    if (abs_x < abs_y && abs_x <= diff_cols && abs_x <= diff_rows)
    {
        if (delta_y < 0)
        {
            dir = kNE;
        }
        else
        {
            dir = kSW;
        }
    }
    else if (abs_y < abs_x && abs_y <= diff_cols && abs_y <= diff_rows)
    {
        if (delta_x < 0)
        {
            dir = kNW;
        }
        else
        {
            dir = kSE;
        }
    }
    else if (diff_cols < abs_x && diff_cols < abs_y && diff_cols < diff_rows)
    {
        if (end_row < orig_row)
        {
            dir = kN;
        }
        else
        {
            dir = kS;
        }
    }
    else
    {
        dir = kE;
        if (end_column < orig_column)
        {
            dir = kW;
        }
    }

    return dir;
}
