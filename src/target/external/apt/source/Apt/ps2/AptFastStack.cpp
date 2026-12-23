#include "target/external/apt/source/Apt/AptFastStack.h"
#include "common/base/ps2/e_ps2interrupt.h"
#include "target/external/apt/source/Apt/_Apt.h"
#include <eetypes.h>

void* AptFastStack::spOldStack;
unsigned int AptFastStack::snQuadWords;

void AptFastStack::Begin(unsigned int nQuadWords, unsigned int nStackOffset)
{
    if (spOldStack)
    {
        return;
    }

    DisableInterrupts();
    u_long128* pOldStack;
    asm volatile("add %0, $0, $sp" : "=r"(pOldStack));
    u_long128* pNewStack = (u_long128*)(kScratchpadAddress + nStackOffset);
    pNewStack -= nQuadWords;
    asm volatile("add $sp, $0, %0" : : "r"(pNewStack));

    spOldStack = pOldStack;
    snQuadWords = nQuadWords;
    while (nQuadWords > 0)
    {
        *pNewStack++ = *pOldStack++;
        nQuadWords--;
    }
    EnableInterrupts();
}

void AptFastStack::End()
{
    if (!spOldStack)
    {
        return;
    }

    DisableInterrupts();
    u_long128* pFastStack;
    asm volatile("add %0, $0, $sp" : "=r"(pFastStack));
    u_long128* pOldStack = (u_long128*)spOldStack;
    unsigned int nQuadWords = snQuadWords;
    asm volatile("add $sp, $0, %0" : : "r"(pOldStack));

    while (nQuadWords > 0)
    {
        *pOldStack++ = *pFastStack++;
        nQuadWords--;
    }
    spOldStack = NULL;
    snQuadWords = 0;
    EnableInterrupts();
}
