#ifndef PS2_LIBCDVD_H
#define PS2_LIBCDVD_H

#ifdef __cplusplus
extern "C" {
#endif

#define SCECdINIT 0x00

#define SCECdCD 1
#define SCECdDVD 2

#define SCECdPS2CD 0x12
#define SCECdPS2CDDA 0x13
#define SCECdPS2DVD 0x14

typedef struct {
    unsigned int lsn;
    unsigned int size;
    char name[16];
    unsigned char date[8];
    unsigned int flag;
} sceCdlFILE;

/* Every field but stat is binary-coded decimal. */
typedef struct {
    unsigned char stat;
    unsigned char second;
    unsigned char minute;
    unsigned char hour;
    unsigned char pad;
    unsigned char day;
    unsigned char month;
    unsigned char year;
} sceCdCLOCK;

int sceCdInit(int init_mode);
int sceCdMmode(int media);
int sceCdDiskReady(int mode);
int sceCdGetDiskType(void);
int sceCdSearchFile(sceCdlFILE* fp, const char* name);
int sceCdPowerOff(int* stat);
int sceCdReadClock(sceCdCLOCK*);
void* sceCdPOffCallback(void (*func)(void*), void* addr);

#ifdef __cplusplus
}
#endif

#endif
