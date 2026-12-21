#ifndef COMMON_ENGINE_NGC_E_NGCDL_H
#define COMMON_ENGINE_NGC_E_NGCDL_H

#include "common/engine/graphics/e_dl.h"

class ENgcDL : public EDL
{
public:
    ENgcDL() : EDL(0x400) {}
    virtual ~ENgcDL() {}
};

#endif
