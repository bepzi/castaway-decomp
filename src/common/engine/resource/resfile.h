#ifndef COMMON_ENGINE_RESOURCE_RESFILE_H
#define COMMON_ENGINE_RESOURCE_RESFILE_H

#include "common/base/core/e_vector.h"
#include "common/base/core/e_locstring.h"
#include "target/game/simulator/qdata/treetabdata.h"

struct AStringSet;
struct AnimRefTable;
struct BehaviorConstants;
struct CatalogData;
struct FloatConstantsData;
struct ObjDefinition;
struct ObjFnData;
struct PropRefTable;
struct SlotDescList;
struct SndInfo;

struct WStringSet : public VECTOR<ELocString>
{
    int resType;
    signed short resID;
};

struct AStringSet : public VECTOR<const char*>
{
    int resType;
    signed short resID;
};

struct ResFile
{
    VECTOR<ObjDefinition*> objDefinition;
    VECTOR<AnimRefTable> animTables;
    VECTOR<PropRefTable> propTables;
    unsigned int treeSetId;
    VECTOR<AStringSet> stringSet;
    VECTOR<WStringSet> locStringSet;
    VECTOR<SndInfo> FWAV;
    VECTOR<CatalogData> catalog;
    VECTOR<BehaviorConstants> BCON;
    VECTOR<TreeTable> TTAB;
    VECTOR<SlotDescList> SLOT;
    VECTOR<ObjFnData> OBJf;
    VECTOR<FloatConstantsData> FCNS;
    ResFile* semiGlobFile;
    const char* pNPCBodyType;
    unsigned int uAnimMemCost;
    unsigned int uPropMemCost;
    unsigned int datasetID_unused;
};

#endif
