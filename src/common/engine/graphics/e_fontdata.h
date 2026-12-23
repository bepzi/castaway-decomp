#ifndef COMMON_ENGINE_GRAPHICS_E_FONTDATA_H
#define COMMON_ENGINE_GRAPHICS_E_FONTDATA_H

#include <new>
#include "common/base/core/e_typeinfo.h"

#include "common/base/core/e_storable.h"
#include "common/base/core/e_nodelist.h"
#include "common/base/core/e_array.h"
#include "common/base/core/e_hashtable.h"

class EFile;
class EFontPage;
class EFontSize;
class ERShader;
class EStream;
class ETypeInfo;
class TArrayDefaultAllocator;

static const int kFontHashTableSize = 237;

class EFontCharacter : public EStorable
{
public:
    E_DECLARE_TYPE(EFontCharacter, EStorable);
    virtual void Read(EStream& s);
    virtual void Write(EStream& s);
    virtual void Load(EFile& s);

    int m_left;
    int m_right;
    unsigned short m_line;
    unsigned short m_page;
};

class EFontPage : public EStorable
{
public:
    E_DECLARE_TYPE(EFontPage, EStorable);
    virtual void Read(EStream& s);
    virtual void Write(EStream& s);
    virtual void Load(EFile& s);
    void DeallocateShader();
    EFontPage() : m_shaderId(0), m_pRShader(NULL) {}

    unsigned int m_shaderId;
    ERShader* m_pRShader;
    int m_xsize;
    int m_ysize;
};

#if defined(EA_PLATFORM_REVOLUTION)
template <>
inline TArray<EFontPage*, TArrayDefaultAllocator>::TArray()
{
    m_p = NULL;
    m_allocSize = 0;
    m_size = 0;
}
#endif

class EFontSize : public EStorable
{
public:
    E_DECLARE_TYPE(EFontSize, EStorable);
    EFontSize() : m_characters(kFontHashTableSize)
    {
        m_lineSize = 0;
        m_size = 0;
        m_superSample = 1;
    }
    virtual ~EFontSize();
    virtual void Read(EStream& s);
    virtual void Write(EStream& s);
    virtual void Load(EFile& s);
    void Deallocate();
    void DeallocateShaders();
    void DeallocatePages();

    int m_size;
    int m_lineSize;
    int m_superSample;
    THashTable<unsigned int, EFontCharacter*> m_characters;
    TArray<EFontPage*, TArrayDefaultAllocator> m_pPages;
};

class EFontData : public EStorable
{
public:
    E_DECLARE_TYPE(EFontData, EStorable);
    virtual ~EFontData();
    virtual void Read(EStream& s);
    virtual void Write(EStream& s);
    virtual void Load(EFile& s);
    EFontData();
    void Deallocate();

    TNodeList<EFontSize*> m_sizeList;
    int m_baseline;
    int m_topline;
    int m_defaultSpacing;
    int m_verticalSpacing;
    int m_sourceImageSize;
    int m_spaceWidth;
    THashTable<unsigned int, int> m_kerningPairs;
};

#endif
