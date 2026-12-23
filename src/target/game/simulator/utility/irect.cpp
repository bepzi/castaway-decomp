#include "target/game/simulator/utility/irect.h"

bool IRect::IsContained(const IRect* r) const
{
    if (bottom <= r->bottom && top >= r->top && left >= r->left && right <= r->right)
        return true;
    return false;
}

bool IRect::Intersect(const IRect* rect1, const IRect* rect2)
{
    const IRect* pTop;
    const IRect* pBottom;
    const IRect* pLeft;
    const IRect* pRight;

    if ((rect1->IsEmpty() && rect1->IsContained(rect2)) || (rect2->IsEmpty() && rect2->IsContained(rect1)))
    {
        top = 0;
        bottom = 0;
        right = 0;
        left = 0;
        return false;
    }

    bool result = false;
    if (rect1->top < rect2->top)
    {
        pTop = rect1;
        pBottom = rect2;
    }
    else
    {
        pTop = rect2;
        pBottom = rect1;
    }

    if (rect1->left < rect2->left)
    {
        pLeft = rect1;
        pRight = rect2;
    }
    else
    {
        pLeft = rect2;
        pRight = rect1;
    }

    if (pTop->bottom <= pBottom->top || pLeft->right <= pRight->left)
    {
        top = 0;
        bottom = 0;
        right = 0;
        left = 0;
    }
    else
    {
        left = pRight->left;
        top = pBottom->top;
        right = pLeft->right < pRight->right ? pLeft->right : pRight->right;
        bottom = pTop->bottom < pBottom->bottom ? pTop->bottom : pBottom->bottom;
        result = true;
    }

    return result;
}
