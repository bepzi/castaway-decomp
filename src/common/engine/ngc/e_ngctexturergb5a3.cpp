#include "common/engine/ngc/e_ngctexturergb5a3.h"
#include "common/engine/ngc/e_ngctexturebase.h"

ENgcTextureRGB5A3::ENgcTextureRGB5A3() : ENgcTextureBase(GX_TF_RGB5A3, kPixelsPerTileRow, kPixelsPerTileCol) {}

ENgcTextureRGB5A3::~ENgcTextureRGB5A3() {}

void ENgcTextureRGB5A3::SwizzleImage(unsigned char* image, int width, int height, unsigned char* dest)
{ ENgcTextureUtil::SwizzleToRGB5A3(image, width, height, dest); }

void ENgcTextureRGB5A3::UnswizzleImage(unsigned char* dest, int width, int height, unsigned char* image)
{ ENgcTextureUtil::SwizzleFromRGB5A3(dest, width, height, image); }
