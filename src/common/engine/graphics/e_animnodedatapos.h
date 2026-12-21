#ifndef COMMON_ENGINE_GRAPHICS_E_ANIMNODEDATAPOS_H
#define COMMON_ENGINE_GRAPHICS_E_ANIMNODEDATAPOS_H

#include <new>
#include "common/base/core/e_typeinfo.h"

#include "common/base/core/e_storable.h"

class ETypeInfo;

class EAnimNodeDataPos : public EStorable
{
public:
    E_DECLARE_TYPE(EAnimNodeDataPos, EStorable);
    EAnimNodeDataPos() : cameraFOV(0) {}

    int rot;
    int scale;
    int trans;
    int visibility;
    int lightColor;
    int lightIntensity;
    int lightAttenuationStart;
    int cameraFOV;
};

#endif
