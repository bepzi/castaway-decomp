#ifndef TARGET_GAME_SIMULATOR_OBJECTDATA_SMARTDATAFACTORY_H
#define TARGET_GAME_SIMULATOR_OBJECTDATA_SMARTDATAFACTORY_H

#include <EASTL/allocator.h>
#include <EASTL/functional.h>
#include <EASTL/map.h>
#include <EASTL/utility.h>
#include "target/game/simulator/objectdata/ismartdatafactory.h"
#include "target/game/simulator/objectdata/objectdataid.h"

class SmartDataFactory : public ISmartDataFactory
{
public:
    virtual bool QueryInterface(unsigned int riid, void** ppvObject);
    virtual unsigned int AddRef();
    virtual unsigned int Release();
    virtual bool CreateObject(unsigned int riid, const ObjectDataID& dataID, void** ppvObject);
    virtual bool CreateObject(unsigned int riid, unsigned int namespaceID, void** ppvObject);
    virtual void SetDataProvider(unsigned int riid,
                                 const ObjectDataID& dataID,
                                 ISmartDataFactory::tDataProvider dataProvider);
    virtual ~SmartDataFactory();
    SmartDataFactory();
    ISmartDataFactory::tDataProvider GetDataProvider(unsigned int riid, const ObjectDataID& dataID) const;
    bool CreateObjectFromProvider(unsigned int riid, ISmartDataFactory::tDataProvider dataProvider, void** ppvObject);

protected:
    typedef eastl::map<eastl::pair<unsigned int, ObjectDataID>,
                       ISmartDataFactory::tDataProvider,
                       eastl::less<eastl::pair<unsigned int, ObjectDataID> >,
                       eastl::allocator>
        ProviderMap;

    ProviderMap mResourceProviderMap;

private:
    unsigned int mRefCount;
};
ISmartDataFactory& GetSmartDataFactory();

#endif
