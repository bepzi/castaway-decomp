#ifndef COMMON_ENGINE_PS2_E_PS2CLOCK_H
#define COMMON_ENGINE_PS2_E_PS2CLOCK_H

#include "common/engine/utility/e_clock.h"

class EPs2ClockMan : public EClockMan
{
public:
    EPs2ClockMan();
    virtual ~EPs2ClockMan();
    virtual void Init();
    virtual void Update();
    virtual void Start(EClock* pData);
    virtual float GetSec(EClock* pData);
    virtual double GetSecDouble(EClock* pData);
};

extern EPs2ClockMan _ps2ClockMan;

#endif
