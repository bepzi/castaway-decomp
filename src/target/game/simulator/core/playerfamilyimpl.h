#ifndef TARGET_GAME_SIMULATOR_CORE_PLAYERFAMILYIMPL_H
#define TARGET_GAME_SIMULATOR_CORE_PLAYERFAMILYIMPL_H

#include "target/game/simulator/core/familyimpl.h"

class FamilyImpl;
class ReconBuffer;

class PlayerFamilyImpl : public FamilyImpl
{
public:
    static const int kResfileStorageFlag = 0x4000;
    static const int kNumStats = 25;

public:
    virtual ~PlayerFamilyImpl();
    virtual signed short GetResfileStorageId(short id) { return id | kResfileStorageFlag; }
    virtual void ClearFamily();
    virtual void DoStream(ReconBuffer* rb, int version);
    virtual signed short GetStatValue(int stat) const;
    virtual bool GetStatRef(int stat, const short** ref);
    virtual bool ShouldSerializeMotives() { return true; }
    virtual bool SetStatValue(int stat, short value);
    PlayerFamilyImpl(int number);
    PlayerFamilyImpl(FamilyImpl* inFam);

private:
    signed short m_stats[kNumStats];
};

#endif
