#include "target/game/simulator/core/chainresfile.h"
#include "target/game/simulator/core/catalogresource.h"
#include "common/base/core/e_locstring.h"
#include "catalogdata.h"
#include "common/engine/resource/resfile.h"
#include "objselector.h"
#include "tfindres.h"

unsigned short* CatalogResourceImpl::pDefault = (unsigned short*)L"?\0";

inline CatalogResourceImpl::CatalogResourceImpl()
{
    fName.SetPtr((const unsigned short* const*)&pDefault);
    fDesc.SetPtr((const unsigned short* const*)&pDefault);
    fShortName.SetPtr((const unsigned short* const*)&pDefault);
}

inline ELocString CatalogResourceImpl::GetName() { return fName; }

inline ELocString CatalogResourceImpl::GetDescription() { return fDesc; }

inline ELocString CatalogResourceImpl::GetShortName() { return fShortName; }

CatalogResource* CatalogResource::CreateInstance() { return new CatalogResourceImpl; }

void CatalogResource::DestroyInstance(CatalogResource* p) { delete (CatalogResourceImpl*)p; }

int CatalogResourceImpl::Load(ObjSelector* sel, short id, bool)
{
    const ResFile* pData = sel->GetResFileData();
    const CatalogData* pCatalogData = FindRes(pData->catalog.begin(), pData->catalog.end(), id);
    if (pCatalogData)
    {
        fName = pCatalogData->name;
        fDesc = pCatalogData->description;
        fShortName = pCatalogData->shortName;
        return 0;
    }
    return -1;
}
