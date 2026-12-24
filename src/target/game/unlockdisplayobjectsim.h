#ifndef TARGET_GAME_UNLOCKDISPLAYOBJECTSIM_H
#define TARGET_GAME_UNLOCKDISPLAYOBJECTSIM_H

#include "target/game/unlockdisplayobject.h"

class ERC;
class ESim;
class cXPerson;

class CUnlockDisplayObjectSim : public CUnlockDisplayObject
{
public:
    virtual ~CUnlockDisplayObjectSim();
    virtual void Draw(ERC* prc);
    virtual void Setup();
    virtual bool ServiceDataReady();
    CUnlockDisplayObjectSim();
    void Shutdown();

private:
    cXPerson* m_pPerson;
    ESim* m_pESim;
};

#endif
