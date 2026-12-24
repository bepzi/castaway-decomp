#ifndef TARGET_GAME_LEVEL_MIDLOTINSTANCE_FACTORY_H
#define TARGET_GAME_LEVEL_MIDLOTINSTANCE_FACTORY_H

#include "target/game/level/e_midlotinstance.h"

class MidLotInstanceFactory
{
public:
    MidLotInstanceFactory();
    EMidLotInstance* CreateMidLotInstance(EMidLotInstance::eMidLotObjectType lotType, MidLotObject* pLotData);
    void DestroyMidLotInstance(EMidLotInstance* pLot);
    static MidLotInstanceFactory* GetSingleton();

    static MidLotInstanceFactory* s_pSingleton;
};

#endif
