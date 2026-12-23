#ifndef PS2_MULTISTREAM_H
#define PS2_MULTISTREAM_H

#ifdef __cplusplus
extern "C" {
#endif

#define SOUND_NUM_CHANNELS 48
#define SOUND_MAX_VOLUME 0x3fff
#define SOUND_VOLUME_MASK 0x7fff
#define SOUND_MAX_PCM_VOLUME 0x7fff

#define SOUND_BASE_PITCH 4096
#define SOUND_BASE_SAMPLE_RATE 48000

/* The first address after the buffers that the SPU2 reserves. */
#define SOUND_SPU_START_ADDRESS 0x5000

/* SOUND_LoadFile's destinations; smaller values are streams. */
#define SOUND_LOAD_TO_IOP 125
#define SOUND_LOAD_TO_EE 126
#define SOUND_LOAD_TO_SPU 127

/* What the fast-load callback returns; an address may be added to CONTINUE. */
#define SOUND_FASTLOAD_IGNORE 0
#define SOUND_FASTLOAD_STOP 2
#define SOUND_FASTLOAD_CONTINUE 4

#define SOUND_FASTLOAD_LOADING 0
#define SOUND_FASTLOAD_FINISHED 1

#define SOUND_STREAM_OFF 0
#define SOUND_STREAM_ON 1

#define SOUND_PLAY_LOOPING 0
#define SOUND_PLAY_ONCE 1

#define SOUND_FLUSH_WAIT 0
#define SOUND_FLUSH_NOWAIT 1

#define SOUND_CDMODE_CD 1
#define SOUND_CDMODE_DVD 2
#define SOUND_CDMODE_INIT 4

#define SOUND_INTERNALFASTLOAD_UNKNOWN1 1
#define SOUND_INTERNALFASTLOAD_UNKNOWN4 4
#define SOUND_INTERNALFASTLOAD_UNKNOWN7 7

typedef struct {
    int unknown0;
    int unknown4;
    int loadedSize;
    unsigned int status;
    int unknown16[4];
    char* address;
    int unknown36;
    int fileHandle;
} SOUND_FastLoadInfo;

typedef struct {
    int lsn;
    int size;
    int location;
    int unknown12;
} SOUND_FileInfo;

typedef struct {
    unsigned char unknown0[17];
    unsigned char status;
    unsigned char unknown18[58];
} SOUND_StreamInfo;

typedef struct {
    int unknown0[2];
    unsigned int channels;
    int unknown12;
    int interleave;
    int unknown20;
    int sampleRate;
    int endOffset;
} SOUND_MIHInfo;

typedef struct {
    unsigned int buffer;
    unsigned int bufferSize;
    unsigned int playAddress;
    int unknown12;
} SOUND_PCMStatus;

int SOUND_InitCommands(void);
void SOUND_Reset(void);
int SOUND_FlushIOPCommand(int mode);
void SOUND_RequestStatus(int, int);
int SOUND_IsRPCBusy(void);
void SOUND_SetCDMode(int mode);
void SOUND_UnknownCDMode6(void);
int SOUND_HandleDiscError(void);
void SOUND_SetCommandDoneCallback(int (*callback)(int, int, int, int));

void SOUND_EnableTickCounter(void);
void SOUND_StartTickCheck(void);
int SOUND_HasTickChanged(void);

void SOUND_InitFileSystem(int, int maxFiles, int maxRequests);
void SOUND_FindFile(const char* name);
int SOUND_GetFoundFile(SOUND_FileInfo* info);
void SOUND_AddFile(int file, int lsn, int size, int location, int);
void SOUND_SetFileName(int file, const char* name);
void SOUND_SetFileSection(int file, int offset, int size);
void SOUND_RemoveFile(int file);
int SOUND_LoadFile(int destination, int stream, int file, void* buffer);

void SOUND_InitINTERNALFastLoad(int priority, void* stack, int stackSize);
void SOUND_SetINTERNALFastLoad(int mode);
void SOUND_CloseFastLoad(void);
void SOUND_SetFastLoadCallback(int (*callback)(void));
int SOUND_GetFastLoadInfo(SOUND_FastLoadInfo* info);
void SOUND_SetFastLoadAddress(int stream, void* address);
void SOUND_SetFastLoadNext(int stream);

void SOUND_SetMaxStreamLimit(int numStreams);
int SOUND_AllocateStreamBuffer(int stream, int spuAddress, int iopSize);
void SOUND_SetTransferBuffer(int spuAddress);
int SOUND_PlayStream(int file,
                     int stream,
                     int channel,
                     int volumeLeft,
                     int volumeRight,
                     int pitch,
                     int mode,
                     int adsr1,
                     int adsr2);
void SOUND_StopStream(int stream);
int SOUND_GetStreamInfo(int stream, SOUND_StreamInfo* info);
int SOUND_SetStreamPriority(int stream, int priority);
void SOUND_SetStreamParent_Int(int stream, int track, int interleave);
int SOUND_SetStreamChild_Int(int stream,
                             int parent,
                             int channel,
                             int track,
                             int volumeLeft,
                             int volumeRight,
                             int);
void SOUND_SetMIBEndOffset(int stream, int offset);
int SOUND_GetMIHInfo(const void* header, SOUND_MIHInfo* info, int);

int SOUND_GetPitch(int sampleRate);
void SOUND_SetSampleAddress(int sample, int spuAddress);
void SOUND_RemoveSample(int sample);
int SOUND_PlaySample(int sample, int channel, int volumeLeft, int volumeRight, int pitch, int adsr1, int adsr2);
int SOUND_PlaySampleEx(int sample, int channel, int volumeLeft, int volumeRight, int pitch, int adsr1, int adsr2, int);
int SOUND_IsChannelFree(int channel);
int SOUND_SetChannelVolume(int channel, int volumeLeft, int volumeRight);
void SOUND_SetChannelVolumeSmooth(short channel, short volumeLeft, short volumeRight);
int SOUND_SetChannelPitch(int channel, int pitch);
int SOUND_PauseChannels(int first, int last);
int SOUND_ResumeChannels(int first, int last);
int SOUND_StopChannel(int channel);

int SOUND_TransferDataToIOP(const void* data, unsigned int iopAddress, int size, int wait);
int SOUND_IsTransferBusy(void);

int SOUND_InitPCMPlayBackNoStream(int size, int);
void SOUND_SetPCMMode(int, int);
void SOUND_SetPCMVolume(int volumeLeft, int volumeRight);
void SOUND_StartPCM(void);
void SOUND_StopPCM(void);
void SOUND_GetPCMStatus(SOUND_PCMStatus* status);

#ifdef __cplusplus
}
#endif

#endif
