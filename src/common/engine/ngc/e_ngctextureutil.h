#ifndef COMMON_ENGINE_NGC_E_NGCTEXTUREUTIL_H
#define COMMON_ENGINE_NGC_E_NGCTEXTUREUTIL_H

class ENgcTextureUtil
{
public:
    static void SwizzleToRGB5A3(unsigned char* image, int width, int height, unsigned char* dest);
    static void SwizzleToC4(unsigned char* image, int width, int height, unsigned char* dest);
    static void SwizzleToC8(unsigned char* image, int width, int height, unsigned char* dest);
    static void SwizzleToRGBA8(unsigned char* image, int width, int height, unsigned char* dst);
    static void SwizzleFromRGB5A3(unsigned char* dest, int width, int height, unsigned char* image);
    static void SwizzleFromC8(unsigned char* dest, int width, int height, unsigned char* image);
    static void SwizzleFromRGBA8(unsigned char* src, int width, int height, unsigned char* image);
};

#endif
