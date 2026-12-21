#ifndef COMMON_ENGINE_WII_E_WIIMEMORYCARD_H
#define COMMON_ENGINE_WII_E_WIIMEMORYCARD_H

#include "common/engine/utility/e_memorycard_enums.h"
#include "target/game/simulator/core/nghresfile_enums.h"
#include "common/engine/utility/e_memorycard.h"

class MemoryDevicePort_t;

extern EMemoryCard* _pMemoryCard;

class EWiiMemoryCard : public EMemoryCard
{
public:
    EWiiMemoryCard();
    bool IsNandIdle() const { return m_nandOperationCount == 0; }
    virtual ~EWiiMemoryCard();
    virtual EMC_OpStatus InitMemoryCard();
    virtual EMC_OpStatus UnInitMemoryCard();
    virtual EMC_OpStatus OpenForIO(const char*, const MemoryDevicePort_t& port);
    virtual EMC_OpStatus CloseForIO(const char*, const MemoryDevicePort_t& port);
    virtual EMC_OpStatus LoadDataChunkS(const char* pFileName,
                                        const MemoryDevicePort_t&,
                                        unsigned int size,
                                        unsigned int offset,
                                        void* pOutData);
    virtual EMC_OpStatus LoadDataS(const char* name, const MemoryDevicePort_t& port, unsigned int size, void* buf);
    virtual EMC_OpStatus SaveDataS(const char* name,
                                   const MemoryDevicePort_t& port,
                                   unsigned int size,
                                   const void* buf);
    virtual EMC_OpStatus SaveDataChunkS(const char* pFileName,
                                        const MemoryDevicePort_t&,
                                        unsigned int size,
                                        unsigned int offset,
                                        const void* pInData);
    virtual EMC_OpStatus DeleteDataS(const char* pFileName, const MemoryDevicePort_t&);
    virtual EMC_OpStatus CreateFileS(const char* pFileName, const MemoryDevicePort_t&, unsigned int size);
    virtual EMC_OpStatus FormatCardS(MemoryDevice_t);
    virtual EMC_OpStatus UnFormatCardS(MemoryDevice_t);
    virtual EMC_OpStatus IsSpaceAvailable(MemoryDevice_t, unsigned int size, bool& available);
    virtual EMC_OpStatus IsSpaceAvailable(MemoryDevice_t, EMC_SaveType, bool& available);
    virtual bool IsCardAvailable(MemoryDevice_t device);
    virtual EMC_OpStatus IsCardFormated(MemoryDevice_t device, bool& formatted);
    virtual void SetupSaveTypes(EMC_SaveType, unsigned int);
    virtual void SetGameCode(const char*);
    virtual EMC_OpStatus DoesFileExist(const char* pFileName, const MemoryDevicePort_t&, bool& bExists);
    virtual bool ValidatePort(const MemoryDevicePort_t& port_);
    virtual bool ValidateDevice(MemoryDevice_t device);
    virtual EMC_OpStatus GetSectorSize(unsigned int, unsigned int& size);
    EMC_OpStatus IsEnoughFiles(MemoryDevice_t, unsigned int numFiles, bool& available);
    void SetLanguage(int language);
    static void SetComments(const unsigned short* title, const unsigned short* comment2);

    friend struct NandOperationScope;

protected:
    int m_nandOperationCount;
    int m_language;
};

extern EWiiMemoryCard _wiiMemCard;

#endif
