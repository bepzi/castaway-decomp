#include <revolution/OS/OSAlarm.h>
#include <revolution/OS/OSContext.h>
#include "common/base/ngc/e_ngcsemaphore.h"
#include "common/base/ngc/e_ngcsleep.h"

void ESleep::_tCallback(OSAlarm* alarm, OSContext*)
{
    ESleep* const _this = (ESleep*)alarm->tag;
    if (_this->m_semaphore.m_osSemaphore.count < _this->m_semaphore.m_maxCount)
    {
        OSSignalSemaphore(&_this->m_semaphore.m_osSemaphore);
    }
}

ESleep::ESleep()
{
    m_semaphore.Create(1, 0);
    OSCreateAlarm(&m_alarm);
    OSSetAlarmTag(&m_alarm, (u32)this);
}

ESleep::~ESleep() {}

void ESleep::Sleep(unsigned int ms)
{
    OSSetAlarm(&m_alarm, OS_MSEC_TO_TICKS(ms), _tCallback);
    m_semaphore.Acquire(ESyncObject::kWaitForever);
}
