#include "target/game/simulator/core/patch.h"
#include "target/game/simulator/core/ambientscoreplayer.h"
#include "target/game/simulator/core/boxx.h"
#include "common/engine/resource/e_rsoundtrackdata.h"
#include "common/engine/resource/e_rsoundevent.h"
#include <EASTL/map.h>
#include <EASTL/functional.h>
#include <EASTL/internal/red_black_tree.h>
#include "target/game/simulator/utility/srand.h"
#include "target/game/simulator/core/igzsndsys.h"
#include "target/game/simulator/core/gzsndsys.h"
#include "target/game/simulator/core/sndevthitpatch.h"
#include "common/engine/core/e_engine.h"
#include "target/game/global.h"
#include "target/game/optionsrecon.h"
#include "target/game/simulator/core/gamesound.h"
#include "common/base/e_standard_macros.h"

float g_musicMinVolume = 0.15f;
static int s_activeDuckPri;
cHitMan* g_pHitMan;
bool cTrack::s_superDuckEnabled;
unsigned char cTrack::s_maxSfxDuckPri;
unsigned char cTrack::s_maxVoxDuckPri;
unsigned char cTrack::s_maxMusicDuckPri;

TrackDataReader::TrackDataReader()
{
    m_trackData = NULL;
    m_index = 0;
}

TrackDataReader::~TrackDataReader() { m_trackData = NULL; }

TrackDataReader& TrackDataReader::operator=(TrackDataReader& r)
{
    m_trackData = r.m_trackData;
    m_index = r.m_index;
    return *this;
}

TrackDataReader& TrackDataReader::operator=(ERSoundTrackData* pData)
{
    m_trackData = pData;
    m_index = 0;
    return *this;
}

TrackDataReader& TrackDataReader::operator--()
{
    m_index -= 1;
    return *this;
}

TrackDataReader& TrackDataReader::operator+=(int n)
{
    m_index += n;
    return *this;
}

SndInstruction& TrackDataReader::ReadCommand()
{
    static SndInstruction nopInst;
    if (!m_trackData)
    {
        Trace();
        nopInst.m_reg.m_cmd = kSndCmdEnd;
        nopInst.m_reg.m_reg1 = 0;
        nopInst.m_reg.m_reg2 = 0;
        nopInst.m_reg.m_reg3 = 0;
        return nopInst;
    }
    if (m_index < m_trackData->GetProgramSize())
    {
        return m_trackData->GetInstruction(m_index++);
    }
    Trace();
    return m_trackData->GetInstruction(m_trackData->GetProgramSize() - 1);
}

void TrackDataReader::Trace() const {}

void cTrack::HandleTrackFlowError(char*)
{
    if (m_soundEvent)
        m_tdrCurrentInstructionPos.Trace();
    Kill();
}

bool cHitMan::RegisterSourceDataRequestHandler(bool (*pfn)(int, int, int*))
{
    m_pfnHandleSourceDataFieldRequest = pfn;
    return true;
}

bool cHitMan::GetSourceDataField(int lSourceId, int lField, int* pValue)
{
    bool bOk = m_pfnHandleSourceDataFieldRequest(lSourceId, lField, pValue);
    return bOk;
}

cHitControlGroup* cHitMan::ControlGroup(int lControlGroupId)
{
    cHitControlGroup* pControlGroup;
    eastl::map<int, cHitControlGroup*, eastl::less<int>, eastl::allocator>::iterator it =
        m_ControlGroupMap.find(lControlGroupId);
    if (it == m_ControlGroupMap.end())
    {
        pControlGroup = new cHitControlGroup(lControlGroupId);
        m_ControlGroupMap[lControlGroupId] = pControlGroup;
    }
    else
    {
        pControlGroup = (*it).second;
    }
    return pControlGroup;
}

cHitControlGroup::cHitControlGroup(int id)
{
    m_lControlGroupId = id;
    m_lVolume = 0x400;
}

bool cHitControlGroup::SetVolume(int lVolume)
{
    m_lVolume = lVolume;
    eastl::list<cTrack*, eastl::allocator>& listActive = g_pHitMan->ActiveTrackList();
    eastl::list<cTrack*, eastl::allocator>::iterator itTrack;
    eastl::list<cTrack*, eastl::allocator>::iterator itTrackEnd = listActive.end();
    for (itTrack = listActive.begin(); itTrack != itTrackEnd; itTrack++)
    {
        cTrack* track = *itTrack;
        if (g_pHitMan->GetSoundCache()->IsInMemory(track))
        {
            if (track->GetControlGroup() == m_lControlGroupId)
            {
                track->UpdateVolPan();
            }
        }
    }
    return true;
}

cHitMan::cHitMan()
    : m_TrackUpdateList(eastl::allocator("EASTL list"))
    , m_bCallbackEnabled(false)
    , m_ControlGroupMap(eastl::allocator("EASTL map"))
    , m_pfnHandleSourceDataFieldRequest(NULL)
    , m_DuckMap(eastl::allocator("EASTL map"))
{ m_pSoundCache = new cSoundCache; }

bool cHitMan::Init()
{
    for (int i = kMinSequenceGroup; i <= kMaxSequenceGroup; i++)
    {
        SetSequenceGroupTrackId(i, NULL);
    }
    g_pHitMan = this;
    m_Timer.Init();
    m_Timer.Start();
    m_bCallbackEnabled = true;
    return true;
}

cHitMan::~cHitMan() { SAFE_DELETE(m_pSoundCache); }

bool cHitMan::Shutdown()
{
    GetSoundCache()->KillAll();
    GetSoundCache()->Shutdown();
    eastl::map<int, cHitControlGroup*, eastl::less<int>, eastl::allocator>::iterator itBegin =
        m_ControlGroupMap.begin();
    eastl::map<int, cHitControlGroup*, eastl::less<int>, eastl::allocator>::iterator itEnd = m_ControlGroupMap.end();
    eastl::map<int, cHitControlGroup*, eastl::less<int>, eastl::allocator>::iterator it = itBegin;
    for (; it != itEnd; it++)
    {
        cHitControlGroup* pControlGroup = (*it).second;
        if (pControlGroup)
            delete pControlGroup;
    }
    m_ControlGroupMap.erase(itBegin, itEnd);
    m_Timer.Shutdown();
    return true;
}

void cHitMan::UpdateActiveTrackVolumes()
{
    cTrack* tracks[cSoundCache::kMaxTracks];
    eastl::list<cTrack*, eastl::allocator>::iterator it = m_TrackUpdateList.begin();
    int j = 0;
    int i = 0;
    while (i < cSoundCache::kMaxTracks && it != m_TrackUpdateList.end())
    {
        tracks[i] = *it;
        i++;
        it++;
        j++;
    }
    for (i = 0; i < j; i++)
    {
        if (tracks[i])
            tracks[i]->UpdateVolPan();
    }
}

void cHitMan::SetSequenceGroupTrackId(int group, ERSoundEvent* pEvent)
{ m_alSequenceGroupTrackId[group - kMinSequenceGroup] = pEvent; }

ERSoundEvent* cHitMan::SequenceGroupTrackId(int group) { return m_alSequenceGroupTrackId[group - kMinSequenceGroup]; }

void cHitMan::TimerCallback()
{
    if (m_bCallbackEnabled)
    {
        m_Timer.Update();
        m_itUpdate = m_TrackUpdateList.begin();
        while (m_itUpdate != m_TrackUpdateList.end())
        {
            eastl::list<cTrack*, eastl::allocator>::iterator itCopy(m_itUpdate);
            cTrack* track = *m_itUpdate;
            if (track && g_pHitMan->GetSoundCache()->IsInMemory(track))
            {
                track->HandleTimerCallback();
            }
            if (m_itUpdate == itCopy)
            {
                m_itUpdate++;
            }
        }
    }
}

bool cHitMan::AddToUpdateList(cTrack* pTrack)
{
    RemoveFromUpdateList(pTrack);
    m_TrackUpdateList.push_back(pTrack);
    return true;
}

bool cHitMan::RemoveFromUpdateList(const cTrack* pTrack)
{
    eastl::list<cTrack*, eastl::allocator>::iterator it;
    for (it = m_TrackUpdateList.begin(); it != m_TrackUpdateList.end(); it++)
    {
        if (*it == pTrack)
            break;
    }
    if (it == m_TrackUpdateList.end())
        return false;
    if (it == m_itUpdate)
    {
        m_itUpdate++;
    }
    m_TrackUpdateList.erase(it);
    return true;
}

void cHitMan::DuckMapSetSndobPri(cTrack* pSndob, int lPri)
{
    if (lPri != 0)
    {
        m_DuckMap[pSndob] = lPri;
    }
    else
    {
        m_DuckMap.erase(pSndob);
    }
    int lNewDuckPri = DuckMapMaxPri();
    s_activeDuckPri = lNewDuckPri;
    UpdateActiveTrackVolumes();
}

int cHitMan::DuckMapMaxPri()
{
    int lMaxPri = 0;
    eastl::map<cTrack*, int, eastl::less<cTrack*>, eastl::allocator>::iterator itEnd = m_DuckMap.end();
    eastl::map<cTrack*, int, eastl::less<cTrack*>, eastl::allocator>::iterator it = m_DuckMap.begin();
    while (it != itEnd)
    {
        int lPri = (*it).second;
        if (lPri > lMaxPri)
            lMaxPri = lPri;
        it++;
    }
    return lMaxPri;
}

void cHitMan::DuckMapRemoveAll()
{
    m_DuckMap.erase(m_DuckMap.begin(), m_DuckMap.end());
    s_activeDuckPri = 0;
    UpdateActiveTrackVolumes();
}

typedef TArray<TArray<SndEvtHitPatch, TArrayERSoundEventAllocator>, TArrayERSoundEventAllocator> HitListArray;

cTrack::cTrack(ERSoundEvent* pEvent)
    : m_pCurrentPatch(NULL)
    , m_lTimeNextCommand(0)
    , m_bIsPlaying(false)
    , m_lPauseRefs(0)
    , m_lLastChooseValue(-1)
    , m_pChannel(NULL)
    , m_lVolume(0x400)
    , m_lPan(0x200)
    , m_lPatchId(NULL)
    , m_fadeOn(0)
    , m_killAfterFade(0)
    , m_fadeVar(0)
    , m_fadeDest(0)
    , m_fadeSpeed(0)
{
    m_bIsPaused = false;
    m_lSource = 0;
    memset(m_regs, 0, sizeof(m_regs));
    pEvent->AddRef();
    m_soundEvent = pEvent;
    m_timeToPlayAt = 0.0f;
    m_pCurrentList = NULL;
    m_pCurrentPatch = NULL;
    if (pEvent->m_hitlists.GetSize() > 0)
    {
        m_pCurrentList = &m_soundEvent->m_hitlists[0];
    }
    if (m_pCurrentList && m_pCurrentList->GetSize() > 0)
    {
        m_lPatchId = &(*m_pCurrentList)[0];
    }
}

cTrack::~cTrack()
{
    OnEndPlaying();
    if (m_pChannel)
    {
        m_pChannel->Shutdown();
        SAFE_DELETE(m_pChannel);
    }
    g_pHitMan->GetSoundCache()->onTrackDelete(this);
    SAFE_DEL_REF(m_soundEvent);
}

bool cTrack::OnStartPlaying()
{
    if (m_soundEvent->m_prob < 100)
    {
        if (m_soundEvent->m_prob == 0)
            return false;
        if (SRand(100) >= (int)m_soundEvent->m_prob)
            return false;
    }
    if (m_soundEvent->m_duck & 1)
    {
        if (m_soundEvent->m_duckingPri > 1)
            SetRegister(kTrackRegisterDuckPri, m_soundEvent->m_duckingPri - 1);
    }
    return true;
}

bool cTrack::OnEndPlaying()
{
    if (m_soundEvent->m_duck & 1)
    {
        SetRegister(kTrackRegisterDuckPri, 0);
    }
    if (m_soundEvent->m_loop)
        return false;
    return true;
}

ERSoundTrackData* cTrack::StartPos() { return m_soundEvent->m_trackData; }

void cTrack::HandleTimerCallback()
{
    if (m_bIsPlaying)
    {
        if (m_lPauseRefs == 0)
        {
            if (m_fadeOn)
            {
                int lCurrentValue = RegisterVal(m_fadeVar);
                if (m_fadeSpeed == 0)
                    m_fadeOn = 0;
                if (((m_fadeSpeed > 0) ^ (m_fadeDest > lCurrentValue)) != 0)
                {
                    m_fadeSpeed = -m_fadeSpeed;
                }
                lCurrentValue += m_fadeSpeed;
                bool bDone =
                    (m_fadeSpeed > 0 && lCurrentValue > m_fadeDest) || (m_fadeSpeed < 0 && lCurrentValue < m_fadeDest);
                if (bDone)
                {
                    lCurrentValue = m_fadeDest;
                    if (bDone)
                        m_fadeOn = 0;
                }
                SetRegister(m_fadeVar, lCurrentValue);
            }
            if (m_killAfterFade)
            {
                if (m_fadeOn)
                {
                    Kill();
                    m_killAfterFade = 0;
                    return;
                }
            }
            unsigned int time = g_pHitMan->Timer()->GetElapsedTime();
            if ((int)time < 0)
            {
                HandleTrackFlowError("Timer wrapped around while at breakpoint");
            }
            int lNumCommands = 0;
            while (m_lTimeNextCommand != 0 && time >= m_lTimeNextCommand)
            {
                if ((int)m_lTimeNextCommand < 0)
                {
                    HandleTrackFlowError("Instruction time wrapped around while at breakpoint");
                }
                DoCommand();
                if (lNumCommands++ > 100)
                {
                    HandleTrackFlowError("Too many instructions executed without wait (infinite loop?)");
                }
            }
        }
    }
}

bool cTrack::PlayPause(int argInstId, int argVol, int argPan, float timeToPlayAt)
{
    m_timeToPlayAt = timeToPlayAt;
    if (m_bIsPlaying)
    {
        if (m_soundEvent->m_interrupt == 1)
        {
            return true;
        }
    }
    if (m_bIsPlaying && IsPaused())
    {
        m_lPauseRefs = 1;
        return Unpause();
    }
    int group = GetControlGroup();
    if (group != kGroupMusic)
    {
        cHitControlGroup* pGroup = g_pHitMan->ControlGroup(group);
        if (pGroup)
        {
            if (pGroup->Volume() == 0)
            {
                return true;
            }
        }
    }
    memset(m_regs, 0, sizeof(m_regs));
    m_lPan = argPan;
    m_fadeOn = 0;
    m_fadeVar = 0;
    m_fadeDest = 0;
    m_fadeSpeed = 0;
    m_killAfterFade = 0;
    SetRegister(kTrackRegisterArgInstId, argInstId);
    SetRegister(kTrackRegisterArgVol, argVol);
    SetRegister(kTrackRegisterArgPan, argPan);
    m_lPauseRefs = 0;
    SetRegister(kTrackRegisterVolume, argVol);
    int argsType = m_soundEvent->m_argsType;
    if (argsType != kArgsNormal && argsType >= kArgsNormal && argsType < kArgsXYZ)
    {
        SetInstanceId(argInstId);
    }
    if (!OnStartPlaying())
        return true;
    SetPatch(m_lPatchId, timeToPlayAt);
    UpdateVolPan();
    m_tdrPlayPos = StartPos();
    m_tdrLoopPos = m_tdrPlayPos;
    m_lTimeNextCommand = g_pHitMan->Timer()->GetElapsedTime();
    m_bIsPlaying = true;
    Pause();
    return true;
}

bool cTrack::Pause()
{
    m_lPauseRefs = 1;
    if (IsPlaying())
    {
        if (m_pChannel)
            m_pChannel->Pause();
        g_pHitMan->RemoveFromUpdateList(this);
    }
    return true;
}

bool cTrack::Unpause()
{
    m_lPauseRefs = 0;
    if (IsPlaying())
    {
        if (m_pChannel)
            m_pChannel->Unpause();
        m_lTimeNextCommand = g_pHitMan->Timer()->GetElapsedTime();
        g_pHitMan->AddToUpdateList(this);
    }
    return true;
}

bool cTrack::Stop()
{
    if (!IsPlaying())
        return true;
    if (m_pChannel && m_pChannel->IsPlaying())
    {
        SetRegister(kTrackRegisterFadeDest, 0);
        SetRegister(kTrackRegisterFadeVar, kTrackRegisterVolume);
        SetRegister(kTrackRegisterFadeSpeed, 100);
        m_killAfterFade = 1;
        SetRegister(kTrackRegisterFadeOn, 1);
    }
    else
    {
        Kill();
    }
    return true;
}

bool cTrack::Kill()
{
    m_bIsPlaying = false;
    NoteOff();
    SetPatch(NULL, _sysclock.GetSec());
    m_tdrPlayPos = StartPos();
    m_lTimeNextCommand = 0;
    g_pHitMan->RemoveFromUpdateList(this);
    g_pHitMan->DuckMapSetSndobPri(this, 0);
    memset(m_regs, 0, sizeof(m_regs));
    m_fadeOn = 0;
    m_fadeVar = 0;
    m_fadeDest = 0;
    m_fadeSpeed = 0;
    m_killAfterFade = 0;
    return true;
}

int cTrack::RegisterVal(int lRegisterId)
{
    switch (lRegisterId)
    {
        case kTrackRegisterArgInstId:
        case kTrackRegisterArgVol:
        case kTrackRegisterArgPan:
        case kTrackRegisterArg4:
        case kTrackRegisterV1:
        case kTrackRegisterV2:
        case kTrackRegisterV3:
        case kTrackRegisterV4:
            return m_regs[lRegisterId - 1];
        case kTrackRegisterVolume:
            return m_lVolume;
        case kTrackRegisterPan:
            return m_lPan;
        case kTrackRegisterPatch:
            return (int)m_lPatchId;
        case kTrackRegisterFadeOn:
            return m_fadeOn;
        case kTrackRegisterKillAfterFade:
            return m_killAfterFade;
        case kTrackRegisterFadeVar:
            return m_fadeVar;
        case kTrackRegisterFadeDest:
            return m_fadeDest;
        case kTrackRegisterFadeSpeed:
            return m_fadeSpeed;
        case kTrackRegisterDuckPri:
            return s_activeDuckPri;
        default:
            return 1;
    }
}

bool cTrack::SetRegister(int lRegisterId, int lValue)
{
    bool bOk = true;
    SetCompareFlags(lValue, 0);
    switch (lRegisterId)
    {
        case kTrackRegisterArgInstId:
        case kTrackRegisterArgVol:
        case kTrackRegisterArgPan:
        case kTrackRegisterArg4:
        case kTrackRegisterV1:
        case kTrackRegisterV2:
        case kTrackRegisterV3:
        case kTrackRegisterV4:
            m_regs[lRegisterId - 1] = lValue;
            break;
        case kTrackRegisterVolume:
            m_lVolume = lValue;
            bOk = UpdateVolPan();
            break;
        case kTrackRegisterPan:
            m_lPan = lValue;
            bOk = UpdateVolPan();
            break;
        case kTrackRegisterPatch:
            m_lPatchId = (SndEvtHitPatch*)lValue;
            bOk = SetPatch((SndEvtHitPatch*)lValue, m_timeToPlayAt);
            if (bOk)
                UpdateVolPan();
            break;
        case kTrackRegisterFadeOn:
            if (IsPlaying() && lValue)
            {
                m_fadeOn = 1;
            }
            else
            {
                m_fadeOn = 0;
            }
            break;
        case kTrackRegisterKillAfterFade:
            m_killAfterFade = lValue;
            break;
        case kTrackRegisterFadeVar:
            m_fadeVar = lValue;
            break;
        case kTrackRegisterFadeDest:
            m_fadeDest = lValue;
            break;
        case kTrackRegisterFadeSpeed:
            m_fadeSpeed = lValue;
            break;
        case kTrackRegisterDuckPri:
            g_pHitMan->DuckMapSetSndobPri(this, lValue);
            break;
    }
    if (!bOk)
    {
        HandleTrackFlowError("Could not set register");
    }
    return bOk;
}

int cTrack::GetVHitList(int list)
{
    if (list < 0)
        list = 0;
    if (list >= m_soundEvent->m_hitlists.GetSize())
    {
        list = m_soundEvent->m_hitlists.GetSize() - 1;
    }
    TArray<SndEvtHitPatch, TArrayERSoundEventAllocator>* hpl = &m_soundEvent->m_hitlists[list];
    return (int)hpl;
}

bool cTrack::DoCommand()
{
    m_tdrCurrentInstructionPos = m_tdrPlayPos;
    SndInstruction cmd = m_tdrPlayPos.ReadCommand();
    switch (cmd.m_reg.m_cmd)
    {
        case kSndCmdNoteOn:
            NoteOn();
            break;
        case kSndCmdLoadB:
        case kSndCmdLoadL:
        {
            int lVal = cmd.m_regVal.m_val;
            SetRegister(cmd.m_reg.m_reg1, lVal);
            break;
        }
        case kSndCmdSet:
        {
            int lVal = RegisterVal(cmd.m_reg.m_reg2);
            SetRegister(cmd.m_reg.m_reg1, lVal);
            break;
        }
        case kSndCmdSetLT:
        {
            int lVal = RegisterVal(cmd.m_reg.m_reg2);
            SetRegister(cmd.m_reg.m_reg1, lVal);
            break;
        }
        case kSndCmdJump:
        {
            int lJumpAddr = cmd.m_regVal.m_val;
            m_tdrPlayPos += lJumpAddr;
            break;
        }
        case kSndCmdEnd:
            if (OnEndPlaying())
            {
                m_lTimeNextCommand = g_pHitMan->Timer()->TimeNTicksFromNow(2);
                Stop();
            }
            else
            {
                m_tdrPlayPos = StartPos();
                m_tdrLoopPos = m_tdrPlayPos;
            }
            break;
        case kSndCmdWait:
        {
            int lTicks = RegisterVal(cmd.m_reg.m_reg1);
            m_lTimeNextCommand = g_pHitMan->Timer()->TimeNTicksFromNow(lTicks);
            break;
        }
        case kSndCmdWaitSamp:
            m_lTimeNextCommand = g_pHitMan->Timer()->TimeNTicksFromNow(2);
            if (m_pChannel)
            {
                if (m_pChannel->IsPlaying())
                {
                    --m_tdrPlayPos;
                }
            }
            break;
        case kSndCmdWaitEq:
        {
            int lSrcValue = RegisterVal(cmd.m_reg.m_reg1);
            int lDestValue = RegisterVal(cmd.m_reg.m_reg2);
            if (lSrcValue != lDestValue)
            {
                --m_tdrPlayPos;
                m_lTimeNextCommand = g_pHitMan->Timer()->TimeNTicksFromNow(2);
            }
            break;
        }
        case kSndCmdTest:
        {
            int lVal = RegisterVal(cmd.m_reg.m_reg1);
            SetCompareFlags(lVal, 0);
            break;
        }
        case kSndCmdCmp:
        {
            int lSrcVal = RegisterVal(cmd.m_reg.m_reg1);
            int lDestVal = RegisterVal(cmd.m_reg.m_reg2);
            SetCompareFlags(lSrcVal, lDestVal);
            break;
        }
        case kSndCmdIfEq:
        {
            int lJumpAddr = cmd.m_regVal.m_val;
            if (m_bCompareFlagEqual)
            {
                m_tdrPlayPos += lJumpAddr;
            }
            break;
        }
        case kSndCmdIfNe:
        {
            int lJumpAddr = cmd.m_regVal.m_val;
            if (!m_bCompareFlagEqual)
            {
                m_tdrPlayPos += lJumpAddr;
            }
            break;
        }
        case kSndCmdIfGt:
        {
            int lJumpAddr = cmd.m_regVal.m_val;
            if (m_bCompareFlagGreater && !m_bCompareFlagEqual)
            {
                m_tdrPlayPos += lJumpAddr;
            }
            break;
        }
        case kSndCmdIfLt:
        {
            int lJumpAddr = cmd.m_regVal.m_val;
            if (m_bCompareFlagLess && !m_bCompareFlagEqual)
            {
                m_tdrPlayPos += lJumpAddr;
            }
            break;
        }
        case kSndCmdIfGe:
        {
            int lJumpAddr = cmd.m_regVal.m_val;
            if (m_bCompareFlagGreater || m_bCompareFlagEqual)
            {
                m_tdrPlayPos += lJumpAddr;
            }
            break;
        }
        case kSndCmdIfLe:
        {
            int lJumpAddr = cmd.m_regVal.m_val;
            if (m_bCompareFlagLess || m_bCompareFlagEqual)
            {
                m_tdrPlayPos += lJumpAddr;
            }
            break;
        }
        case kSndCmdAdd:
        {
            int lDestReg = cmd.m_reg.m_reg1;
            int lValue = RegisterVal(lDestReg);
            lValue += RegisterVal(cmd.m_reg.m_reg2);
            SetRegister(lDestReg, lValue);
            break;
        }
        case kSndCmdSub:
        {
            int lDestReg = cmd.m_reg.m_reg1;
            int lValue = RegisterVal(lDestReg);
            lValue -= RegisterVal(cmd.m_reg.m_reg2);
            SetRegister(lDestReg, lValue);
            break;
        }
        case kSndCmdDiv:
        {
            int lDestReg = cmd.m_reg.m_reg1;
            int lValue = RegisterVal(lDestReg);
            lValue /= RegisterVal(cmd.m_reg.m_reg2);
            SetRegister(lDestReg, lValue);
            break;
        }
        case kSndCmdMul:
        {
            int lDestReg = cmd.m_reg.m_reg1;
            int lValue = RegisterVal(lDestReg);
            lValue *= RegisterVal(cmd.m_reg.m_reg2);
            SetRegister(lDestReg, lValue);
            break;
        }
        case kSndCmdRand:
        {
            int lMinVal = RegisterVal(cmd.m_reg.m_reg2);
            int lMaxVal = RegisterVal(cmd.m_reg.m_reg3);
            int lRand = g_pHitMan->Random(lMaxVal, lMinVal);
            SetRegister(cmd.m_reg.m_reg1, lRand);
            break;
        }
        case kSndCmdLoop:
            m_tdrPlayPos = m_tdrLoopPos;
            break;
        case kSndCmdSetLoop:
            m_tdrLoopPos = m_tdrPlayPos;
            break;
        case kSndCmdGetVHitListFirst:
        {
            int lVal = GetVHitList(0);
            SetRegister(cmd.m_reg.m_reg1, lVal);
            m_bCompareFlagLess = false;
            break;
        }
        case kSndCmdGetVHitListConst:
        {
            int lVal = GetVHitList(cmd.m_regVal.m_val);
            SetRegister(cmd.m_reg.m_reg1, lVal);
            m_bCompareFlagLess = false;
            break;
        }
        case kSndCmdGetVHitList:
        {
            int lVal = GetVHitList(RegisterVal(cmd.m_reg.m_reg2));
            SetRegister(cmd.m_reg.m_reg1, lVal);
            m_bCompareFlagLess = false;
            break;
        }
        case kSndCmdGetVHitListSrc:
        {
            int lDstReg = cmd.m_reg.m_reg1;
            int lSourceId = RegisterVal(kTrackRegisterArgInstId);
            int lParmVal;
            bool bOk = g_pHitMan->GetSourceDataField(lSourceId, 0, &lParmVal);
            if (!bOk)
            {
                HandleTrackFlowError("Illegal source parameter request");
                break;
            }
            int lVal = GetVHitList(lParmVal);
            SetRegister(lDstReg, lVal);
            m_bCompareFlagLess = false;
            break;
        }
        case kSndCmdSmartSetList:
        {
            int lHitListId = RegisterVal(cmd.m_reg.m_reg1);
            if (lHitListId)
            {
                m_pCurrentList = (TArray<SndEvtHitPatch, TArrayERSoundEventAllocator>*)lHitListId;
            }
            else
            {
                m_pCurrentList = NULL;
            }
            if (!m_pCurrentList)
            {
                HandleTrackFlowError("Undefined Hit List");
            }
            break;
        }
        case kSndCmdSmartChoose:
        {
            int lDestReg = cmd.m_reg.m_reg1;
            if (m_pCurrentList)
            {
                int size = m_pCurrentList->GetSize();
                if (size == 0)
                {
                    HandleTrackFlowError("Attempt to choose from empty track list");
                    break;
                }
                int lValue = SRand(size);
                if (size > 1)
                {
                    for (int i = 0; lValue == m_lLastChooseValue && i < 4; i++)
                    {
                        lValue = SRand(size);
                    }
                    m_lLastChooseValue = lValue;
                }
                SndEvtHitPatch* patch = &(*m_pCurrentList)[lValue];
                SetRegister(lDestReg, (int)patch);
            }
            m_bCompareFlagLess = false;
            break;
        }
        case kSndCmdSmartChooseSong:
        {
            int lDestReg = cmd.m_reg.m_reg1;
            int size = m_soundEvent->m_hitlists.GetSize();
            if (size == 0)
            {
                HandleTrackFlowError("Attempt to choose from empty list of sound lists");
                break;
            }
            int lVal = SRand(size);
            TArray<SndEvtHitPatch, TArrayERSoundEventAllocator>* list = &m_soundEvent->m_hitlists[lVal];
            size = list->GetSize();
            if (size == 0)
            {
                HandleTrackFlowError("Attempt to choose from empty sound list");
                break;
            }
            int genreindex = _globals.m_pOptionsRecon->GetMusicGenreIndex(m_soundEvent->GetResId());
            int enabledsongcount = 0;
            unsigned int enabledsongs[16];
            for (int patchindex = 0; patchindex < size; patchindex++)
            {
                SndEvtHitPatch& patch = (*list)[patchindex];
                bool currenabled = _globals.m_pOptionsRecon->GetIsSongEnabledByResourceID(genreindex, patch.m_musicID);
                if (currenabled)
                {
                    enabledsongs[enabledsongcount] = patch.m_musicID;
                    enabledsongcount++;
                }
            }
            if (enabledsongcount == 0)
            {
                int lValue = SRand(size);
                if (size > 1)
                {
                    for (int i = 0; lValue == m_lLastChooseValue && i < 4; i++)
                    {
                        lValue = SRand(size);
                    }
                    m_lLastChooseValue = lValue;
                }
                SndEvtHitPatch* patch = &(*list)[lValue];
                SetRegister(lDestReg, (int)patch);
                m_bCompareFlagLess = false;
                break;
            }
            int randomindex = 0;
            if (enabledsongcount > 1)
            {
                unsigned long attemptcount = 0;
                do
                {
                    randomindex = SRand(enabledsongcount);
                } while (randomindex == m_lLastChooseValue && ++attemptcount < 100);
            }
            m_lLastChooseValue = randomindex;
            unsigned int musicid = enabledsongs[randomindex];
            SndEvtHitPatch* patch;
            for (int patchindex = 0; patchindex < size; patchindex++)
            {
                patch = &(*list)[patchindex];
                if (patch->m_musicID == musicid)
                {
                    SetRegister(lDestReg, (int)patch);
                    break;
                }
            }
            m_bCompareFlagLess = false;
            break;
        }
        case kSndCmdSeqGroupKill:
        {
            int lGroupId = RegisterVal(cmd.m_reg.m_reg1);
            if (lGroupId > cHitMan::kMaxSequenceGroup)
            {
                HandleTrackFlowError("Bad group id");
                break;
            }
            ERSoundEvent* lGroupTrackId = g_pHitMan->SequenceGroupTrackId(lGroupId);
            if (lGroupTrackId && lGroupTrackId != m_soundEvent)
            {
                if (g_pHitMan->GetSoundCache()->IsInMemory(lGroupTrackId))
                {
                    cTrack* pGroupSndob = g_pHitMan->GetSoundCache()->GetTrackObject(lGroupTrackId, true);
                    if (pGroupSndob->RegisterVal(kTrackRegisterVolume) == 0)
                    {
                        pGroupSndob->Kill();
                    }
                    else if (pGroupSndob->RegisterVal(kTrackRegisterFadeOn) == 0 ||
                             pGroupSndob->RegisterVal(kTrackRegisterFadeVar) != kTrackRegisterVolume)
                    {
                        pGroupSndob->SetRegister(kTrackRegisterFadeSpeed, 200);
                        pGroupSndob->SetRegister(kTrackRegisterFadeVar, kTrackRegisterVolume);
                        pGroupSndob->SetRegister(kTrackRegisterFadeOn, 1);
                        m_tdrPlayPos = m_tdrCurrentInstructionPos;
                        m_lTimeNextCommand = g_pHitMan->Timer()->TimeNTicksFromNow(2);
                    }
                    else
                    {
                        m_tdrPlayPos = m_tdrCurrentInstructionPos;
                        m_lTimeNextCommand = g_pHitMan->Timer()->TimeNTicksFromNow(2);
                    }
                }
            }
            g_pHitMan->SetSequenceGroupTrackId(lGroupId, m_soundEvent);
            break;
        }
        case kSndCmdGetSrcDataField:
        {
            int lDestReg = cmd.m_reg.m_reg1;
            int lSourceId = RegisterVal(cmd.m_reg.m_reg2);
            int lParmId = RegisterVal(cmd.m_reg.m_reg3);
            int lParmVal;
            bool bOk = g_pHitMan->GetSourceDataField(lSourceId, lParmId, &lParmVal);
            if (!bOk)
            {
                HandleTrackFlowError("Illegal source parameter request");
                break;
            }
            SetRegister(lDestReg, lParmVal);
            break;
        }
        case kSndCmdNoteOff:
        case kSndCmdCall:
        case kSndCmdReturn:
        case kSndCmdNop:
        case kSndCmdLess:
        case kSndCmdGreater:
        case kSndCmdNot:
        case kSndCmdAbs:
        case kSndCmdError:
        case kSndCmdAssert:
        case kSndCmdAddToGroup:
        case kSndCmdRemoveFromGroup:
        case kSndCmdGetVar:
        case kSndCmdCallback:
        case kSndCmdAnd:
        case kSndCmdNand:
        case kSndCmdOr:
        case kSndCmdNor:
        case kSndCmdXor:
        case kSndCmdMax:
        case kSndCmdMin:
        case kSndCmdInc:
        case kSndCmdDec:
        case kSndCmdPrintReg:
        case kSndCmdPlayTrk:
        case kSndCmdKillTrk:
        case kSndCmdSeqGroupWait:
        case kSndCmdSeqGroupReturn:
        case kSndCmdSeqGroupTrkId:
        case kSndCmdSetLL:
        case kSndCmdSetTL:
        case kSndCmdWaitNe:
        case kSndCmdWaitGt:
        case kSndCmdWaitLt:
        case kSndCmdWaitGe:
        case kSndCmdWaitLe:
        case kSndCmdSetLG:
        case kSndCmdSetGL:
            break;
        default:
            HandleTrackFlowError("Illegal Instruction");
            break;
    }
    return true;
}

void cTrack::SetCompareFlags(int a, int b)
{
    m_bCompareFlagEqual = a == b;
    m_bCompareFlagGreater = a > b;
    m_bCompareFlagLess = a < b;
}

bool cTrack::NoteOn()
{
    if (!m_pChannel)
    {
        HandleTrackFlowError("Attempt to play note with no channel");
        return false;
    }
    if (!m_pCurrentPatch)
    {
        HandleTrackFlowError("Attempt to play note with no patch");
        return false;
    }
    bool bOk = m_pChannel->NoteOn();
    UpdateVolPan();
    return bOk;
}

bool cTrack::SetPatch(SndEvtHitPatch* pSndHitPatch, float timeToPlayAt)
{
    if (m_pCurrentPatch)
    {
        NoteOff();
        SAFE_DELETE(m_pCurrentPatch);
    }
    if (m_pChannel)
    {
        m_pChannel->Shutdown();
        SAFE_DELETE(m_pChannel);
    }
    if (pSndHitPatch)
    {
        m_pCurrentPatch = new cSamplePatch(pSndHitPatch, timeToPlayAt, m_isFootStep);
        if (!m_pCurrentPatch)
            return false;
        m_pCurrentPatch->SetLooped(m_soundEvent->m_loop);
        m_pChannel = m_pCurrentPatch->CreateChannel();
        UpdateVolPan();
    }
    return true;
}

bool cTrack::NoteOff()
{
    if (m_pChannel)
        return m_pChannel->NoteOff();
    return true;
}

bool cTrack::SetVolume(int lValue) { return SetRegister(kTrackRegisterVolume, lValue); }

bool cTrack::SetPan(int lPanPos) { return SetRegister(kTrackRegisterPan, lPanPos); }

int cTrack::CalculateCurrentVolume()
{
    int baseVolume = (m_soundEvent->m_volume * m_lVolume) / 1024;
    int lControlGroupId = GetControlGroup();
    if (lControlGroupId != kGroupNone)
    {
        cHitControlGroup* pControlGroup = g_pHitMan->ControlGroup(lControlGroupId);
        baseVolume = (baseVolume * pControlGroup->Volume()) / 1024;
    }
    if (lControlGroupId == kGroupMusic)
    {
        int minVol = 1024.0f * g_musicMinVolume * _globals.m_pOptionsRecon->m_nMusicVolume / 10.0f;
        if (baseVolume < minVol)
            baseVolume = minVol;
    }
    if ((lControlGroupId == kGroupSfx && m_soundEvent->m_duckingPri < s_maxSfxDuckPri) ||
        (lControlGroupId == kGroupMusic && m_soundEvent->m_duckingPri < s_maxMusicDuckPri) ||
        (lControlGroupId == kGroupVox && m_soundEvent->m_duckingPri < s_maxVoxDuckPri))
    {
        if (s_superDuckEnabled)
        {
            baseVolume = 0;
        }
        else
        {
            baseVolume = baseVolume / 2;
        }
    }
    return baseVolume;
}

bool cTrack::UpdateVolPan()
{
    if (m_pChannel)
    {
        m_pChannel->SetVolume(CalculateCurrentVolume());
        m_pChannel->SetPan(m_lPan);
    }
    return true;
}

unsigned char cTrack::GetMinRange() { return m_soundEvent->m_minRange; }

unsigned char cTrack::GetMaxRange() { return m_soundEvent->m_maxRange; }

int cTrack::GetControlGroup() { return m_soundEvent->m_controlGroup; }

int cTrack::GetArgsType() { return m_soundEvent->m_argsType; }

cSamplePatch::cSamplePatch(const SndEvtHitPatch* pPatch, float timeToPlayAt, bool isFootStep)
{
    m_pDefaultChannel = NULL;
    m_isLooped = 0;
    m_pSnd = NULL;
    m_sampleID = pPatch->m_sampleID;
    m_musicID = pPatch->m_musicID;
    m_timeToPlayAt = timeToPlayAt;
    m_isFootStep = isFootStep;
}

cSamplePatch::~cSamplePatch() { FreeSnd(); }

void cSamplePatch::SetLooped(int isLooped) { m_isLooped = isLooped; }

bool cSamplePatch::CreateSnd()
{
    if (m_sampleID != 0)
    {
        m_pSnd = g_pSndSys->CreateSoundEffect(m_sampleID, m_timeToPlayAt, m_isFootStep);
    }
    else
    {
        m_pSnd = g_pSndSys->CreateAudioStream(m_musicID, m_isLooped == 2, m_timeToPlayAt);
    }
    return false;
}

bool cSamplePatch::FreeSnd()
{
    if (m_pSnd)
    {
        m_pSnd->Release();
        m_pSnd = NULL;
    }
    return true;
}

cSampleChannel* cSamplePatch::CreateChannel() { return new cSampleChannel(this); }

cSampleChannel::cSampleChannel(cSamplePatch* pPatch)
{
    m_pPatch = NULL;
    m_pSnd = NULL;
    SetChannelPatch(pPatch);
}

cSampleChannel::~cSampleChannel()
{
    Shutdown();
    m_pPatch = NULL;
    m_pSnd = NULL;
}

bool cSampleChannel::SetVolume(int vol)
{
    if (m_pSnd)
        return m_pSnd->SetVolume(vol);
    return false;
}

bool cSampleChannel::Shutdown()
{
    NoteOff();
    return true;
}

bool cSampleChannel::SetChannelPatch(cSamplePatch* pPatch)
{
    m_pPatch = pPatch;
    if (m_pSnd)
    {
        m_pSnd->Release();
        m_pSnd = NULL;
    }
    m_pSnd = pPatch->TempGetSnd();
    if (!m_pSnd)
    {
        pPatch->CreateSnd();
        m_pSnd = pPatch->TempGetSnd();
    }
    m_pSnd->SetTimeToPlayAt(pPatch->m_timeToPlayAt);
    m_pSnd->m_IsFootStep = pPatch->m_isFootStep;
    m_pSnd->AddRef();
    return true;
}

bool cSampleChannel::SetPan(int lPanPos)
{
    if (!m_pSnd)
        SetChannelPatch(m_pPatch);
    return m_pSnd->SetPan(lPanPos);
}

bool cSampleChannel::NoteOn()
{
    float time = _sysclock.GetSec();
    if (m_pSnd->GetTimeToPlayAt() < time)
    {
        m_pSnd->SetTimeToPlayAt(time);
    }
    m_pSnd->SetPosition(0);
    return m_pSnd->Play();
}

bool cSampleChannel::NoteOff()
{
    if (m_pSnd)
    {
        m_pSnd->Release();
        m_pSnd = NULL;
    }
    return true;
}

bool cSampleChannel::IsPlaying()
{
    if (m_pSnd)
        return m_pSnd->IsPlaying();
    return false;
}

bool cSampleChannel::Pause()
{
    if (m_pPatch)
    {
        cIGZSnd* pSnd = m_pPatch->TempGetSnd();
        if (pSnd)
            pSnd->Pause();
    }
    return true;
}

bool cSampleChannel::Unpause()
{
    if (m_pPatch)
    {
        cIGZSnd* pSnd = m_pPatch->TempGetSnd();
        if (pSnd)
            pSnd->Unpause();
    }
    return true;
}

cSoundCache::cSoundCache()
{
    memset(m_vTracks, 0, sizeof(m_vTracks));
    m_iTrackHead = 0;
}

cSoundCache::~cSoundCache() { Shutdown(); }

void cSoundCache::onTrackDelete(const cTrack* pTrack)
{
    for (int i = 0; i < kMaxTracks; i++)
    {
        if (m_vTracks[i] == pTrack)
        {
            m_vTracks[i] = NULL;
            return;
        }
    }
}

void cSoundCache::Shutdown()
{
    for (int i = 0; i < kMaxTracks; i++)
    {
        if (m_vTracks[i])
        {
            SAFE_DELETE(m_vTracks[i]);
        }
    }
}

void cSoundCache::CleanupIdleTracks()
{
    int i;
    int iNumActiveTracks = 0;
    for (i = 0; i < kMaxTracks; i++)
    {
        if (m_vTracks[i] && !m_vTracks[i]->IsPlaying())
        {
            g_pBoxX->m_InstanceIdFromSndobId.erase(m_vTracks[i]->m_soundEvent);
            m_vTracks[i]->Kill();
            SAFE_DELETE(m_vTracks[i]);
        }
        else if (m_vTracks[i])
        {
            iNumActiveTracks++;
        }
    }
    if (iNumActiveTracks > 32)
    {
        int j = m_iTrackHead;
        while (iNumActiveTracks > 32)
        {
            if (m_vTracks[j])
            {
                g_pBoxX->m_InstanceIdFromSndobId.erase(m_vTracks[j]->m_soundEvent);
                m_vTracks[j]->Kill();
                SAFE_DELETE(m_vTracks[j]);
                iNumActiveTracks--;
            }
            j = (j + 1) % kMaxTracks;
        }
    }
}

void cSoundCache::UpdateDuckingPriorities()
{
    cTrack::s_maxSfxDuckPri = 0;
    cTrack::s_maxMusicDuckPri = 0;
    cTrack::s_maxVoxDuckPri = 0;
    cTrack::s_superDuckEnabled = false;
    AmbientScorePlayer::s_duckAmbient = false;
    for (int i = 0; i < kMaxTracks; i++)
    {
        if (m_vTracks[i] && m_vTracks[i]->IsPlaying())
        {
            ERSoundEvent* pEvent = m_vTracks[i]->m_soundEvent;
            signed char duckSelect = pEvent->m_duck;
            if (duckSelect & 1)
            {
                if (pEvent->m_duckingPri > cTrack::s_maxSfxDuckPri)
                    cTrack::s_maxSfxDuckPri = pEvent->m_duckingPri;
            }
            if (duckSelect & 2)
            {
                if (pEvent->m_duckingPri > cTrack::s_maxMusicDuckPri)
                    cTrack::s_maxMusicDuckPri = pEvent->m_duckingPri;
            }
            if (duckSelect & 8)
            {
                if (pEvent->m_duckingPri > cTrack::s_maxVoxDuckPri)
                    cTrack::s_maxVoxDuckPri = pEvent->m_duckingPri;
            }
            if ((duckSelect & 4) && pEvent->m_duckingPri)
            {
                AmbientScorePlayer::s_duckAmbient = true;
            }
            if (pEvent->m_superduck)
            {
                cTrack::s_superDuckEnabled = true;
            }
        }
    }
}

void cSoundCache::KillAll()
{
    for (int i = 0; i < kMaxTracks; i++)
    {
        if (m_vTracks[i])
            m_vTracks[i]->Kill();
    }
}

void cSoundCache::PauseGroup(int group)
{
    for (int i = 0; i < kMaxTracks; i++)
    {
        if (m_vTracks[i])
        {
            if (group == kGroupAll || (m_vTracks[i]->m_soundEvent && m_vTracks[i]->GetControlGroup() == group))
            {
                m_vTracks[i]->Pause();
            }
        }
    }
}

void cSoundCache::UnpauseGroup(int group)
{
    for (int i = 0; i < kMaxTracks; i++)
    {
        if (m_vTracks[i])
        {
            if (group == kGroupAll || (m_vTracks[i]->m_soundEvent && group == m_vTracks[i]->GetControlGroup()))
            {
                m_vTracks[i]->Unpause();
            }
        }
    }
}

cTrack* cSoundCache::GetTrackObject(ERSoundEvent* id, bool create)
{
    for (int i = 0; i < kMaxTracks; i++)
    {
        if (m_vTracks[i] && m_vTracks[i]->m_soundEvent == id)
        {
            m_iTrackHead = (m_iTrackHead + 1) % kMaxTracks;
            return m_vTracks[i];
        }
    }
    if (create)
    {
        for (int i = 0; i < kMaxTracks; i++)
        {
            if (m_vTracks[m_iTrackHead] == NULL)
            {
                cTrack* pResult = new cTrack(id);
                m_vTracks[m_iTrackHead] = pResult;
                if (pResult)
                {
                    pResult = m_vTracks[m_iTrackHead];
                    m_iTrackHead = (m_iTrackHead + 1) % kMaxTracks;
                    return pResult;
                }
                break;
            }
            m_iTrackHead = (m_iTrackHead + 1) % kMaxTracks;
        }
        printTrackList();
    }
    return NULL;
}

bool cSoundCache::IsInMemory(const cTrack* pTrack) const { return IsInMemory(pTrack->m_soundEvent); }

bool cSoundCache::IsInMemory(const ERSoundEvent* pEvent) const
{
    for (int i = 0; i < kMaxTracks; i++)
    {
        if (m_vTracks[i] && m_vTracks[i]->m_soundEvent == pEvent)
            return true;
    }
    return false;
}

void cSoundCache::printTrackList() {}
