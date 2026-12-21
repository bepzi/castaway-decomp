#ifndef TARGET_GAME_SIMULATOR_CORE_OBJECTTYPEATTRIBUTES_H
#define TARGET_GAME_SIMULATOR_CORE_OBJECTTYPEATTRIBUTES_H

class ObjectTypeAttrBlock
{
public:
    ObjectTypeAttrBlock(int guid, int numAttr);
    ~ObjectTypeAttrBlock();
    void Clear();
    int GetNumAttr() const { return fNumAttr; }
    void SetNumAttr(int numAttr) { fNumAttr = numAttr; }
    void SetAttributeBuffer(short* pAttr) { fAttr = pAttr; }
    signed short* GetAttr() { return fAttr; }
    int GetGUID() const { return fGUID; }

private:
    int fGUID;
    int fNumAttr;
    signed short* fAttr;
};

#endif
