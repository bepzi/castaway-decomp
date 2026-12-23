#include "target/game/simulator/utility/strsetimpl.h"
#include "common/base/core/e_vector.h"
#include "target/game/simulator/core/tfindres.h"
#include "target/game/simulator/utility/swizzle.h"

void Swizzle4(void* val)
{
    signed short loWord = ((signed short*)val)[0];
    signed short hiWord = ((signed short*)val)[1];
    Swizzle2(&loWord);
    Swizzle2(&hiWord);
    ((signed short*)val)[0] = hiWord;
    ((signed short*)val)[1] = loWord;
}

void Swizzle2(void* val)
{
    signed char loByte = ((signed char*)val)[0];
    signed char hiByte = ((signed char*)val)[1];
    ((signed char*)val)[0] = hiByte;
    ((signed char*)val)[1] = loByte;
}
