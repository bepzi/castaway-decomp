#ifndef TARGET_GAME_SIMULATOR_CORE_OBJECTITERATOR_H
#define TARGET_GAME_SIMULATOR_CORE_OBJECTITERATOR_H

class CTilePt;
class cXObject;

class ObjectIterator
{
public:
    enum IterateType
    {
        kAll = 0
    };

public:
    ObjectIterator(const CTilePt& location, ObjectIterator::IterateType type) { init(location, type); }
    cXObject* operator*() const { return fCurrent; }
    bool finished() { return fCurrent == NULL; }
    void init(const CTilePt& location, ObjectIterator::IterateType type);
    ObjectIterator(cXObject*, ObjectIterator::IterateType);
    bool matches(cXObject* obj) const;
    ObjectIterator& operator++();

private:
    cXObject* fRoot;
    cXObject* fCurrent;
    ObjectIterator::IterateType fType;
};

#endif
