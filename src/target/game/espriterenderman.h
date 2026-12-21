#ifndef TARGET_GAME_ESPRITERENDERMAN_H
#define TARGET_GAME_ESPRITERENDERMAN_H

#include "common/base/core/e_nodelist.h"

class ERC;
class ESpriteRender;
class SpriteSlot;
class cXObject;

class ESpriteRenderMan
{
public:
    ESpriteRenderMan();
    ~ESpriteRenderMan();
    void Update();
    void RemoveMarkedSprites();
    void DrawIntoOrderTable();
    void DrawDirectly(ERC* prc);
    void SetSprite(SpriteSlot* pSprite);
    ESpriteRender* AddSprite(cXObject* pSprite);
    void MarkSprite(cXObject* pSprite);

protected:
    TNodeList<ESpriteRender*> m_sprites;
};

#endif
