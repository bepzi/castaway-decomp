#ifndef TARGET_GAME_SIMULATOR_UTILITY_IRECT_H
#define TARGET_GAME_SIMULATOR_UTILITY_IRECT_H

class IPoint
{
public:
    IPoint() {}
    IPoint(int a, int b)
    {
        x = a;
        y = b;
    }

    ~IPoint() {}

    int x;
    int y;
};

class IRect
{
public:
    IRect() {}
    ~IRect() {}
    void Set(int a, int b, int c, int d)
    {
        left = a;
        top = b;
        right = c;
        bottom = d;
    }
    void Offset(int a, int b)
    {
        top += b;
        bottom += b;
        left += a;
        right += a;
    }
    void Inflate(int a, int b)
    {
        left -= a;
        right += a;
        top -= b;
        bottom += b;
    }
    bool IsEmpty() const
    {
        if (top >= bottom || left >= right)
            return true;
        return false;
    }
    bool PointIn(IPoint pt)
    {
        bool result = false;
        if (pt.x >= left && pt.x < right && pt.y >= top && pt.y < bottom)
            result = true;
        return result;
    }
    bool IsContained(const IRect* r) const;
    bool Intersect(const IRect* rect1, const IRect* rect2);

    int top;
    int left;
    int bottom;
    int right;
};

#endif
