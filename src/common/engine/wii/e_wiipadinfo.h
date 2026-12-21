#ifndef COMMON_ENGINE_WII_E_WIIPADINFO_H
#define COMMON_ENGINE_WII_E_WIIPADINFO_H

enum _PADDataType
{
    PAD_DATA_TYPE_UNKNOWN0 = 0,
    PAD_DATA_TYPE_UNKNOWN1 = 1,
    PAD_DATA_TYPE_CORE = 2,
    PAD_DATA_TYPE_NUNCHUK = 3,
    PAD_DATA_TYPE_UNKNOWN4 = 4
};

enum _PADWiiBatteryStatus
{
    PAD_BATTERY_LEVEL_CRITICAL = 0,
    PAD_BATTERY_LEVEL_LOW = 1,
    PAD_BATTERY_LEVEL_MEDIUM = 2,
    PAD_BATTERY_LEVEL_HIGH = 3,

    PAD_BATTERY_LEVEL_MAX
};

struct _WiiPadInfo
{
    unsigned char dpd;
    unsigned char speaker;
    unsigned char attach;
    unsigned char lowBat;
    unsigned char nearempty;
    _PADWiiBatteryStatus battery;
    unsigned char led;
    unsigned short reserved;
};

#endif
