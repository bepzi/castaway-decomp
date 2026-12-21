#ifndef TARGET_GAME_UI_TARGETS_STRUCTDRAWCBPARAMS_H
#define TARGET_GAME_UI_TARGETS_STRUCTDRAWCBPARAMS_H

class EVec2;
class EVec4;

struct structDrawCBparams
{
    EVec2* TL;
    EVec2* BR;
    EVec4* nColourScale;
    EVec4* nColourTranslate;
};

#endif
