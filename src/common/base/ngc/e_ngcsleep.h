#ifndef COMMON_BASE_NGC_E_NGCSLEEP_H
#define COMMON_BASE_NGC_E_NGCSLEEP_H

#include <revolution/OS/OSAlarm.h>
#include <revolution/OS/OSContext.h>
#include "common/base/ngc/e_ngcsemaphore.h"

class ESleep
{
public:
    static void _tCallback(OSAlarm* alarm, OSContext*);
    ESleep();
    ~ESleep();
    void Sleep(unsigned int ms);

protected:
    ESemaphore m_semaphore;
    OSAlarm m_alarm;
};

#endif
