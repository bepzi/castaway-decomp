#ifndef TARGET_GAME_SIMULATOR_OBJECTDATA_ITREETABLEAD_H
#define TARGET_GAME_SIMULATOR_OBJECTDATA_ITREETABLEAD_H

#include "target/game/simulator/core/iconsoleunknown.h"

static const unsigned int kIID_ITreeTableAd = 0x6BF32227;

class ITreeTableAd : public IConsoleUnknown
{
public:
    virtual ITreeTableAd& operator=(const ITreeTableAd& ad) = 0;

    virtual int GetPersonalityAd() const = 0;
    virtual void SetPersonalityAd(int) = 0;
    virtual int GetMin() const = 0;
    virtual void SetMin(int) = 0;
    virtual int GetMax() const = 0;
    virtual void SetMax(int) = 0;
    virtual int GetRange() const = 0;
    virtual void SetRange(int) = 0;
};

#endif
