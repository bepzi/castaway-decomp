#include "common/base/core/e_string.h"
#include "common/engine/utility/interestfade.h"
#include "common/engine/utility/tgawriter.h"
#include "common/base/core/e_filesystem.h"
#include "common/base/core/e_platformfilesystem.h"
#include "common/engine/graphics/e_texture.h"
#include "common/base/core/allocpoolmanager.h"
#include "common/base/e_standard_heap.h"
#include "common/base/core/e_file.h"
#include "common/engine/utility/textureutils.h"
#include "common/engine/graphics/e_texture_enums.h"

#include <string.h>
#if defined(EA_PLATFORM_PS2)
#include <eekernel.h>
#endif

static inline void PutByte(unsigned char*& p, unsigned char value)
{
    memcpy(p, &value, sizeof(value));
    p += sizeof(value);
}

static inline void PutShort(unsigned char*& p, unsigned short value)
{
#if defined(EA_SYSTEM_BIG_ENDIAN)
    value = (value >> 8) | (value << 8);
#endif
    memcpy(p, &value, sizeof(value));
    p += sizeof(value);
}

static unsigned char WriteTGAHeader(const TGA_INFO& info, unsigned char* buffer)
{
    unsigned char* p = buffer;

    PutByte(p, info.identsize);
    PutByte(p, info.colourmaptype);
    PutByte(p, info.imagetype);
    PutShort(p, info.colourmapstart);
    PutShort(p, info.colourmaplength);
    PutByte(p, info.colourmapbits);
    PutShort(p, info.xstart);
    PutShort(p, info.ystart);
    PutShort(p, info.width);
    PutShort(p, info.height);
    PutByte(p, info.bits);
    PutByte(p, info.descriptor);
    int size = p - buffer;
    return size;
}

static inline void WriteTGAFooter(void* buffer)
{
    unsigned char footer[TGA_INFO::kFooterSize] = { 0,   0,   0,   0,   0,   0,   0,   0,   'T', 'R', 'U', 'E', 'V',
                                                    'I', 'S', 'I', 'O', 'N', '-', 'X', 'F', 'I', 'L', 'E', '.', 0 };
    memcpy(buffer, footer, sizeof(footer));
}

bool TGAWriter::Write(const char* szFileName,
                      ETexture* pTexture,
                      bool bWriteTDF,
                      bool bWriteSDF,
                      TDF_INFO* pTDFOverride,
                      bool bCatalogThumbnail)
{
    if (!pTexture || !szFileName || !strlen(szFileName))
    {
        return false;
    }

    bool bSwizzled = TextureUtils::PrepareTextureForUpdateBegin(pTexture);

    bool bTexturePalettized = false;
    if (pTexture->GetPaletteFormat())
    {
        bTexturePalettized = true;
    }

    pTexture->UpdateBegin(E_TEXUPDATE_READONLY);
    void* paletteData = NULL;
    if (bTexturePalettized)
    {
        paletteData = pTexture->UpdatePalette();
    }

    int pitchX = 0;
    int pitchY = 0;
    void* pixelData = pTexture->UpdateMipLevel(0, pitchX, pitchY);

    m_fileName = szFileName;
    m_fileName.MakeLower();
    m_pPaletteData = paletteData;
    m_info.width = pTexture->GetXSize();
    m_info.height = pTexture->GetYSize();

    EString strTGAName;
    strTGAName.Format("%s.tga", (const char*)m_fileName);
    OpenTGA(strTGAName, m_info);
    WriteTGARows(pixelData, m_info.width, m_info.height);
    CloseTGA();

    pTexture->UpdateEnd();

    if (pTexture && bSwizzled)
    {
        pTexture->SetSwizzleFlag();
    }

    if (bWriteTDF)
    {
        WriteTDF(pTDFOverride, bCatalogThumbnail);
    }

    if (bWriteSDF)
    {
        WriteSDF(bCatalogThumbnail);
    }

    return true;
}

bool TGAWriter::Write(const char* szFileName, ETexture* pTexture, bool bWriteTDF)
{ return Write(szFileName, pTexture, bWriteTDF, false, NULL, false); }

bool TGAWriter::Write(const char* szFileName,
                      ETexture* pTexture,
                      bool bWriteTDF,
                      bool bWriteSDF,
                      TDF_INFO* pTDFOverride)
{ return Write(szFileName, pTexture, bWriteTDF, bWriteSDF, pTDFOverride, false); }

bool TGAWriter::OpenTGA(const char* fileName, TGA_INFO& info)
{
    unsigned int rowSize = info.width * (info.bits / 8);
    m_pPixelBuffer = MainHeap()->MallocWrapper(rowSize, 0);
    if (!m_pPixelBuffer)
    {
        return false;
    }

    if (!_eorFileSys.Create(m_pTGAFile, fileName, "w", EFile::DT_HOST, EFile::AM_UNSPECIFIED, 0))
    {
        // POTENTIAL RETAIL BUG: CloseTGA frees it again
        MainHeap()->Free(m_pPixelBuffer);
        return false;
    }

    m_info = info;
    WriteTGAHeader(info, (unsigned char*)m_pPixelBuffer);
    m_pTGAFile->Write(m_pPixelBuffer, TGA_INFO::kHeaderSize);
    return true;
}

static inline void ColorToArray(unsigned int color, unsigned char* a)
{
    unsigned int pixel = color;
    a[1] = PIXEL_GREEN(pixel);
    a[2] = PIXEL_BLUE(pixel);
    a[0] = PIXEL_RED(pixel);
    a[3] = PIXEL_ALPHA(pixel);
}

static inline void ArrayToTGAColor(const unsigned char* a, unsigned int* out)
{
    unsigned char alpha = a[3];

#if defined(EA_PLATFORM_PS2)
    if (alpha == TextureUtils::s_fullAlphaValue)
    {
        alpha = 255;
    }
    else
    {
        alpha *= 2;
    }
#endif

    *out = PIXEL_RGBA(a[2], a[1], a[0], alpha);
}

bool TGAWriter::WriteTGARows(void* pPixelData, unsigned int width, unsigned int height)
{
    if (!m_pPixelBuffer || !m_pTGAFile)
    {
        return false;
    }

    unsigned int color = 0;
    unsigned char colorArray[4];

    if (m_pPaletteData)
    {
        for (unsigned int y = 0; y < height; y++)
        {
            unsigned int* pBuffer = (unsigned int*)m_pPixelBuffer;

            for (unsigned int x = 0; x < width; x++)
            {
                color = ((unsigned int*)m_pPaletteData)[((unsigned char*)pPixelData)[y * width + x]];
                ColorToArray(color, colorArray);
                ArrayToTGAColor(colorArray, &color);
                *pBuffer++ = color;
            }

            m_pTGAFile->Write(m_pPixelBuffer, width * sizeof(unsigned int));
        }
    }
    else
    {
        for (unsigned int y = 0; y < height; y++)
        {
            unsigned int* pBuffer = (unsigned int*)m_pPixelBuffer;

            for (unsigned int x = 0; x < width; x++)
            {
                color = ((unsigned int*)pPixelData)[y * width + x];
                ColorToArray(color, colorArray);
                ArrayToTGAColor(colorArray, &color);
                *pBuffer++ = color;
            }

            m_pTGAFile->Write(m_pPixelBuffer, width * sizeof(unsigned int));
        }
    }

    return true;
}

bool TGAWriter::CloseTGA()
{
    if (m_pTGAFile)
    {
        if (m_pPixelBuffer)
        {
            WriteTGAFooter(m_pPixelBuffer);
            m_pTGAFile->Write(m_pPixelBuffer, TGA_INFO::kFooterSize);
        }

        _eorFileSys.Destroy(m_pTGAFile);
        m_pTGAFile = NULL;
    }

    if (m_pPixelBuffer)
    {
        MainHeap()->Free(m_pPixelBuffer);
        m_pPixelBuffer = NULL;
    }

    return true;
}

bool TGAWriter::WriteTDF(TDF_INFO* pTDFOverride, bool bCatalogThumbnail)
{
    EString strTDFName;
    strTDFName.Format("%s.tdf", (const char*)m_fileName);

    EString strTDF;
    EString strWidth;
    EString strHeight;
    EString strDoubleWidth;
    EString strDoubleHeight;
    EString strFilter("LancZos3");
    EString strFormat("Index256");
    EString strClamp("Tile");
    EString strSourceFile("");

    strWidth.Convert(m_info.width);
    strHeight.Convert(m_info.height);
    strDoubleWidth.Convert(m_info.width * 2);
    strDoubleHeight.Convert(m_info.height * 2);

    if (pTDFOverride)
    {
        if (((const TDF_INFO*)pTDFOverride)->width != 0)
        {
            strWidth.Convert(pTDFOverride->width);
            strDoubleWidth.Convert(pTDFOverride->width * 2);
        }

        if (((const TDF_INFO*)pTDFOverride)->height)
        {
            strHeight.Convert(pTDFOverride->height);
            strDoubleHeight.Convert(pTDFOverride->height * 2);
        }

        if (*pTDFOverride->filter)
        {
            strFilter = (const char*)pTDFOverride->filter;
        }
        if (*pTDFOverride->format)
        {
            strFormat = (const char*)pTDFOverride->format;
        }
        if (*pTDFOverride->clamp)
        {
            strClamp = (const char*)pTDFOverride->clamp;
        }
        if (*pTDFOverride->sourceFile)
        {
            strSourceFile = (const char*)pTDFOverride->sourceFile;
        }
    }

    strTDF = "Version=4\n";
    strTDF += "MinorVersion=0\n";
    strTDF += "PS2:Width=" + strWidth + "\n";
    strTDF += "PS2:Height=" + strHeight + "\n";
    strTDF += "PS2:Filter=" + strFilter + "\n";
    strTDF += "PS2:Format=" + strFormat + "\n";
    strTDF += "PS2:Trilinear=True\n";
    strTDF += "PS2:Mipmap=False\n";
    strTDF += "PS2:Composite=False\n";
    strTDF += "PS2:U=" + strClamp + "\n";
    strTDF += "PS2:V=" + strClamp + "\n";

    if (bCatalogThumbnail)
    {
        strTDF += "XBox:Width=" + strDoubleWidth + "\n";
        strTDF += "XBox:Height=" + strDoubleHeight + "\n";
    }
    else
    {
        strTDF += "XBox:Width=" + strWidth + "\n";
        strTDF += "XBox:Height=" + strHeight + "\n";
    }

    strTDF += "XBox:Filter=" + strFilter + "\n";
    strTDF += "XBox:Format=" + strFormat + "\n";
    strTDF += "XBox:Trilinear=True\n";
    strTDF += "XBox:Mipmap=False\n";
    strTDF += "XBox:Composite=False\n";
    strTDF += "XBox:U=" + strClamp + "\n";
    strTDF += "XBox:V=" + strClamp + "\n";

    strTDF += "NGC:Width=" + strWidth + "\n";
    strTDF += "NGC:Height=" + strHeight + "\n";
    strTDF += "NGC:Filter=" + strFilter + "\n";
    strTDF += "NGC:Format=" + strFormat + "\n";
    strTDF += "NGC:Trilinear=True\n";
    strTDF += "NGC:Mipmap=False\n";

    if (bCatalogThumbnail)
    {
        strTDF += "NGC:Composite=False\n";
    }
    else
    {
        strTDF += "NGC:Composite=True\n";
    }

    strTDF += "NGC:U=" + strClamp + "\n";
    strTDF += "NGC:V=" + strClamp + "\n";
    strTDF += "SourceFile=" + strSourceFile + "\n";

    return WriteFile(strTDFName, strTDF.c_str(), strTDF.GetLength());
}

bool TGAWriter::WriteSDF(bool bCatalogThumbnail)
{
    EString strSDFPath;
    strSDFPath.Format("%s.sdf", (const char*)m_fileName);
    EString strSDF;

    if (bCatalogThumbnail)
    {
        strSDF += "Version=3\n";
        strSDF += "MinorVersion=0\n";
        strSDF += "AmbientColor=[R=255, G=255, B=255]\n";
        strSDF += "AmbientScale=1\n";
        strSDF += "BackfaceCull=False\n";
        strSDF += "DiffuseColor=[R=255, G=255, B=255]\n";
        strSDF += "DiffuseScale=1\n";
        strSDF += "FaceCamera=Normal\n";
        strSDF += "FrontfaceCull=False\n";
        strSDF += "LightOtherSide=False\n";
        strSDF += "PassCount=1\n";
        strSDF += "RuntimeLight=False\n";
        strSDF += "Shadow=Normal\n";
        strSDF += "Sort=Objects\n";
        strSDF += "SortOffset=0\n";
        strSDF += "0:AlphaBlendEnabled=True\n";
        strSDF += "0:AlphaTest=True\n";
        strSDF += "0:AlphaTestThreshold=0.01\n";
        strSDF += "0:BlendEquation=[Src,Src,Src,Src,1]\n";
        strSDF += "0:FramesPerTexture=1\n";
        strSDF += "0:GouraudShaded=False\n";
        strSDF += "0:MipmapShift=1\n";
        strSDF += "0:Projection=Side\n";
        strSDF += "0:RenderMode=Modulate\n";
        strSDF += "0:SequenceCount=0\n";
        strSDF += "0:TextureCoordinateSource=First\n";
        strSDF += "0:TextureCount=1\n";
        strSDF += "0:TextureName0=";
        strSDF += m_fileName.ExtractFilename();
        strSDF += ".tga\n";
        strSDF += "0:TextureSequence=\n";
        strSDF += "0:UOffset=0\n";
        strSDF += "0:UScale=1\n";
        strSDF += "0:UScroll=0\n";
        strSDF += "0:VOffset=0\n";
        strSDF += "0:VScale=1\n";
        strSDF += "0:VScroll=0\n";
        strSDF += "0:ZTest=False\n";
        strSDF += "0:ZWrite=False\n";
    }
    else
    {
        strSDF = "Version=3\n";
        strSDF += "MinorVersion=0\n";
        strSDF += "AmbientColor=[R=255, G=255, B=255]\n";
        strSDF += "AmbientScale=1\n";
        strSDF += "BackfaceCull=False\n";
        strSDF += "DiffuseColor=[R=255, G=255, B=255]\n";
        strSDF += "DiffuseScale=1\n";
        strSDF += "FaceCamera=Normal\n";
        strSDF += "FrontfaceCull=False\n";
        strSDF += "LightOtherSide=False\n";
        strSDF += "PassCount=1\n";
        strSDF += "RuntimeLight=False\n";
        strSDF += "Shadow=Normal\n";
        strSDF += "Sort=Objects\n";
        strSDF += "SortOffset=0\n";
        strSDF += "0:AlphaBlendEnabled=True\n";
        strSDF += "0:AlphaTest=False\n";
        strSDF += "0:AlphaTestThreshold=0.01\n";
        strSDF += "0:BlendEquation=[Src,Dst,Src,Dst,1]\n";
        strSDF += "0:FramesPerTexture=1\n";
        strSDF += "0:GouraudShaded=True\n";
        strSDF += "0:MipmapShift=0\n";
        strSDF += "0:Projection=Side\n";
        strSDF += "0:RenderMode=Modulate\n";
        strSDF += "0:SequenceCount=0\n";
        strSDF += "0:TextureCoordinateSource=First\n";
        strSDF += "0:TextureCount=1\n";
        strSDF += "0:TextureName0=";
        strSDF += m_fileName.ExtractFilename();
        strSDF += ".tga\n";
        strSDF += "0:TextureSequence=\n";
        strSDF += "0:UOffset=0\n";
        strSDF += "0:UScale=1\n";
        strSDF += "0:UScroll=0\n";
        strSDF += "0:VOffset=0\n";
        strSDF += "0:VScale=1\n";
        strSDF += "0:VScroll=0\n";
        strSDF += "0:ZTest=True\n";
        strSDF += "0:ZWrite=True\n";
    }

    return WriteFile(strSDFPath, strSDF.c_str(), strSDF.GetLength());
}

bool TGAWriter::WriteFile(const char* szFileName, void* pData, unsigned int nDataLen)
{
    bool bResult = false;

#if defined(EA_PLATFORM_PS2)
    FlushCache(WRITEBACK_DCACHE);
#endif

    EFile* pFile = NULL;
    if (_eorFileSys.Create(pFile, szFileName, "w", EFile::DT_HOST, EFile::AM_UNSPECIFIED, 0))
    {
        unsigned int nBytesWritten = pFile->Write(pData, nDataLen);
        if (nBytesWritten == nDataLen)
        {
            bResult = true;
        }

        _eorFileSys.Destroy(pFile);
    }

    return bResult;
}
