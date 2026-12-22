#include "target/game/simulator/objectdata/smartdatafactory.h"
#include <EASTL/internal/red_black_tree.h>
#include <EASTL/map.h>
#include <EASTL/utility.h>
#include "common/base/core/iconsoleunknown.h"
#include "target/game/simulator/core/slots.h"
#include <EASTL/vector.h>
#include "target/game/simulator/core/soundinfo.h"

#include <EASTL/allocator.h>
#include <EASTL/functional.h>
#include <EASTL/map.h>
#include <EASTL/utility.h>
#include "target/game/simulator/objectdata/ismartdatafactory.h"
#include "target/game/simulator/objectdata/objectdataid.h"
#include "target/game/simulator/objectdata/objectdatafactory.h"
#include "target/game/simulator/utility/stringbuffer.h"
#include "target/game/simulator/utility/strset.h"
#include "target/game/simulator/core/floatconstants.h"
#include "target/game/simulator/core/objfntable.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/objectdata/behaviorconstants.h"
#include "target/game/simulator/core/behavior.h"
#include "target/game/simulator/objectdata/behaviortree.h"
#include "target/game/simulator/objectdata/objectdataobjdefinition.h"

static const unsigned int kIID_Default = 0x0BCF7843;

SmartDataFactory* gpSmartDataFactoryInstance;

ISmartDataFactory& GetSmartDataFactory()
{
    if (!gpSmartDataFactoryInstance)
    {
        gpSmartDataFactoryInstance = new SmartDataFactory;
    }
    return *gpSmartDataFactoryInstance;
}

SmartDataFactory::SmartDataFactory() : mResourceProviderMap(eastl::allocator("EASTL map")), mRefCount(0) {}

SmartDataFactory::~SmartDataFactory() {}

bool SmartDataFactory::QueryInterface(unsigned int riid, void** ppvObject)
{
    if (!ppvObject)
    {
        return false;
    }

    switch (riid)
    {
        case kIID_ISmartDataFactory:
            AddRef();
            *ppvObject = this;
            return true;
        case kIID_IConsoleUnknown:
            AddRef();
            *ppvObject = this;
            return true;
    }
    return false;
}

unsigned int SmartDataFactory::AddRef() { return ++mRefCount; }

unsigned int SmartDataFactory::Release()
{
    if (--mRefCount != 0)
        return mRefCount;
    delete this;
    return 0;
}

ISmartDataFactory::tDataProvider SmartDataFactory::GetDataProvider(unsigned int riid, const ObjectDataID& dataID) const
{
    eastl::pair<unsigned int, ObjectDataID> resourceID(riid, dataID);
    ProviderMap::const_iterator it = mResourceProviderMap.find(resourceID);
    if (it == mResourceProviderMap.end())
    {
        if (dataID.GetResourceID() != 0 || riid != kIID_Default)
        {
            ObjectDataID resID(dataID.GetNamespaceID(), 0);
            return GetDataProvider(kIID_Default, resID);
        }
        return kDefaultDataProvider;
    }
    return (*it).second;
}

void SmartDataFactory::SetDataProvider(unsigned int riid,
                                       const ObjectDataID& dataID,
                                       ISmartDataFactory::tDataProvider dataProvider)
{
    eastl::pair<unsigned int, ObjectDataID> resourceID(riid, dataID);
    ProviderMap::iterator it;
    it = mResourceProviderMap.find(resourceID);
    if (it == mResourceProviderMap.end())
    {
        mResourceProviderMap.insert(ProviderMap::value_type(resourceID, dataProvider));
    }
    else
    {
        (*it).second = dataProvider;
    }
}

bool SmartDataFactory::CreateObject(unsigned int riid, unsigned int namespaceID, void** ppvObject)
{ return CreateObject(riid, ObjectDataID(namespaceID, 0), ppvObject); }

bool SmartDataFactory::CreateObject(unsigned int riid, const ObjectDataID& dataID, void** ppvObject)
{
    if (!ppvObject)
    {
        return false;
    }

    ISmartDataFactory::tDataProvider dataProvider = GetDataProvider(riid, dataID);
    if (dataProvider == kDefaultDataProvider)
    {
        switch (riid)
        {
            case kIID_ObjectDataBehaviorTree:
            case kIID_Behavior:
                dataProvider = kFromResource;
                break;
            default:
                dataProvider = kFromQuickData;
                break;
        }
    }
    return CreateObjectFromProvider(riid, dataProvider, ppvObject);
}

bool SmartDataFactory::CreateObjectFromProvider(unsigned int riid,
                                                ISmartDataFactory::tDataProvider dataProvider,
                                                void** ppvObject)
{
    ConsoleAutoRefCount<IConsoleUnknown> pNewObject(NULL);
    switch (riid)
    {
        case kIID_StringSet:
            switch (dataProvider)
            {
                case kFromQuickData:
                {
                    ObjectDataFactoryQuickData<StringSet> alloc;
                    pNewObject = alloc();
                    break;
                }
                case kFromIFF:
                {
                    ObjectDataFactoryIFF<StringSet> alloc;
                    pNewObject = alloc();
                    break;
                }
                case kFromDatabase:
                {
                    ObjectDataFactoryDatabase<StringSet> alloc;
                    pNewObject = alloc();
                    break;
                }
            }
            break;

        case kIID_FloatConstants:
            switch (dataProvider)
            {
                case kFromQuickData:
                {
                    ObjectDataFactoryQuickData<FloatConstants> alloc;
                    pNewObject = alloc();
                    break;
                }
                case kFromIFF:
                {
                    ObjectDataFactoryIFF<FloatConstants> alloc;
                    pNewObject = alloc();
                    break;
                }
                case kFromDatabase:
                {
                    ObjectDataFactoryDatabase<FloatConstants> alloc;
                    pNewObject = alloc();
                    break;
                }
            }
            break;

        case kIID_ObjFnTable:
            switch (dataProvider)
            {
                case kFromQuickData:
                {
                    ObjectDataFactoryQuickData<ObjFnTable> alloc;
                    pNewObject = alloc();
                    break;
                }
                case kFromIFF:
                {
                    ObjectDataFactoryIFF<ObjFnTable> alloc;
                    pNewObject = alloc();
                    break;
                }
                case kFromDatabase:
                {
                    ObjectDataFactoryDatabase<ObjFnTable> alloc;
                    pNewObject = alloc();
                    break;
                }
            }
            break;

        case kIID_ITreeTable:
            switch (dataProvider)
            {
                case kFromQuickData:
                {
                    ObjectDataFactoryQuickData<ITreeTable> alloc;
                    pNewObject = alloc();
                    break;
                }
                case kFromIFF:
                {
                    ObjectDataFactoryIFF<ITreeTable> alloc;
                    pNewObject = alloc();
                    break;
                }
                case kFromDatabase:
                {
                    ObjectDataFactoryDatabase<ITreeTable> alloc;
                    pNewObject = alloc();
                    break;
                }
            }
            break;

        case kIID_ObjectDataBehaviorConstants:
            switch (dataProvider)
            {
                case kFromQuickData:
                    pNewObject = new QuickDataBehaviorConstants;
                    break;
                case kFromIFF:
                    pNewObject = new IFFBehaviorConstants;
                    break;
            }
            break;

        case kIID_Behavior:
            switch (dataProvider)
            {
                case kFromIFF:
                    pNewObject = new IFFBehavior;
                    break;
                case kFromDatabase:
                    break;
                case kFromResource:
                    pNewObject = new ResourceBehavior;
                    break;
            }
            break;

        case kIID_ObjectDataBehaviorTree:
            switch (dataProvider)
            {
                case kFromIFF:
                    pNewObject = new IFFBehaviorTree;
                    break;
                case kFromDatabase:
                    break;
                case kFromResource:
                    pNewObject = new ResourceBehaviorTree;
                    break;
            }
            break;

        case kIID_ObjectDataInterface:
            pNewObject = new ObjectDataObjDefinition;
            break;
        case kIID_SoundInfo:
            switch (dataProvider)
            {
                case kFromQuickData:
                    pNewObject = new QuickDataSoundInfo;
                    break;
            }
            break;

        case kIID_ObjectDataSlotDescList:
            switch (dataProvider)
            {
                case kFromQuickData:
                    pNewObject = new QuickDataSlotDescList;
                    break;
                case kFromIFF:
                    pNewObject = new IFFSlotDescList;
                    break;
            }
            break;
    }

    if (!(IConsoleUnknown*)pNewObject)
    {
        return false;
    }
    return pNewObject->QueryInterface(riid, ppvObject);
}
