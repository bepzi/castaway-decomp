#ifndef TARGET_GAME_SIMULATOR_CORE_RELMATRIXIMPL_H
#define TARGET_GAME_SIMULATOR_CORE_RELMATRIXIMPL_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "target/game/simulator/core/relmatrix.h"

class ReconBuffer;
class RelArray;

class RelInt
{
public:
    void DoStream(ReconBuffer* rb, int);
    RelInt(int = 0);

    int n;
};

class RelArray : public eastl::vector<RelInt, eastl::allocator>
{
public:
    RelArray(int inKey);
    RelArray();
    void DoStream(ReconBuffer* rb, int version);

    friend class RelMatrixImpl;

private:
    int key;
};

class RelMatrixImpl : public RelMatrix
{
public:
    virtual ~RelMatrixImpl();
    virtual bool Init();
    virtual void CopyTo(RelMatrix& dest);
    virtual int GetArraySize(int key);
    virtual void SetArraySize(int key, int numValues);
    virtual void RemoveArray(int key);
    virtual void Clear();
    virtual int GetValue(int key, int index);
    virtual void SetValue(int key, int index, int value);
    virtual void DoStream(ReconBuffer* rb, int version);
    virtual int CountKeys();
    virtual int GetNthKey(int n);
    RelMatrixImpl();
    void CreateNewArray(int key);
    RelArray** FindArray(int key);

private:
    eastl::vector<RelArray*, eastl::allocator> m_pArray;
};

#endif
