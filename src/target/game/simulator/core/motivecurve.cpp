#include "target/game/simulator/core/motivecurve.h"
#include "common/base/core/e_debug.h"
#include "target/game/simulator/utility/tautoptr.h"
#include "target/game/simulator/utility/strset.h"

void MotiveCurveSet::LoadFromFile(unsigned int fileID, short id)
{
    AUTOPTR<StringSet> newPoints;
    newPoints.CreateInstance();
    newPoints->LoadRes(fileID, id);
    E_ASSERT(newPoints->Count(-1) == size());

    for (int strCnt = 1; strCnt <= size(); strCnt++)
    {
        MotiveCurve& curve = fCurves[strCnt - 1];
        curve.Reset();
        const char* pointsStr = newPoints->GetString(strCnt, -1);
        if (pointsStr)
        {
            curve.AddPointsFromText(pointsStr);
        }
    }
}

bool MotiveCurveSet::LoadFromStringSet(StringSet* points)
{
    if (points->Count(-1) != size())
    {
        return false;
    }

    for (int strCnt = 1; strCnt <= size(); strCnt++)
    {
        MotiveCurve& curve = fCurves[strCnt - 1];
        curve.Reset();
        const char* pointsStr = points->GetString(strCnt, -1);
        if (pointsStr)
        {
            curve.AddPointsFromText(pointsStr);
        }
    }
    return true;
}
