#ifndef TARGET_GAME_SIMULATOR_CORE_MOTIVE_ENUMS_H
#define TARGET_GAME_SIMULATOR_CORE_MOTIVE_ENUMS_H

#include <stddef.h>

enum MotiveIndex
{
    kMotiveAspiration = 0,
    kMotiveMood = 3,
    kMotiveRain = 4,
    kMotiveEnergy = 5,
    kMotiveComfort = 6,
    kMotiveHunger = 7,
    kMotiveHygiene = 8,
    kMotiveBladder = 9,
    kMotiveScratch = 10,
    kMotiveSleepState = 11,
    kMotiveChew = 12,
    kMotiveRoom = 13,
    kMotiveSocial = 14,
    kMotiveFun = 15,

    kMotiveCount
};

static const int kNumMotiveCurves = 11;
static const int kNumMoodWeightCurves = kNumMotiveCurves - 1;

#endif
