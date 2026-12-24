#ifndef COMMON_ENGINE_UTILITY_TGAWRITER_H
#define COMMON_ENGINE_UTILITY_TGAWRITER_H

#include "common/base/core/e_string.h"

class EFile;
class ETexture;
struct TDF_INFO;
struct TGA_INFO;

struct TDF_INFO
{
    TDF_INFO() : width(0), height(0) {}

    int width;
    int height;
    EString filter;
    EString format;
    EString clamp;
    EString sourceFile;
};

struct TGA_INFO
{
    static const int kImageTypeTrueColor = 2;
    static const int kHeaderSize = 18;
    static const int kFooterSize = 26;

    ~TGA_INFO() {}
    TGA_INFO()
    {
        identsize = 0;
        colourmaptype = 0;
        imagetype = kImageTypeTrueColor;
        colourmapstart = 0;
        colourmaplength = 0;
        colourmapbits = 0;
        xstart = 0;
        ystart = 0;
        width = 0;
        height = 0;
        bits = 32;
        descriptor = 8;
    }

    unsigned char identsize;
    unsigned char colourmaptype;
    unsigned char imagetype;
    unsigned short colourmapstart;
    unsigned short colourmaplength;
    unsigned char colourmapbits;
    unsigned short xstart;
    unsigned short ystart;
    unsigned short width;
    unsigned short height;
    unsigned char bits;
    unsigned char descriptor;
};

class TGAWriter
{
public:
    ~TGAWriter() {}
    TGAWriter()
    {
        m_pPaletteData = NULL;
        m_pPixelBuffer = NULL;
        m_pTGAFile = NULL;
    }

    bool Write(const char* szFileName,
               ETexture* pTexture,
               bool bWriteTDF,
               bool bWriteSDF,
               TDF_INFO* pTDFOverride,
               bool bCatalogThumbnail);
    bool Write(const char* szFileName, ETexture* pTexture, bool bWriteTDF);
    bool Write(const char* szFileName, ETexture* pTexture, bool bWriteTDF, bool bWriteSDF, TDF_INFO* pTDFOverride);
    bool OpenTGA(const char* fileName, TGA_INFO& info);
    bool WriteTGARows(void* pPixelData, unsigned int width, unsigned int height);
    bool CloseTGA();
    bool WriteTDF(TDF_INFO* pTDFOverride, bool bCatalogThumbnail);
    bool WriteSDF(bool bCatalogThumbnail);
    bool WriteFile(const char* szFileName, void* pData, unsigned int nDataLen);
    TGA_INFO& GetInfo() { return m_info; }

private:
    EString m_fileName;
    TGA_INFO m_info;
    void* m_pPaletteData;
    void* m_pPixelBuffer;
    EFile* m_pTGAFile;
};

#endif
