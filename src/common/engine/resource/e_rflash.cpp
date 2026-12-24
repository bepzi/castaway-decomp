#include "common/base/core/e_dataheader.h"
#include "common/base/core/e_debug.h"
#include "common/base/core/e_endian.h"
#include "common/engine/graphics/e_texturedef.h"
#include "common/base/core/e_file.h"
#include "common/engine/resource/e_rflash.h"
#include <string.h>
#include "common/engine/manager/e_flashman.h"
#include "common/engine/resource/e_rtexture.h"
#include "common/engine/manager/e_textureman.h"
#include "target/game/aptauxgeoinfo.h"
#include "common/engine/utility/locatbig.h"

class FlashTexture
{
public:
    FlashTexture()
    {
        m_texture = NULL;
        m_width = 0;
        m_height = 0;
    }
    ~FlashTexture()
    {
        if (m_texture)
        {
            m_texture->DelRef();
        }
        m_width = 0;
        m_height = 0;
    }

    ERTexture* m_texture;
    int m_width;
    int m_height;
};

#include "common/base/core/e_typeinfo.h"
#include "common/base/stdio/ea_printf.h"
#include "common/base/e_standard_macros.h"

E_IMPLEMENT_TYPE(ERFlash, 0);
E_IMPLEMENT_TYPE_STREAMING(ERFlash)

ERFlash::ERFlash() { m_bigFileData = NULL; }

ERFlash::~ERFlash() { Deallocate(); }

void ERFlash::Deallocate()
{
    if (m_bigFileData)
    {
        SAFE_DELETE(m_bigFileData);
    }
}

static const int kFlashVersion = 3;

void ERFlash::Load(EFile* pFile, unsigned int)
{
    if (m_bigFileData)
    {
        SAFE_DELETE(m_bigFileData);
    }

    EDataHeader resourceHeader;
    if (!resourceHeader.Read(*pFile, 'FLSH', kFlashVersion, kFlashVersion))
    {
        return;
    }

    E_ASSERT(resourceHeader.GetName());
    SetResSize(resourceHeader.m_nSize);
    m_bigFileData = new FlashBigFile;
    m_bigFileData->LoadFiles(pFile);
}

FlashBigFile* ERFlash::GetFlashBigData()
{
    m_pManager->Detach(this);
    FlashBigFile* temp = m_bigFileData;
    m_bigFileData = NULL;
    return temp;
}

FlashBigFile::FlashBigFile()
{
    m_header = NULL;
    m_files = NULL;
}

FlashBigFile::~FlashBigFile()
{
    int numFiles = BIG_count(m_header);
    for (int curFile = 0; curFile < numFiles; curFile++)
    {
        if (IsTexture(curFile))
        {
            FlashTexture* tex = (FlashTexture*)m_files[curFile];
            delete tex;
        }
        else
        {
            _flashman.Free(m_files[curFile]);
        }
        m_files[curFile] = NULL;
    }

    _flashman.Free(m_files);
    m_files = NULL;
    _flashman.Free(m_header);
    m_header = NULL;
}

bool FlashBigFile::IsTexture(int index)
{
    const char* name = BIG_locateentry(m_header, NULL, &index, NULL, NULL);
    int len = strlen(name);
    if (len < 4)
    {
        return false;
    }
    return stricmp(&name[len - 4], ".tgq") == 0;
}

static const int kFirstEntryNameOffset = 24;

const char* FlashBigFile::GetFirstEntryName() const { return (const char*)m_header + kFirstEntryNameOffset; }

void FlashBigFile::LoadFiles(EFile* file)
{
    char header[kFirstEntryNameOffset];
    int fileoffset = file->Tell();
    file->Read(header, sizeof(header));
    int headersize = BIG_sizeofheader(header);
    m_header = (unsigned char*)_flashman.Alloc(headersize, 8);
    memcpy(m_header, header, sizeof(header));
    file->Read(m_header + sizeof(header), headersize - sizeof(header));

    int offset;
    int size;
    int numFiles = BIG_count(m_header);
    m_files = (unsigned char**)_flashman.Alloc(numFiles * sizeof(*m_files), 8);
    for (int curFile = 0; curFile < numFiles; curFile++)
    {
        if (BIG_locateentry(m_header, NULL, &curFile, &offset, &size) && size != -1)
        {
            m_files[curFile] = (unsigned char*)_flashman.Alloc(size, 8);
            file->Seek(fileoffset + offset, EFile::ST_SET);
            file->Read(m_files[curFile], size);
            if (IsTexture(curFile))
            {
                m_files[curFile] = (unsigned char*)CreateTexture(curFile);
            }
        }
        else
        {
            m_files[curFile] = NULL;
        }
    }
}

void* FlashBigFile::GetDataSection(const char* name)
{
    int offset;
    int size;
    int index;
    BIG_locateentry(m_header, name, &index, &offset, &size);
    return m_files[index];
}

AptAuxGeoInfo* FlashBigFile::GetGeometry(const char* name)
{
    AptAuxGeoInfo* pInfo = (AptAuxGeoInfo*)GetDataSection(name);
    if (strcmp(pInfo->szMagic, "Apt PCGL geometry file\x1a") == 0)
    {
        return pInfo;
    }
    return NULL;
}

ERTexture* FlashBigFile::GetTexture(const char* name, int& width, int& height)
{
    FlashTexture* flashTex = (FlashTexture*)GetDataSection(name);
    flashTex->m_texture->AddRef();
    width = flashTex->m_width;
    height = flashTex->m_height;
    return flashTex->m_texture;
}

static const int kNumPaletteColors = 256;
static const int kPaletteBytes = kNumPaletteColors * 4;
#if defined(EA_PLATFORM_PS2)
static const float kPaletteAlphaScale = 128.0f / 255.0f;
#endif

FlashTexture* FlashBigFile::CreateTexture(int index)
{
    unsigned char* texData = m_files[index];
    unsigned char* pData = texData + sizeof(unsigned int) + sizeof(ETextureDef);
    unsigned int* signature = (unsigned int*)texData;
    *signature = EA_FROM_LE32(*signature);

    ETextureDef* td = (ETextureDef*)(texData + sizeof(*signature));
    td->paletteSize = EA_FROM_LE16(td->paletteSize);
    td->xsize = EA_FROM_LE16(td->xsize);
    td->ysize = EA_FROM_LE16(td->ysize);
    td->mipMapLevels = EA_FROM_LE16(td->mipMapLevels);
    pData += td->xsize * td->ysize;
    td->flags = EA_FROM_LE32(td->flags);

#if defined(EA_PLATFORM_PS2)
    unsigned char* pColor = pData;
    for (int i = 0; i < kNumPaletteColors; i++)
    {
        pColor += 3;
        *pColor = *pColor * kPaletteAlphaScale;
        pColor++;
    }
#endif

    int width = 0;
    int height = 0;
    pData += kPaletteBytes;
    memcpy(&width, pData, sizeof(width));
    memcpy(&height, pData + sizeof(width), sizeof(height));
    width = EA_FROM_LE32(width);
    height = EA_FROM_LE32(height);

    ERTexture* pTex = new ERTexture;
    char texNameBuf2[64];
    Sprintf(texNameBuf2, "%.32s%.16s", GetFirstEntryName(), BIG_locateentry(m_header, NULL, &index, NULL, NULL));

    pTex->Load(texData);
    FlashTexture* pFlashTex = new FlashTexture;
    pFlashTex->m_texture = pTex;
    pFlashTex->m_width = width;
    pFlashTex->m_height = height;
    _flashman.Free(texData);
    return pFlashTex;
}
