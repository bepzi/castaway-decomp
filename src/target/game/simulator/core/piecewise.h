#ifndef TARGET_GAME_SIMULATOR_CORE_PIECEWISE_H
#define TARGET_GAME_SIMULATOR_CORE_PIECEWISE_H
#include "piecewisept.h"

class PiecewisePt;

class PiecewiseFn
{
public:
    void UpdateReciprocals()
    {
        int i;
        for (i = 0; i < fNumPoints - 1; i++)
        {
            fReciprocals[i] = 1.0f / (fPoints[i + 1].fX - fPoints[i].fX);
        }
    }
    float GetValue(float x) const
    {
        int i;
        float diff;
        if (fNumPoints == 0)
        {
            return 0.0f;
        }

        diff = 0.0f;
        for (i = fNumPoints - 1; i >= 0; i--)
        {
            diff = x - fPoints[i].fX;
            if (diff > 0.0f)
            {
                break;
            }
        }

        if (i == fNumPoints - 1)
        {
            return fPoints[i].fY;
        }
        if (i == -1)
        {
            return fPoints[0].fY;
        }

        diff *= fReciprocals[i];
        diff *= fPoints[i + 1].fY - fPoints[i].fY;
        diff += fPoints[i].fY;
        return diff;
    }
    PiecewiseFn();
    ~PiecewiseFn();
    void Reset();
    void SetMaxPoints(int maxPoints);
    void AddPoint(const PiecewisePt& inPt);
    void AddPointsFromText(const char* text);

private:
    PiecewisePt* fPoints;
    float* fReciprocals;
    int fNumPoints;
    int fMaxPoints;
};

#endif
