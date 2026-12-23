#include "common/base/core/e_nodelist.h"

#include "target/game/espriterenderman.h"
#include "espriterender.h"
#include "target/game/simulator/core/slots.h"

ESpriteRenderMan::ESpriteRenderMan() {}

ESpriteRenderMan::~ESpriteRenderMan() { m_sprites.DeleteAll(); }

void ESpriteRenderMan::Update()
{
    for (NLIteratorPtrType* i = m_sprites.Head(); i != NULL; i = ENodeList::Next(i))
    {
        ESpriteRender* pSprite = TNodeList<ESpriteRender*>::GetData(i);
        pSprite->Update();
    }
    RemoveMarkedSprites();
}

void ESpriteRenderMan::RemoveMarkedSprites()
{
    NLIteratorPtrType* i = m_sprites.Head();
    while (i != NULL)
    {
        NLIteratorPtrType* next = ENodeList::Next(i);
        ESpriteRender* pSprite = TNodeList<ESpriteRender*>::GetData(i);
        if (pSprite->GetMarked())
        {
            m_sprites.Remove(i);
            delete pSprite;
        }
        else if (pSprite->GetMarkedAsNew())
        {
            pSprite->SetSprite();
        }

        i = next;
    }
}

void ESpriteRenderMan::DrawIntoOrderTable()
{
    for (NLIteratorPtrType* i = m_sprites.Head(); i != NULL; i = ENodeList::Next(i))
    {
        ESpriteRender* pSprite = TNodeList<ESpriteRender*>::GetData(i);
        pSprite->DrawIntoOrderTable();
    }
}

void ESpriteRenderMan::DrawDirectly(ERC* prc)
{
    for (NLIteratorPtrType* i = m_sprites.Head(); i != NULL; i = ENodeList::Next(i))
    {
        ESpriteRender* pSprite = TNodeList<ESpriteRender*>::GetData(i);
        pSprite->DrawDirectly(prc);
    }
}

void ESpriteRenderMan::SetSprite(SpriteSlot* pSprite)
{
    for (NLIteratorPtrType* i = m_sprites.Head(); i != NULL; i = ENodeList::Next(i))
    {
        ESpriteRender* pRender = TNodeList<ESpriteRender*>::GetData(i);
        if (pRender->m_pObj == pSprite->GetPPerson())
        {
            pRender->MarkAsNew();
            break;
        }
    }
}

ESpriteRender* ESpriteRenderMan::AddSprite(cXObject* pSprite)
{
    ESpriteRender* r = new ESpriteRender();
    r->m_pObj = pSprite;
    m_sprites.AddTail(r);
    return r;
}

void ESpriteRenderMan::MarkSprite(cXObject* pSprite)
{
    for (NLIteratorPtrType* i = m_sprites.Head(); i != NULL; i = ENodeList::Next(i))
    {
        ESpriteRender* pRender = TNodeList<ESpriteRender*>::GetData(i);
        if (pRender->m_pObj == pSprite)
        {
            pRender->Mark();
        }
    }
}
