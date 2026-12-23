#ifndef COMMON_ENGINE_UTILITY_E_MEMORYCARD_H
#define COMMON_ENGINE_UTILITY_E_MEMORYCARD_H

#include "common/engine/utility/e_memorycard_enums.h"
#include "target/game/simulator/core/nghresfile_enums.h"
#include "common/base/core/e_checksum.h"

class MemoryDevicePort_t;

enum MemorySaveNum_t
{
    SAVENUM_1 = 0,
    SAVENUM_2 = 1,
    SAVENUM_3 = 2,
    SAVENUM_4 = 3,
    SAVENUM_5 = 4,
    SAVENUM_6 = 5,
    SAVENUM_7 = 6,
    SAVENUM_8 = 7,
    SAVENUM_MAX = 8,
    SAVENUM_PENDING = 255,
    SAVENUM_EXCLUSIVE = 333
};

class NghResFileSectionHeader;
class EMemoryCard
{
public:
    template <class T>
    static EMC_OpStatus VerifyChecksum(T* pOutData, unsigned int size);
    template <class T>
    static void SetChecksum(T* pInData, unsigned int size);
    virtual ~EMemoryCard() {}
    virtual EMC_OpStatus InitMemoryCard() = 0;
    virtual EMC_OpStatus UnInitMemoryCard() = 0;
    virtual EMC_OpStatus OpenForIO(const char*, const MemoryDevicePort_t&) { return EMC_SUCCESS; }
    virtual EMC_OpStatus CloseForIO(const char*, const MemoryDevicePort_t&) { return EMC_SUCCESS; }
    virtual unsigned char GetFileRefCount(const char*, const MemoryDevicePort_t&) { return 0; }
    virtual EMC_OpStatus LoadDataChunkS(const char*, const MemoryDevicePort_t&, unsigned int, unsigned int, void*)
    { return EMC_SUCCESS; }
    virtual EMC_OpStatus LoadDataS(const char*, const MemoryDevicePort_t&, unsigned int, void*) = 0;
    virtual EMC_OpStatus SaveDataS(const char*, const MemoryDevicePort_t&, unsigned int, const void*) = 0;
    virtual EMC_OpStatus SaveDataChunkS(const char*, const MemoryDevicePort_t&, unsigned int, unsigned int, const void*)
    { return EMC_SUCCESS; }
    virtual EMC_OpStatus DeleteDataS(const char*, const MemoryDevicePort_t&) = 0;
    virtual EMC_OpStatus CreateFileS(const char*, const MemoryDevicePort_t&, unsigned int) { return EMC_SUCCESS; }
    virtual EMC_OpStatus FormatCardS(MemoryDevice_t) = 0;
    virtual EMC_OpStatus UnFormatCardS(MemoryDevice_t) = 0;
    virtual void SetMemCardCopyProtection(const MemoryDevicePort_t&) {}
    virtual EMC_OpStatus IsSpaceAvailable(MemoryDevice_t, unsigned int, bool&) = 0;
    virtual EMC_OpStatus IsSpaceAvailable(MemoryDevice_t, EMC_SaveType, bool&) = 0;
    virtual EMC_OpStatus PollCards(bool) { return EMC_SUCCESS; }
    virtual bool IsPolledCardAvailable(const MemoryDevicePort_t&) { return true; }
    virtual bool IsCardAvailable(MemoryDevice_t) = 0;
    virtual bool IsWrongDevice(MemoryDevice_t) { return false; }
    virtual EMC_OpStatus IsCardFormated(MemoryDevice_t, bool&) = 0;
    virtual void SetupSaveTypes(EMC_SaveType, unsigned int) = 0;
    virtual void SetGameCode(const char*) = 0;
    virtual EMC_OpStatus DoesFileExist(const char*, const MemoryDevicePort_t&, bool&) = 0;
    virtual bool ValidatePort(const MemoryDevicePort_t& port_) = 0;
    virtual bool ValidateDevice(MemoryDevice_t) = 0;
};

class MemoryDevicePort_t
{
public:
    MemoryDevicePort_t() { Reset(); }
    MemoryDevicePort_t(MemoryDevice_t p0, MemorySaveNum_t p1)
    {
        device = p0;
        savenum = p1;
    }
    void Reset()
    {
        device = DEVICE_PENDING;
        savenum = SAVENUM_PENDING;
    }
    bool IsHDD() const { return device == DEVICE_HDD; }
    bool operator==(const MemoryDevicePort_t& port) const { return device == port.device && savenum == port.savenum; }

    MemoryDevice_t device;
    MemorySaveNum_t savenum;
};

template <class T>
inline EMC_OpStatus EMemoryCard::VerifyChecksum(T* pOutData, unsigned int size)
{
    unsigned int uChecksum = pOutData->m_uChecksum;
    pOutData->m_uChecksum = 0;
    unsigned int uNewCheck = EChecksum::Compute(pOutData, size);
    pOutData->m_uChecksum = uChecksum;
    return uChecksum == uNewCheck ? EMC_SUCCESS : EMC_DATACORRUPTED;
}
template <class T>
inline void EMemoryCard::SetChecksum(T* pInData, unsigned int size)
{
    pInData->m_uChecksum = 0;
    pInData->m_uChecksum = EChecksum::Compute(pInData, size);
}

extern EMemoryCard* _pMemoryCard;

#endif
