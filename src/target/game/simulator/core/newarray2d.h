#ifndef TARGET_GAME_SIMULATOR_CORE_NEWARRAY2D_H
#define TARGET_GAME_SIMULATOR_CORE_NEWARRAY2D_H

#include "target/game/simulator/utility/bstring.h"
#include "target/game/simulator/core/ctilept.h"

class BString;
class CTilePt;
class ReconBuffer;
class iResFile;

template <class T>
class cArrayRow
{
public:
    cArrayRow(T* inRow) : mRowPtr(inRow) {}
    cArrayRow(const cArrayRow& other) : mRowPtr(other.mRowPtr) {}
    ~cArrayRow() {}
    T& operator[](int y) { return mRowPtr[y]; }

private:
    T* mRowPtr;
};

class _c2DArray
{
public:
    int GetXSize() const { return fxSize; }

    int GetYSize() const { return fySize; }

    static void (*GetFreeFn())(void*) { return m_pfnFree; }
    static void* (*GetAllocFn())(unsigned int) { return m_pfnAlloc; }

    int ReadFromDisk(iResFile* pFile, int rType, short id, void (*swizzle)(void*, int));
    static void Swizzle(void*, int);
    _c2DArray(int entrySize, int xSize, int ySize, const BString& name);
    ~_c2DArray();
    static void AddArray(_c2DArray* arr);
    static void RemoveArray(const _c2DArray* arr);
    int WriteToDisk(iResFile* pFile, int rType, short id, bool enableCompression);
    void ClearBytes(signed char value);
    bool SetSize(int newxSize, int newySize);
    void DoStream(ReconBuffer* r, bool compressionEnabledForWriting);
    void CopyFrom(const BString& name);
    void CopyFrom(const _c2DArray* src);
    void GetName(BString& name) const;
    void FreeData();
    static _c2DArray* GetArray(const BString& name);
    static _c2DArray* GetLargestArray();
    static int GetTotalMemory();
    void SetName(const BString& name);

private:
    _c2DArray* fNextArray;

protected:
    int fySize;
    int fxSize;
    void* fData;
    BString fName;
    int fEntrySize;

public:
    static _c2DArray* sArrayList;
    static void* (*m_pfnAlloc)(unsigned int);
    static void (*m_pfnFree)(void*);
};

template <class T>
class c2DArray : public _c2DArray
{
public:
    c2DArray(int xSize, int ySize, const BString& name) : _c2DArray(sizeof(T), xSize, ySize, name) {}
    void Clear(T val);
};

template <class T>
class cArray : public c2DArray<T>
{
public:
    cArray(int xSize, int ySize) : c2DArray<T>(xSize, ySize, BString("")) {}
    T& operator()(const CTilePt& in) { return ((T**)this->fData)[in.GetX()][in.GetY()]; }
    cArrayRow<T> operator[](int x) { return cArrayRow<T>(((T**)this->fData)[x]); }
    void AndAll(const T& inVal);
    void DoOffset(const CTilePt& delta, const T& init);
    cArray<T>* Clone();
};

template <class T>
inline void c2DArray<T>::Clear(T val)
{
    if (sizeof(T) == 1)
    {
        ClearBytes(*(signed char*)&val);
    }
    else
    {
        T* spot = *(T**)fData;
        for (int cnt = fxSize * fySize - 1; cnt >= 0; cnt--)
        {
            *spot++ = val;
        }
    }
}

template <class T>
inline cArray<T>* cArray<T>::Clone()
{
    cArray<T>* result;
    const int xSize = this->GetXSize();
    const int ySize = this->GetYSize();
    result = new cArray<T>(xSize, ySize);
    if (result)
    {
        for (int y = 0; y < ySize; y++)
        {
            for (int x = 0; x < xSize; x++)
            {
                (*result)(CTilePt(x, y, 0)) = (*this)(CTilePt(x, y, 0));
            }
        }
    }

    return result;
}

template <class T>
inline void cArray<T>::DoOffset(const CTilePt& delta, const T& init)
{
    cArray<T>* temp = Clone();
    const int xSize = this->GetXSize();
    const int ySize = this->GetYSize();
    if (temp)
    {
        int x;
        int y;
        for (y = 0; y < ySize; y++)
        {
            for (x = 0; x < xSize; x++)
            {
                int new_x = x + delta.GetX();
                int new_y = y + delta.GetY();
                if (new_x < 0 || new_x >= xSize || new_y < 0 || new_y >= ySize)
                {
                    continue;
                }

                if (new_x == 0 || new_x == xSize - 1 || new_y == 0 || new_y == ySize - 1)
                {
                    (*this)(CTilePt(new_x, new_y, 0)) = init;
                }
                else
                {
                    (*this)(CTilePt(new_x, new_y, 0)) = (*temp)(CTilePt(x, y, 0));
                }
            }
        }

        for (y = 0; y < ySize; y++)
        {
            for (x = 0; x < xSize; x++)
            {
                int new_x = x - delta.GetX();
                int new_y = y - delta.GetY();
                if (new_x < 0 || new_x >= xSize || new_y < 0 || new_y >= ySize)
                {
                    (*this)(CTilePt(x, y, 0)) = init;
                }
            }
        }
    }

    delete temp;
}

template <class T>
inline void cArray<T>::AndAll(const T& inVal)
{
    const int xSize = this->GetXSize();
    const int ySize = this->GetYSize();
    for (int y = 0; y < ySize; y++)
    {
        for (int x = 0; x < xSize; x++)
        {
            (*this)(CTilePt(x, y, 0)) &= inVal;
        }
    }
}

#endif
