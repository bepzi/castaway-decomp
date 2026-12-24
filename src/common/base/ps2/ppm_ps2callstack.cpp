#include "common/base/ps2/ppm_ps2callstack.h"
#include "common/base/e_standard_heap.h"
#include "common/base/stdio/ea_printf.h"

static const unsigned int kTextStart = 0x100000;

static const unsigned int kOpcodeMask = 0x7FFF0000;
static const unsigned int kOpcodeSaveReturnAddress = 0x7FBF0000; // sd or sq $ra, offset($sp)
static const unsigned int kOpcodeAdjustStack = 0x27BD0000;       // addiu $sp, $sp, size

static const int kAddressLength = 10;

static const unsigned int kNearestCallers = 4;
static const unsigned int kMaxCallers = 8;

extern unsigned int _end[];

// Searches backwards from an instruction for an opcode and returns its operand, in words.
int FindOperand(const unsigned int* pInstruction, unsigned int opcode)
{
    const unsigned int* pTextStart = (const unsigned int*)kTextStart;
    while (pInstruction > pTextStart)
    {
        unsigned int instruction = *pInstruction--;
        if ((instruction & kOpcodeMask) == opcode)
        {
            return (short)instruction / 4;
        }
    }

    return -1;
}

unsigned int** GetStackPointer()
{
    unsigned int** pStack;
    __asm__("addu %0, $0, $29" : "=r"(pStack));
    return pStack;
}

unsigned int GetCallstack(unsigned int* pReturnAddresses, unsigned int nCapacity)
{
    unsigned int* pReturnAddress;
    __asm__("addu %0, $0, $31" : "=r"(pReturnAddress));
    unsigned int** pStack = GetStackPointer();

    unsigned int count;
    for (count = 0; count < nCapacity; count++)
    {
        const unsigned int* pTextStart = (const unsigned int*)kTextStart;
        unsigned int* pCaller = pStack[FindOperand(pReturnAddress, kOpcodeSaveReturnAddress)];
        unsigned int** pCallerStack = pStack - FindOperand(pReturnAddress, kOpcodeAdjustStack);
        if (pCaller < pTextStart || pCaller >= _end)
        {
            break;
        }

        pReturnAddresses[count] = (unsigned int)pCaller;
        pReturnAddress = pCaller;
        pStack = pCallerStack;
    }

    return count;
}

unsigned int DescribeCallstack(const unsigned int* pReturnAddresses,
                               unsigned int nCount,
                               char* pBuffer,
                               unsigned int nBufferSize)
{
    const char* pStart = pBuffer;
    for (unsigned int i = 0; i < nCount; i++)
    {
        if (nBufferSize < kAddressLength + 2)
        {
            break;
        }

        if (i)
        {
            *pBuffer = '\t';
            nBufferSize--;
            pBuffer++;
        }

        Sprintf(pBuffer, "0x%08x", pReturnAddresses[i]);
        pBuffer += kAddressLength;
        nBufferSize -= kAddressLength;
    }

    return pBuffer - pStart;
}

bool IsInCallstack(unsigned int address)
{
    unsigned int returnAddresses[kMaxCallers];
    unsigned int nCount = GetCallstack(returnAddresses, kMaxCallers);
    for (unsigned int i = 0; i < nCount; i++)
    {
        if (returnAddresses[i] == address)
        {
            return true;
        }
    }

    return false;
}

unsigned int GetCallstack(unsigned int* pReturnAddresses, unsigned int nCapacity, unsigned int nSkip)
{
    unsigned int returnAddresses[kMaxCallers];
    unsigned int nCount = GetCallstack(returnAddresses, kMaxCallers);
    unsigned int nCopied = 0;
    for (unsigned int i = nSkip; i < nCount && nCopied < nCapacity; i++)
    {
        pReturnAddresses[nCopied++] = returnAddresses[i];
    }

    return nCopied;
}

bool IsCalledFrom(unsigned int nStart, unsigned int nEnd)
{
    unsigned int returnAddresses[kNearestCallers];
    unsigned int nCount = GetCallstack(returnAddresses, kNearestCallers);
    for (unsigned int i = 0; i < nCount; i++)
    {
        if (returnAddresses[i] >= nStart && returnAddresses[i] < nEnd)
        {
            return true;
        }
    }

    return false;
}

void PrintCallstack(const unsigned int* pReturnAddresses, unsigned int nCount)
{
    for (unsigned int i = 0; i < nCount; i++)
    {
        Printf("0x%08X", pReturnAddresses[i]);
        Printf("\n");
    }
}

unsigned int GetCaller()
{
    unsigned int returnAddress;
    return GetCallstack(&returnAddress, 1) ? returnAddress : 0;
}
