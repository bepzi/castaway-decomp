#ifndef PS2_LIBPAD_H
#define PS2_LIBPAD_H

#ifdef __cplusplus
extern "C" {
#endif

#define scePadStateDiscon 0
#define scePadStateFindCTP1 2
#define scePadStateStable 6

#define scePadReqStateComplete 0

#define InfoActFunct 1
#define InfoActSub 2
#define InfoActSize 3

#define InfoModeCurID 1

int scePadInit(int mode);
int scePadEnd(void);
int scePadPortOpen(int port, int slot, void* addr);
int scePadPortClose(int port, int slot);
int scePadRead(int port, int slot, unsigned char* rdata);
int scePadGetState(int port, int slot);
int scePadGetReqState(int port, int slot);
int scePadInfoMode(int port, int slot, int term, int offs);
int scePadSetMainMode(int port, int slot, int offs, int lock);
int scePadInfoAct(int port, int slot, int actuator, int term);
int scePadSetActAlign(int port, int slot, const unsigned char* data);
int scePadSetActDirect(int port, int slot, const unsigned char* data);

#ifdef __cplusplus
}
#endif

#endif
