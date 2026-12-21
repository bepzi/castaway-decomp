#ifndef TARGET_GAME_SIMULATOR_CORE_RELMATRIX_H
#define TARGET_GAME_SIMULATOR_CORE_RELMATRIX_H

class ReconBuffer;
class RelArray;
class RelMatrix;

class RelMatrix
{
public:
    virtual ~RelMatrix() {}
    virtual bool Init() = 0;
    virtual void CopyTo(RelMatrix& dest) = 0;
    virtual int GetArraySize(int) = 0;
    virtual void SetArraySize(int key, int numValues) = 0;
    virtual void RemoveArray(int key) = 0;
    virtual void Clear() = 0;
    virtual int GetValue(int, int) = 0;
    virtual void SetValue(int key, int index, int value) = 0;
    virtual void DoStream(ReconBuffer* rb, int version) = 0;
    virtual int CountKeys() = 0;
    virtual int GetNthKey(int n) = 0;
    static RelMatrix* CreateInstance();
    static void DestroyInstance(RelMatrix* p);
    RelMatrix() {}
};

void ResetRelMatrixStats();
void LogRelMatrixStats();

#endif
