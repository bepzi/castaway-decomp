#ifndef TARGET_GAME_SIMULATOR_CORE_TIMEOFDAY_H
#define TARGET_GAME_SIMULATOR_CORE_TIMEOFDAY_H

#include "target/game/simulator/core/simulator_enums.h"

static const int kDawnHour = 6;
static const int kDayHour = 7;
static const int kDuskHour = 18;
static const int kNightHour = 19;

class GameTime
{
public:
    static const short DaysInAMonth;
    static const short MonthsInAYear;
    static const signed short DaysInAYear = 336;
    static const short HoursInADay;
    static const short MinutesInAnHour;
    static const short SecondsInAMinute;
    static const int SecondsInAnHour;
    static const int SecondsInADay;
    static const int SecondsInAMonth = 2419200;
    static const int SecondsInAYear = 29030400;
    static const signed short EpochYear = 2000;
    static const short EpochMonth;
    static const short EpochDay;
    static const short EpochHour;
    static const short EpochMinute;
    static const short EpochSecond;
    static const short GameStartYear;
    static const short GameStartMonth;
    static const short GameStartDay;
    static const short GameStartHour;
    static const short GameStartMinute;
    static const short GameStartSecond;

public:
    ~GameTime() {}

    GameTime();
    GameTime(const GameTime& other);
    GameTime(const int& secs);
    void SetTime(short year, short month, short day, short hour, short minute, short second);
    void AddTime(short year, short month, short day, short hour, short minute, short second);
    void GetTimeParts(short& year, short& month, short& day, short& hour, short& minute, short& second);
    void SetToCurrentTime();
    int GetElapsedSeconds();
    int GetDeltaSeconds(GameTime other);
    static GameTime Now();
    static GameTime GetGameStartTime();
    static GameTime GetTimeFromNow(short hours, short minutes);
    static bool IsHourBetween(short hour, short startHour, short endHour);
    float GetTimeInHours();
    int GetSecondsSinceEpoch() { return m_nSecondsSinceEpoch; }
    GameTime& operator=(const GameTime& other)
    {
        m_nSecondsSinceEpoch = other.m_nSecondsSinceEpoch;
        return *this;
    }
    GameTime& operator=(const int& seconds)
    {
        m_nSecondsSinceEpoch = seconds;
        return *this;
    }
    GameTime operator+(const int& rhs) const
    {
        GameTime newTime(*this);
        newTime.m_nSecondsSinceEpoch += rhs;
        return newTime;
    }
    GameTime& operator+=(const int& seconds)
    {
        m_nSecondsSinceEpoch += seconds;
        return *this;
    }
    bool operator<(const GameTime& other) { return m_nSecondsSinceEpoch < other.m_nSecondsSinceEpoch; }

    bool operator>=(const GameTime& other) { return m_nSecondsSinceEpoch >= other.m_nSecondsSinceEpoch; }

    operator int() const { return m_nSecondsSinceEpoch; }
    static TimeOfDay ComputeTimeOfDay(int hour)
    {
        if (hour < kDawnHour)
        {
            return kNight;
        }
        if (hour < kDayHour)
        {
            return kDawn;
        }
        if (hour < kDuskHour)
        {
            return kDay;
        }
        if (hour < kNightHour)
        {
            return kDusk;
        }
        return kNight;
    }

private:
    int m_nSecondsSinceEpoch;
};

#endif
