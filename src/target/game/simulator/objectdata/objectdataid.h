#ifndef TARGET_GAME_SIMULATOR_OBJECTDATA_OBJECTDATAID_H
#define TARGET_GAME_SIMULATOR_OBJECTDATA_OBJECTDATAID_H

class ObjectDataID
{
public:
    unsigned int GetNamespaceID() const { return mNamespaceID; }
    unsigned short GetResourceID() const { return mResourceID; }
    ObjectDataID(unsigned int namespaceID, unsigned short resourceID);
    ObjectDataID(const ObjectDataID& other);

    ObjectDataID& operator=(const ObjectDataID& other);

    bool operator<(const ObjectDataID& other) const;

    bool operator==(const ObjectDataID& other) const;

    bool operator!=(const ObjectDataID& other) const;

    bool IsValid() const;

    void SetNamespaceID(unsigned int namespaceID);
    void SetResourceID(unsigned short resourceID);

private:
    unsigned int mNamespaceID;
    unsigned short mResourceID;
};

#endif
