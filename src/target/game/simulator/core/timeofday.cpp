#include "target/game/simulator/core/timeofday.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/simulator/core/globs.h"

const short GameTime::DaysInAMonth = 28;
const short GameTime::MonthsInAYear = 12;
const short GameTime::HoursInADay = 24;
const short GameTime::MinutesInAnHour = 60;
const short GameTime::SecondsInAMinute = 60;
const int GameTime::SecondsInAnHour = 3600;
const int GameTime::SecondsInADay = 86400;
const short GameTime::EpochMonth = 1;
const short GameTime::EpochDay = 1;
const short GameTime::EpochHour = 0;
const short GameTime::EpochMinute = 0;
const short GameTime::EpochSecond = 0;
const short GameTime::GameStartYear = 2000;
const short GameTime::GameStartMonth = 1;
const short GameTime::GameStartDay = 1;
const short GameTime::GameStartHour = 9;
const short GameTime::GameStartMinute = 0;
const short GameTime::GameStartSecond = 0;

GameTime::GameTime() { m_nSecondsSinceEpoch = 0; }

GameTime::GameTime(const GameTime& other) { m_nSecondsSinceEpoch = other.m_nSecondsSinceEpoch; }

GameTime::GameTime(const int& secs) { m_nSecondsSinceEpoch = secs; }

void GameTime::SetTime(short year, short month, short day, short hour, short minute, short second)
{
    m_nSecondsSinceEpoch = (year - EpochYear) * SecondsInAYear + (month - EpochMonth) * SecondsInAMonth +
                           (day - EpochDay) * SecondsInADay + hour * SecondsInAnHour + minute * SecondsInAMinute +
                           second;
}

void GameTime::AddTime(short year, short month, short day, short hour, short minute, short second)
{
    m_nSecondsSinceEpoch += year * SecondsInAYear + month * SecondsInAMonth + day * SecondsInADay +
                            hour * SecondsInAnHour + minute * SecondsInAMinute + second;
}

void GameTime::GetTimeParts(short& year, short& month, short& day, short& hour, short& minute, short& second)
{
    int tsec = m_nSecondsSinceEpoch;
    int t = tsec / SecondsInAYear;
    tsec -= t * SecondsInAYear;
    year = t + EpochYear;

    int m = tsec / SecondsInAMonth;
    tsec -= m * SecondsInAMonth;
    month = m + EpochMonth;

    int d = tsec / SecondsInADay;
    tsec -= d * SecondsInADay;
    day = d + EpochDay;

    int h = tsec / SecondsInAnHour;
    hour = h;
    tsec -= h * SecondsInAnHour;

    int mi = tsec / SecondsInAMinute;
    minute = mi;
    tsec -= mi * SecondsInAMinute;
    second = tsec;
}

void GameTime::SetToCurrentTime()
{
    cSimulator* pSimulator = GetSimulator();
    if (pSimulator)
    {
        m_nSecondsSinceEpoch = (pSimulator->GetGlobal(cSimulator::kSimGlobalYear) - EpochYear) * SecondsInAYear +
                               (pSimulator->GetGlobal(cSimulator::kSimGlobalMonth) - EpochMonth) * SecondsInAMonth +
                               (pSimulator->GetGlobal(cSimulator::kSimGlobalDay) - EpochDay) * SecondsInADay +
                               pSimulator->GetGlobal(cSimulator::kSimGlobalHour) * SecondsInAnHour +
                               pSimulator->GetGlobal(cSimulator::kSimGlobalMinute) * SecondsInAMinute +
                               pSimulator->GetGlobal(cSimulator::kSimGlobalSecond);
    }
    else
    {
        m_nSecondsSinceEpoch = 0;
    }
}

int GameTime::GetDeltaSeconds(GameTime other) { return other.m_nSecondsSinceEpoch - m_nSecondsSinceEpoch; }

GameTime GameTime::Now()
{
    GameTime now;
    now.SetToCurrentTime();
    return now;
}

GameTime GameTime::GetGameStartTime()
{
    GameTime start;
    start.SetTime(GameStartYear, GameStartMonth, GameStartDay, GameStartHour, GameStartMinute, GameStartSecond);
    return start;
}

float GameTime::GetTimeInHours()
{
    short nCurrentYear;
    short nCurrentMonth;
    short nCurrentDay;
    short nCurrentHour;
    short nCurrentMinute;
    short nCurrentSecond;
    GetTimeParts(nCurrentYear, nCurrentMonth, nCurrentDay, nCurrentHour, nCurrentMinute, nCurrentSecond);
    float fTimeInHours = nCurrentHour + nCurrentMinute / (float)MinutesInAnHour;
    fTimeInHours += nCurrentSecond / (float)SecondsInAnHour;
    return fTimeInHours;
}
