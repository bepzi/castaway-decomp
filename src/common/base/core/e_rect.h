#ifndef COMMON_BASE_CORE_E_RECT_H
#define COMMON_BASE_CORE_E_RECT_H

template <class T>
class TRect
{
public:
    TRect() {}
    TRect(int l, int t, int r, int b) : left(l), top(t), right(r), bottom(b) {}
    TRect(float l, float t, float r, float b) : left(l), top(t), right(r), bottom(b) {}

    bool operator==(const TRect& r) const
    { return left == r.left && top == r.top && right == r.right && bottom == r.bottom; }
    bool operator!=(const TRect& r) const
    { return left != r.left || top != r.top || right != r.right || bottom != r.bottom; }

    TRect(const TRect& r) { *this = r; }

    TRect& operator=(const TRect& r)
    {
        left = r.left;
        top = r.top;
        right = r.right;
        bottom = r.bottom;
        return *this;
    }

    void Set(T l, T t, T r, T b)
    {
        left = l;
        top = t;
        right = r;
        bottom = b;
    }

    T Height() const { return bottom - top; }
    T Width() const { return right - left; }

    T left;
    T top;
    T right;
    T bottom;
};

#endif
