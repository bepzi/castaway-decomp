#include "target/game/simulator/core/house.h"
#include "target/game/simulator/core/slots.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simulator/core/family.h"
#include "target/game/simulator/core/world.h"
#include "target/game/simulator/core/rooms.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/core/recon.h"
#include "target/game/global.h"
#include "target/game/simulator/core/commander.h"

short kSimulatorResourceID = 1;
short kHouseResourceID = 1;

House::House() { fFamily = NULL; }

House::~House() { Destroy(); }

void House::Initialize()
{
    cFixedWorld::CreateTheWorld();
    Globs::pSimulator = new cSimulator;
    Globs::pObjectModule = new ObjectModule;
    GetSimulator()->Init();
    GetObjectModule()->Init();
    fFamily = GetNeighborhood()->GetFamily(0);
    Globs::pRoomManager = RoomManager::CreateInstance();
}

void House::Destroy()
{
    RoomManager::DestroyInstance(GetRoomManager());
    Globs::pRoomManager = NULL;
    if (GetObjectModule())
    {
        GetObjectModule()->Destroy();
        delete Globs::pObjectModule;
        Globs::pObjectModule = NULL;
    }
    delete Globs::pSimulator;
    Globs::pSimulator = NULL;
    fFamily = NULL;
    cFixedWorld::DestroyTheWorld();
}

void House::RefreshHouse()
{
    GetRoomManager()->AllRoomsScoreChanged();
    GetFixedWorld()->ComputeRooms(0);
    GetRoomManager()->ComputeRooms();
    _globals.RecalcHouse();
    GetHouse()->ComputeAndStoreLotData();
}

void House::SetLotSize(int xSize, int ySize)
{
    if (xSize != GetFixedWorld()->GetXSize() || ySize != GetFixedWorld()->GetYSize())
    {
        GetObjectModule()->KillObjectsOutsideBounds(0, 0, xSize, ySize);
        if (GetFixedWorld()->SetSize(xSize, ySize, true))
        {
            RefreshHouse();
            GlobalDispatch(kCommandLotSizeChanged, 0);
        }
    }
}

int House::LoadFile(iResFile* file, int* pVersion)
{
    int version;
    int houseVersion;

    signed short gameEdition = GetSimulator()->GetGlobal(cSimulator::kSimGlobalGameEdition);
    int err = ReconLoadObject(GetSimulator(), file, 'SIMI', kSimulatorResourceID, &version);
    if (err)
    {
        ReconLoadObject(GetSimulator(), file, 'SIMI', 0, NULL);
        version = 0;
    }
    GetSimulator()->SetGlobal(cSimulator::kSimGlobalGameEdition, gameEdition);
    fHouseDesc = "";
    ReconLoadObject(this, file, 'HOUS', kHouseResourceID, &houseVersion);
    GetSimulator()->SetGlobal(cSimulator::kSimGlobalFamilyNum, 0);
    fFamily = GetNeighborhood()->GetFamily(0);
    GetObjectModule()->KillAllObjects();
    GetFixedWorld()->Load(file, version);
    GetObjectModule()->Load(file);
    GlobalDispatch(kCommandComputeRooms, 0);
    GlobalDispatch(kCommandAllRoomsLightingChanged, 0);
    GetRoomManager()->UpdateRooms();
    if (pVersion)
    {
        *pVersion = version;
    }
    return 0;
}

void House::ComputeAndStoreLotData()
{
    bool hasPhone;
    bool hasBaby;
    bool hasHouse;
    bool hasUserPlacedObjects;
    int familyObjectsValue;
    int lotObjectsValue;
    GetObjectModule()->ComputeStats(&familyObjectsValue, &lotObjectsValue, &hasPhone, &hasBaby, &hasUserPlacedObjects);
    int archValue = GetFixedWorld()->ComputeArchValue(&hasHouse);
    if (fFamily)
    {
        fFamily->SetHasPhone(hasPhone);
        fFamily->SetHasBaby(hasBaby);
    }
    GetSimulator()->SetObjectsValue(familyObjectsValue);
    GetSimulator()->SetArchValue(archValue + lotObjectsValue);
}

int House::SaveFile(iResFile* pFile)
{
    int version = GetSaveFileVersion();
    ComputeAndStoreLotData();
    ReconSaveObject(GetSimulator(), pFile, 'SIMI', kSimulatorResourceID, version);
    ReconSaveObject(this, pFile, 'HOUS', kHouseResourceID, version);
    GetFixedWorld()->Save(pFile, version);
    GetObjectModule()->Save(pFile);
    return 0;
}

bool House::DoCommand(short command, int info)
{
    if (fFamily)
    {
        fFamily->MyDoCommand(command, info);
    }
    switch (command)
    {
        case kCommandUpdateRooms:
            GetObjectModule()->UpdateRooms(info);
            GetRoomManager()->ComputeRooms();
            break;
        case kCommandRoomLightingChanged:
            GetRoomManager()->RoomLightingChanged(info);
            break;
        case kCommandRoomScoreChanged:
            if (info != Room::kInvalidRoomID)
            {
                GetRoomManager()->RoomScoreChanged(info);
            }
            break;
        case kCommandAllRoomsLightingChanged:
            GetRoomManager()->AllRoomsLightingChanged();
            break;
        case kCommandSetLotSize:
            SetLotSize(info >> 16, info & Room::kUnassignedRoomID);
            break;
        case kCommandObjectCreated:
        {
            cXObject* obj = GetObjectModule()->GetObjectFromID(info);
            if (obj && obj->GetType() == kObjTypePerson)
            {
                GetNeighborhood()->UpdateInstanceVisitorTypes();
            }
            break;
        }
        default:
            return false;
    }
    return true;
}

bool House::IsNative(cXPerson* person)
{
    Family* family = GetHouse()->GetFamily();
    if (family && family->TestMember(person))
    {
        return true;
    }
    return false;
}

bool House::IsResident(cXPerson* person)
{
    Family* family = GetHouse()->GetFamily();
    if (family && family->TestMember(person))
    {
        return true;
    }
    return false;
}

void House::EnterLiveMode()
{
    GetRoomManager()->ClearRoomPartitions();
    GetRoomManager()->AllRoomsScoreChanged();
    GetRoomManager()->ComputeRooms();
    GetObjectModule()->InvalidateAllRoutes();
    ComputeAndStoreLotData();
}

void House::PrepareForBudgetWindow()
{
    if (GetSimulator()->GetMode() != cSimulator::kSimMode)
    {
        ComputeAndStoreLotData();
    }
}

void House::DoStream(ReconBuffer* r, int version)
{
    int junkValue;
    r->ReconString(fHouseDesc);
    if (version < 90)
    {
        for (int i = 0; i < 5; i++)
        {
            r->Recon32(&junkValue, 1);
            r->Recon32(&junkValue, 1);
        }
        r->Recon32(&junkValue, 1);
        r->Recon32(&junkValue, 1);
    }
}
