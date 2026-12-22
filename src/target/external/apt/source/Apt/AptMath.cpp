#include "target/external/apt/include/apt/AptStd/AptMath.h"
#include "target/external/apt/include/apt/DogmaAllocator.h"
#include "target/external/apt/include/apt/AptSharedPtr.h"

AptMath::ClipTransform_t* AptMath::m_pStackBase;
AptMath::ClipTransform_t* AptMath::m_pAllocatedBase;
unsigned short AptMath::m_nStackCapacity;
unsigned short AptMath::m_nStackCount;

void AptMath::ClipStackMakeUnit()
{
    Vec4_t vUnitOne = { 1.0f, 1.0f, 1.0f, 1.0f };
    Vec4_t vUnitZero = { 0.0f, 0.0f, 0.0f, 0.0f };
    ClipTransform_t* pTransform = ClipStackGetTop();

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
    m_pAllocatedBase = (ClipTransform_t*)gpNonGCPoolManager->Allocate(nMaxTransforms * sizeof(ClipTransform_t) + 16);
    unsigned int temp = (unsigned int)m_pAllocatedBase;
    if (temp & 15)
    {
        temp += 16;
        temp &= ~15;
    }
    m_pStackBase = (ClipTransform_t*)temp;

    m_nStackCapacity = nMaxTransforms;
    m_nStackCount = 0;
    ClipStackMakeUnit();
}

void AptMath::ClipStackShutdown()
{
    if (m_pStackBase)
    {
        gpNonGCPoolManager->Deallocate(m_pAllocatedBase, m_nStackCapacity * sizeof(ClipTransform_t) + 16);
    }
    m_pStackBase = NULL;
}
