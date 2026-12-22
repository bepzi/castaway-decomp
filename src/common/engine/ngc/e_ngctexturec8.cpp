#include "common/engine/ngc/e_ngctexturec8.h"
#include "common/engine/ngc/e_ngctextureutil.h"
#include "common/engine/ngc/e_ngctexturebase.h"

ENgcTextureC8::ENgcTextureC8() : ENgcTextureBase(GX_TF_C8, kPixelsPerTileRow, kPixelsPerTileCol) {}

ENgcTextureC8::~ENgcTextureC8() {}

void ENgcTextureC8::SwizzleImage(unsigned char* src, int width, int height, unsigned char* dst)
{ ENgcTextureUtil::SwizzleToC8(src, width, height, dst); }

void ENgcTextureC8::UnswizzleImage(unsigned char* src, int width, int height, unsigned char* dst)
{ ENgcTextureUtil::SwizzleFromC8(src, width, height, dst); }
