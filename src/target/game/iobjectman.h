#ifndef TARGET_GAME_IOBJECTMAN_H
#define TARGET_GAME_IOBJECTMAN_H

#include "common/base/core/e_nodelist.h"
#include "common/base/core/e_redblacktree.h"

class EHouse;
class ERLevel;
class ISimInstance;
class cXObject;

class EIObjectMan
{
public:
    class ISimInstanceHandleGenerator;
    class ISimInstanceHandleGenerator
    {
    public:
        ISimInstanceHandleGenerator() { m_lastHandle = 0; }
        ~ISimInstanceHandleGenerator() { m_lastHandle = 0; }
        unsigned int GetNewHandle()
        {
            unsigned int ret = m_lastHandle;
            m_lastHandle++;
            return ret;
        }

    protected:
        unsigned int m_lastHandle;
    };

    EIObjectMan(EHouse* pHouse);
    void Init();
    ~EIObjectMan();
    bool HasObject(unsigned int handle) const;
    void TurnOffAllHighlights(unsigned int flag);
    void GetObjectsWithCursorHighlight(unsigned int flag, TNodeList<ISimInstance*>& vList);
    void GetObjects(TNodeList<ISimInstance*>& vList);
    void FreeSimsObjectInstance(ISimInstance* pInst);
    void AttachObject(ISimInstance* pModel);
    ISimInstance* AddObject(cXObject* pXObject, ERLevel* pLevel);
    void RemoveObjectsFromHouse(ERLevel* pLevel);
    ISimInstance* AllocSimsObjectInstance(cXObject* pXOb);
    bool IsEmpty() const;
    void PostLoad();
    void CountObjects(float& uniqueObjects,
                      float& totalObjects,
                      float& totalObjectsNodes,
                      float& totalStructureObjects,
                      float& modelRam);
    void ReOrientHouse(bool);
    unsigned int GetHandle(const cXObject* pXOb);
    ISimInstance* GetObject(unsigned int handle) const;
    unsigned int GetHandle(const ISimInstance* pInst)
    {
        for (RBIteratorPtrType* i = m_objects.Head(); i != NULL; i = ERedBlackTree::Next(i))
        {
            ISimInstance* pValue = TRedBlackTree<unsigned int, ISimInstance*>::GetValue(i);
            if (pInst == pValue)
            {
                return TRedBlackTree<unsigned int, ISimInstance*>::GetKey(i);
            }
        }
        return -1;
    }

protected:
    EIObjectMan::ISimInstanceHandleGenerator m_handleGen;
    TRedBlackTree<unsigned int, ISimInstance*> m_objects;
    EHouse* m_pHouse;
};

bool APlacementObject(unsigned int guid);

#endif
