#ifndef COMMON_ENGINE_RESOURCE_E_RSOUNDTRACKDATA_H
#define COMMON_ENGINE_RESOURCE_E_RSOUNDTRACKDATA_H

#include <new>
#include "common/base/core/e_typeinfo.h"

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/engine/resource/e_resource.h"
#include "common/engine/manager/e_soundtrackdataman.h"

class EFile;
class ETypeInfo;
union SndInstruction;

enum SndCommand
{
    kSndCmdNoteOn = 2,
    kSndCmdNoteOff = 3,
    kSndCmdLoadB = 4,
    kSndCmdLoadL = 5,
    kSndCmdSet = 6,
    kSndCmdCall = 7,
    kSndCmdReturn = 8,
    kSndCmdWait = 9,
    kSndCmdWaitSamp = 11,
    kSndCmdEnd = 12,
    kSndCmdJump = 13,
    kSndCmdTest = 14,
    kSndCmdNop = 15,
    kSndCmdAdd = 16,
    kSndCmdSub = 17,
    kSndCmdDiv = 18,
    kSndCmdMul = 19,
    kSndCmdCmp = 20,
    kSndCmdLess = 21,
    kSndCmdGreater = 22,
    kSndCmdNot = 23,
    kSndCmdRand = 24,
    kSndCmdAbs = 25,
    kSndCmdError = 27,
    kSndCmdAssert = 28,
    kSndCmdAddToGroup = 29,
    kSndCmdRemoveFromGroup = 30,
    kSndCmdGetVar = 31,
    kSndCmdLoop = 32,
    kSndCmdSetLoop = 33,
    kSndCmdCallback = 34,
    kSndCmdSmartChoose = 39,
    kSndCmdAnd = 40,
    kSndCmdNand = 41,
    kSndCmdOr = 42,
    kSndCmdNor = 43,
    kSndCmdXor = 44,
    kSndCmdMax = 45,
    kSndCmdMin = 46,
    kSndCmdInc = 47,
    kSndCmdDec = 48,
    kSndCmdPrintReg = 49,
    kSndCmdPlayTrk = 50,
    kSndCmdKillTrk = 51,
    kSndCmdIfEq = 62,
    kSndCmdIfNe = 63,
    kSndCmdIfGt = 64,
    kSndCmdIfLt = 65,
    kSndCmdIfGe = 66,
    kSndCmdIfLe = 67,
    kSndCmdSmartSetList = 68,
    kSndCmdSeqGroupKill = 69,
    kSndCmdSeqGroupWait = 70,
    kSndCmdSeqGroupReturn = 71,
    kSndCmdGetSrcDataField = 72,
    kSndCmdSeqGroupTrkId = 73,
    kSndCmdSetLL = 74,
    kSndCmdSetLT = 75,
    kSndCmdSetTL = 76,
    kSndCmdWaitEq = 77,
    kSndCmdWaitNe = 78,
    kSndCmdWaitGt = 79,
    kSndCmdWaitLt = 80,
    kSndCmdWaitGe = 81,
    kSndCmdWaitLe = 82,
    kSndCmdGetVHitListFirst = 83,
    kSndCmdGetVHitListSrc = 84,
    kSndCmdGetVHitListConst = 85,
    kSndCmdSetLG = 86,
    kSndCmdSetGL = 87,
    kSndCmdSmartChooseSong = 88,
    kSndCmdGetVHitList = 89
};

struct SndRegInst
{
    signed char m_cmd;
    signed char m_reg1;
    signed char m_reg2;
    signed char m_reg3;
};

struct SndRegValInst
{
    signed char m_cmd;
    signed char m_reg1;
    unsigned short m_val;
};

union SndInstruction
{
public:
    SndRegInst m_reg;
    SndRegValInst m_regVal;
};

class ERSoundTrackData : public EResource
{
public:
    E_DECLARE_INSTANCE_TYPE(ERSoundTrackData, EResource);
    virtual ~ERSoundTrackData();
    SndInstruction& GetInstruction(unsigned int i) { return m_prog[i]; }
    unsigned int GetProgramSize() { return m_prog.size(); }
    ERSoundTrackData();
    void Load(EFile* s);

protected:
    eastl::vector<SndInstruction, eastl::allocator> m_prog;
};

#endif
