#include "target/game/simulator/core/stubobject.h"
#include "target/game/simulator/utility/stringbuffer.h"
#include "target/game/simulator/utility/ctgmicrotimer.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/objectfolder.h"

unsigned int StubObject::MakeNewGUID()
{
    unsigned int result;
    long long li;
    GetObjectFolder();
    do
    {
        QueryPerformanceCounter(&li);
        result = GetTimeDate();
        result ^= (li ^ rand());
    } while (GetObjectFolder()->GuidAlreadyExists(result));
    GetObjectFolder()->AddNewGuid(result);
    return result;
}
