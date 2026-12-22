#include "target/external/apt/source/Apt/Display/AptRenderingContext.h"
#include "target/external/apt/source/Apt/AptUserFunctions.h"
#include "target/external/apt/source/Apt/_Apt.h"

AptRenderingContext::AptRenderingContext()
{
    curCXForm.scale[0] = 1.0f;
    curCXForm.scale[1] = 1.0f;
    curCXForm.scale[2] = 1.0f;
    curCXForm.scale[3] = 1.0f;
    curCXForm.translate[0] = 0.0f;
    curCXForm.translate[1] = 0.0f;
    curCXForm.translate[2] = 0.0f;
    curCXForm.translate[3] = 0.0f;

    curVertexMatrix.a = 1.0f;
    curVertexMatrix.b = 0.0f;
    curVertexMatrix.c = 0.0f;
    curVertexMatrix.d = 1.0f;
    curVertexMatrix.tx = 0.0f;
    curVertexMatrix.ty = 0.0f;

    nCXFormStack = 0;
    nVertexMatrixStack = 0;
}

void AptRenderingContext::pushColourTransform() { aCXFormStack[nCXFormStack++] = curCXForm; }

void AptRenderingContext::popColourTransform() { curCXForm = aCXFormStack[--nCXFormStack]; }

void AptRenderingContext::appendColourTransform(AptCXForm* pCXForm)
{
    curCXForm.scale[0] *= pCXForm->scale[0];
    curCXForm.scale[1] *= pCXForm->scale[1];
    curCXForm.scale[2] *= pCXForm->scale[2];
    curCXForm.scale[3] *= pCXForm->scale[3];
    curCXForm.translate[0] += pCXForm->translate[0];
    curCXForm.translate[1] += pCXForm->translate[1];
    curCXForm.translate[2] += pCXForm->translate[2];
    curCXForm.translate[3] += pCXForm->translate[3];
    gAptFuncs.pfnSetColourTransform(&curCXForm);
}

void AptRenderingContext::getVertexMatrix(AptMatrix* pMatrix)
{
    if (nVertexMatrixStack > 0)
    {
        *pMatrix = curVertexMatrix;
    }
    else
    {
        *pMatrix = gIdentityMatrix;
    }
}

void AptRenderingContext::pushVertexMatrix() { aVertexMatrixStack[nVertexMatrixStack++] = curVertexMatrix; }

void AptRenderingContext::popVertexMatrix()
{
    curVertexMatrix = aVertexMatrixStack[--nVertexMatrixStack];
    gAptFuncs.pfnSetVertexMatrix(&curVertexMatrix);
}

void AptRenderingContext::multMatrix(AptMatrix* pA, AptMatrix* pB, AptMatrix* pResult)
{
    AptMatrix temp = *pA;
    AptMatrix temp2 = *pB;
    pResult->a = temp2.a * temp.a + temp2.b * temp.c;
    pResult->b = temp2.a * temp.b + temp2.b * temp.d;
    pResult->c = temp2.c * temp.a + temp2.d * temp.c;
    pResult->d = temp2.c * temp.b + temp2.d * temp.d;
    pResult->tx = temp.tx + (temp2.tx * temp.a + temp2.ty * temp.c);
    pResult->ty = temp.ty + (temp2.tx * temp.b + temp2.ty * temp.d);
}

void AptRenderingContext::appendVertexMatrix(AptMatrix* pMatrix)
{
    multMatrix(&curVertexMatrix, pMatrix, &curVertexMatrix);
    gAptFuncs.pfnSetVertexMatrix(&curVertexMatrix);
}

void AptRenderingContext::expandBoundingRect(AptRect* pRect, AptRect* pBounds)
{
    static const int kNumCorners = 4;
    float x[kNumCorners];
    float y[kNumCorners];
    float xfX[kNumCorners];
    float xfY[kNumCorners];

    x[0] = pBounds->fLeft;
    y[0] = pBounds->fTop;
    x[1] = pBounds->fRight;
    y[1] = pBounds->fTop;
    x[2] = pBounds->fRight;
    y[2] = pBounds->fBottom;
    x[3] = pBounds->fLeft;
    y[3] = pBounds->fBottom;

    for (int i = 0; i < kNumCorners; i++)
    {
        xfX[i] = curVertexMatrix.a * x[i] + curVertexMatrix.c * y[i] + curVertexMatrix.tx;
        xfY[i] = curVertexMatrix.b * x[i] + curVertexMatrix.d * y[i] + curVertexMatrix.ty;
    }

    for (int i = 0; i < kNumCorners; i++)
    {
        if (xfX[i] < pRect->fLeft)
        {
            pRect->fLeft = xfX[i];
        }
        if (xfX[i] > pRect->fRight)
        {
            pRect->fRight = xfX[i];
        }
        if (xfY[i] < pRect->fTop)
        {
            pRect->fTop = xfY[i];
        }
        if (xfY[i] > pRect->fBottom)
        {
            pRect->fBottom = xfY[i];
        }
    }
}
