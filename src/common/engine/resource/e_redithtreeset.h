#ifndef COMMON_ENGINE_RESOURCE_E_REDITHTREESET_H
#define COMMON_ENGINE_RESOURCE_E_REDITHTREESET_H

#include <new>
#include "common/base/core/e_typeinfo.h"

#include "common/engine/manager/e_edithtreesetman.h"
#include "common/engine/resource/e_resource.h"

class EFile;
class EStream;
class ETypeInfo;
struct IffMap;

class EREdithTreeSet : public EResource
{
public:
    E_DECLARE_INSTANCE_TYPE(EREdithTreeSet, EResource);
    virtual ~EREdithTreeSet();
    virtual void Read(EStream&);
    virtual void Write(EStream&);
    unsigned int GetNumTrees() { return m_numTrees; }
    EREdithTreeSet();
    void Deallocate();
    void Load(EFile* pFile, unsigned int);
    void* GetBehaviorTree(int id);
    int GetTreeIDByIndex(int index);
    int GetTreeIDByName(const char* name);

    static unsigned int kMaxTreesToPrint;

protected:
    void* m_pData;
    unsigned int m_numTrees;
    IffMap* m_trees;
};

int IffMapCompare(const void* a, const void* b);

#endif
