#include "target/game/eorhouse.h"
#include "common/base/core/e_debug.h"
#include "target/game/simulator/core/lotmanager.h"
#include "target/game/level/e_iamblight.h"
#include "target/game/level/e_ipointamblight.h"
#include "target/game/level/e_ispotlight.h"
#include "target/game/ifloor.h"
#include "target/game/iobjectman.h"
#include "target/game/eroom.h"
#include "target/game/level/e_rlevel.h"
#include "common/engine/resource/e_resource.h"
#include "target/game/level/e_levelman.h"
#include <EASTL/internal/red_black_tree.h>
#include "common/engine/utility/interestfade.h"
#include "target/game/level/e_instance.h"
#include "target/game/simulator/qdata/levellightingdata.h"
#include "target/game/global.h"
#include "target/game/level/e_rleveltuning.h"
#include "target/game/camera.h"
#include "target/game/interactor/interactormanager.h"
#include "target/game/interactor/interactortypes.h"
#include "target/game/simulator/core/interaction.h"
#include "target/game/simulator/core/person.h"
#include "target/game/simulator/core/object.h"
#include "target/game/gamedata.h"
#include "target/game/statemachine/livemode.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/base/core/e_mat4.h"
#include "common/base/e_standard_macros.h"

static const float kMaxInterestObjectDistance = 2.0f;
static const int kInterestFadePlaneCount = 3;
static const float kDirectorExcludeFromFadeHeight = 0.25f;
static const float kExcludeFromFadeHeight = 1.5f;
static const float kLineFadeHeight = 0.5f;
static const float kInterestMinAlpha = 0.5f;

static char* s_houseNames[kLotCount - 1] = { "house 01", "house 02", "house 03", "house 04", "house 05", "house 06",
                                             "house 07", "house 08", "house 09", "house 10", "house 11", "house 12",
                                             "house 13", "house 14", "house 15", "house 16", "house 17", "house 18",
                                             "house 19", "house 20", "house 21", "house 22", "house 23", "house 24",
                                             "house 25", "house 26", "house 27" };

char* GetHouseNameText(int lot)
{
    int houseId = lot - 1;
    if (houseId < 0)
    {
        houseId = 0;
    }
    else if (houseId > (int)NghResFile::GetNumHouses() - 1)
    {
        houseId = NghResFile::GetNumHouses() - 1;
    }

    return s_houseNames[houseId];
}

char* EHouse::GetHouseName() { return GetHouseNameText(m_lotNum); }

EHouse::EHouse(const EVec2& vOff, int lot, ERLevel* pLevel, bool bObjects, bool bWalls, bool, bool bForNeighborHoodMode)
{
    m_pLevel = NULL;
    m_pLevelModel = NULL;
    m_roomCount = 0;
    m_roomAmbientLights = NULL;
    m_bForNeighborHoodMode = bForNeighborHoodMode;
    m_lotNum = lot;
    m_wallUpDownState = WallFade;
    m_vHouse_off[0] = vOff[1];
    m_vHouse_off[1] = vOff[0];
    m_bAmInit = false;
    m_forceLightUpdate = true;
    m_pWallMan = bWalls ? new ERoom : NULL;
    m_pObjectMan = bObjects ? new EIObjectMan(this) : NULL;

    if (pLevel == NULL)
    {
        unsigned int levelId = _globals.GetHouseLevelId(GetHouseName());
        char hack_lots[64];
        Sprintf(hack_lots, "lot_%02d", lot + _globals.ngh_offset);
        if (_globals.ngh_offset != 0)
        {
            m_pLevel = _levelman.AddRef(hack_lots, NULL, 0);
        }
        else
        {
            m_pLevel = _levelman.AddRef(levelId, NULL, 0);
        }
        _pEngine->SetCurrentLevel(m_pLevel);
    }
    else
    {
        m_pLevel = pLevel;
        pLevel->AddRef();
        _pEngine->SetCurrentLevel(m_pLevel);
    }

    if (m_pLevel)
    {
        const Level::LightingSequence* pLightingSequence = _globals.GetHouseLightingSequence(m_lotNum);
        m_pLevel->SetDayNightLightTable(pLightingSequence);
        m_pLevel->SetSunYawOffset(0.0f);
        m_pLevelModel = (ERModel*)_modelman.GetRef(m_pLevel->GetResId());
        m_pLevel->SetDrawWallShadowsFunc(EIWallPart::DrawOutsideShadows);
    }

    m_binUpdate = false;
    m_bIsBuilt = false;
    m_cursorOrderTableData.SetDefaults();
}

EHouse::~EHouse()
{
    LotManager::Instance()->SetLotExitTimeNow();
    Cleanup();
}

void EHouse::Init()
{
    BuildHouse();
    m_bAmInit = true;
}

void EHouse::BuildHouse()
{
    _pGfx->Flush();
    EBound3 bLevel = m_pLevel->CalcBounds();
    EBoundSphere tempSphere;
    bLevel.CalcBoundSphere(tempSphere);

    m_forceLightUpdate = true;
    if (m_bAmInit)
    {
        Cleanup();
    }

    if (m_pObjectMan)
    {
        m_pObjectMan->Init();
        m_pObjectMan->PostLoad();
    }

    m_pLevel->ClearWallIndexSaves();
    m_pWallMan->Init();
    m_pLevel->CreateMidLotObjects();

    if (!m_bForNeighborHoodMode)
    {
        m_roomCount = GetRoomManager()->GetMaxRoomId() + 1;
        m_pLevel->UpdateRooms(m_roomCount);
        InitRoomLighting();
    }

    m_bIsBuilt = true;
    SAnimator2::SetIsRaining(false);
}

void EHouse::SetNextWallMode()
{
    switch (m_wallUpDownState)
    {
        case WallFade:
            m_wallUpDownState = WallDown;
            break;
        case WallDown:
            m_wallUpDownState = WallFade;
            break;
        default:
            m_wallUpDownState = WallFade;
            break;
    }

    g_heightFade.SetCeilingForceInvisible(m_wallUpDownState == WallDown);
    if (m_pWallMan)
    {
        m_pWallMan->SetWallState(m_wallUpDownState);
        m_pLevel->SetWallFadeState(m_wallUpDownState);
    }

#if defined(EA_PLATFORM_REVOLUTION)
    _pGfx->Flush();
#endif
}

static void SetupInterestFade()
{
    bool bLetterBox = _globals._pCurCameraDirector && _globals._pCurCameraDirector->GetLetterBox();
    bool bEnable = !((_gd.m_pLiveMode && _gd.m_pLiveMode->IsRunningIntroCamera()) || bLetterBox);

    g_pyramidFade.SetEnabled(bEnable);
    g_lineFade.SetEnabled(bEnable);
    _interestFade.Enable(bEnable);
    g_pyramidFade.SetInstantFade(false);

    ESimsCam* pCam = _globals._pCurCam;
    if (_globals.Cheats.m_debugEnable3DWallFade && pCam)
    {
        const EVec3& eye = pCam->GetEye();

        InteractorModule::Interactor* pInteractor =
            InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(
                0, InteractorModule::DIRECT_INTERACTOR);
        if (pInteractor)
        {
            ERoom::s_wallFadeParms = &ERoom::s_wallFadeParmsDC;
        }
        else
        {
            ERoom::s_wallFadeParms = &ERoom::s_wallFadeParmsClassic;
        }

        ERoom::s_wallFadeParms->Validate();
        _interestFade.SetParms(ERoom::s_wallFadeParms->m_trapWidthAtEye, ERoom::s_wallFadeParms->m_trapWidthAtCursor,
                               ERoom::s_wallFadeParms->m_fadeRange,
                               ERoom::s_wallFadeParms->m_fadeDistNearSideOfFadeLine,
                               ERoom::s_wallFadeParms->m_fadeRecipricalRange, ERoom::s_wallFadeParms->m_fadeMaxAlpha,
                               ERoom::s_wallFadeParms->m_fadeMinAlpha, ERoom::s_wallFadeParms->m_fadeLowAlpha,
                               ERoom::s_wallFadeParms->m_3d, kInterestFadePlaneCount);

        _interestFade.SetEye(eye);
        _interestFade.SetUp(_globals._pCurCam->GetWin()->m_mLookAtPos[1]);

        const InteractorModule::InteractorInfo& info =
            InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractorInfo(0);
        EVec3 top(info.m_floorPos.x, info.m_floorPos.y, info.m_extents.y);
        float halfWidth = 0.5f * info.m_extents.x;
        const EVec3& at = pCam->GetWin()->GetLookDir();
        EVec3 right(at.y, -at.x, 0.0f);
        if (right.MagSq() > 0.0f)
        {
            right.Normalize();
        }

        EVec2 leftSide(top.x - right.x * halfWidth, top.y - right.y * halfWidth);
        EVec2 rightSide(top.x + right.x * halfWidth, top.y + right.y * halfWidth);

        EInstance* inst = NULL;
        EInstance* cont = NULL;
        bool isPointTest = true;

        cXPerson* person = _globals.GetSelectedPerson();
        if (person)
        {
            const Interaction& action = person->GetCurrentAction();
            cXObject* obj = action.GetIconObject();
            if (!obj)
            {
                obj = action.GetStackObject();
            }

            if (obj)
            {
                inst = (EInstance*)obj->GetISimInstance();
                cXObject* obj2 = obj->GetContainer();
                if (obj2)
                {
                    cont = (EInstance*)obj2->GetISimInstance();
                }
            }

            CameraDirector* director = _globals.m_pCameraDirector;
            if (director && director->IsInControl())
            {
                g_pyramidFade.SetExcludeFromFadeHeight(kDirectorExcludeFromFadeHeight);
                const EMat4* targetMatrix = director->GetOffsetMatrix();
                if (targetMatrix && inst)
                {
                    const EBound3& bbox = inst->GetBounds();
                    EVec2 objCenter(0.5f * (bbox.vMax.x + bbox.vMin.x), 0.5f * (bbox.vMax.y + bbox.vMin.y));
                    EVec2 simCenter(targetMatrix->d[3][0], targetMatrix->d[3][1]);

                    if (fabsf(objCenter.x - simCenter.x) <= kMaxInterestObjectDistance &&
                        fabsf(objCenter.y - simCenter.y) <= kMaxInterestObjectDistance)
                    {
                        isPointTest = false;
                        float objDot = right * EVec3(objCenter);
                        float simDot = right * EVec3(simCenter);
                        if (objDot < simDot)
                        {
                            leftSide = objCenter;
                            rightSide = simCenter;
                        }
                        else
                        {
                            leftSide = simCenter;
                            rightSide = objCenter;
                        }

                        top.x = 0.5f * (leftSide.x + rightSide.x);
                        top.y = 0.5f * (leftSide.y + rightSide.y);
                    }
                }
                else if (targetMatrix)
                {
                    EVec2 simCenter(targetMatrix->d[3][0], targetMatrix->d[3][1]);
                    top.x = simCenter.x;
                    top.y = simCenter.y;
                    leftSide.Set(top.x - right.x * halfWidth, top.y - right.y * halfWidth);
                    rightSide.Set(top.x + right.x * halfWidth, top.y + right.y * halfWidth);
                }
            }
            else
            {
                g_pyramidFade.SetExcludeFromFadeHeight(kExcludeFromFadeHeight);
            }

            float alphaMin = kInterestMinAlpha;
            g_pyramidFade.SetAlphaMin(alphaMin);
        }

        g_pyramidFade.m_excludeFromFade[0] = inst;
        g_pyramidFade.m_excludeFromFade[1] = cont;
        g_pyramidFade.SetPointTest(isPointTest);
        g_pyramidFade.SetSimPos(top);

        EVec3 corners[4];
        corners[0] = EVec3(leftSide.x, leftSide.y, 0.0f);
        corners[1] = EVec3(rightSide.x, rightSide.y, 0.0f);
        corners[2] = EVec3(rightSide.x, rightSide.y, top.z);
        corners[3] = EVec3(leftSide.x, leftSide.y, top.z);

        g_pyramidFade.Setup(eye, corners);
        g_lineFade.Setup(eye, EVec3(top.x, top.y, kLineFadeHeight));
        g_heightFade.Setup(eye);

        EVec3 adjustedInterestPoint = g_heightFade.GenerateAdjustedInterestPt(eye, EVec3(top));
        _interestFade.SetInterest(adjustedInterestPoint);
    }
    else
    {
        _interestFade.Enable(false);
    }
}

void EHouse::Draw(ERC* prc)
{
    if (!m_pLevel)
    {
        return;
    }

    SetupInterestFade();
    m_pWallMan->UpdateWallFade(0);
    m_pLevel->Draw(prc);
}

void EHouse::Update()
{
    EController* controller = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    if (controller->GetBtnPressed(E_BTN_NUNCHUK_C, 0))
    {
        Refresh();
    }

    if (EIFloor::m_bRebuildFloors)
    {
        EIFloor::DestroyFloors();
        EIFloor::CreateFloors(_globals._pCurHouse);
        EIFloor::m_bRebuildFloors = false;
    }

    m_binUpdate = true;
    WeatherManager* pWeatherManager = GetWeatherManager();
    short hour = GetSimulator()->GetGlobal(cSimulator::kSimGlobalHour);
    short minutes = GetSimulator()->GetGlobal(cSimulator::kSimGlobalMinute);
    short seconds = GetSimulator()->GetGlobal(cSimulator::kSimGlobalSecond);
    m_timeInHours = hour + minutes / 60.0f + seconds / 3600.0f;
    pWeatherManager->Update(GetSimulator()->GetCurrentGameTime());

    Level::CreatedLightingEntry lighting;
    if (m_pLevel)
    {
        m_pLevel->OutsideLightsUpdate(m_timeInHours, lighting.lightingEntry, true);
    }

    UpdateRoomAmbient(lighting.lightingEntry);
    UpdateRoomLights();

    if (m_pLevel)
    {
        m_pLevel->Update();
    }

    m_binUpdate = false;
}

void EHouse::UpdateRoomAmbient(const Level::LightingEntry& lighting) const
{
    for (int roomId = 1; roomId < m_roomCount; roomId++)
    {
        EIAmbLight* pLight = m_roomAmbientLights[roomId];
        if (pLight)
        {
            Room* pRoom = GetRoomManager()->GetRoom(roomId);
            pLight->SetIntensity(lighting.insideAmbientIntensity * pRoom->GetAmbientLightMultiplier());
            pLight->SetColor(*lighting.insideAmbientColor);
        }
    }
}

void EHouse::Cleanup()
{
    if (m_pObjectMan)
    {
        m_pObjectMan->RemoveObjectsFromHouse(m_pLevel);
    }

    CleanUpRoomLights();
    DestroyWalls();
    EIFloor::DestroyFloors();
    SAFE_DELETE(m_pObjectMan);

    m_pLevel->InitializeLightingGrid();
    m_pLevel->SetRoomCount(0);
    SAFE_DEL_REF(m_pLevel);
    m_pLevelModel = NULL;
    m_forceLightUpdate = true;
    m_bIsBuilt = false;
}

void EHouse::DestroyWalls()
{
    if (m_pWallMan)
    {
        SAFE_DELETE(m_pWallMan);
    }
    m_pLevel->ResetLightLocations();
}

void EHouse::ReCalcHouse()
{
    if (!m_pLevel)
    {
        return;
    }
    if (!IsBuilt())
    {
        return;
    }

    _pGfx->Flush();
    CleanUpRoomLights();
    DestroyWalls();
    EIFloor::DestroyFloors();

    m_roomCount = GetRoomManager()->GetMaxRoomId() + 1;
    m_pLevel->ClearWallIndexSaves();
    m_pWallMan = new ERoom;
    m_pWallMan->Init();

    if (!m_bForNeighborHoodMode)
    {
        m_pLevel->ResetLightLocations();
        m_pLevel->UpdateRooms(m_roomCount);
        InitRoomLighting();
        EIFloor::CreateFloors(this);
        GetObjectModule()->UpdateInteractionInfluences();
    }

    if (m_pObjectMan)
    {
        m_pObjectMan->ReOrientHouse(false);
    }

    SAnimator2::SetWallArrayDirty();
}

void EHouse::UpdateRoomLights()
{
    if (m_pLevel->m_isFloorLightingCompleted)
    {
        m_pLevel->m_isFloorLightingCompleted = !g_levelLightingTuning.m_alwaysUpdateFloorLighting;
    }

    RoomManager* pRoomman = GetRoomManager();
    const eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator>& roomlist =
        pRoomman->GetRoomCollection();
    eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator>::const_iterator roomItr =
        roomlist.begin();
    for (; roomItr != roomlist.end(); ++roomItr)
    {
        Room* pRoom = pRoomman->GetRoom(roomItr);
        if (!pRoom)
        {
            continue;
        }

        pRoom->SetPointLightDimmer(m_pLevel->GetPointLightDimmer());
        Room* pLightRoom = pRoomman->GetRoom(pRoom->GetLightingGroup());
        if (pRoom->Used() && pLightRoom && pLightRoom->IsRoomIntensityScaleDirty())
        {
            if (pLightRoom->GetRoomID() == Room::kOutsideRoomID)
            {
                m_pLevel->GetSun()->SetIntensityScale(pLightRoom->GetRoomIntensityScale());
                m_pLevel->GetMoon()->SetIntensityScale(pLightRoom->GetRoomIntensityScale());
            }
            m_pLevel->UpdateLightsIntensityScale(pLightRoom->GetRoomID(), EVec3(pLightRoom->GetRoomIntensityScale()));
            pLightRoom->ClearRoomIntensityScaleDirty();
        }
    }
}

void LightLocation(unsigned int loc_, bool, short& loc, short& lightLoc)
{
    lightLoc = loc_;
    loc = loc_;

    RoomManager* roomManager = GetRoomManager();
    if (roomManager && VALIDROOMID(loc))
    {
        Room* room = roomManager->GetRoom(loc);
        if (room)
        {
            lightLoc = room->GetLightingGroup();
        }
    }
}

void EHouse::InitRoomLighting()
{
    CleanUpRoomLights();
    m_forceLightUpdate = true;
    m_roomAmbientLights = new EIAmbLight*[m_roomCount];

    RoomManager* roomManager = GetRoomManager();
    for (int c = 0; c < m_roomCount; c++)
    {
        Room* room = roomManager->GetRoom(c);
        unsigned short lightGroup = room->GetLightingGroup();
        if (lightGroup != Room::kOutsideRoomID)
        {
            EIAmbLight* pLight = new EIAmbLight;
            pLight->Init();
            m_roomAmbientLights[c] = pLight;
            pLight->RegisterThisSideFn(c, LightLocation);
            m_pLevel->InsertLight(pLight);
        }
        else
        {
            m_roomAmbientLights[c] = NULL;
        }
    }

    Level::CreatedLightingEntry lighting;
    if (m_pLevel)
    {
        m_pLevel->OutsideLightsInit(m_timeInHours, lighting.lightingEntry);
    }

    UpdateRoomAmbient(lighting.lightingEntry);
    if (m_pLevel)
    {
        m_pLevel->ResetLightLocations();
        m_pLevel->InitializeLightingGrid();
    }
}

EIAmbLight* EHouse::GetRoomAmbientLight(int room) const { return m_roomAmbientLights[room]; }

void EHouse::CleanUpRoomLights()
{
    if (!m_roomAmbientLights)
    {
        return;
    }

    for (int c = 1; c < m_roomCount; c++)
    {
        if (m_roomAmbientLights[c])
        {
            m_pLevel->RemoveLight(m_roomAmbientLights[c]);
            delete m_roomAmbientLights[c];
        }
    }

    SAFE_DELETE_ARR(m_roomAmbientLights);
}

void EHouse::InsertHouseObject(EOrderTableData* pData)
{
    if (m_pLevel && pData)
    {
        pData->pInstance = &m_cursorInstance;
        m_pLevel->InsertHouseObject(pData);
    }
}

void EHouse::Refresh() const { _quickdataman.MakeSpace(); }

void EHouse::InsertCursor(const EVec3& vPos)
{
    m_cursorPosition = vPos;

    EMat4 mOrient;
    mOrient.Id();
    mOrient.Translate(vPos);
    m_cursorInstance.SetOrient(mOrient);

    m_cursorOrderTableData.pvPos = &m_cursorPosition;
    m_cursorOrderTableData.instanceAlpha = m_iconAlpha;
    InsertHouseObject(&m_cursorOrderTableData);
}
