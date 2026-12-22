#include "target/game/simulator/core/motivecurve.h"
#include "target/game/simulator/utility/tautoptr.h"
#include "target/game/simulator/utility/strset.h"

void MotiveCurveSet::LoadFromFile(unsigned int fileID, short id)
{
    AUTOPTR<StringSet> newPoints;
    newPoints.CreateInstance();
    newPoints->LoadRes(fileID, id);
    size();
    newPoints->Count(-1);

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
