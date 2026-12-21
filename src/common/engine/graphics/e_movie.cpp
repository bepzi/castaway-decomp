#include "common/engine/graphics/e_movie.h"

void EMovie::Update()
{
    if (!IsFinished())
    {
        ERC* pRC = _pGfx->Open(RC_IMMEDIATE);
        pRC->MovieFrame(this);
        _pGfx->Close(pRC);
    }
}
