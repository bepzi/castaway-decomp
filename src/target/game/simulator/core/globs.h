#ifndef TARGET_GAME_SIMULATOR_CORE_GLOBS_H
#define TARGET_GAME_SIMULATOR_CORE_GLOBS_H

class Careers;
struct ECheatVariables;
class EGlobal;
class House;
class LightingParameters;
class Neighborhood;
class NghResFile;
class ObjectFolder;
class ObjectModule;
class RoomManager;
class WeatherManager;
class cFixedWorld;
class cSimulator;
class cSoundPlayer;

class Globs
{
public:
    enum TransitionType
    {
        kTTUninitialized = 0,
        kTTNewGame = 1,
        kTTSavedGame = 2,
        kTTViaPortal = 3,
        kTTViaMap = 4,
        kTTDevMenu = 5,
        kTTAutoTest = 6
    };

public:
    void Startup();
    void Shutdown();
    static int GetHouseNumber();

    static cSimulator* pSimulator;
    static ObjectFolder* pObjectFolder;
    static ObjectModule* pObjectModule;
    static cFixedWorld* pFixedWorld;
    static House* pHouse;
    static cSoundPlayer* pSound;
    static Neighborhood* pNeighborhood;
    static RoomManager* pRoomManager;
    static Careers* pCareers;
    static NghResFile* pNghResFile;
    static WeatherManager* pWeatherManager;
    static LightingParameters* pLightingParameters;
    static int iSaveFileVersion;
    static EGlobal* pEORGlobals;
    static ECheatVariables* pEORCheats;
    static bool s_handlingPlacementObject;
};

class LightingParameters
{
public:
    LightingParameters();
    ~LightingParameters();

    float gTweeks[13];
    unsigned int gTimeParamsLastTweeked;
    bool gObjectShadowsEnabled;
    bool gSpriteAntialiasingEnabled;
    bool gLampLightingEnabled;
};

extern Globs* globs;

inline cSimulator* GetSimulator() { return Globs::pSimulator; }
inline ObjectFolder* GetObjectFolder() { return Globs::pObjectFolder; }
inline ObjectModule* GetObjectModule() { return Globs::pObjectModule; }
inline cFixedWorld* GetFixedWorld() { return Globs::pFixedWorld; }
inline int GetSaveFileVersion() { return Globs::iSaveFileVersion; }
inline House* GetHouse() { return Globs::pHouse; }
inline cSoundPlayer* GetSoundPlayer() { return Globs::pSound; }
inline LightingParameters* GetLightingParameters() { return Globs::pLightingParameters; }
inline Neighborhood* GetNeighborhood() { return Globs::pNeighborhood; }
inline RoomManager* GetRoomManager() { return Globs::pRoomManager; }
inline NghResFile* GetNghResFile() { return Globs::pNghResFile; }
inline WeatherManager* GetWeatherManager() { return Globs::pWeatherManager; }
inline EGlobal* GetEORGlobals() { return Globs::pEORGlobals; }
inline ECheatVariables* GetEORCheats() { return Globs::pEORCheats; }

#endif
