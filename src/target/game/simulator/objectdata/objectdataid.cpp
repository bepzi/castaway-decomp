#include "target/game/simulator/objectdata/objectdataid.h"

ObjectDataID::ObjectDataID(unsigned int namespaceID, unsigned short resourceID)
{
    mNamespaceID = namespaceID;
    mResourceID = resourceID;
}

ObjectDataID::ObjectDataID(const ObjectDataID& other)
{
    mNamespaceID = other.mNamespaceID;
    mResourceID = other.mResourceID;
}

ObjectDataID& ObjectDataID::operator=(const ObjectDataID& other)
{
    mNamespaceID = other.mNamespaceID;
    mResourceID = other.mResourceID;
    return *this;
}

bool ObjectDataID::operator<(const ObjectDataID& other) const
{ return mNamespaceID < other.mNamespaceID || (mNamespaceID == other.mNamespaceID && mResourceID < other.mResourceID); }

bool ObjectDataID::operator==(const ObjectDataID& other) const
{ return mNamespaceID == other.mNamespaceID && mResourceID == other.mResourceID; }

bool ObjectDataID::operator!=(const ObjectDataID& other) const { return !(*this == other); }

bool ObjectDataID::IsValid() const { return mNamespaceID != 0 && mResourceID != 0; }

void ObjectDataID::SetNamespaceID(unsigned int namespaceID) { mNamespaceID = namespaceID; }

void ObjectDataID::SetResourceID(unsigned short resourceID) { mResourceID = resourceID; }
