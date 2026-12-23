#include "common/engine/ps2/e_ps2reboot.h"
#include "common/base/stdio/ea_printf.h"
#include <eekernel.h>
#include <libcdvd.h>
#include <sifdev.h>
#include <sifrpc.h>

static const int kMaxSystemConfigSize = 4096;
static const int kMaxExecutableName = 100;

void Ps2Reboot()
{
    char config[kMaxSystemConfigSize];
    sceCdlFILE configFile;
    char executable[kMaxExecutableName];
    char path[kMaxExecutableName];

    sceCdDiskReady(0);
    if (!sceCdSearchFile(&configFile, "\\SYSTEM.CNF;1"))
    {
        return;
    }

    int file = sceOpen("cdrom0:\\SYSTEM.CNF;1", SCE_RDONLY);
    if (file < 0)
    {
        return;
    }

    int length = sceLseek(file, 0, SCE_SEEK_END);
    if (length > kMaxSystemConfigSize)
    {
        sceClose(file);
        return;
    }
    sceLseek(file, 0, SCE_SEEK_SET);
    sceRead(file, config, length);
    sceClose(file);

    char* p = config;
    int i;
    for (i = 0; *p != '\n' && i < length; i++)
    {
        p++;
    }
    if (i == length)
    {
        return;
    }
    *p = 0;

    p = config;
    for (i = 0; *p != ':' && i < length; i++)
    {
        p++;
    }
    if (i == length)
    {
        return;
    }
    p += 2;

    // POTENTIAL RETAIL BUG: the name isn't terminated
    int executableLength = 0;
    while (p[-1] != '1' || p[-2] != ';')
    {
        executable[executableLength++] = *p++;
    }

    Sprintf(path, "cdrom0:\\%s", executable);
    sceSifExitCmd();
    LoadExecPS2(path, 0, NULL);
}
