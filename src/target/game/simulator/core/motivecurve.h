#ifndef TARGET_GAME_SIMULATOR_CORE_MOTIVECURVE_H
#define TARGET_GAME_SIMULATOR_CORE_MOTIVECURVE_H

#include "target/game/simulator/core/piecewise.h"
#include "common/base/e_standard_macros.h"

class MotiveCurve;
class StringSet;

class MotiveCurve : public PiecewiseFn
{
public:
    MotiveCurve() { fMotive = -1; }
    void SetMotive(int motive) { fMotive = motive; }
    int GetMotive() const { return fMotive; }

private:
    int fMotive;
};

class MotiveCurveSet
{
public:
    MotiveCurveSet(MotiveCurve* curves, int numCurves) : fCurves(curves), fNumCurves(numCurves) {}
    int size() const { return fNumCurves; }
    MotiveCurve* begin() { return fCurves; }
    MotiveCurve* end() { return fCurves + fNumCurves; }
    MotiveCurve& operator[](int i) { return fCurves[i]; }
    void LoadFromFile(unsigned int fileID, short id);
    bool LoadFromStringSet(StringSet* points);

protected:
    MotiveCurve* fCurves;
    int fNumCurves;
};

template <int N>
class MotiveCurveArray : public MotiveCurveSet
{
public:
    MotiveCurveArray() : MotiveCurveSet(fCurveArray, N) {}

private:
    MotiveCurve fCurveArray[N];
};

class MotiveCurveTable : public MotiveCurveSet
{
public:
    MotiveCurveTable(int numCurves, int maxPoints) : MotiveCurveSet(NULL, numCurves)
    {
        fCurves = new MotiveCurve[numCurves];
        for (int i = 0; i < numCurves; i++)
        {
            fCurves[i].SetMaxPoints(maxPoints);
            fCurves[i].SetMotive(i);
        }
    }
    ~MotiveCurveTable() { SAFE_DELETE_ARR(fCurves); }
};

#endif
