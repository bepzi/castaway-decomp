#ifndef PS2_LIBMC_H
#define PS2_LIBMC_H

#ifdef __cplusplus
extern "C" {
#endif

#define sceMcResSucceed 0
#define sceMcResChangedCard -1
#define sceMcResNoFormat -2
#define sceMcResFullDevice -3
#define sceMcResNoEntry -4
#define sceMcResDeniedPermit -5
#define sceMcResNotEmpty -6
#define sceMcResUpLimitHandle -7
#define sceMcResFailReplace -8

#define sceMcIniErrKernel -101
#define sceMcIniErrOldMcserv -120
#define sceMcIniErrOldMcman -121

#define sceMcTypeNoCard 0
#define sceMcTypePS1 1
#define sceMcTypePS2 2
#define sceMcTypePDA 3

#define sceMcExecIdle -1
#define sceMcExecRun 0
#define sceMcExecFinish 1

#define sceMcFuncNoCardInfo 1

#define sceMcFileInfoAttr 4

#define sceMcFileAttrReadable 0x0001
#define sceMcFileAttrWriteable 0x0002
#define sceMcFileAttrExecutable 0x0004
#define sceMcFileAttrDupProhibit 0x0008
#define sceMcFileAttrSubdir 0x0020

typedef struct {
    unsigned char Reserve0, Sec, Min, Hour;
    unsigned char Day, Month;
    unsigned short Year;
} sceMcStDateTime;

typedef struct {
    sceMcStDateTime _Create;
    sceMcStDateTime _Modify;
    unsigned int FileSizeByte;
    unsigned short AttrFile;
    unsigned short Reserve1;
    unsigned int Reserve2;
    unsigned int PdaAplNo;
    unsigned char EntryName[32];
} sceMcTblGetDir;

typedef struct {
    unsigned char Head[4];
    unsigned short Reserv1;
    unsigned short OffsLF;
    unsigned int Reserv2;
    unsigned int TransRate;
    int BgColor[4][4];
    float LightDir[3][4];
    float LightCol[3][4];
    float Ambient[4];
    unsigned char TitleName[68];
    unsigned char FnameView[64];
    unsigned char FnameCopy[64];
    unsigned char FnameDel[64];
    unsigned char Reserve3[512];
} sceMcIconSys;

int sceMcInit(void);
int sceMcEnd(void);
int sceMcOpen(int port, int slot, const char* name, int mode);
int sceMcMkdir(int port, int slot, const char* name);
int sceMcClose(int fd);
int sceMcSeek(int fd, int offset, int mode);
int sceMcRead(int fd, void* buff, int size);
int sceMcWrite(int fd, const void* buff, int size);
int sceMcSync(int mode, int* cmd, int* result);
int sceMcGetInfo(int port, int slot, int* type, int* free, int* format);
int sceMcGetDir(int port, int slot, const char* name, unsigned int mode, int maxent, sceMcTblGetDir* table);
int sceMcFormat(int port, int slot);
int sceMcUnformat(int port, int slot);
int sceMcDelete(int port, int slot, const char* name);
int sceMcSetFileInfo(int port, int slot, const char* name, const char* info, unsigned int valid);

#ifdef __cplusplus
}
#endif

#endif
