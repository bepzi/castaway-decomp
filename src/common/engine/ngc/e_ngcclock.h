#ifndef COMMON_ENGINE_NGC_E_NGCCLOCK_H
#define COMMON_ENGINE_NGC_E_NGCCLOCK_H

#include "common/engine/utility/e_clock.h"

class ENgcClockMan : public EClockMan
{
public:
    ENgcClockMan();
    virtual ~ENgcClockMan();
    virtual void Init();
    virtual void Update();
    virtual void Start(EClock* pData);
    virtual float GetSec(EClock* pData);
    virtual double GetSecDouble(EClock* pData);
};

extern ENgcClockMan _ngcClockMan;

#endif
