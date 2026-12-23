#ifndef PS2_SIFRPC_H
#define PS2_SIFRPC_H

#ifdef __cplusplus
extern "C" {
#endif

#define SIF_RPCM_NOWAIT 0x01

typedef void (*sceSifEndFunc)(void*);

struct _sif_rpc_data {
    void* paddr;
    unsigned int pid;
    int tid;
    unsigned int mode;
};

struct _sif_serve_data;

typedef struct {
    struct _sif_rpc_data rpcd;
    unsigned int command;
    void* buff;
    void* gp;
    sceSifEndFunc func;
    void* para;
    struct _sif_serve_data* serve;
} sceSifClientData;

typedef struct {
    unsigned int data;
    unsigned int addr;
    unsigned int size;
    unsigned int mode;
} sceSifDmaData;

unsigned int sceSifSetDma(sceSifDmaData* sdd, int len);

void sceSifInitRpc(unsigned int mode);
void sceSifExitCmd(void);
int sceSifBindRpc(sceSifClientData* cd, unsigned int rpcno, unsigned int mode);
int sceSifCallRpc(sceSifClientData* cd, unsigned int fno, unsigned int mode, void* send, int ssize, void* receive,
                  int rsize, sceSifEndFunc end_func, void* end_para);

#ifdef __cplusplus
}
#endif

#endif
