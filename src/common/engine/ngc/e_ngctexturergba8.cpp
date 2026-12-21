#include "common/engine/ngc/e_ngctexturergba8.h"
#include "common/engine/ngc/e_ngctexturebase.h"

ENgcTextureRGBA8::ENgcTextureRGBA8() : ENgcTextureBase(GX_TF_RGBA8, kPixelsPerTileRow, kPixelsPerTileCol) {}

ENgcTextureRGBA8::~ENgcTextureRGBA8() {}

void ENgcTextureRGBA8::SwizzleImage(unsigned char* image, int width, int height, unsigned char* dst)
{ ENgcTextureUtil::SwizzleToRGBA8(image, width, height, dst); }

void ENgcTextureRGBA8::UnswizzleImage(unsigned char* src, int width, int height, unsigned char* image)
{ ENgcTextureUtil::SwizzleFromRGBA8(src, width, height, image); }
