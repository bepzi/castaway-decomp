#ifndef TARGET_GAME_SIMULATOR_CORE_BEHAVIORFINDER_H
#define TARGET_GAME_SIMULATOR_CORE_BEHAVIORFINDER_H

class Behavior;
class ReconBuffer;

class BehaviorFinder
{
public:
    virtual void ReconBehavior(Behavior**, ReconBuffer*, int) = 0;
};

#endif
