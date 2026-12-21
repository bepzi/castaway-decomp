#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_DISPLAY_APTRENDERINGCONTEXT_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_DISPLAY_APTRENDERINGCONTEXT_H

#include <stddef.h>
#include "target/external/apt/source/Apt/Display/aptcxform.h"
#include "target/external/apt/source/Apt/aptmatrix.h"
#include "target/external/apt/include/apt/DogmaAllocator.h"
#include "target/external/apt/include/apt/AptSharedPtr.h"

struct AptCXForm;
struct AptMatrix;
struct AptRect;

struct AptRenderingContext
{
    AptRenderingContext();
    void pushColourTransform();
    void popColourTransform();
    void appendColourTransform(AptCXForm* pCXForm);
    void getVertexMatrix(AptMatrix* pMatrix);
    void pushVertexMatrix();
    void popVertexMatrix();
    static void multMatrix(AptMatrix* pA, AptMatrix* pB, AptMatrix* pResult);
    void appendVertexMatrix(AptMatrix* pMatrix);
    void expandBoundingRect(AptRect* pRect, AptRect* pBounds);
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }

    AptCXForm curCXForm;
    AptMatrix curVertexMatrix;
    AptCXForm aCXFormStack[16];
    AptMatrix aVertexMatrixStack[16];
    int nCXFormStack;
    int nVertexMatrixStack;
};

#endif
