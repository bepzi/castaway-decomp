#include "target/game/simulator/core/simulator.h"
#include "target/game/simulator/core/timeofday.h"
#include "common/engine/manager/e_quickdataman.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "target/game/ui/targets/trctarget.h"
#endif
#include "target/game/simulator/core/passiveinfluencemap.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/utility/srand.h"
#include "target/game/simulator/core/house.h"
#include "target/game/simulator/core/person.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "target/game/appmain.h"
#include "target/game/global.h"
#include "target/game/aptviewer.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/simulator/core/planmanager.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/simulator/qdata/objdefinition.h"
#include "target/game/simulator/core/objfntable.h"
#include "common/engine/manager/e_datasetman.h"
#include "common/engine/utility/e_ctrl.h"
#include "common/engine/core/e_engine.h"
#include "common/base/stdio/ea_printf.h"
#include "common/base/e_standard_macros.h"

static const int kDefaultLotValue = 8500;
static const short kOldGameStartYear = 1997;
static const float kMaxFrameMilliseconds = 66.67f;
static const int kSimGlobalHighUnit = 10000;
static const int kListenerFilterPriority = 150;

static bool bSkipATimeAdvance = false;
const float cSimulator::REAL_TIME_MILLISECONDS_PER_TICK = 42.0f;
const float cSimulator::SPEED_MULTIPLIER_REGULAR = 1.0f;
const float cSimulator::SPEED_MULTIPLIER_MOSTLY_SLOW = 0.5f;
const float cSimulator::SPEED_MULTIPLIER_MOSTLY_FAST = 5.0f;
const float cSimulator::SPEED_MULTIPLIER_VERY_FAST = 30.0f;
const float cSimulator::MAX_TICKS_PER_UPDATE = 60.0f;
const float cSimulator::MAX_ELAPSED_TIME = MAX_TICKS_PER_UPDATE * REAL_TIME_MILLISECONDS_PER_TICK;

cSimulator::cSimulator()
    : m_speedMultiplier(0.0f)
    , m_fTicks(0)
    , m_fElapsedTime(0.0f)
    , m_fOrigDt(-1.0f)
    , m_passiveInfluenceSystem(NULL)
    , m_nLotValue(kDefaultLotValue)
    , m_nArchValue(0)
    , fObjectsValue(0)
    , m_Funds(0)
    , fRandSeed(0)
    , m_DatasetLoaded(0)
    , fCurObjectID(0)
    , fProbe(NULL)
    , bIsLoading(false)
    , fStalled(false)
    , bIsPausedOnNullMainTree(false)
    , fInsideSimulate(false)
    , fInsideBuildMode(false)
{
    m_nSimGlobals[kSimGlobalPaused] = kPauseFlagPaused;
    SetMode(kNotRunning);
}

cSimulator::~cSimulator() { SAFE_DELETE(m_passiveInfluenceSystem); }

void cSimulator::Init()
{
    for (signed short cnt = 0; cnt < kSimGlobalCount; cnt++)
    {
        m_nSimGlobals[cnt] = 0;
    }

    m_nLotValue = kDefaultLotValue;
    m_nArchValue = 0;
    fObjectsValue = 0;
    fStalled = false;
    bIsPausedOnNullMainTree = false;
    m_nSimGlobals[kSimGlobalSpeed] = 2;
    fCurObjectID = 0;
    m_fTicks = 0;
    m_Funds = 0;

    SetGameTime(GameTime::GameStartYear, GameTime::GameStartMonth, GameTime::GameStartDay, GameTime::GameStartHour,
                GameTime::GameStartMinute, GameTime::GameStartSecond);
    m_nSimGlobals[kSimGlobalSavedSpeed] = -1;
    m_nSimGlobals[kSimGlobalLanguage] = _quickdataman.GetCurrentLanguage();
    m_nSimGlobals[kSimGlobalPaused] = kPauseFlagPaused;
    m_nSimGlobals[kSimGlobalFreeWillOverride] = -1;
    m_nSimGlobals[kSimGlobalGamePlatform] = kCurrentGamePlatform;

    fRandSeed = GetSRandSeed();
    SetSpeed(kSpeedMed);
    m_nSimGlobals[kSimGlobalGameEdition] = kCurrentGameEdition;
    m_passiveInfluenceSystem = new PassiveInfluenceSystem;

    bInListenerCallback = false;
    listenerSelectedSimID = 0;
    bListenerFilterActive = false;
    listenerActiveEventCount = 0;
    listenerFilterID = 0;
    bListenerFilterPaused = false;

    cXObject::overrideDialogReturnCode = kGlobalEngaged;
}

static const int kDummyBufSize = 8;
static const int kNumDummyBufs = 5;

void cSimulator::DoStream(ReconBuffer* r, int version)
{
    bIsLoading = true;
    signed short paused = m_nSimGlobals[kSimGlobalPaused];
    m_speedMultiplier = 0.0f;
    signed short freeWillOverride = m_nSimGlobals[kSimGlobalFreeWillOverride];
    signed short flags = m_nSimGlobals[kSimGlobalDebugFlags];

    r->Recon16(m_nSimGlobals, kSimGlobalCount);
    if (r->IsReading())
    {
        if (m_nSimGlobals[kSimGlobalYear] == kOldGameStartYear)
        {
            m_nSimGlobals[kSimGlobalYear] = GameTime::GameStartYear;
            m_nSimGlobals[kSimGlobalMonth] = GameTime::GameStartMonth;
            m_nSimGlobals[kSimGlobalDay] = GameTime::GameStartDay;
            m_nSimGlobals[kSimGlobalHour] = GameTime::GameStartHour;
            m_nSimGlobals[kSimGlobalMinute] = GameTime::GameStartMinute;
            m_nSimGlobals[kSimGlobalSecond] = GameTime::GameStartSecond;
        }

        m_currentGameTime = GameTime::Now();
    }

    if (r->IsReading())
    {
        m_nSimGlobals[kSimGlobalFreeWillOverride] = freeWillOverride;
        m_nSimGlobals[kSimGlobalPaused] = (paused & kPauseFlagUnknown1) | kPauseFlagPaused;
    }
    m_nSimGlobals[kSimGlobalDebugFlags] = flags;
    m_nSimGlobals[kSimGlobalLanguage] = _quickdataman.GetCurrentLanguage();
    m_nSimGlobals[kSimGlobalGamePlatform] = kCurrentGamePlatform;

    r->Recon32(&m_fTicks, 1);
    if (r->IsReading())
    {
        m_fTicks = 1;
    }

    signed short objID = fCurObjectID;
    r->Recon16(&objID, 1);
    fCurObjectID = objID;

    SetFunds(m_Funds);
    r->Recon32(&m_Funds, 1);
    if (version >= 101)
    {
        int dummyPetPoints = 0;
        r->Recon32(&dummyPetPoints, 1);
    }

    r->Recon32((int*)&fRandSeed, 1);
    unsigned int randSeed = GetSRandSeed();
    r->Recon32((int*)&randSeed, 1);
    SetSRandSeed(randSeed);

    if (version < 101)
    {
        int dummyWasPendingFunds = 0;
        r->Recon32(&dummyWasPendingFunds, 1);
    }

    r->ReconInt(&m_nLotValue, 1);
    r->ReconInt(&fObjectsValue, 1);
    r->ReconInt(&m_nArchValue, 1);
    m_nSimGlobals[kSimGlobalArchValueLow] = m_nArchValue % kSimGlobalHighUnit;
    m_nSimGlobals[kSimGlobalArchValueHigh] = m_nArchValue / kSimGlobalHighUnit;
    m_nSimGlobals[kSimGlobalObjectsValueLow] = fObjectsValue % kSimGlobalHighUnit;
    m_nSimGlobals[kSimGlobalObjectsValueHigh] = fObjectsValue / kSimGlobalHighUnit;

    if (version < 101)
    {
        int version = 1;
        int dummyBuf[kDummyBufSize];
        r->Recon32(&version, 1);
        r->ReconInt(dummyBuf, kDummyBufSize);
        for (int i = 0; i < kNumDummyBufs; i++)
        {
            r->Recon32(&version, 1);
            r->ReconInt(dummyBuf, kDummyBufSize);
        }
    }

    if (r->IsReading())
    {
        if (version < 64 || !IsValidSpeed(m_nSimGlobals[kSimGlobalSavedSpeed]))
        {
            m_nSimGlobals[kSimGlobalSavedSpeed] = kSpeedMed;
            m_nSimGlobals[kSimGlobalSpeed] = kSpeedMed;
        }
        SetSpeed((SimSpeed)m_nSimGlobals[kSimGlobalSavedSpeed]);
        m_nSimGlobals[kSimGlobalDaysInMonth] = GameTime::DaysInAMonth;
        m_nSimGlobals[kSimGlobalFreeWill] = cXObject::GetFreeWill();
    }

    if (version >= 92 && m_passiveInfluenceSystem)
    {
        m_passiveInfluenceSystem->DoStream(r, version);
    }

    bIsLoading = false;
    UpdateSpeed();
}

bool cSimulator::DoCommand(short cmd, int param)
{
    switch (cmd)
    {
        case kCommandKillingObject:
            if (fCurObjectID == param)
            {
                fCurObjectID++;
            }
            break;
        case kCommandRemoveAllListeners:
            RemoveAllListeners();
            break;
        default:
            return false;
    }

    return true;
}

bool cSimulator::SimulateOneTick()
{
    unsigned int stashSeed = GetSRandSeed();
    SetSRandSeed(fRandSeed);
    bool incTicks = TickAllObjects();
    fRandSeed = GetSRandSeed();
    SetSRandSeed(stashSeed);

    bool hourChanged = false;
    bool dayChanged = false;
    if (incTicks)
    {
        m_fTicks++;
        UpdateGameTime(GAME_TIME_SECONDS_PER_TICK, hourChanged, dayChanged);
    }

    GetSimulator()->GetPassiveInfluenceSystem()->CheckObjects(PASSIVE_INFLUENCE_TICKS_TO_ADVANCE);
    PlanManager::GetInstance()->Update();
    if (GetObjectModule()->PostSim(!incTicks))
    {
        m_fElapsedTime = 0.0f;
    }

    CheckForGameTimeChangeThresholds(hourChanged, dayChanged);
    return incTicks;
}

void cSimulator::Simulate()
{
    fInsideSimulate = true;
    UpdateSpeed();
    ListenForInputs();

    float dt = 1000.0f * _dt;
    dt = dt < kMaxFrameMilliseconds ? dt : kMaxFrameMilliseconds;

    if (!IsPausedAtAll())
    {
        float multiplier = GetSpeedMultiplier();
        m_fElapsedTime += dt * multiplier;
        float overtime = m_fElapsedTime - MAX_ELAPSED_TIME;
        if (overtime > 0.0f)
        {
            m_fElapsedTime = MAX_ELAPSED_TIME;
            dt -= overtime / multiplier;
        }
    }

    m_fOrigDt = _dt;
    _dt = 0.001f * dt;

    if (!IsPausedAtAll())
    {
        while (m_fElapsedTime >= REAL_TIME_MILLISECONDS_PER_TICK)
        {
            m_fElapsedTime -= REAL_TIME_MILLISECONDS_PER_TICK;
            fStalled = !SimulateOneTick();
            if (IsPausedAtAll())
            {
                m_fElapsedTime = 0.0f;
            }
        }
    }
    else
    {
        SimulateOneTick();
    }

    fInsideSimulate = false;
    UpdateSpeed();
}

bool cSimulator::TickAllObjects()
{
    bool stopped = IsPausedAtAll() || (GetMode() != kSimMode && m_nSimGlobals[kSimGlobalHouseNum] != 0);

    if (_gd.IsBuildBuyMode() && !fInsideBuildMode)
    {
        fInsideBuildMode = true;
        NotifyBuildModeObjects(1);
    }
    else if (fInsideBuildMode && !_gd.IsBuildBuyMode())
    {
        fInsideBuildMode = false;
        NotifyBuildModeObjects(0);
    }

    cXPerson::ResetNumRoutedThisFrame();
    cXPerson::ResetNumTrappedThisFrame();

    int maxID = GetObjectModule()->GetNumObjects();
    if (fCurObjectID == 0)
    {
        fCurObjectID = 1;
        m_speedMultiplier = 0.0f;
    }

    for (; fCurObjectID <= maxID; fCurObjectID++)
    {
        cXObject* obj = GetObjectModule()->GetObjectFromID(fCurObjectID);
        if (!obj)
        {
            continue;
        }

        if (obj->GetSelector()->GetGUID() == kGUID_transition_triggerplate)
        {
            int lot_tran = obj->GetAttr(0);
            cXPerson* selected_sim = _globals.GetSelectedPerson();
            if (selected_sim)
            {
                int dist = selected_sim->GetLocation().SquareDist(obj->GetLocation());
                if (dist < TRANSITION_PLATE_TRIGGER_DISTANCE)
                {
                    PreLoadLotDataset(lot_tran);
                }
            }
        }

        if (GetObjectModule()->GetSimFlag(fCurObjectID, ObjectModule::kSF_HasError))
        {
            if (obj->GetError())
            {
                obj->HandleError();
                return false;
            }

            GetObjectModule()->SetSimFlag(fCurObjectID, ObjectModule::kSF_HasError, false);
        }

        if (!GetObjectModule()->GetSimFlag(fCurObjectID, ObjectModule::kSF_Enabled))
        {
            continue;
        }
        if (stopped && !GetObjectModule()->GetSimFlag(fCurObjectID, ObjectModule::kSF_Independent))
        {
            continue;
        }

        int idleStatus = GetObjectModule()->GetIdleStatus(fCurObjectID);
        if (idleStatus > 0)
        {
            GetObjectModule()->SetIdleStatus(fCurObjectID, idleStatus - 1);
            continue;
        }

        if (!obj->Simulate(m_fTicks))
        {
            return false;
        }
        if (obj->GetError())
        {
            obj->HandleError();
            return false;
        }
    }

    fCurObjectID = 0;
    UpdateSpeed();
    return !stopped;
}

void cSimulator::Resume()
{
#if defined(EA_PLATFORM_REVOLUTION)
    if (_globals.m_pTRCTarget->IsShowing())
    {
        return;
    }
#endif

    if (IsPaused())
    {
        m_fElapsedTime = 0.0f;
        ApplyInitalObjectDepreciation();
    }

    m_nSimGlobals[kSimGlobalPaused] &= ~kPauseFlagPaused;
    UpdateSpeed();
}

void cSimulator::RestoreTrueDt()
{
    _dt = m_fOrigDt;
    m_fOrigDt = -1.0f;
}

void cSimulator::UpdateGameTime(short seconds, bool& hourChanged, bool& dayChanged)
{
    if (!bSkipATimeAdvance)
    {
        m_nSimGlobals[kSimGlobalSecond] += seconds;
    }
    else
    {
        bSkipATimeAdvance = false;
    }

    if (m_nSimGlobals[kSimGlobalSecond] >= GameTime::SecondsInAMinute)
    {
        m_nSimGlobals[kSimGlobalSecond] = m_nSimGlobals[kSimGlobalSecond] - GameTime::SecondsInAMinute;
        m_nSimGlobals[kSimGlobalMinute]++;
        if (m_nSimGlobals[kSimGlobalMinute] >= GameTime::MinutesInAnHour)
        {
            m_nSimGlobals[kSimGlobalMinute] = m_nSimGlobals[kSimGlobalMinute] - GameTime::MinutesInAnHour;
            m_nSimGlobals[kSimGlobalHour]++;
            hourChanged = true;
            if (m_nSimGlobals[kSimGlobalHour] >= GameTime::HoursInADay)
            {
                m_nSimGlobals[kSimGlobalHour] = m_nSimGlobals[kSimGlobalHour] - GameTime::HoursInADay;
                m_nSimGlobals[kSimGlobalDayCount]++;
                m_nSimGlobals[kSimGlobalDay]++;
                dayChanged = true;
                GetObjectModule()->DayChanged();
                if (m_nSimGlobals[kSimGlobalDay] > GameTime::DaysInAMonth)
                {
                    m_nSimGlobals[kSimGlobalDay] = 1;
                    m_nSimGlobals[kSimGlobalMonth]++;
                    if (m_nSimGlobals[kSimGlobalMonth] > GameTime::MonthsInAYear)
                    {
                        m_nSimGlobals[kSimGlobalMonth] = 1;
                        m_nSimGlobals[kSimGlobalYear]++;
                    }
                    m_nSimGlobals[kSimGlobalDaysInMonth] = GameTime::DaysInAMonth;
                }
            }
        }
    }

    m_currentGameTime.SetToCurrentTime();
}

void cSimulator::CheckForGameTimeChangeThresholds(bool hourChanged, bool bRecomputeLotData)
{
    if (bRecomputeLotData)
    {
        GetHouse()->ComputeAndStoreLotData();
    }

    if (!hourChanged)
    {
        return;
    }

    TimeOfDay lastTimeOfDay = GetTimeOfDay();
    TimeOfDay newTimeOfDay = ComputeTimeOfDay();
    if (newTimeOfDay != lastTimeOfDay)
    {
        m_nSimGlobals[kSimGlobalTimeOfDay] = newTimeOfDay;
        GlobalDispatch(kCommandAllRoomsLightingChanged, 0);
    }
}

void cSimulator::ApplyInitalObjectDepreciation()
{
    if (GetGlobal(kSimGlobalDepreciationOff))
    {
        return;
    }

    ObjectModule* objModule = GetObjectModule();
    if (!objModule)
    {
        return;
    }

    for (int currId = 0; currId <= objModule->GetNumObjects(); currId++)
    {
        cXObject* obj = objModule->GetObjectFromID(currId);
        if (!obj)
        {
            continue;
        }

        signed short value = obj->GetData(cXObject::kObjDataCurrentValue);
        const ObjDefinition* def = obj->GetDef();
        if (value >= def->price)
        {
            obj->ApplyDepreciation();
        }
    }
}

void cSimulator::PreLoadLotDataset(int lot)
{
    if (!lot)
    {
        return;
    }
    if (lot == m_DatasetLoaded)
    {
        return;
    }

    if (m_DatasetLoaded)
    {
        PostDelRefLotDataset();
    }

    m_DatasetLoaded = lot;
    char housepredataset[64];
    Sprintf(housepredataset, "housepre%02d", lot);
    _datasetman.AddRefAsync(housepredataset);
    Sprintf(housepredataset, "housepre%02db", m_DatasetLoaded);
    _datasetman.AddRefAsync(housepredataset);
    Sprintf(housepredataset, "housepre%02dc", m_DatasetLoaded);
    _datasetman.AddRefAsync(housepredataset);
}

void cSimulator::PostDelRefLotDataset()
{
    if (!m_DatasetLoaded)
    {
        return;
    }

    char housepredataset[64];
    Sprintf(housepredataset, "housepre%02d", m_DatasetLoaded);
    _datasetman.DelRefAsync(housepredataset, EResourceManager::DISABLE_CACHING);
    Sprintf(housepredataset, "housepre%02db", m_DatasetLoaded);
    _datasetman.DelRefAsync(housepredataset, EResourceManager::DISABLE_CACHING);
    Sprintf(housepredataset, "housepre%02dc", m_DatasetLoaded);
    _datasetman.DelRefAsync(housepredataset, EResourceManager::DISABLE_CACHING);
    m_DatasetLoaded = 0;
}

int cSimulator::GetPlayerCheatsValue()
{
    unsigned int cheats = _globals.GetPlayerCheats();
    m_nSimGlobals[kSimGlobalCheatsLow] = cheats;
    m_nSimGlobals[kSimGlobalCheatsHigh] = m_nSimGlobals[kSimGlobalCheatsLow] >> 16;
    return cheats;
}

void cSimulator::UpdateSpeed()
{
    if (GetSimulator()->IsPausedAtAll() || GetSimulator()->IsStopped())
    {
        m_speedMultiplier = 0.0f;
    }
    else
    {
        m_speedMultiplier = TranslateSpeedToFloat((cSimulator::SimSpeed)m_nSimGlobals[kSimGlobalSpeed]);
    }
}

float cSimulator::TranslateSpeedToFloat(cSimulator::SimSpeed speed)
{
    switch (speed)
    {
        case kSpeedMed:
            return SPEED_MULTIPLIER_REGULAR;
        case kSpeedSlow:
            return SPEED_MULTIPLIER_MOSTLY_SLOW;
        case kSpeedFast:
            return SPEED_MULTIPLIER_MOSTLY_FAST;
        case kSpeedVeryFast:
            return SPEED_MULTIPLIER_VERY_FAST;
    }

    return SPEED_MULTIPLIER_REGULAR;
}

void cSimulator::SetGameTime(short year, short month, short day, short hour, short minute, short second)
{
    m_nSimGlobals[kSimGlobalYear] = year;
    m_nSimGlobals[kSimGlobalMonth] = month;
    m_nSimGlobals[kSimGlobalDay] = day;
    m_nSimGlobals[kSimGlobalHour] = hour;
    m_nSimGlobals[kSimGlobalMinute] = minute;
    m_nSimGlobals[kSimGlobalSecond] = second;
    m_currentGameTime = GameTime::Now();
    m_nSimGlobals[kSimGlobalTimeOfDay] = ComputeTimeOfDay();
}

void cSimulator::SetGameTime(GameTime time)
{
    time.GetTimeParts(m_nSimGlobals[kSimGlobalYear], m_nSimGlobals[kSimGlobalMonth], m_nSimGlobals[kSimGlobalDay],
                      m_nSimGlobals[kSimGlobalHour], m_nSimGlobals[kSimGlobalMinute], m_nSimGlobals[kSimGlobalSecond]);
    m_currentGameTime = GameTime::Now();
    m_nSimGlobals[kSimGlobalTimeOfDay] = ComputeTimeOfDay();
}

void cSimulator::SetTimeOfDay(short hour, short minute, short second)
{
    m_nSimGlobals[kSimGlobalHour] = hour;
    m_nSimGlobals[kSimGlobalMinute] = minute;
    m_nSimGlobals[kSimGlobalSecond] = second;
    m_currentGameTime = GameTime::Now();
    m_nSimGlobals[kSimGlobalTimeOfDay] = ComputeTimeOfDay();
    bSkipATimeAdvance = true;
}

int cSimulator::GetFunds() const { return m_Funds; }

void cSimulator::SetFunds(int funds)
{
    if (funds == m_Funds)
    {
        return;
    }

    m_Funds = funds;
    if (funds > MAX_FUNDS)
    {
        m_Funds = MAX_FUNDS;
    }

    m_nSimGlobals[kSimGlobalFundsLow] = m_Funds % kSimGlobalHighUnit;
    m_nSimGlobals[kSimGlobalFundsHigh] = m_Funds / kSimGlobalHighUnit;
}

bool cSimulator::AddListener(unsigned short listenerID,
                             unsigned short simID,
                             ECTRL_CMD command,
                             unsigned short callbackParam)
{
    E_ASSERT(listenerID != 0);

    for (unsigned int i = 0; i < listenerEvents.size(); i++)
    {
        if (listenerEvents[i].listenerID == listenerID && listenerEvents[i].simID == simID &&
            listenerEvents[i].command == command)
        {
            return true;
        }
    }

    ListenPacket newPacket;
    newPacket.listenerID = listenerID;
    newPacket.simID = simID;
    newPacket.command = command;
    newPacket.callbackParam = callbackParam;
    newPacket.bActive = false;
    newPacket.bMarkedForDelete = false;

    if (simID == listenerSelectedSimID)
    {
        if (!TurnOnEvent(newPacket))
        {
            return false;
        }
    }

    listenerEvents.push_back(newPacket);
    return true;
}

void cSimulator::RemoveListener(unsigned short listenerID, unsigned short simID, ECTRL_CMD command, unsigned short)
{
    for (unsigned int i = 0; i < listenerEvents.size(); i++)
    {
        if (listenerEvents[i].listenerID == listenerID && listenerEvents[i].simID == simID &&
            listenerEvents[i].command == command)
        {
            if (listenerEvents[i].bActive == true)
            {
                TurnOffEvent(listenerEvents[i]);
            }
            if (bInListenerCallback)
            {
                listenerEvents[i].bMarkedForDelete = true;
            }
            else
            {
                listenerEvents.erase(&listenerEvents[i]);
            }
            break;
        }
    }

    if (listenerEvents.size() == 0)
    {
        StopListenerFilter();
        listenerSelectedSimID = 0;
    }
}

void cSimulator::RemoveAllForListener(unsigned short listenerID)
{
    for (unsigned int i = 0; i < listenerEvents.size(); i++)
    {
        if (listenerEvents[i].listenerID != listenerID)
        {
            continue;
        }

        if (listenerEvents[i].bActive == true)
        {
            TurnOffEvent(listenerEvents[i]);
        }

        if (bInListenerCallback)
        {
            listenerEvents[i].bMarkedForDelete = true;
        }
        else
        {
            listenerEvents.erase(&listenerEvents[i]);
            i--;
        }
    }

    if (listenerEvents.size() == 0)
    {
        StopListenerFilter();
        listenerSelectedSimID = 0;
    }
}

void cSimulator::RemoveAllListeners()
{
    for (unsigned int i = 0; i < listenerEvents.size(); i++)
    {
        if (listenerEvents[i].bActive == true)
        {
            TurnOffEvent(listenerEvents[i]);
        }
    }

    listenerEvents.clear();
    listenerSelectedSimID = 0;
    StopListenerFilter();
}

void cSimulator::ListenForInputs()
{
    unsigned int i;
    if (listenerEvents.size() == 0)
    {
        return;
    }

    unsigned short lastSelectedSimID = listenerSelectedSimID;
    if (!_globals._pSelectedSim)
    {
        listenerSelectedSimID = 0;
    }
    else
    {
        listenerSelectedSimID = _globals._pSelectedSim->GetID();
    }

    if (IsPausedAtAll())
    {
        StopListenerFilter();
        bListenerFilterPaused = true;
    }
    else if (bListenerFilterPaused)
    {
        StartListenerFilter();
        for (i = 0; i < listenerEvents.size(); i++)
        {
            if (listenerEvents[i].simID == listenerSelectedSimID)
            {
                listenerEvents[i].bActive = false;
                TurnOnEvent(listenerEvents[i]);
            }
        }

        bListenerFilterPaused = false;
    }

    if (lastSelectedSimID != listenerSelectedSimID)
    {
        if (lastSelectedSimID)
        {
            for (i = 0; i < listenerEvents.size(); i++)
            {
                if (listenerEvents[i].simID == lastSelectedSimID)
                {
                    TurnOffEvent(listenerEvents[i]);
                }
            }
        }

        if (listenerSelectedSimID)
        {
            for (i = 0; i < listenerEvents.size(); i++)
            {
                if (listenerEvents[i].simID == listenerSelectedSimID)
                {
                    TurnOnEvent(listenerEvents[i]);
                }
            }
        }

        if (!listenerActiveEventCount && bListenerFilterActive)
        {
            StopListenerFilter();
        }
    }
    else if (bListenerFilterActive)
    {
        for (i = 0; i < listenerEvents.size(); i++)
        {
            if (listenerEvents[i].bActive)
            {
                CheckForEvent(listenerEvents[i]);
            }
        }

        for (i = 0; i < listenerEvents.size(); i++)
        {
            if (!listenerEvents[i].bMarkedForDelete)
            {
                continue;
            }

            if (listenerEvents[i].bActive)
            {
                TurnOffEvent(listenerEvents[i]);
            }
            listenerEvents.erase(&listenerEvents[i]);
            i--;
        }

        if (!listenerActiveEventCount)
        {
            StopListenerFilter();
        }
    }
}

bool cSimulator::TurnOnEvent(cSimulator::ListenPacket& packet)
{
    if (packet.bActive)
    {
        return true;
    }

    EController* pCtrl = GetPlayersController();
    if (!pCtrl)
    {
        return false;
    }

    if (!bListenerFilterActive)
    {
        StartListenerFilter();
    }

    pCtrl->AddCmdToFilter(listenerFilterID, packet.command);
    packet.bActive = true;
    listenerActiveEventCount++;
    return true;
}

bool cSimulator::TurnOffEvent(cSimulator::ListenPacket& packet)
{
    if (!packet.bActive)
    {
        return true;
    }

    EController* pCtrl = GetPlayersController();
    if (!pCtrl)
    {
        return false;
    }

    pCtrl->RemoveCmdFromFilter(listenerFilterID, packet.command);
    packet.bActive = false;
    listenerActiveEventCount--;
    return true;
}

void cSimulator::CheckForEvent(cSimulator::ListenPacket& packet)
{
    signed short valueArray[cXObject::kNumTemps];
    if (!packet.bActive)
    {
        return;
    }

    EController* pCtrl = GetPlayersController();
    if (!pCtrl)
    {
        return;
    }

    if (!listenerFilterID)
    {
        return;
    }
    if (!pCtrl->GetCmdPressed(packet.command, listenerFilterID))
    {
        return;
    }

    cXObject* obj = GetObjectModule()->GetObjectFromID(packet.listenerID);
    if (!obj)
    {
        packet.bMarkedForDelete = true;
        return;
    }

    E_ASSERT(obj->GetFnTable()->GetTreeID(kOEP_listenForInput));
    valueArray[0] = packet.callbackParam;
    bInListenerCallback = true;
    obj->RunTree(kOEP_listenForInput, packet.simID, valueArray);
    bInListenerCallback = false;
}

void cSimulator::StartListenerFilter()
{
    if (listenerFilterID)
    {
        return;
    }

    EController* pCtrl = GetPlayersController();
    if (pCtrl)
    {
        listenerFilterID = pCtrl->AddFilter(0, "ListenForInput", kListenerFilterPriority);
        bListenerFilterActive = true;
    }
}

void cSimulator::StopListenerFilter()
{
    if (!listenerFilterID)
    {
        return;
    }

    EController* pCtrl = GetPlayersController();
    if (pCtrl && listenerFilterID)
    {
        pCtrl->RemoveFilter(listenerFilterID);
    }

    listenerFilterID = 0;
    bListenerFilterActive = false;
}

EController* cSimulator::GetPlayersController()
{
    if (_gpAptViewer)
    {
        return _gpAptViewer->GetPlayersController();
    }
    return NULL;
}

void cSimulator::NotifySimOfCancel()
{
    cXPerson* selected_sim = _globals.GetSelectedPerson();
    if (selected_sim)
    {
        selected_sim->SetPersonData(cXPerson::kPersonDataUserCancel, 1);
    }
}

void cSimulator::ApplyGlobalDamage(const Weather::DamageEvent& damage)
{
    if (_globals.Cheats.m_cheatIgnoreDamage)
    {
        return;
    }

    ObjectModule* pObjModule = GetObjectModule();
    if (!pObjModule)
    {
        return;
    }

    for (cXObject* pObject = pObjModule->GetFirst(); pObject; pObject = pObject->GetNext())
    {
        pObject->ApplyDamage(damage, 1);
    }
}

void cSimulator::NotifyBuildModeObjects(int mode)
{
    signed short params[cXObject::kNumTemps];
    params[0] = mode;

    ObjectModule* pObjModule = GetObjectModule();
    if (!pObjModule)
    {
        return;
    }

    for (cXObject* pObject = pObjModule->GetFirst(); pObject; pObject = pObject->GetNext())
    {
        if (pObject->GetTreeID(kOEP_buildModeNotify))
        {
            pObject->RunTree(kOEP_buildModeNotify, 0, params);
        }
    }
}
