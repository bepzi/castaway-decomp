#ifndef PS2_SIFDEV_H
#define PS2_SIFDEV_H

#ifdef __cplusplus
extern "C" {
#endif

#define SCE_RDONLY 0x0001
#define SCE_WRONLY 0x0002
#define SCE_RDWR 0x0003
#define SCE_APPEND 0x0100
#define SCE_CREAT 0x0200
#define SCE_TRUNC 0x0400

#define SCE_SEEK_SET 0
#define SCE_SEEK_CUR 1
#define SCE_SEEK_END 2

#define SCE_CST_MODE 0x0001
#define SCE_CST_ATTR 0x0002

#define SCE_STM_FMT 0xF000
#define SCE_STM_FLNK 0x4000
#define SCE_STM_FREG 0x2000
#define SCE_STM_FDIR 0x1000

#define PDIOC_ZONESZ 0x5001
#define PDIOC_ZONEFREE 0x5002
#define PDIOC_CLOSEALL 0x5003
#define DDIOC_OFF 0x4402
#define PIOCALLOC 0x7001

struct sce_stat {
    unsigned int st_mode;
    unsigned int st_attr;
    unsigned int st_size;
    unsigned char st_ctime[8];
    unsigned char st_atime[8];
    unsigned char st_mtime[8];
    unsigned int st_hisize;
    unsigned int st_private[6];
};

struct sce_dirent {
    struct sce_stat d_stat;
    char d_name[256];
    void* d_private;
};

int sceOpen(const char* filename, int flag, ...);
int sceClose(int fd);
int sceRead(int fd, void* buf, int nbyte);
int sceWrite(int fd, const void* buf, int nbyte);
int sceLseek(int fd, int offset, int where);
int sceIoctl2(int fd, int request, const void* argp, unsigned int arglen, void* bufp, unsigned int buflen);
int sceDevctl(const char* devname, int cmd, const void* arg, unsigned int arglen, void* bufp, unsigned int buflen);
int sceDopen(const char* dirname);
int sceDclose(int fd);
int sceDread(int fd, struct sce_dirent* buf);
int sceMkdir(const char* dirname, int mode);
int sceRemove(const char* filename);
int sceChstat(const char* name, struct sce_stat* buf, unsigned int cbit);
int sceSync(const char* path, int flag);
int sceFsReset(void);

int sceSifRebootIop(const char* img);
int sceSifSyncIop(void);

int sceSifInitIopHeap(void);
void* sceSifAllocIopHeap(unsigned int size);
int sceSifFreeIopHeap(void* addr);
unsigned int sceSifQueryMemSize(void);
int sceSifQueryMaxFreeMemSize(void);
unsigned int sceSifQueryTotalFreeMemSize(void);

int sceSifLoadFileReset(void);
int sceSifLoadModuleBuffer(const void* addr, int args, const char* argp);
int sceSifLoadStartModuleBuffer(const void* addr, int args, const char* argp, int* result);
int sceSifSearchModuleByName(const char* modulename);
int sceSifStopModule(int modid, int args, const char* argp, int* result);
int sceSifUnloadModule(int modid);

#ifdef __cplusplus
}
#endif

#endif
