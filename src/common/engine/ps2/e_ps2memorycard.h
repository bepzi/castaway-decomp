#ifndef COMMON_ENGINE_PS2_E_PS2MEMORYCARD_H
#define COMMON_ENGINE_PS2_E_PS2MEMORYCARD_H

#include "common/engine/utility/e_memorycard.h"
#include <libmc.h>
#include <string.h>

class ERBinary;

class EPs2MemoryCard : public EMemoryCard
{
public:
    enum SpaceStatus
    {
        kSpaceStatusNoFolders = 1,
        kSpaceStatusNoFiles = 2,
        kSpaceStatusNoSpace = 3
    };

    enum IconType
    {
        kIconView = 0,
        kIconCopy = 1,
        kIconDelete = 2,
        kNumIconTypes
    };

    EPs2MemoryCard();
    virtual ~EPs2MemoryCard();
    virtual EMC_OpStatus InitMemoryCard();
    virtual EMC_OpStatus UnInitMemoryCard();
    virtual EMC_OpStatus OpenForIO(const char* pFileName, const MemoryDevicePort_t& port);
    virtual EMC_OpStatus CloseForIO(const char* pFileName, const MemoryDevicePort_t& port);
    virtual unsigned char GetFileRefCount(const char* pFileName, const MemoryDevicePort_t& port);
    virtual EMC_OpStatus LoadDataChunkS(const char* pFileName,
                                        const MemoryDevicePort_t& port,
                                        unsigned int size,
                                        unsigned int offset,
                                        void* pOutData);
    virtual EMC_OpStatus LoadDataS(const char* pFileName,
                                   const MemoryDevicePort_t& port,
                                   unsigned int size,
                                   void* pOutData);
    virtual EMC_OpStatus SaveDataS(const char* pFileName,
                                   const MemoryDevicePort_t& port,
                                   unsigned int size,
                                   const void* pInData);
    virtual EMC_OpStatus SaveDataChunkS(const char* pFileName,
                                        const MemoryDevicePort_t& port,
                                        unsigned int size,
                                        unsigned int offset,
                                        const void* pInData);
    virtual EMC_OpStatus DeleteDataS(const char* pFileName, const MemoryDevicePort_t& port);
    virtual EMC_OpStatus CreateFileS(const char* pFileName, const MemoryDevicePort_t& port, unsigned int size);
    virtual EMC_OpStatus FormatCardS(MemoryDevice_t device);
    virtual EMC_OpStatus UnFormatCardS(MemoryDevice_t device);
    virtual void SetMemCardCopyProtection(const MemoryDevicePort_t& port);
    virtual EMC_OpStatus IsSpaceAvailable(MemoryDevice_t device, unsigned int size, bool& available);
    virtual EMC_OpStatus IsSpaceAvailable(MemoryDevice_t device, EMC_SaveType saveType, bool& available);
    virtual EMC_OpStatus PollCards(bool);
    virtual bool IsPolledCardAvailable(const MemoryDevicePort_t& port);
    virtual bool IsCardAvailable(MemoryDevice_t device);
    virtual EMC_OpStatus IsCardFormated(MemoryDevice_t device, bool& formatted);
    virtual void SetupSaveTypes(EMC_SaveType saveType, unsigned int size);
    virtual void SetGameCode(const char* pGameCode);
    virtual EMC_OpStatus DoesFileExist(const char* pFileName, const MemoryDevicePort_t& port, bool& bExists);
    virtual bool ValidatePort(const MemoryDevicePort_t& port);
    virtual bool ValidateDevice(MemoryDevice_t device);
    EMC_OpStatus IsSpaceAvailable(MemoryDevice_t device, unsigned int size, bool& available, unsigned int& status);
    EMC_OpStatus SaveIcons(const MemoryDevicePort_t& port, EMC_SaveType saveType, const char* pFileName);
    void SetIconData(EMC_SaveType saveType, ERBinary* pIconSys, ERBinary* pView, ERBinary* pCopy, ERBinary* pDelete);
    EMC_OpStatus SetIconTitle(const MemoryDevicePort_t& port,
                              EMC_SaveType saveType,
                              const unsigned short* pTitle,
                              int lineBreakPos);

protected:
    enum CardState
    {
        kCardStateNone = 0,
        kCardStateReady = 1,
        kCardStateWrongType = 2
    };

    static const int kMaxPathLength = 128;
    static const int kMaxGameCodeLength = 15;
    static const int kNumSaveTypes = 3;
    static const int kMaxOpenFiles = 4;
    static const int kNumCardStates = 32;

    struct SaveTypeInfo
    {
        EMC_SaveType m_type;
        unsigned int m_size;
        unsigned int m_sizeKB;
        unsigned int m_iconIds[kNumIconTypes];
        unsigned int m_iconSizes[kNumIconTypes];
        sceMcIconSys m_iconSys;
    };

    struct OpenFile
    {
        char m_path[kMaxPathLength];
        MemoryDevicePort_t m_port;
        int m_refCount;
        int m_handle;
    };

    unsigned int BytesToKB(unsigned int size);
    static EMC_OpStatus ResultToStatus(int result);
    void GetFilePath(char* pPath, const char* pFileName, const MemoryDevicePort_t& port);
    void GetSaveDirectory(char* pPath, const MemoryDevicePort_t& port);
    void GetMainFilePath(char* pPath, const MemoryDevicePort_t& port);
    OpenFile* FindOpenFile(const char* pFileName, const MemoryDevicePort_t& port);
    EMC_SaveType FindSaveType(unsigned int size);
    EMC_OpStatus CreateSaveDirectory(EMC_SaveType saveType, const MemoryDevicePort_t& port, const char* pFileName);
    EMC_OpStatus SaveMainFile(EMC_SaveType saveType, const MemoryDevicePort_t& port, const char* pFileName);
    EMC_OpStatus SaveIconSys(EMC_SaveType saveType, const MemoryDevicePort_t& port);
    EMC_OpStatus SaveIcon(EMC_SaveType saveType, const MemoryDevicePort_t& port, unsigned int icon);
    EMC_OpStatus SaveIconFiles(EMC_SaveType saveType, const MemoryDevicePort_t& port);
    EMC_OpStatus GetCardStatus(MemoryDevice_t device);
    EMC_OpStatus GetPortStatus(const MemoryDevicePort_t& port);
    bool DoesSaveDirectoryExist(const MemoryDevicePort_t& port, EMC_SaveType saveType, const char* pFileName);
    static int GetNumSaveFolders(const char* pPath);
    unsigned int GetRequiredSize(EMC_SaveType saveType, bool bWithIcons);
    unsigned int GetIconsSize(EMC_SaveType saveType, unsigned int& numFiles);
    void WaitForCard();

    bool m_initialized;
    char m_directoryName[kMaxGameCodeLength + 1];
    SaveTypeInfo m_saveTypes[kNumSaveTypes];
    int m_unknown3024;
    int m_unknown3028;
    int m_unknown3032;
    int m_unknown3036;
    int m_unknown3040;
    OpenFile m_openFiles[kMaxOpenFiles];
    int m_cardStates[kNumCardStates];
};

extern EPs2MemoryCard _ps2MemCard;

#endif
