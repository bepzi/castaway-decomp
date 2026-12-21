#include "common/engine/ngc/e_ngctexturecmpr.h"
#include "common/engine/ngc/e_ngctexturebase.h"

ENgcTextureCMPR::ENgcTextureCMPR() : ENgcTextureBase(GX_TF_CMPR, kPixelsPerTileRow, kPixelsPerTileCol) {}

ENgcTextureCMPR::~ENgcTextureCMPR() {}

void ENgcTextureCMPR::SwizzleImage(unsigned char*, int, int, unsigned char*) {}
