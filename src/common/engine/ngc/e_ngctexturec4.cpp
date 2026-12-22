#include "common/engine/ngc/e_ngctexturec4.h"
#include "common/engine/ngc/e_ngctextureutil.h"
#include "common/engine/ngc/e_ngctexturebase.h"

ENgcTextureC4::ENgcTextureC4() : ENgcTextureBase(GX_TF_C4, kPixelsPerTileRow, kPixelsPerTileCol) {}

ENgcTextureC4::~ENgcTextureC4() {}

void ENgcTextureC4::SwizzleImage(unsigned char* src, int width, int height, unsigned char* dst)
{ ENgcTextureUtil::SwizzleToC4(src, width, height, dst); }
