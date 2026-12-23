#include "target/game/simulator/core/objectitem.h"
#include "relmatrix.h"
#include "object.h"
#include "objselector.h"
#include "objectfolder.h"
#include "objectmodule.h"
#include "globs.h"
#include "inventory.h"
#include "recon.h"

ObjectItem::ObjectItem() : mGuid(0), mStatusText(-1), mCurrentValue(0), mRepairState(0), mDirtyLevel(0) {}

ObjectItem::ObjectItem(cXObject* obj)
    : mGuid(obj->GetDef()->guid)
    , mStatusText(-1)
    , mCurrentValue(obj->GetData(cXObject::kObjDataCurrentValue))
    , mRepairState(obj->GetData(cXObject::kObjDataRepairState))
    , mDirtyLevel(obj->GetData(cXObject::kObjDataDirtyLevel))
{
}

ObjectItem::ObjectItem(unsigned int guid)
    : mGuid(guid), mStatusText(-1), mCurrentValue(0), mRepairState(0), mDirtyLevel(0)
{
    if (GetObjectFolder() && GetObjectFolder()->GetSelectorByGUID(guid) &&
        GetObjectFolder()->GetSelectorByGUID(guid)->GetDefinition())
    {
        mCurrentValue = GetObjectFolder()->GetSelectorByGUID(guid)->GetDefinition()->price;
    }
}

cXObject* ObjectItem::MakeObject(Family* fam, short index)
{
    ObjSelector* selector = GetObjectFolder()->GetSelectorByGUID(GetGuid());
    short newObjectID = GetObjectModule()->MakeNewOutOfWorldObject(selector, NULL);
    cXObject* retObj = GetObjectModule()->GetObjectFromID(newObjectID);

    retObj->SetData(cXObject::kObjDataCurrentValue, mCurrentValue);
    retObj->SetData(cXObject::kObjDataRepairState, mRepairState);
    retObj->SetData(cXObject::kObjDataDirtyLevel, mDirtyLevel);
    retObj->SetWasPlacedByPlayer(true);

    LoadItemInfo(retObj, fam, index);
    return retObj;
}

void ObjectItem::LoadItemInfo(cXObject* obj, Family* fam, short index)
{
    obj->SetData(cXObject::kObjDataCurrentValue, mCurrentValue);
    obj->SetData(cXObject::kObjDataRepairState, mRepairState);
    obj->SetData(cXObject::kObjDataDirtyLevel, mDirtyLevel);
    obj->SetWasPlacedByPlayer(true);
    InventoryItems::RunOnRemoveTree(fam, obj, index);
}

void ObjectItem::DoStream(ReconBuffer* rb, int version)
{
    short length;
    short temp;
    bool dummy;

    rb->Recon32(&mGuid, 1);
    rb->Recon8(&mStatusText, 1);

    length = mAttrs.size();
    rb->Recon16(&length, 1);
    for (int i = 0; i < length; i++)
    {
        if (rb->IsReading())
        {
            rb->Recon16(&temp, 1);
            mAttrs.push_back(temp);
        }
        else
        {
            rb->Recon16(&mAttrs[i], 1);
        }
    }

    if (version >= 109)
    {
        rb->Recon16(&mCurrentValue, 1);
        rb->Recon16(&mRepairState, 1);
    }

    if (version < 113)
    {
        rb->ReconBool(&dummy);
        mDirtyLevel = 0;
    }
    else
    {
        rb->Recon16(&mDirtyLevel, 1);
    }
}

OwnableItem::OwnableItem(cXObject* obj) : ObjectItem(obj) { SetupOwnershipInfo(obj); }

OwnableItem::OwnableItem(unsigned int guid) : ObjectItem(guid) {}

void OwnableItem::SetupOwnershipInfo(cXObject* obj)
{
    mOwners.clear();
    RelMatrix* relations = &obj->GetRelMatrix();
    for (int i = 0; i < relations->CountKeys(); i++)
    {
        OwnerInfo oi;
        oi.mId = relations->GetNthKey(i);
        oi.mPoints = relations->GetValue(oi.mId, kPetOwnershipMatrixIndex);
        if (oi.mPoints > 0)
        {
            AddOwner(oi);
        }
    }
}

void OwnableItem::AddOwner(OwnableItem::OwnerInfo& oi)
{
    OwnerInfo* i;
    for (i = mOwners.begin(); i != mOwners.end(); i++)
    {
        if (i->mPoints < oi.mPoints)
        {
            mOwners.insert(i, oi);
            return;
        }
    }
    mOwners.push_back(oi);
}

signed short OwnableItem::GetOwnerID() const
{
    if (mOwners.empty())
    {
        return 0;
    }
    return mOwners[0].mId;
}

signed short OwnableItem::GetOwnershipPoints(short ownerID) const
{
    const OwnerInfo* i;
    for (i = mOwners.begin(); i != mOwners.end(); i++)
    {
        if (i->mId == ownerID)
        {
            return i->mPoints;
        }
    }
    return 0;
}

cXObject* OwnableItem::MakeObject(Family* fam, short index)
{
    cXObject* retObj = ObjectItem::MakeObject(fam, index);
    // POTENTIAL RETAIL BUG: removal tree runs twice
    LoadItemInfo(retObj, fam, index);
    return retObj;
}

void OwnableItem::LoadItemInfo(cXObject* obj, Family* fam, short index)
{
    ObjectItem::LoadItemInfo(obj, fam, index);
    RelMatrix* relMat = &obj->GetRelMatrix();
    for (OwnerInfo* i = mOwners.begin(); i != mOwners.end(); i++)
    {
        relMat->SetValue(i->mId, kPetOwnershipMatrixIndex, i->mPoints);
    }
}

void OwnableItem::DoStream(ReconBuffer* rb, int version)
{
    ObjectItem::DoStream(rb, version);
    short length = mOwners.size();
    rb->Recon16(&length, 1);
    for (int i = 0; i < length; i++)
    {
        if (rb->IsReading())
        {
            OwnerInfo temp;
            rb->Recon16(&temp.mId, 1);
            rb->Recon16(&temp.mPoints, 1);
            mOwners.push_back(temp);
        }
        else
        {
            OwnerInfo curr = mOwners[i];
            rb->Recon16(&curr.mId, 1);
            rb->Recon16(&curr.mPoints, 1);
        }
    }
}
