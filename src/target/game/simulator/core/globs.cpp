#include "target/game/simulator/core/globs.h"
#include <cstring>
#include "target/game/global.h"
#include "target/game/simulator/core/ingredientmanager.h"
#include "target/game/simulator/utility/srand.h"
#include "target/game/simulator/core/gamesound.h"
#include "target/game/simulator/core/house.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simulator/core/nghresfile.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/weather/weather_manager.h"
#include <stdlib.h>
#include "common/base/e_standard_macros.h"

static LightingParameters sLightingParameters;
Globs* globs = NULL;
cSimulator* Globs::pSimulator;
ObjectFolder* Globs::pObjectFolder;
ObjectModule* Globs::pObjectModule;
cFixedWorld* Globs::pFixedWorld;
House* Globs::pHouse;
cSoundPlayer* Globs::pSound;
Neighborhood* Globs::pNeighborhood;
RoomManager* Globs::pRoomManager;
NghResFile* Globs::pNghResFile = NULL;
WeatherManager* Globs::pWeatherManager;
EGlobal* Globs::pEORGlobals;
ECheatVariables* Globs::pEORCheats;
bool Globs::s_handlingPlacementObject = false;
int Globs::iSaveFileVersion = 130;
LightingParameters* Globs::pLightingParameters;

LightingParameters::LightingParameters() { memset(this, 0, sizeof(*this)); }

LightingParameters::~LightingParameters() {}

int Globs::GetHouseNumber() { return pNeighborhood->GetHouseNumber(); }

void Globs::Startup()
{
    pLightingParameters = &sLightingParameters;
    pObjectFolder = new ObjectFolder;
    pObjectFolder->Init("./", true);
    GetIngredientManager();

    pNeighborhood = new Neighborhood;
    pHouse = new House;
    pHouse->Initialize();

    pSound = new cSoundPlayer;
    pSound->Initialize();

    unsigned int nClockCycleCount = GetClockCycleCount();
    srand(nClockCycleCount);
    SetSRandSeed(nClockCycleCount);

    pWeatherManager = new WeatherManager;
    pWeatherManager->Init();
}

void Globs::Shutdown()
{
    if (pSound)
    {
        pSound->Shutdown();
        SAFE_DELETE(pSound);
    }

    SAFE_DELETE(pHouse);
    SAFE_DELETE(pNeighborhood);
    SAFE_DELETE(pNghResFile);
    SAFE_DELETE(pWeatherManager);
    SAFE_DELETE(pObjectFolder);
}
