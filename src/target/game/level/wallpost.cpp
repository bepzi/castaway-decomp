#include "target/game/level/wallpost.h"
#include "common/base/core/e_debug.h"
#include "target/game/simulator/core/mtobject.h"
#include "target/game/iobjectman.h"
#include "target/game/global.h"
#include "target/game/interactor/interactorvisualizer.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "target/game/eorhouse.h"
#include "common/base/core/e_bound3.h"
#include "target/game/assets/models.h"
#include "target/game/simulator/core/world.h"

void WallPostCollection::Initialize()
{
    if (m_Initialized)
    {
        return;
    }

    m_Initialized = true;
    m_WallPostResId[kPostFence][kPostMakeshift] = kModel_postmakeshiftfence;
    m_WallPostResId[kPostFence][kPostSurvival] = kModel_postsurvivalfence;
    m_WallPostResId[kPostFence][kPostDurable] = kModel_postdurablefence;
    m_WallPostResId[kPostFence][kPostStylish] = kModel_poststylishfence;
    m_WallPostResId[kPostWall][kPostMakeshift] = kModel_postmakeshiftwall;
    m_WallPostResId[kPostWall][kPostSurvival] = kModel_postsurvivalwall;
    m_WallPostResId[kPostWall][kPostDurable] = kModel_postdurablewall;
    m_WallPostResId[kPostWall][kPostStylish] = kModel_poststylishwall;
    m_WallPostResId[kPostRoof][kPostMakeshift] = kModel_postmakeshiftroof;
    m_WallPostResId[kPostRoof][kPostSurvival] = kModel_postsurvivalroof;
    m_WallPostResId[kPostRoof][kPostDurable] = kModel_postdurableroof;
    m_WallPostResId[kPostRoof][kPostStylish] = kModel_poststylishroof;

    if (!m_Data)
    {
        Allocate();
    }
}

void WallPostCollection::Deallocate()
{
    for (int i = 0; i < m_DataSize; i++)
    {
        if (m_Data[i])
        {
            m_Data[i]->SafeDelete();
            m_Data[i] = NULL;
        }
    }
}

void WallPostCollection::Update()
{
    for (int i = 0; i < m_DataSize; i++)
    {
        if (m_Data[i])
        {
            m_Data[i]->Update();
        }
    }
}

void WallPostCollection::SetPost(const EVec3& pos,
                                 WallPostCollection::PostHeight requestedHeight,
                                 WallPostCollection::PostStyle requestedStyle,
                                 cXObject* obj)
{
    unsigned char x = pos.x;
    unsigned char y = pos.y;
    WallPostInstance* pWpi = Get(x, y);
    if (!pWpi)
    {
        pWpi = new WallPostInstance(requestedHeight, requestedStyle, m_pLevel);
        Set(x, y, pWpi);
        pWpi->m_pObject = obj;
        pWpi->m_MidLotData.fScale.x = 1.0f;
        pWpi->m_MidLotData.fScale.y = 1.0f;
        pWpi->m_MidLotData.fScale.z = 1.0f;
        pWpi->m_MidLotData.fRotation = EVec3(0.0f);
        pWpi->m_MidLotData.fTransform = pos;
        pWpi->m_MidLotData.charID = 0;
    }
    else
    {
        if (requestedStyle < pWpi->GetStyle())
        {
            requestedStyle = pWpi->GetStyle();
        }
        if (requestedHeight < pWpi->GetHeight())
        {
            requestedHeight = pWpi->GetHeight();
        }

        if (requestedHeight == pWpi->GetHeight() && requestedStyle == pWpi->GetStyle())
        {
            pWpi->m_pObject = obj;
            return;
        }

        pWpi->SafeDelete();
        pWpi = new WallPostInstance(requestedHeight, requestedStyle, m_pLevel);
        Set(x, y, pWpi);
        pWpi->m_pObject = obj;
        pWpi->m_MidLotData.fScale.x = 1.0f;
        pWpi->m_MidLotData.fScale.y = 1.0f;
        pWpi->m_MidLotData.fScale.z = 1.0f;
        pWpi->m_MidLotData.fRotation = EVec3(0.0f);
        pWpi->m_MidLotData.fTransform = pos;
        pWpi->m_MidLotData.charID = 0;
    }

    pWpi->m_MidLotData.modelID = m_WallPostResId[requestedHeight][requestedStyle];
    pWpi->Init();
}

void WallPostCollection::FindRoofBounds(cXObject* obj, EBound3& bounds)
{
    E_ASSERT(obj->IsRoof());
    bounds.vMax.x = 0.0f;
    bounds.vMax.y = 0.0f;
    bounds.vMin.x = cFixedWorld::kMaxWorldSize;
    bounds.vMin.y = cFixedWorld::kMaxWorldSize;

    cXMTObject* pMTObj = obj->GetMTObject()->GetFirstMultiTileObject();
    while (pMTObj)
    {
        FTilePt ftilept = pMTObj->GetLocation();
        float fx = ftilept.x.ToFloat();
        float fy = ftilept.y.ToFloat();

        if (fx > bounds.vMax.y)
            bounds.vMax.y = fx;
        if (fx < bounds.vMin.y)
            bounds.vMin.y = fx;
        if (fy > bounds.vMax.x)
            bounds.vMax.x = fy;
        if (fy < bounds.vMin.x)
            bounds.vMin.x = fy;

        pMTObj = pMTObj->GetNextMultiTileObject();
    }

    bounds.vMin.x = (float)(int)(bounds.vMin.x - 0.5f);
    bounds.vMin.y = (float)(int)(bounds.vMin.y - 0.5f);
    bounds.vMax.x = (float)(int)(0.5f + bounds.vMax.x);
    bounds.vMax.y = (int)(0.5f + bounds.vMax.y);
    bounds.vMin.z = 0.0f;
    bounds.vMax.z = 0.0f;
}

void WallPostCollection::FindWallBounds(cXObject* obj, EBound3& bounds)
{
    bool isWall = false;
    if (obj->IsStructure() || obj->IsDoor() || obj->IsGate())
    {
        isWall = true;
    }
    if (!isWall)
    {
        E_ASSERT(obj->IsWindow());
    }

    signed short dir = obj->GetData(cXObject::kObjDataDirection);
    float posX = obj->GetLocation().y.ToFloat();
    float posY = obj->GetLocation().x.ToFloat();

    switch (dir)
    {
        case kTileDirectionNorth:
            bounds.vMin.x = (int)posX;
            bounds.vMin.y = (int)(posY - 0.5f);
            bounds.vMax.x = (int)posX;
            bounds.vMax.y = (int)(0.5f + posY);
            break;

        case kTileDirectionEast:
            bounds.vMin.x = (int)(posX - 0.5f);
            bounds.vMin.y = (int)(1.0f + posY);
            bounds.vMax.x = (int)(0.5f + posX);
            bounds.vMax.y = (int)(1.0f + posY);
            break;

        case kTileDirectionSouth:
            bounds.vMin.x = (int)(1.0f + posX);
            bounds.vMin.y = (int)(posY - 0.5f);
            bounds.vMax.x = (int)(1.0f + posX);
            bounds.vMax.y = (int)(0.5f + posY);
            break;

        case kTileDirectionWest:
            bounds.vMin.x = (int)(posX - 0.5f);
            bounds.vMin.y = (int)posY;
            bounds.vMax.x = (int)(0.5f + posX);
            bounds.vMax.y = (int)posY;
            break;

        case kTileDirectionNorthEast:
        case kTileDirectionSouthEast:
        case kTileDirectionSouthWest:
        case kTileDirectionNorthWest:
        default:
            break;
    }

    bounds.vMin.z = 0.0f;
    bounds.vMax.z = 0.0f;
}

void WallPostCollection::UpdateWallPosts(cXObject* pDeletedObject)
{
    Initialize();
    EIObjectMan* pObjMan = _globals._pCurHouse->m_pObjectMan;
    TNodeList<ISimInstance*> allObjects(true);
    pObjMan->GetObjects(allObjects);

    for (int i = 0; i < m_DataSize; i++)
    {
        if (m_Data[i])
        {
            m_Data[i]->m_pObject = NULL;
            m_Data[i]->SetStyle(kPostMakeshift);
        }
    }

    for (NLIteratorPtrType* i = allObjects.Head(); i; i = ENodeList::Next(i))
    {
        ISimInstance* instance = TNodeList<ISimInstance*>::GetData(i);
        cXObject* obj = instance->GetXOb();
        if (!obj->IsMultiTile() || !obj->IsInWorld() || obj == pDeletedObject || obj->IsBeingKilled())
        {
            continue;
        }

        PostStyle style = kPostMakeshift;
        switch (obj->GetStyle())
        {
            case kStyleMakeshift:
                break;
            case kStyleSurvival:
                style = kPostSurvival;
                break;
            case kStyleDurable:
                style = kPostDurable;
                break;
            case kStyleStylish:
                style = kPostStylish;
                break;
        }

        if (obj->IsRoof())
        {
            EBound3 bounds;
            FindRoofBounds(obj, bounds);

            EVec3 pos;
            pos.z = 0.0f;

            pos.x = bounds.vMin.x;
            pos.y = bounds.vMin.y;
            SetPost(pos, kPostRoof, style, obj);

            pos.x = bounds.vMin.x;
            pos.y = bounds.vMax.y;
            SetPost(pos, kPostRoof, style, obj);

            pos.x = bounds.vMax.x;
            pos.y = bounds.vMin.y;
            SetPost(pos, kPostRoof, style, obj);

            pos.x = bounds.vMax.x;
            pos.y = bounds.vMax.y;
            SetPost(pos, kPostRoof, style, obj);
        }
        else if (obj->IsStructure() || obj->IsWindow() || obj->IsDoor() || obj->IsGate())
        {
            PostHeight height = kPostWall;
            if (obj->GetHeight() == kObjHeightFence)
            {
                height = kPostFence;
            }

            EBound3 bounds;
            FindWallBounds(obj, bounds);
            SetPost(bounds.vMin, height, style, obj);
            SetPost(bounds.vMax, height, style, obj);
        }
    }

    for (int i = 0; i < m_DataSize; i++)
    {
        WallPostInstance* pWpi = m_Data[i];
        if (pWpi && pWpi->m_pObject == NULL)
        {
            pWpi->SafeDelete();
            m_Data[i] = NULL;
        }
    }
}

unsigned int WallPostInstance::VisibilityTest(E3DWindow& win)
{
    EBound3 bPos(m_bPos);
    int lotId = _globals._pCurHouse->GetLotNum();
    float k_z = InteractorModule::InteractorVisualizer::s_gridDrawOffset[lotId - 1];
    bPos.vMin.z += k_z;
    bPos.vMax.z += k_z;

    if (m_visMidFlags == E_VIS_CULLED)
    {
        return E_VIS_CULLED;
    }

    return win.Test(bPos);
}
