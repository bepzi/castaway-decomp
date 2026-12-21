#ifndef COMMON_ENGINE_GRAPHICS_E_MORPHWEIGHTCHANNELNODEDATAPOS_H
#define COMMON_ENGINE_GRAPHICS_E_MORPHWEIGHTCHANNELNODEDATAPOS_H

#include <new>
#include "common/base/core/e_typeinfo.h"

#include "common/base/core/e_storable.h"

class ETypeInfo;

class EMorphWeightChannelNodeDataPos : public EStorable
{
public:
    E_DECLARE_TYPE(EMorphWeightChannelNodeDataPos, EStorable);
    EMorphWeightChannelNodeDataPos() : m_morphWeightChannelPos(0) {}

    int m_morphWeightChannelPos;
};

#endif
