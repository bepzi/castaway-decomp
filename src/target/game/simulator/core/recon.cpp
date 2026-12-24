#include "target/game/simulator/core/recon.h"
#include "common/base/core/e_debug.h"
#include "target/game/simulator/utility/strset.h"
#include "target/game/simulator/utility/mhandle.h"
#include "target/game/simulator/core/resfile.h"
#include <stdio.h>
#include "target/game/simulator/utility/bstring.h"
#include "target/game/simulator/utility/bstring2.h"
#include "target/game/simulator/utility/stringbuffer.h"
#include "target/game/simulator/utility/stringbuffer2.h"
#include "common/base/core/wcharutil.h"
#include <string.h>
#include "target/game/simulator/utility/swizzle.h"

static Scheme scheme8(2, 4, 6, 8);
static Scheme scheme16(5, 8, 13, 16);
static Scheme scheme32(6, 11, 21, 32);
static Scheme schemeVer1(2, 13, 21, 32);
bool gDumpReconData = false;
static FILE* dumpFile = NULL;

static const unsigned short kWideStringMark = 0xFFFE;
static const unsigned short kWideStringMarkSwapped = 0xFEFF;

void ReconBuffer::SetDumpFile(const char* name)
{
    if (dumpFile)
    {
        fclose(dumpFile);
        dumpFile = NULL;
    }

    if (name)
    {
        dumpFile = fopen(name, "w");
    }
}

ReconBuffer::ReconBuffer(void* data, int size, ReconBuffer::Mode mode, bool swizzle)
{
    fData = data;
    fSize = size;
    fPosition = 0;
    fMode = mode;
    fSwizzle = swizzle;

    fUsesStringTable = false;
    fCmprsOn = false;

    fStrings = NULL;
    fLastStringIndex = 0;
    fNextMask = 0;
    fMarkPos = 0;
#if defined(EA_SYSTEM_BIG_ENDIAN)
    fSwizzle = true;
#endif
}

ReconBuffer::ReconBuffer()
{
    fData = NULL;
    fSize = 0;
    fPosition = 0;
    fMode = kCounting;
    fSwizzle = false;

    fUsesStringTable = false;
    fCmprsOn = false;

    fStrings = NULL;
    fLastStringIndex = 0;
    fNextMask = 0;
    fMarkPos = 0;
#if defined(EA_SYSTEM_BIG_ENDIAN)
    fSwizzle = true;
#endif
}

ReconBuffer::~ReconBuffer()
{
    if (IsWriting() && fStrings)
    {
        fStrings->Save();
    }

    StringSet::DestroyInstance(fStrings);
    fStrings = NULL;
}

bool ReconBuffer::IsSizing() { return IsCounting(); }

void ReconBuffer::EnableStringTable(unsigned int fileID, short resID, char language)
{
    fUsesStringTable = true;
    fLastStringIndex = 0;
    fStrings = StringSet::CreateInstance();
    if (IsReading())
    {
        fStrings->LoadRes(fileID, resID);
    }
    else
    {
        fStrings->SetInfo(fileID, resID, 'STR#', false, language);
    }
}

void ReconBuffer::EnableCompression() { fCmprsOn = true; }

inline void Precision::SignExtend(int* value)
{
    if (*value & fMask)
    {
        *value |= fMask;
    }
}

inline int Precision::GetBitCount() { return fBitCount; }

inline Precision* Scheme::GetPrecision(int i) { return &precsn[i]; }

inline bool Precision::Fits(int intVal)
{
    int tmp = intVal & fMask;
    return tmp == fMask || tmp == 0;
}

inline int Scheme::GetSize(int intVal)
{
    if (precsn[0].Fits(intVal))
    {
        return 0;
    }
    if (precsn[1].Fits(intVal))
    {
        return 1;
    }
    if (precsn[2].Fits(intVal))
    {
        return 2;
    }
    if (precsn[3].Fits(intVal))
    {
        return 3;
    }

    return 4;
}

void ReconBuffer::ReconCmprInt(int* value, Scheme* sch)
{
    if (fMode == kWriting || fMode == kCounting)
    {
        int nonZero = (*value != 0);
        ReconBits(1, &nonZero);
        if (nonZero)
        {
            int size = sch->GetSize(*value);
            ReconBits(2, &size);
            ReconBits(sch->GetPrecision(size)->GetBitCount(), value);
        }
    }
    else
    {
        int nonZero;
        ReconBits(1, &nonZero);
        if (nonZero)
        {
            int size;
            ReconBits(2, &size);
            Precision* p = sch->GetPrecision(size);
            ReconBits(p->GetBitCount(), value);
            p->SignExtend(value);
        }
        else
        {
            *value = 0;
        }
    }
}

void ReconBuffer::ReconBits(int bitCount, int* bitVal)
{
    if (dumpFile && fMode != kReading)
    {
        fprintf(dumpFile, "bit %d, %d at %d:%d\n", bitCount, *bitVal, fPosition, fNextMask);
    }

    if (fMode == kCounting)
    {
        while (bitCount > 7)
        {
            fPosition++;
            bitCount -= 8;
        }

        while (bitCount > 0)
        {
            if (fNextMask == 0)
            {
                fNextMask = 0x80;
                fPosition++;
            }
            bitCount--;
            fNextMask /= 2;
        }
    }
    else if (fMode == kWriting)
    {
        unsigned char* dest = (unsigned char*)fData + fPosition - 1;
        unsigned int mask = 1 << (bitCount - 1);
        unsigned int destMask = fNextMask;

        while (mask != 0)
        {
            if (destMask == 0)
            {
                *++dest = 0;
                destMask = 0x80;
            }

            if (*bitVal & mask)
            {
                *dest |= destMask;
            }
            mask >>= 1;
            destMask >>= 1;
        }

        fNextMask = destMask;
        fPosition = dest - (unsigned char*)fData + 1;
    }
    else
    {
        unsigned char* src = (unsigned char*)fData + fPosition - 1;
        unsigned int mask = 1 << (bitCount - 1);
        unsigned int srcMask = fNextMask;
        *bitVal = 0;

        while (mask != 0)
        {
            if (srcMask == 0)
            {
                src++;
                srcMask = 0x80;
            }

            if (*src & srcMask)
            {
                *bitVal |= mask;
            }
            mask >>= 1;
            srcMask >>= 1;
        }

        fNextMask = srcMask;
        fPosition = src - (unsigned char*)fData + 1;
    }
}

void ReconBuffer::PadBits() { fNextMask = 0; }

void ReconBuffer::Recon8(signed char* value, int numelems)
{
    if (fCmprsOn)
    {
        if (fMode == kWriting || fMode == kCounting)
        {
            while (numelems-- > 0)
            {
                int intVal = *value;
                ReconCmprInt(&intVal, &scheme8);
                value++;
            }
        }
        else
        {
            while (numelems-- > 0)
            {
                int intVal;
                ReconCmprInt(&intVal, &scheme8);
                *value = intVal;
                value++;
            }
        }

        return;
    }

    if (fMode == kCounting)
    {
        fPosition += numelems;
        return;
    }

    char* src;
    char* dest;
    if (fMode == kReading)
    {
        src = (char*)fData + fPosition;
        dest = (char*)value;
    }
    else
    {
        src = (char*)value;
        dest = (char*)fData + fPosition;
    }

    while (numelems-- > 0)
    {
        *dest++ = *src++;
        fPosition++;
    }
}

void ReconBuffer::ReconBool(bool* value)
{
    signed char byte = *value;
    Recon8(&byte, 1);
    *value = byte != 0;
}

void ReconBuffer::Recon16(short* value, int numelems)
{
    if (fCmprsOn)
    {
        if (fMode == kWriting || fMode == kCounting)
        {
            while (numelems-- > 0)
            {
                int intVal = *value;
                ReconCmprInt(&intVal, &scheme16);
                value++;
            }
        }
        else
        {
            while (numelems-- > 0)
            {
                int intVal;
                ReconCmprInt(&intVal, &scheme16);
                *value = intVal;
                value++;
            }
        }

        return;
    }

    if (fMode == kCounting)
    {
        fPosition += numelems * 2;
        return;
    }

    char* src;
    char* dest;
    if (fMode == kReading)
    {
        src = (char*)fData + fPosition;
        dest = (char*)value;
    }
    else
    {
        src = (char*)value;
        dest = (char*)fData + fPosition;
    }

    while (numelems-- > 0)
    {
        if (fSwizzle)
        {
            dest[0] = src[1];
            dest[1] = src[0];
            src += 2;
            dest += 2;
        }
        else
        {
            *dest++ = *src++;
            *dest++ = *src++;
        }
        fPosition += 2;
    }
}

void ReconBuffer::ReconInt(int* value, int numelems) { Recon32(value, numelems); }

void ReconBuffer::Recon32(int* value, int numelems)
{
    if (fCmprsOn)
    {
        if (fMode == kWriting || fMode == kCounting)
        {
            while (numelems-- > 0)
            {
                int intVal = *value;
                ReconCmprInt(&intVal, &scheme32);
                value++;
            }
        }
        else
        {
            while (numelems-- > 0)
            {
                int intVal;
                ReconCmprInt(&intVal, &scheme32);
                *value = intVal;
                value++;
            }
        }

        return;
    }

    if (fMode == kCounting)
    {
        fPosition += numelems * 4;
        return;
    }

    char* src;
    char* dest;
    if (fMode == kReading)
    {
        src = (char*)fData + fPosition;
        dest = (char*)value;
    }
    else
    {
        src = (char*)value;
        dest = (char*)fData + fPosition;
    }

    while (numelems-- > 0)
    {
        if (fSwizzle)
        {
            dest[0] = src[3];
            dest[1] = src[2];
            dest[2] = src[1];
            dest[3] = src[0];
            src += 4;
            dest += 4;
        }
        else
        {
            *dest++ = *src++;
            *dest++ = *src++;
            *dest++ = *src++;
            *dest++ = *src++;
        }

        fPosition += 4;
    }
}

void ReconBuffer::ReconFloat(float* value, int numelems)
{
    if (fCmprsOn)
    {
        if (fMode == kWriting || fMode == kCounting)
        {
            while (numelems-- > 0)
            {
                int intVal = *(int*)value;
                ReconCmprInt(&intVal, &scheme32);
                value++;
            }
        }
        else
        {
            while (numelems-- > 0)
            {
                int intVal;
                ReconCmprInt(&intVal, &scheme32);
                *(int*)value = intVal;
                value++;
            }
        }

        return;
    }

    if (fMode == kCounting)
    {
        fPosition += numelems * 4;
        return;
    }

    char* src;
    char* dest;
    if (fMode == kReading)
    {
        src = (char*)fData + fPosition;
        dest = (char*)value;
    }
    else
    {
        src = (char*)value;
        dest = (char*)fData + fPosition;
    }

    while (numelems-- > 0)
    {
        if (fSwizzle)
        {
            dest[0] = src[3];
            dest[1] = src[2];
            dest[2] = src[1];
            dest[3] = src[0];
            src += 4;
            dest += 4;
        }
        else
        {
            *dest++ = *src++;
            *dest++ = *src++;
            *dest++ = *src++;
            *dest++ = *src++;
        }

        fPosition += 4;
    }
}

void ReconBuffer::ReconMark()
{
    if (fCmprsOn)
    {
        PadBits();
    }

    if (fMode != kCounting)
    {
        if (fMode == kWriting)
        {
            if (fMarkPos != 0)
            {
                int* lastMark = (int*)((char*)fData + fMarkPos);
                signed char* src = (signed char*)&fPosition;
                signed char* dest = (signed char*)lastMark;
                *dest++ = *src++;
                *dest++ = *src++;
                *dest++ = *src++;
                *dest++ = *src++;
                if (fSwizzle)
                {
                    Swizzle4(lastMark);
                }
            }

            fMarkPos = fPosition;
            signed char* dest = (signed char*)fData + fPosition;
            dest[0] = 0;
            dest[1] = 0;
            dest[2] = 0;
            dest[3] = 0;
        }
        else
        {
            signed char* src = (signed char*)fData + fPosition;
            signed char* dest = (signed char*)&fMarkPos;
            *dest++ = *src++;
            *dest++ = *src++;
            *dest++ = *src++;
            *dest++ = *src++;
            if (fSwizzle)
            {
                Swizzle4(&fMarkPos);
            }
        }
    }

    fPosition += 4;
}

void ReconBuffer::ReadToNextMark()
{
    if (fCmprsOn)
    {
        PadBits();
    }
    if (fMode == kReading)
    {
        fPosition = fMarkPos;
    }
}

void ReconBuffer::ReconString(BString& str)
{
    if (fUsesStringTable)
    {
        int index = ++fLastStringIndex;
        if (fMode == kCounting)
        {
            return;
        }

        if (fMode == kWriting)
        {
            fStrings->SetString(index, str.c_str(), -1);
        }
        else
        {
            const char* cstr = fStrings->GetString(index, -1);
            str = cstr ? cstr : "";
        }
        return;
    }

    if (fCmprsOn)
    {
        PadBits();
    }

    if (fMode != kCounting)
    {
        if (fMode == kReading)
        {
            str = (const char*)fData + fPosition;
        }
        else if (fMode == kWriting)
        {
            strcpy((char*)fData + fPosition, str.c_str());
        }
    }

    fPosition += str.length() + 1;
    if (fPosition & 1)
    {
        fPosition++;
    }
}

void ReconBuffer::ReconString(BString2& str)
{
    if (fUsesStringTable)
    {
        int index = ++fLastStringIndex;
        if (fMode == kCounting)
        {
            return;
        }

        if (fMode == kWriting)
        {
            fStrings->SetString(index, str.c_str(), -1);
        }
        else
        {
            const char* cstr = fStrings->GetString(index, -1);
            str.assignDebug(cstr ? cstr : "");
        }
        return;
    }

    if (fCmprsOn)
    {
        PadBits();
    }
    if (fPosition & 1)
    {
        fPosition = (fPosition + 1) & ~1;
    }

    if (fMode == kCounting)
    {
        fPosition += (str.length() + 2) * 2;
    }
    else if (fMode == kReading)
    {
        unsigned short* out = (unsigned short*)((char*)fData + fPosition);
        if (((unsigned long)out & 1) == 0 && *out == kWideStringMark)
        {
            str = out + 1;
            fPosition += (str.length() + 2) * 2;
        }
        else if (((unsigned long)out & 1) == 0 && *out == kWideStringMarkSwapped)
        {
            str = out + 1;
            unsigned int strLength = str.length();
            fPosition += (strLength + 2) * 2;
            for (unsigned int i = 0; i < strLength; i++)
            {
                unsigned short curChar = str[i];
                unsigned char* pOffset = (unsigned char*)&curChar;
                unsigned char pTempValue = pOffset[0];
                pOffset[0] = pOffset[1];
                pOffset[1] = pTempValue;
                str[i] = curChar;
            }
        }
        else
        {
            str.assignDebug((const char*)fData + fPosition);
            fPosition += str.length() + 1;
        }
    }
    else if (fMode == kWriting)
    {
        if (fPosition & 1)
        {
            fPosition++;
        }

        unsigned short* out = (unsigned short*)((char*)fData + fPosition);
        *out++ = kWideStringMark;
        ewcscpy(out, str.c_str());
        fPosition += (str.length() + 2) * 2;
    }

    if (fPosition & 1)
    {
        fPosition++;
    }
}

void ReconBuffer::ReconString(StringBuffer& str)
{
    if (fUsesStringTable)
    {
        int index = ++fLastStringIndex;
        if (fMode == kCounting)
        {
            return;
        }

        if (fMode == kWriting)
        {
            fStrings->SetString(index, str.c_str(), -1);
        }
        else
        {
            str.copy(fStrings->GetString(index, -1));
        }
        return;
    }

    if (fCmprsOn)
    {
        PadBits();
    }

    if (fMode != kCounting)
    {
        if (fMode == kReading)
        {
            str.copy((const char*)fData + fPosition);
        }
        else if (fMode == kWriting)
        {
            strcpy((char*)fData + fPosition, str.c_str());
        }
    }

    fPosition += str.length() + 1;
    if (fPosition & 1)
    {
        fPosition++;
    }
}

void ReconBuffer::ReconString(StringBuffer2& str)
{
    if (fUsesStringTable)
    {
        int index = ++fLastStringIndex;
        if (fMode == kCounting)
        {
            return;
        }

        if (fMode == kWriting)
        {
            fStrings->SetString(index, str.c_str(), -1);
        }
        else
        {
            str.assignDebug(fStrings->GetString(index, -1));
        }
        return;
    }

    if (fCmprsOn)
    {
        PadBits();
    }
    if (fPosition & 1)
    {
        fPosition = (fPosition + 1) & ~1;
    }

    if (fMode == kCounting)
    {
        fPosition += (str.length() + 2) * 2;
    }
    else if (fMode == kReading)
    {
        unsigned short* out = (unsigned short*)((char*)fData + fPosition);
        if (*out == kWideStringMark)
        {
            str.copy(out + 1);
            fPosition += (str.length() + 2) * 2;
        }
        else if (*out == kWideStringMarkSwapped)
        {
            str.copy(out + 1);
            int len = str.length();
#if defined(EA_SYSTEM_BIG_ENDIAN)
            for (int i = 0; i < len; i++)
            {
                str.buffer()[i] = SWAP_U16(str.buffer()[i]);
            }
#endif
            fPosition += (len + 2) * 2;
        }
        else
        {
            str.assignDebug((const char*)fData + fPosition);
            fPosition += str.length() + 1;
        }
    }
    else if (fMode == kWriting)
    {
        unsigned short* out = (unsigned short*)((char*)fData + fPosition);
        *out++ = kWideStringMark;
        ewcscpy(out, str.c_str());
        fPosition += (str.length() + 2) * 2;
    }

    if (fPosition & 1)
    {
        fPosition++;
    }
}

struct Header
{
    char swizzle;
    char _pad[3];
    int version;
    int type;
};

Memory::HandleNode* ReconBuilder::Compact(ReconObject* recon, int version)
{
    int size;
    {
        ReconBuffer rb;
        recon->DoStream(&rb, version);
        size = rb.GetPosition();
    }

    Memory::HandleNode* hmem = Memory::HAlloc_nodbg(size + sizeof(Header));
    if (!hmem)
    {
        return NULL;
    }

    unsigned char* data = Memory::HLock(hmem);
    data[0] = 0;
    data[1] = 0;
    data[2] = 0;
    data[3] = 0;
    ((Header*)data)->version = version;
    ((Header*)data)->type = recon->GetType();
    ReconBuffer rb2(data + sizeof(Header), size, ReconBuffer::kWriting, false);
    recon->DoStream(&rb2, version);

#if defined(EA_SYSTEM_BIG_ENDIAN)
    SwapFourByteNumber((unsigned int*)&((Header*)data)->type);
    SwapFourByteNumber((unsigned int*)&((Header*)data)->swizzle);
    SwapFourByteNumber((unsigned int*)&((Header*)data)->version);
#endif
    Memory::HUnlock(hmem);

    return hmem;
}

int ReconBuilder::Compact(ReconObject* recon, int version, iResFile* pFile, short id)
{
    StackString<64> empty;
    Memory::HandleNode* res = Compact(recon, version);
    if (!res)
    {
        return -1;
    }

    pFile->Add(res, recon->GetType(), id, empty, !kIsBigEndian);
    int err = pFile->GetError();
    if (err)
    {
        Memory::HFree(res);
        return err;
    }

    pFile->Write(res);
    err = pFile->GetError();
    if (err)
    {
        pFile->Remove(res);
        return err;
    }

    return 0;
}

int ReconBuilder::Reconstitute(ReconObject* recon, iResFile* pFile, short id, int* version)
{
    Memory::HandleNode* res = pFile->GetByID(recon->GetType(), id, Swizzle);
    if (res)
    {
        Reconstitute(recon, res, version);
        return 0;
    }
    return pFile->GetError();
}

void ReconBuilder::Reconstitute(ReconObject* recon, Memory::HandleNode* hmem, int* version)
{
    unsigned char* data = Memory::HLock(hmem);
    int headerType = ((Header*)data)->type;
    unsigned int headerSwizzle = ((Header*)data)->swizzle;
    unsigned int headerVersion = ((Header*)data)->version;

#if defined(EA_SYSTEM_BIG_ENDIAN)
    SwapFourByteNumber((unsigned int*)&headerType);
    SwapFourByteNumber(&headerSwizzle);
    SwapFourByteNumber(&headerVersion);
#endif

    E_ASSERT(recon->GetType());
    ReconBuffer rb(data + sizeof(Header), Memory::HGetSize(hmem), ReconBuffer::kReading, headerSwizzle != 0);
    if (version)
    {
        *version = headerVersion;
    }
    recon->DoStream(&rb, headerVersion);
}

void ReconBuilder::Swizzle(void* recon, int)
{
    Header* rh = (Header*)recon;
    rh->swizzle = 1;
    Swizzle4(&rh->version);
    Swizzle4(&rh->type);
}

#if defined(EA_SYSTEM_BIG_ENDIAN)
void ReconBuilder::SwapFourByteNumber(unsigned int* pNumber)
{
    unsigned char* pFakeArray = (unsigned char*)pNumber;
    unsigned char nBuffer = pFakeArray[3];
    pFakeArray[3] = pFakeArray[0];
    pFakeArray[0] = nBuffer;
    nBuffer = pFakeArray[2];
    pFakeArray[2] = pFakeArray[1];
    pFakeArray[1] = nBuffer;
}
#endif

ReconObject::~ReconObject() {}

void ReconObject::DoStream(ReconBuffer*, int) {}

int ReconObject::GetType() { return 'Rcon'; }

inline Precision::Precision(int bitCount) : fBitCount(bitCount), fMask(-1 << (bitCount - 1)) {}

inline Precision::Precision() {}

inline Scheme::Scheme(int bcnt0, int bcnt1, int bcnt2, int bcnt3)
{
    precsn[0] = Precision(bcnt0);
    precsn[1] = Precision(bcnt1);
    precsn[2] = Precision(bcnt2);
    precsn[3] = Precision(bcnt3);
}
