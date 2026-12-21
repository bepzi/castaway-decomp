#ifndef COMMON_ENGINE_NGC_XFONT_H
#define COMMON_ENGINE_NGC_XFONT_H

extern "C" void XFONTInit(unsigned int xfbWidth, unsigned int fbSize);
extern "C" void XFONTSetFrameBuffer(unsigned char* xfb);
void XFONTDrawRGBPixel(unsigned char* rgb, int dx, int dy, int x, int y);

#endif
