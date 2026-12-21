#ifndef TARGET_GAME_SIMULATOR_CORE_SPRITEIDTORESIDNODE_H
#define TARGET_GAME_SIMULATOR_CORE_SPRITEIDTORESIDNODE_H

struct SpriteProperties;

struct SpriteIdToResIdNode
{
    unsigned int resID;
    unsigned int shaderID;
    SpriteProperties* m_pProps;
};

#endif
