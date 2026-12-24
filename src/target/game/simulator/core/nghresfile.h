#ifndef TARGET_GAME_SIMULATOR_CORE_NGHRESFILE_H
#define TARGET_GAME_SIMULATOR_CORE_NGHRESFILE_H

#include <EASTL/allocator.h>
#include "target/game/simulator/utility/mhandle.h"
#include <EASTL/vector.h>
#include "target/game/simulator/core/nghresfile_enums.h"
#include "target/game/simulator/utility/stringbuffer.h"
#include "target/game/simulator/core/resfile.h"

class EFile;
namespace Memory
{
    struct HandleNode;
}
class MemoryCardCache;
class MemoryDevicePort_t;
class NghLayout;
class NghResFileSectionHeader;
class NghSection;
class StringBuffer;

enum SourceType
{
    SOURCE_CARD = 0,
    SOURCE_DISK = 1
};

class NghResFile : public iResFile
{
public:
    enum RegistryID
    {
        RegistryNullId = 0,
        UIDBRegistryID = 'UidR',
        UIxxRegistryID = 'Uixx'
    };
    enum SectionID
    {
        SectionNullId = 0,
        UIDBSection1ID = 'Uid1',
        UIDBSection2ID = 'Uid2',
        UIDBSection3ID = 'Uid3',
        UIDBSection4ID = 'Uid4',
        UIxxSection1ID = 'Uix1',
        UIxxSection2ID = 'Uix2',
        UIxxSection3ID = 'Uix3',
        UIxxSection4ID = 'Uix4'
    };
    enum SectionType
    {
        kSectionHost = 0,
        kSectionBoth = 1,
        kSectionThumb = 2,
        kSectionHouse = 3
    };

    enum NghResType
    {
        kNghResNGBH = 0,
        kNghResNBRS = 1,
        kNghResTATT = 2,
        kNghResFAMI = 3,

        kNghResCount
    };
    enum HouseResType
    {
        kHouseResSIMI = 0,
        kHouseResHOUS = 1,
        kHouseResArry = 2,
        kHouseResobjt = 3,
        kHouseResObjM = 4,
        kHouseResDUMP = 5,

        kHouseResCount
    };
    enum UserResType
    {
        kUserResUser = 0,
        kUserResthmb = 1,

        kUserResCount
    };

    static const int kRES_ENTRY_SIZE = 14;
    static const int s_nghIndex[];
    static const int s_houseIndex[];
    static const int s_userIndex[];
    static const char s_ValidationValue[];

public:
    struct NghResFileWriteInfo;
    struct RegistryNode;
    class SaveRecord;
    struct NghResFileWriteInfo
    {
        NghResFileWriteInfo()
        {
            pNext = NULL;
            handle = NULL;
            resIndex = 0;
        }

        ~NghResFileWriteInfo()
        {
            Memory::HFree(handle);
            handle = NULL;
            pNext = NULL;
        }

        NghResFile::NghResFileWriteInfo* pNext;
        Memory::HandleNode* handle;
        unsigned short resIndex;
    };
    class SaveRecord
    {
    public:
        SaveRecord()
        {
            size = 0;
            ptr = NULL;
        }

        unsigned int size;
        void* ptr;
    };
    struct RegistryNode
    {
        RegistryNode() : id(0), saveSection(NULL), loadSection(NULL), saveComplete(NULL) {}
        RegistryNode(unsigned int i,
                     void (*save)(NghResFile::SectionID, NghResFile::SaveRecord&),
                     void (*load)(NghResFile::SectionID, const NghResFile::SaveRecord&),
                     void (*complete)(NghResFile::SectionID, const NghResFile::SaveRecord&))
            : id(i)
            , saveSection(save)
            , loadSection((void (*)(NghResFile::SectionID, NghResFile::SaveRecord&))load)
            , saveComplete((void (*)(NghResFile::SectionID, NghResFile::SaveRecord&))complete)
        {
        }

        unsigned int id;
        void (*saveSection)(NghResFile::SectionID, NghResFile::SaveRecord&);
        void (*loadSection)(NghResFile::SectionID, NghResFile::SaveRecord&);
        void (*saveComplete)(NghResFile::SectionID, NghResFile::SaveRecord&);
    };

    virtual ~NghResFile();
    virtual int Create(const StringBuffer&);
    virtual int Delete(const StringBuffer&);
    virtual int Open(const StringBuffer&);
    virtual int CloseForReopen();
    virtual int Reopen();
    virtual int Close();
    virtual void Update();
    virtual bool Writable();
    virtual void GetFileName(StringBuffer& name);
    virtual bool ValidFile();
    virtual signed short CountTypes();
    virtual int GetIndType(short);
    virtual signed short Count(int type);
    virtual Memory::HandleNode* GetByID(int type, short id, void (*)(void*, int));
    virtual Memory::HandleNode* GetByName(int, const StringBuffer&, void (*)(void*, int));
    virtual Memory::HandleNode* GetByIndex(int type, short index, void (*)(void*, int));
    virtual void GetName(Memory::HandleNode*, StringBuffer&);
    virtual int GetResType(Memory::HandleNode*);
    virtual void GetID(Memory::HandleNode*, short* id);
    virtual void GetIndex(Memory::HandleNode*, short*);
    virtual void FindUniqueName(int, StringBuffer&);
    virtual signed short FindUniqueID(int);
    virtual void Detach(Memory::HandleNode*);
    virtual void Load(Memory::HandleNode*);
    virtual bool IsLittleEndian(Memory::HandleNode* res);
    virtual void SetID(Memory::HandleNode*, short);
    virtual void Add(Memory::HandleNode* theHandle, int rType, short rID, const StringBuffer&, bool);
    virtual void Write(Memory::HandleNode*);
    virtual void Remove(Memory::HandleNode*);
    virtual void SetInfo(Memory::HandleNode*, short, const StringBuffer&, char);
    unsigned int GetCurrentHouse() const { return m_uCurrentHouse + 1; }
    NghLayout* GetLayout() { return m_pLayout; }
    static unsigned int GetNumThumbnails() { return s_nNumThumbnails; }
    static unsigned int GetNumHouses() { return s_nNumHouses; }
    static unsigned int GetNumModifiableFamilies() { return s_nNumModifiableFamilies; }
    static unsigned int GetNumSimsPerFamily() { return s_nNumSimsPerFamily; }
    NghResFile();
    int GetNghIndex(int id);
    int GetHouseIndex(int id);
    int GetUserIndex(int id);
    unsigned int* GetTableResArray(void* pData);
    unsigned int* GetStartOffsetArray(void* pData, unsigned int numEntries);
    unsigned int* GetChunkLengthArray(void* pData, unsigned int numEntries);
    unsigned short* GetResIndexArray(void* pData, unsigned int numEntries);
    static void DeleteList(NghResFile::NghResFileWriteInfo* pList);
    static unsigned int CalculateDataSizeForList(NghResFile::NghResFileWriteInfo* pList, int& iNumEntries);
    void SetCurrentHouse(unsigned int house);
    void FlushHouseData(unsigned int house) const;
    void FlushCharacterData(bool flushThumbnails);
    void FlushNeighborData();
    void FlushAllData();
    void Init();
    void reset();
    NghResFile::NghResFileWriteInfo** FindListByResType(unsigned int type);
    void WriteList(char* pDest,
                   unsigned int uResType,
                   unsigned int*& pTableResArray,
                   unsigned int*& pStartOffsetArray,
                   unsigned int*& pChunkLengthArray,
                   unsigned short*& pResIndexArray,
                   unsigned int& uDataOffset,
                   unsigned int& uEntryOffset);
    bool IsSectionLoaded(unsigned int uSecType) const;
    void FlushSection(unsigned int uSecType);
    char* ReadSection(unsigned int uSectionOffset,
                      unsigned int uSectionSize,
                      bool& isFromMemoryCard,
                      EMC_OpStatus& errReturn);
    NghResFileSectionHeader* DecompressSection(NghResFileSectionHeader* pSecHeader, bool bIgnoreEndian);
    EMC_OpStatus ValidateSaveGame(const char* fileName, const MemoryDevicePort_t& port_, bool bValidate) const;
    static EMC_OpStatus IsSaveGameValid(const char* fileName, const MemoryDevicePort_t& port_, bool& bIsValid);
    EMC_OpStatus ReadHostSection(void* pSource, bool bIgnoreEndian);
    EMC_OpStatus ReadBothSection(void* pSource, bool bIgnoreEndian);
    void StoreThumbGUID(unsigned int index, unsigned int guid);
    unsigned int GetThumbGUID(unsigned int index) const;
    unsigned short GetResIDFromThumbGUID(unsigned int guid) const;
    unsigned short GetResIDFromThumbID(int id) const;
    EMC_OpStatus ReadThumbSection(void* pSource, bool bIgnoreEndian);
    EMC_OpStatus ReadThumbSubSection(void* pMemoryBlock, int nIndex, bool bIgnoreEndian);
    EMC_OpStatus WriteHostSection(void* pMemoryBlock);
    EMC_OpStatus WriteBothSection(void* pMemoryBlock);
    EMC_OpStatus WriteThumbSection(void* pMemoryBlock);
    EMC_OpStatus WriteThumbSubSection(void* pMemoryBlock,
                                      int nIndex,
                                      unsigned int& nDataSize,
                                      unsigned int& nCompressedSize);
    EMC_OpStatus LoadHouseContents(unsigned int uHouseNum, void* pSource, bool bIgnoreEndian);
    EMC_OpStatus SaveHouseContents(unsigned int uHouseNum, void* pMemoryBlock);
    void FlushHouseContents(unsigned int house) const;
    void FlushAllHouseContents();
    bool AreHouseContentsLoaded(unsigned int house) const;
    void SetLayout(NghLayout* pLayout);
    int SaveToFileInMemoryBlocks(const char* szFileName);
    int LoadFromFile(const char* fileName);
    EMC_OpStatus LoadAllHouseContents();
    EMC_OpStatus SaveToMemoryCardCache();
    unsigned int ReadNghVersion(EFile* pFile) const;
    EMC_OpStatus CopyDefaultNghToCache(const char* inFileName);
    EMC_OpStatus CopyDefaultNghToCache_Version11(EFile* pFile);
    EMC_OpStatus ConvertDefaultNghToVersion11(EFile* pFile);
    EMC_OpStatus LoadFromMemoryCardCache();
    EMC_OpStatus CopyHouse(int dstHouseNum, NghResFile& srcFile, int srcHouseNum);
    void GetDefaultNghPath(const char* fileName, StackString<kMaxPathLength>& outPath) const;
    MemoryCardCache* GetMemoryCardCache();
#if defined(EA_SYSTEM_BIG_ENDIAN)
    void SwapTwoByteNumber(unsigned short* pNumber);
    void SwapFourByteNumber(unsigned int* pNumber);
#endif
    bool HasSaveSection(NghResFile::RegistryID id);
    bool RegisterSection(NghResFile::RegistryID id,
                         void (*saveSection)(NghResFile::SectionID, NghResFile::SaveRecord&),
                         void (*loadSection)(NghResFile::SectionID, const NghResFile::SaveRecord&),
                         void (*saveComplete)(NghResFile::SectionID, const NghResFile::SaveRecord&));
    bool FindNodeInRegistry(NghResFile::RegistryID id, NghResFile::RegistryNode& node);
    void SectionSaveViaRegistry(NghResFile::RegistryID id,
                                NghResFile::SectionID section,
                                NghResFile::SaveRecord& saveRec);
    void SaveCompleteViaRegistry(NghResFile::RegistryID id,
                                 NghResFile::SectionID section,
                                 NghResFile::SaveRecord& saveRec);
    void SectionLoadViaRegistry(NghResFile::RegistryID id,
                                NghResFile::SectionID section,
                                NghResFile::SaveRecord& saveRec);
    void SetStoreChecksum(bool storeChecksum);
    static void ResetChecksums();

    SourceType m_nSourceType;
    StackString<kMaxPathLength> m_sSourceFilePath;

    static const char* s_saveFileName;
    static const char* s_configFileName;
    static NghSection s_nghSectionLayout11[];
    static NghSection s_nghSectionLayout10[];
    static unsigned int m_uBothSectionChecksum;
    static unsigned int m_uLastBothSectionChecksum;
    static unsigned int s_nNumThumbnails;
    static unsigned int s_nNumHouses;
    static unsigned int s_nNumModifiableFamilies;
    static unsigned int s_nNumSimsPerFamily;

private:
    eastl::vector<NghResFile::RegistryNode, eastl::allocator> m_registry;
    unsigned int m_uCurrentHouse;
    NghResFile::NghResFileWriteInfo** m_ppNghWriteInfo;
    NghResFile::NghResFileWriteInfo*** m_ppHouseWriteInfo;
    NghResFile::NghResFileWriteInfo** m_ppUserWriteInfo;
    NghResFile::NghResFileWriteInfo* m_pLastGetByIndexNode;
    MemoryCardCache* m_pMemoryCardCache;
    unsigned int* m_pThumbGUID;
    NghLayout* m_pLayout;
    bool m_bStoreChecksum;
    bool m_bConvertingFromV10ToV11;
};

class NghLayout
{
public:
    enum LayoutSection
    {
        kLayoutUnknown0 = 0,
        kLayoutValidation = 1,
        kLayoutHost = 2,
        kLayoutBoth = 3,
        kLayoutThumb = 4,
        kLayoutHouse = 5,
        kLayoutUnknown6 = 6,
        kLayoutUnknown7 = 7
    };

    static const int kVersion10 = 10;
    static const int kVersion11 = 11;

public:
    ~NghLayout() { m_section = NULL; }
    unsigned int GetVersion() const { return m_version; }
    const NghSection* GetSection(unsigned int i) const;
    unsigned int GetSubSectionSize(unsigned int i) const;
    unsigned int GetSectionOffset(unsigned int i) const;
    unsigned int GetSectionTotalSize(unsigned int i) const;
    unsigned int GetSectionCnt() const { return m_sectionCnt; }
    unsigned int GetSubSectionCnt() const { return m_subSectionCnt; }
    unsigned int GetSectionMaxSize() const { return m_sectionMaxSize; }
    unsigned int GetTotalSize() const { return m_size; }
    unsigned int GetNumHouses() const { return m_numHouses; }
    unsigned int GetNumThumbnails() const { return m_numThumbnails; }
    unsigned int GetNumModifiableFamilies() const { return m_numModifiableFamilies; }
    unsigned int GetNumSimsPerFamily() const { return m_numSimsPerFamily; }
    NghLayout(unsigned int version,
              NghSection* section,
              unsigned int numHouses,
              unsigned int numThumbnails,
              unsigned int numModifiableFamilies,
              unsigned int numSimsPerFamily);
    int GetSectionNumberForOffset(unsigned int offset) const;
    int GetSubSectionNumberForOffset(unsigned int offset) const;
    bool IsOffsetARegistrySubSection(unsigned int offset,
                                     NghResFile::RegistryID& registryId,
                                     NghResFile::SectionID& sectionId);

private:
    unsigned int m_version;
    NghSection* m_section;
    unsigned int m_sectionCnt;
    unsigned int m_subSectionCnt;
    unsigned int m_size;
    unsigned int m_sectionMaxSize;
    unsigned int m_numHouses;
    unsigned int m_numThumbnails;
    unsigned int m_numModifiableFamilies;
    unsigned int m_numSimsPerFamily;
};

class NghResFileSectionHeader
{
public:
    unsigned int GetSize() const { return m_uCompressedDataSize + m_uSize; }
    void EndianSwap();

    unsigned int m_uSectionType;
    unsigned int m_uSize;
    unsigned int m_uDataSize;
    unsigned int m_uCompressedDataSize;
    unsigned int m_uChecksum;
    unsigned int m_uVersion;
    unsigned int m_uNumEntries;
};

struct ThumbNailImageFormat
{
    static const int kImageSize = 32;
    static const int kNumImageWords = kImageSize * kImageSize / 4;
    static const int kNumPaletteEntries = 256;
    static const int kNumColors = 3;
    static const int kBitsPerColor = 8;
    static const int kColorMask = 0xFF;
#if defined(EA_SYSTEM_BIG_ENDIAN)
    static const int kFirstColorByte = 1;
    static const int kAlphaShift = 0;
#else
    static const int kFirstColorByte = 0;
    static const int kAlphaShift = 24;
#endif
#if defined(EA_PLATFORM_PS2)
    static const unsigned int kOpaqueAlpha = 0x80;
#else
    static const unsigned int kOpaqueAlpha = 0xFF;
#endif

    unsigned int header[3];
    unsigned int image[kNumImageWords];
    unsigned int paletteEntry[kNumPaletteEntries];
};

struct ThumbNailCompressedImageFormat
{
    unsigned int header[3];
    unsigned int image[ThumbNailImageFormat::kNumImageWords];
    unsigned char paletteEntry[ThumbNailImageFormat::kNumPaletteEntries][ThumbNailImageFormat::kNumColors];
    unsigned char alphaMap[ThumbNailImageFormat::kNumPaletteEntries / 8];
};

class NghSubSectionIterator
{
public:
    unsigned int GetCurrSubSectionSize();
    void Next();
    NghSubSectionIterator(NghLayout* p0)
    {
        m_pLayout = p0;
        m_currSection = 0;
        m_currSubSection = 0;
        m_currOffset = 0;
    }
    unsigned int GetCurrSection() const { return m_currSection; }
    unsigned int GetCurrSubSection() const { return m_currSubSection; }
    unsigned int GetCurrOffset() const { return m_currOffset; }

private:
    NghLayout* m_pLayout;
    unsigned int m_currSection;
    unsigned int m_currSubSection;
    unsigned int m_currOffset;
};

class ThumbnailCompresser
{
public:
    static const unsigned int kTHUMB_NO_COMPRESSION = 0;
    static const unsigned int kTHUMB_COMPRESSED = 2;

public:
    static int Encode(unsigned char* inBuffer, int inBufferLen, unsigned char* outBuffer, int);
    static int Decode(unsigned char* inBuffer, int inBufferLen, unsigned char* outBuffer, int);
};

class NghSection
{
public:
    unsigned int m_subSectionCnt;
    unsigned int m_subSectionSize;
    unsigned int m_sectionOffset;
    unsigned int m_sectionSize;
    NghResFile::RegistryID m_registeryId;
    NghResFile::SectionID m_firstSubSectionId;
};

inline NghLayout::NghLayout(unsigned int version,
                            NghSection* section,
                            unsigned int numHouses,
                            unsigned int numThumbnails,
                            unsigned int numModifiableFamilies,
                            unsigned int numSimsPerFamily)
    : m_version(version)
    , m_section(section)
    , m_sectionCnt(0)
    , m_subSectionCnt(0)
    , m_size(0)
    , m_sectionMaxSize(0)
    , m_numHouses(numHouses)
    , m_numThumbnails(numThumbnails)
    , m_numModifiableFamilies(numModifiableFamilies)
    , m_numSimsPerFamily(numSimsPerFamily)
{
    unsigned int sectionCnt = 0;
    unsigned int subSectionCnt = 0;
    unsigned int maxSize = 0;
    unsigned int size = 0;
    unsigned int ssCnt;
    NghSection* pSection = section;

    while ((ssCnt = pSection->m_subSectionCnt) != 0)
    {
        if (maxSize < pSection->m_subSectionSize)
        {
            maxSize = pSection->m_subSectionSize;
        }

        pSection->m_sectionOffset = size;
        subSectionCnt += ssCnt;
        sectionCnt++;

        pSection->m_sectionSize = pSection->m_subSectionSize * ssCnt;
        size += pSection->m_sectionSize;
        pSection++;
    }

    m_sectionMaxSize = maxSize;
    m_sectionCnt = sectionCnt;
    m_subSectionCnt = subSectionCnt;
    m_size = size;
}

inline const NghSection* NghLayout::GetSection(unsigned int i) const { return &m_section[i]; }

inline unsigned int NghLayout::GetSubSectionSize(unsigned int i) const { return m_section[i].m_subSectionSize; }
inline unsigned int NghLayout::GetSectionOffset(unsigned int i) const { return m_section[i].m_sectionOffset; }
inline unsigned int NghLayout::GetSectionTotalSize(unsigned int i) const { return m_section[i].m_sectionSize; }
inline unsigned int NghSubSectionIterator::GetCurrSubSectionSize()
{ return m_pLayout->GetSubSectionSize(m_currSection); }
inline void NghSubSectionIterator::Next()
{
    m_currOffset += GetCurrSubSectionSize();
    if (m_currSubSection < m_pLayout->GetSection(m_currSection)->m_subSectionCnt - 1)
    {
        m_currSubSection++;
    }
    else if (m_pLayout->GetSection(m_currSection)->m_subSectionCnt != 0)
    {
        m_currSubSection = 0;
        m_currSection++;
    }
}

extern NghLayout s_nghLayout11;
extern NghLayout s_nghLayout10;

#endif
