#include "target/external/apt/source/Apt/AptFastStack.h"
#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/_Apt.inl"

static const unsigned int kFastClipStackOffset = 0x2000;
static const int kClipStackAlignment = 16;

AptMath::ClipTransform_t* AptMath::m_pStackBase = NULL;
AptMath::ClipTransform_t* AptMath::m_pAllocatedBase = NULL;
unsigned short AptMath::m_nStackCapacity = 0;
unsigned short AptMath::m_nStackCount = 0;

void AptMath::ClipStackMakeUnit()
{
    ClipTransform_t* pTransform;
    Vec4_t vUnitOne = { 1.0f, 1.0f, 1.0f, 1.0f };
    Vec4_t vUnitZero = { 0.0f, 0.0f, 0.0f, 0.0f };

    pTransform = ClipStackGetTop();
    pTransform->Pos44.m[0] = 1.0f;
    pTransform->Pos44.m[1] = 0.0f;
    pTransform->Pos44.m[2] = 0.0f;
    pTransform->Pos44.m[3] = 0.0f;

    pTransform->Pos44.m[4] = 0.0f;
    pTransform->Pos44.m[5] = 1.0f;
    pTransform->Pos44.m[6] = 0.0f;
    pTransform->Pos44.m[7] = 0.0f;

    pTransform->Pos44.m[8] = 0.0f;
    pTransform->Pos44.m[9] = 0.0f;
    pTransform->Pos44.m[10] = 1.0f;
    pTransform->Pos44.m[11] = 0.0f;

    pTransform->Pos44.m[12] = 0.0f;
    pTransform->Pos44.m[13] = 0.0f;
    pTransform->Pos44.m[14] = 0.0f;
    pTransform->Pos44.m[15] = 1.0f;

    pTransform->vColorMul4 = vUnitOne;
    pTransform->vColorAdd4 = vUnitZero;
}

void AptMath::ClipStackPushUnit()
{
    ClipStackPush();
    ClipStackMakeUnit();
}

void AptMath::ClipStackInit(unsigned int nMaxTransforms)
{
#if defined(EA_PLATFORM_PS2)
    if (gAptOptFlags & AptOptFlag_FastStack)
    {
        m_pAllocatedBase = m_pStackBase = (ClipTransform_t*)(kScratchpadAddress + kFastClipStackOffset);
    }
    else
#endif
    {
        m_pAllocatedBase = (ClipTransform_t*)gpNonGCPoolManager->Allocate(nMaxTransforms * sizeof(ClipTransform_t) +
                                                                          kClipStackAlignment);
        unsigned int temp = (unsigned int)m_pAllocatedBase;
        if (temp & (kClipStackAlignment - 1))
        {
            temp += kClipStackAlignment;
            temp &= ~(kClipStackAlignment - 1);
        }
        m_pStackBase = (ClipTransform_t*)temp;
    }

    m_nStackCapacity = nMaxTransforms;
    m_nStackCount = 0;
    ClipStackMakeUnit();
}

void AptMath::ClipStackShutdown()
{
    if (m_pStackBase)
    {
#if defined(EA_PLATFORM_PS2)
        if (!(gAptOptFlags & AptOptFlag_FastStack))
#endif
        {
            gpNonGCPoolManager->Deallocate(m_pAllocatedBase,
                                           m_nStackCapacity * sizeof(ClipTransform_t) + kClipStackAlignment);
        }
    }
    m_pStackBase = NULL;
}
