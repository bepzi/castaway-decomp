#include "target/game/iobjectman.h"
#include "common/base/core/e_debug.h"
#include "target/game/isiminstance.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/qdata/objdefinition.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "common/engine/resource/e_rmodel.h"
#include <EASTL/map.h>
#include "target/game/ui/targets/kfttarget.h"
#include "iobject.h"
#include "target/game/level/e_iportalpointlight.h"
#include "target/game/level/e_istaticmodel.h"
#include "target/game/level/e_rlevel.h"
#include "common/engine/manager/e_resourceman.h"
#include "target/game/simulator/core/ctilept.h"

EIObjectMan::EIObjectMan(EHouse* pHouse) { m_pHouse = pHouse; }

void EIObjectMan::Init() {}

EIObjectMan::~EIObjectMan() {}

bool EIObjectMan::HasObject(unsigned int handle) const
{
    ISimInstance* pInst;
    return m_objects.Find(handle, &pInst) != NULL;
}

void EIObjectMan::TurnOffAllHighlights(unsigned int flag)
{
    unsigned int flags = 0;
    switch (flag)
    {
        case 0:
            flags = kCursFlagHighlightPlayer1 | kCursFlagPlacementError;
            break;
        case 1:
            flags = kCursFlagHighlightPlayer2 | kCursFlagUnknown5;
            break;
    }

    for (RBIteratorPtrType* i = m_objects.Head(); i != NULL; i = ERedBlackTree::Next(i))
    {
        ISimInstance* pData = m_objects.GetValue(i);
        pData->m_cursFlags &= ~flags;
    }
}

void EIObjectMan::GetObjectsWithCursorHighlight(unsigned int flag, TNodeList<ISimInstance*>& vList)
{
    TileList paintingTileList;
    ObjectModule* pModule = GetObjectModule();
    for (cXObject* pObject = pModule->GetFirst(); pObject; pObject = pObject->GetNext())
    {
        signed short wflags = pObject->GetData(cXObject::kObjDataWallPlacementFlags);
        if (wflags != 0 && !pObject->IsStructure())
        {
            FTilePt fTilePt(pObject->GetLocation());
            paintingTileList.push_back(fTilePt);
        }
    }

    for (RBIteratorPtrType* i = m_objects.Head(); i; i = ERedBlackTree::Next(i))
    {
        ISimInstance* pData = m_objects.GetValue(i);
        cXObject* pObj = pData->GetXOb();
        if (!(pData->m_cursFlags & flag))
        {
            continue;
        }

        bool restricted = false;
        if (pObj->IsStructure())
        {
            cXMTObject* pMTObj = pObj->GetMTObject();
            if (pMTObj)
            {
                for (cXMTObject* pMTObject = pMTObj->GetFirstMultiTileObject(); pMTObject;
                     pMTObject = pMTObject->GetNextMultiTileObject())
                {
                    FTilePt fTilePt(pMTObject->GetLocation());
                    const FTilePt* it = eastl::find(paintingTileList.begin(), paintingTileList.end(), fTilePt);
                    if (it != paintingTileList.end())
                    {
                        restricted = true;
                    }
                }
            }
        }

        if (!restricted)
        {
            vList.AddTail(pData);
        }
    }
}

void EIObjectMan::GetObjects(TNodeList<ISimInstance*>& vList)
{
    for (RBIteratorPtrType* i = m_objects.Head(); i; i = ERedBlackTree::Next(i))
    {
        ISimInstance* pData = m_objects.GetValue(i);
        vList.AddTail(pData);
    }
}

void EIObjectMan::FreeSimsObjectInstance(ISimInstance* pInst)
{
    m_objects.Remove(GetHandle(pInst));
    delete pInst;
}

void EIObjectMan::AttachObject(ISimInstance* pModel)
{
    unsigned int handel = m_handleGen.GetNewHandle();
    m_objects.Insert(handel, pModel, false);
}

ISimInstance* EIObjectMan::AddObject(cXObject* pXObject, ERLevel* pLevel)
{
    ISimInstance* pModel = AllocSimsObjectInstance(pXObject);
    if (pModel)
    {
        unsigned int handle = m_handleGen.GetNewHandle();
        RBIteratorPtrType* rbi = m_objects.Insert(handle, pModel, false);
        if (rbi == NULL)
        {
            delete pModel;
            return NULL;
        }

        if (pLevel)
        {
            if (!pModel->IsSkydome())
            {
                pLevel->InsertInstance(pModel, NULL);
            }
            else
            {
                pLevel->InsertSkydomeInstance(pModel);
            }

            pModel->InsertSubModelsInHouse(pLevel);

            if (!pModel->GetXOb()->IsVehicle())
            {
                pModel->RegisterThisSideFn((unsigned int)pXObject, ThisSide);
                pModel->RegisterOtherSideFn((unsigned int)pModel, OtherSide);
            }

            pModel->RegisterHiddenFn((unsigned int)pXObject, Hidden);

            if (pModel->GetXOb()->IsWindow())
            {
                if (pModel->GetPortalType() == ePortalNone)
                {
                    pModel->SetPortalType(ePortalStandardWindow);
                }

                pModel->m_pPortalLight[0] = new EIPortalPointLight;
                pModel->m_pPortalLight[0]->SetPortal(pModel, false);
                pLevel->InsertLight(pModel->m_pPortalLight[0]);

                pModel->m_pPortalLight[1] = new EIPortalPointLight;
                pModel->m_pPortalLight[1]->SetPortal(pModel, true);
                pLevel->InsertLight(pModel->m_pPortalLight[1]);
            }
        }
    }

    return pModel;
}

void EIObjectMan::RemoveObjectsFromHouse(ERLevel* pLevel)
{
    for (RBIteratorPtrType* i = m_objects.Head(); i; i = ERedBlackTree::Next(i))
    {
        ISimInstance* pIModel = m_objects.GetValue(i);
        pLevel->RemoveInstance(pIModel);
        pIModel->RemoveSubModelsFromHouse(pLevel);
    }
    m_objects.SafeDeleteAll();
}

ISimInstance* EIObjectMan::AllocSimsObjectInstance(cXObject* pXOb)
{
    ObjDefinition* pDef = pXOb->GetDef();
    if (pDef->guid == kGUID_destination_gohereandshow)
    {
        return NULL;
    }

    CTilePt tile = pXOb->GetCTilePt();
    if (pDef == NULL) // POTENTIAL RETAIL BUG: pDef already used above
    {
        return NULL;
    }

    int numStates = pDef->pResData ? pDef->pResData->objectStates.size() : 0;
    if (numStates < 1)
    {
        return NULL;
    }

    const VECTOR<ObjAnimDef>& vStates = pDef->pResData->objectStates;
    if (vStates[0].modelID == 0)
    {
        return NULL;
    }

    unsigned int eormodelId = vStates[0].modelID;
    ISimsObjectModel* pRetVal;
    if (pDef->IsSingleTile())
    {
        if (pDef->pResData->bIsWallObj == true)
        {
            pRetVal = new ISimsWallObjectModel;
        }
        else if (pDef->pResData->bIsCounter == true)
        {
            pRetVal = new ISimsCounterTopObject;
        }
        else if (EResourceManager::CalcId("boxwood_hedge", true) == eormodelId)
        {
            pRetVal = new IShrubObject;
        }
        else
        {
            pRetVal = new ISimsObjectModel;
        }
    }
    else
    {
        E_ASSERT(pXOb->IsMultiTile());
        if (pDef->pResData->bIsWallObj == true)
        {
            pRetVal = new ISimsWallObjectModel;
        }
        else if (pDef->pResData->bIsCounter == true)
        {
            pRetVal = new ISimsCounterTopObject;
        }
        else
        {
            pRetVal = new ISimsMultiTileObjectModel;
        }
    }

    pRetVal->Create(pXOb, m_pHouse);
    if (!(pXOb->GetDef()->miscFlags & kObjDefMiscFlagZeroExtentOverrideMask))
    {
        pRetVal->CreateShadow();
    }

    return pRetVal;
}

bool EIObjectMan::IsEmpty() const { return m_objects.Head() == NULL; }

void EIObjectMan::PostLoad() { ReOrientHouse(false); }

bool APlacementObject(unsigned int guid)
{
    for (int q = 0; q < KFTTarget::kNumHuts; q++)
    {
        if (KFTTarget::HutDataTable[q].placementObjectGuid == (int)guid)
        {
            return true;
        }
    }
    return false;
}

static const int kMaxSkippedObjects = 15;
static const float kNodesPerObjectCost = 6.75f;

struct model_dat
{
    int size;
    int count;
    float cost;
};

void EIObjectMan::CountObjects(float& uniqueObjects,
                               float& totalObjects,
                               float& totalObjectsNodes,
                               float& totalStructureObjects,
                               float& modelRam)
{
    uniqueObjects = 0.0f;
    totalObjects = 0.0f;
    totalObjectsNodes = 0.0f;
    int skipCount = 0;
    modelRam = 0.0f;
    totalStructureObjects = 0.0f;

    eastl::map<ERModel*, model_dat> modelMap;
    for (RBIteratorPtrType* i = m_objects.Head(); i; i = ERedBlackTree::Next(i))
    {
        ISimInstance* pInst = m_objects.GetValue(i);
        if (pInst->GetIsPerson() || pInst->GetXOb()->IsBeingKilled())
        {
            continue;
        }

        if (skipCount < kMaxSkippedObjects && pInst->GetXOb() && pInst->GetXOb()->GetDef() &&
            (pInst->GetXOb()->GetDef()->miscFlags & kObjDefMiscFlagSkipInObjectCount))
        {
            skipCount++;
            continue;
        }

        ObjSelector* sel = pInst->GetSelector();
        if (!sel || sel->GetGUID() == kGUID_cursor_tile || APlacementObject(sel->GetGUID()))
        {
            continue;
        }

        float cost = 1.0f;
        EAnimController* ac = pInst->GetAnimController();
        if (ac)
        {
            cost += ac->GetNodeCount() / kNodesPerObjectCost;
        }

        ERModel* model = pInst->GetModel();
        if (model)
        {
            modelMap[model].size = model->GetResSize();
            modelMap[model].count++;
            modelMap[model].cost = cost;
        }

        if (pInst->GetXOb()->IsStructure() || pInst->GetXOb()->IsPortal())
        {
            totalStructureObjects += 1.0f;
        }
        totalObjects += 1.0f;
        totalObjectsNodes += cost;
    }

    uniqueObjects = modelMap.size();
    eastl::map<ERModel*, model_dat>::iterator it;
    for (it = modelMap.begin(); it != modelMap.end(); ++it)
    {
        model_dat mdat = it->second;
        modelRam += mdat.size;
    }
}

void EIObjectMan::ReOrientHouse(bool)
{
    for (RBIteratorPtrType* it = m_objects.Head(); it != NULL; it = ERedBlackTree::Next(it))
    {
        ISimInstance* pInst = m_objects.GetValue(it);
        if (!pInst->GetIsPerson())
        {
            pInst->SetObjOrient();
        }
    }
}

unsigned int EIObjectMan::GetHandle(const cXObject* pXOb)
{
    if (!pXOb)
    {
        return -1;
    }

    for (RBIteratorPtrType* it = m_objects.Head(); it != NULL; it = ERedBlackTree::Next(it))
    {
        ISimInstance* pInst = m_objects.GetValue(it);
        if (pInst->GetXOb() == pXOb)
        {
            return m_objects.GetKey(it);
        }
    }

    return -1;
}

ISimInstance* EIObjectMan::GetObject(unsigned int handle) const
{
    ISimInstance* pInst;
    if (!m_objects.Find(handle, &pInst))
    {
        return NULL;
    }

    return pInst;
}
