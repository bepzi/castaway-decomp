#ifndef TARGET_GAME_SIMULATOR_CORE_TFINDRES_H
#define TARGET_GAME_SIMULATOR_CORE_TFINDRES_H

template <class T>
T* FindRes(T* pBegin, T* pEnd, int id)
{
    int iCmp = pEnd - pBegin;
    if (iCmp <= 0)
    {
        return 0;
    }

    if (iCmp == 1)
    {
        if ((int)pBegin->resID == id)
        {
            return pBegin;
        }
        return 0;
    }

    T* middle = pBegin + iCmp / 2;
    iCmp = id - middle->resID;
    if (iCmp == 0)
    {
        return middle;
    }

    if (iCmp > 0)
    {
        return FindRes(middle + 1, pEnd, id);
    }
    return FindRes(pBegin, middle, id);
}

template <class T>
T* FindResIndirect(T* pBegin, T* pEnd, int id)
{
    int iCmp = pEnd - pBegin;
    if (iCmp <= 0)
    {
        return 0;
    }

    if (iCmp == 1)
    {
        if ((*pBegin)->resID == id)
        {
            return pBegin;
        }
        return 0;
    }

    T* middle = pBegin + iCmp / 2;
    iCmp = id - (*middle)->resID;
    if (iCmp == 0)
    {
        return middle;
    }

    if (iCmp > 0)
    {
        return FindResIndirect(middle + 1, pEnd, id);
    }
    return FindResIndirect(pBegin, middle, id);
}

#endif
