#ifndef TARGET_GAME_SIMSMEMCARDWRAP_H
#define TARGET_GAME_SIMSMEMCARDWRAP_H

#include "common/engine/utility/e_memorycard.h"
#include "target/game/simulator/core/nghresfile_enums.h"
#include "common/engine/utility/e_memorycard_enums.h"
#include "target/game/simulator/core/nghresfile_enums.h"

class MemoryDevicePort_t;
class OptionsRecon;

class SimsMemCardWrap
{
public:
    enum SpaceStatus
    {
        kSpaceStatusNoFiles = 1 << 0,
        kSpaceStatusNoSpace = 1 << 1
    };

public:
    static void Init();
    static EMC_OpStatus IsCardInSlot(MemoryDevice_t device_, bool& bResult);
    static EMC_OpStatus IsWrongDevice(MemoryDevice_t device_, bool& bResult);
    static EMC_OpStatus IsCardFormatted(MemoryDevice_t device_, bool& bResult);
    static EMC_OpStatus IsCardCorrupted(const MemoryDevicePort_t& port_, bool& bCorrupted);
    static EMC_OpStatus IsCardDamaged(const MemoryDevicePort_t& port_, bool& bResult);
    static EMC_OpStatus HasSavedGame(const MemoryDevicePort_t& port_, bool& bResult);
    static EMC_OpStatus HasInvalidGame(const MemoryDevicePort_t& port_, bool& bResult);
    static EMC_OpStatus HasSpaceForSave(MemoryDevice_t device_, bool& bResult, unsigned int* status);
    static EMC_OpStatus SaveConfigFile(const MemoryDevicePort_t& port_);
    static EMC_OpStatus FormatCard(MemoryDevice_t device_);
    static EMC_OpStatus DeleteFile(const MemoryDevicePort_t& port_);
    static unsigned int GetSpaceRequiredForSave();
    static EMC_OpStatus LoadGame(const MemoryDevicePort_t& port_);
    static EMC_OpStatus SaveGame(const MemoryDevicePort_t& port_, bool bForcePristine_);
    static EMC_OpStatus LoadHouse(int houseNum_);

    static const char* saveFileName;
};

#endif
