#include "target/game/level/e_midlotinstance.h"
#include "target/game/level/midlotinstance_factory.h"

MidLotInstanceFactory* MidLotInstanceFactory::s_pSingleton = NULL;

MidLotInstanceFactory::MidLotInstanceFactory() {}

void MidLotInstanceFactory::DestroyMidLotInstance(EMidLotInstance* pLot)
{
    if (pLot)
    {
        pLot->SafeDelete();
    }
}

EMidLotInstance* MidLotInstanceFactory::CreateMidLotInstance(EMidLotInstance::eMidLotObjectType lotType,
                                                             MidLotObject* pLotData)
{
    EMidLotInstance* pLot = NULL;
    switch (lotType)
    {
        case EMidLotInstance::kGenericObject:
        case EMidLotInstance::kBoatType:
        case EMidLotInstance::kDockType:
        case EMidLotInstance::kPropSim2Pole:
        case EMidLotInstance::kPropSim4Pole:
        case EMidLotInstance::kPropSim5Pole:
        case EMidLotInstance::kWindyPlant:
        case EMidLotInstance::kRainType:
        case EMidLotInstance::kSunMoonType:
        case EMidLotInstance::kPostEarthquakeOnly:
        case EMidLotInstance::kBackgroundType:
        case EMidLotInstance::kPropSim0Cup:
        case EMidLotInstance::kPropSim3Cup:
        case EMidLotInstance::kPropSim5Cup:
        case EMidLotInstance::kPropSimLeftCup:
        case EMidLotInstance::kPropSimMicrophone:
            pLot = new EMidLotInstance(pLotData, lotType);
            break;
        case EMidLotInstance::kPalmTree:
            pLot = new TreeInstance(WindTree::kPalmTree, pLotData);
            break;
        case EMidLotInstance::kDateTree:
            pLot = new TreeInstance(WindTree::kDateTree, pLotData);
            break;
        case EMidLotInstance::kBananaTree:
            pLot = new TreeInstance(WindTree::kBananaTree, pLotData);
            break;
        case EMidLotInstance::kPapayaTree:
            pLot = new TreeInstance(WindTree::kPapayaTree, pLotData);
            break;
    }

    pLot->Init();
    return pLot;
}

MidLotInstanceFactory* MidLotInstanceFactory::GetSingleton()
{
    if (s_pSingleton == NULL)
    {
        s_pSingleton = new MidLotInstanceFactory();
    }
    return s_pSingleton;
}
