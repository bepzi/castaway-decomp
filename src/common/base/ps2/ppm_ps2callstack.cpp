#include "common/base/ps2/ppm_ps2callstack.h"
#include "common/base/stdio/ea_printf.h"

static const unsigned int kTextStart = 0x100000;

static const unsigned int kOpcodeMask = 0x7FFF0000;
static const unsigned int kOpcodeSaveReturnAddress = 0x7FBF0000; // sd or sq $ra, offset($sp)
static const unsigned int kOpcodeAdjustStack = 0x27BD0000;       // addiu $sp, $sp, size

static const int kAddressLength = 10;

extern unsigned int _end[];

// Searches backwards from an instruction for an opcode and returns its operand, in words.
static inline int FindOperand(const unsigned int* pInstruction, unsigned int opcode)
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

unsigned int GetCallstack(unsigned int* pReturnAddresses, unsigned int nCapacity)
{
    unsigned int* pReturnAddress;
    unsigned int** pStack;
    __asm__("addu %0, $0, $31" : "=r"(pReturnAddress));
    __asm__("addu %0, $0, $29" : "=r"(pStack));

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
