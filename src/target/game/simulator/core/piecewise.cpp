#include "target/game/simulator/core/piecewise.h"
#include "target/game/simulator/core/piecewisept.h"
#include "common/base/stdio/ea_printf.h"

static const int kMaxPointTextLength = 256;

PiecewiseFn::PiecewiseFn()
{
    fNumPoints = 0;
    fMaxPoints = 0;
    fPoints = NULL;
    fReciprocals = NULL;
}

PiecewiseFn::~PiecewiseFn() { SetMaxPoints(0); }

void PiecewiseFn::Reset() { fNumPoints = 0; }

void PiecewiseFn::SetMaxPoints(int maxPoints)
{
    if (fPoints)
    {
        delete[] fPoints;
    }
    fPoints = NULL;

    if (fReciprocals)
    {
        delete[] fReciprocals;
    }
    fReciprocals = NULL;

    fNumPoints = 0;
    fMaxPoints = maxPoints;

    if (maxPoints > 0)
    {
        fPoints = new PiecewisePt[maxPoints];
        fReciprocals = new float[fMaxPoints - 1];
    }
    else
    {
        fMaxPoints = 0;
    }
}

void PiecewiseFn::AddPoint(const PiecewisePt& inPt)
{
    if (fNumPoints == fMaxPoints)
    {
        return;
    }

    int newIndex = 0;
    for (int i = 0; i < fNumPoints; i++)
    {
        if (fPoints[i].fX == inPt.fX)
        {
            return;
        }

        if (inPt.fX < fPoints[i].fX)
        {
            newIndex = i;
            break;
        }

        newIndex = i + 1;
    }

    fNumPoints++;
    for (int j = fNumPoints - 1; j >= newIndex + 1; j--)
    {
        fPoints[j] = fPoints[j - 1];
    }

    fPoints[newIndex] = inPt;
    UpdateReciprocals();
}

void PiecewiseFn::AddPointsFromText(const char* text)
{
    const char* scan = text;
    char point[kMaxPointTextLength];
    int x;
    int y;
    PiecewisePt newPoint;

    for (;;)
    {
        while (*scan != 0 && *scan != '(')
        {
            scan++;
        }

        int len = 0;
        while (scan[len] != 0 && scan[len] != ')')
        {
            len++;
        }
        if (len == 0 || scan[len] == 0)
        {
            break;
        }

        len++;
        for (int cnt = 0; cnt < len; cnt++)
        {
            point[cnt] = scan[cnt];
        }
        point[len] = 0;

        int valsRead = Sscanf(point, "(%d;%d)", &x, &y);
        if (valsRead == 2)
        {
            newPoint.fX = x;
            newPoint.fY = y;
            AddPoint(newPoint);
        }
        scan += len;
    }
}
