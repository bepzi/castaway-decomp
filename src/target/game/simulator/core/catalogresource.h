#ifndef TARGET_GAME_SIMULATOR_CORE_CATALOGRESOURCE_H
#define TARGET_GAME_SIMULATOR_CORE_CATALOGRESOURCE_H

#include "common/base/core/e_locstring.h"

class ObjSelector;

class CatalogResource
{
public:
    static const int kFirstObjectCatalogID = 2000;
    static const int kLastObjectCatalogID = 2063;

    virtual ~CatalogResource() {}
    virtual int Load(ObjSelector*, short, bool) = 0;
    virtual ELocString GetName() = 0;
    virtual ELocString GetDescription() = 0;
    virtual ELocString GetShortName() = 0;
    static CatalogResource* CreateInstance();
    static void DestroyInstance(CatalogResource* p);
    CatalogResource() {}
};

class CatalogResourceImpl : public CatalogResource
{
public:
    CatalogResourceImpl();

    virtual int Load(ObjSelector* sel, short id, bool);
    virtual ELocString GetName();
    virtual ELocString GetDescription();
    virtual ELocString GetShortName();

    ELocString fName;
    ELocString fDesc;
    ELocString fShortName;

    static unsigned short* pDefault;
};

#endif
