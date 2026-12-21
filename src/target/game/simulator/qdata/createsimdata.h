#ifndef TARGET_GAME_SIMULATOR_QDATA_CREATESIMDATA_H
#define TARGET_GAME_SIMULATOR_QDATA_CREATESIMDATA_H

namespace Sim
{
    struct ClothingSetIndexInfo
    {
        static const unsigned char kFlagUndeletable = 1 << 0;

        ClothingSetIndexInfo()
        {
            m_nIconTextureID = 0;
            m_nClothingItemInstanceID = 0;
            m_nClothingSetIndex = 0;
            m_nFlags = 0;
        }

        unsigned int m_nIconTextureID;
        signed short m_nClothingItemInstanceID;
        unsigned char m_nClothingSetIndex;
        unsigned char m_nFlags;
    };
} // namespace Sim

#endif
