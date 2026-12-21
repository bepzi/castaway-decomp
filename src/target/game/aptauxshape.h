#ifndef TARGET_GAME_APTAUXSHAPE_H
#define TARGET_GAME_APTAUXSHAPE_H


struct AptAuxUnit;

struct AptAuxShape
{
    int nID;
    int nUnits;
    AptAuxUnit** apUnits;
};

#endif
