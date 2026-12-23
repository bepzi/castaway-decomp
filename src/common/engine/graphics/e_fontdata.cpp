#include "common/engine/graphics/e_fontdata.h"
#include "common/engine/resource/e_rshader.h"
#include "common/base/core/e_hashtable.h"
#include "common/base/core/e_storage.h"
#include "common/base/core/e_filecommonoperextract.h"
#include "common/engine/graphics/e_morphweightchannelnodedatapos.h"
#include "common/base/core/e_typeinfo.h"
#include "common/base/e_standard_macros.h"

E_IMPLEMENT_TYPE_STREAMING(EFontSize)
E_IMPLEMENT_TYPE_STREAMING(EFontCharacter)
E_IMPLEMENT_TYPE_STREAMING(EFontPage)

E_IMPLEMENT_TYPE(EFontCharacter, 0);
E_IMPLEMENT_TYPE(EFontPage, 0);
E_IMPLEMENT_TYPE(EFontSize, 0);
E_IMPLEMENT_TYPE(EFontData, 0);
E_IMPLEMENT_TYPE(EMorphWeightChannelNodeDataPos, 0);

void EFontCharacter::Write(EStream& s) { s << m_left << m_right << m_line << m_page; }

void EFontCharacter::Read(EStream& s)
{
    switch (m_typeInfo.m_readVersion)
    {
        case 0:
            s >> m_left >> m_right >> m_line >> m_page;
            break;
    }
}

void EFontCharacter::Load(EFile& s)
{
    switch (m_typeInfo.m_readVersion)
    {
        case 0:
            s >> m_left >> m_right;
            s.Read(&m_line, sizeof(m_line));
            s.Read(&m_page, sizeof(m_page));
            break;
    }
}

void EFontPage::Write(EStream& s) { s << m_shaderId << m_xsize << m_ysize; }

void EFontPage::Read(EStream& s)
{
    DeallocateShader();
    switch (m_typeInfo.m_readVersion)
    {
        case 0:
            s >> m_shaderId >> m_xsize >> m_ysize;
            break;
    }
}

void EFontPage::Load(EFile& s)
{
    DeallocateShader();
    switch (m_typeInfo.m_readVersion)
    {
        case 0:
            s >> m_shaderId >> m_xsize >> m_ysize;
            break;
    }
}

void EFontPage::DeallocateShader()
{
    if (m_pRShader)
    {
        m_pRShader->DelRef();
        m_pRShader = NULL;
    }
}

EFontSize::~EFontSize() { Deallocate(); }

void EFontSize::Deallocate()
{
    m_characters.SafeDeleteAll();
    DeallocatePages();
}

inline void DeallocatePageShader(EFontPage* pPage)
{
    if (pPage->m_pRShader)
    {
        pPage->m_pRShader->DelRef();
        pPage->m_pRShader = NULL;
    }
}

void EFontSize::DeallocateShaders()
{
    for (int cp = 0; cp < m_pPages.GetSize(); cp++)
    {
        DeallocatePageShader(m_pPages[cp]);
    }
}

void EFontSize::DeallocatePages() { m_pPages.SafeDeleteAll(); }

void EFontSize::Write(EStream& s) { s << m_size << m_lineSize << m_superSample << m_characters << m_pPages; }

void EFontSize::Read(EStream& s)
{
    Deallocate();
    switch (m_typeInfo.m_readVersion)
    {
        case 0:
            s >> m_size >> m_lineSize >> m_superSample >> m_characters >> m_pPages;
            break;
    }
}

void EFontSize::Load(EFile& s)
{
    Deallocate();
    switch (m_typeInfo.m_readVersion)
    {
        case 0:
            s >> m_size >> m_lineSize >> m_superSample >> m_characters >> m_pPages;
            break;
    }
}

EFontData::EFontData() : m_kerningPairs(kFontHashTableSize)
{
    m_baseline = 0;
    m_topline = 0;
    m_verticalSpacing = 0;
    m_defaultSpacing = 0;
    m_sourceImageSize = 0;
    m_spaceWidth = 0;
}

#pragma auto_inline off
EFontData::~EFontData() { Deallocate(); }
#pragma auto_inline reset

#pragma push
#pragma auto_inline off
void EFontData::Deallocate()
{
    m_sizeList.SafeDeleteAll();
    m_kerningPairs.RemoveAll();
}
#pragma pop

void EFontData::Write(EStream& s)
{
    int baseline;
    int topline;
    int sourceImageSize;
    int defaultSpacing;
    int verticalSpacing;
    int spaceWidth = m_spaceWidth;
    verticalSpacing = m_verticalSpacing;
    defaultSpacing = m_defaultSpacing;
    sourceImageSize = m_sourceImageSize;
    topline = m_topline;
    baseline = m_baseline;

    EStream& f = s << m_sizeList;
    f.Write(&baseline, sizeof(baseline));
    f.Write(&topline, sizeof(topline));
    f.Write(&sourceImageSize, sizeof(sourceImageSize));
    f.Write(&defaultSpacing, sizeof(defaultSpacing));
    f.Write(&verticalSpacing, sizeof(verticalSpacing));
    f.Write(&spaceWidth, sizeof(spaceWidth));
    f << m_kerningPairs;
}

void EFontData::Read(EStream& s)
{
    Deallocate();
    switch (m_typeInfo.m_readVersion)
    {
        case 0:
        {
            EStream& f = s >> m_sizeList;
            f.Read(&m_baseline, sizeof(m_baseline));
            f.Read(&m_topline, sizeof(m_topline));
            f.Read(&m_sourceImageSize, sizeof(m_sourceImageSize));
            f.Read(&m_defaultSpacing, sizeof(m_defaultSpacing));
            f.Read(&m_verticalSpacing, sizeof(m_verticalSpacing));
            f.Read(&m_spaceWidth, sizeof(m_spaceWidth));
            f >> m_kerningPairs;
            break;
        }
    }
}

void EFontData::Load(EFile& s)
{
    Deallocate();
    switch (m_typeInfo.m_readVersion)
    {
        case 0:
        {
            m_sizeList.RemoveAll();
            int nSizes;
            s >> nSizes;
            while (nSizes--)
            {
                EStorable* pSize;
                s >> pSize;
                m_sizeList.AddTail((EFontSize*)pSize);
            }

            s >> m_baseline;
            s >> m_topline;
            s >> m_sourceImageSize;
            s >> m_defaultSpacing;
            s >> m_verticalSpacing;
            s >> m_spaceWidth;
            s >> m_kerningPairs;
            break;
        }
    }
}
