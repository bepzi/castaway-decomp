#ifndef PS2_LIBMPEG_H
#define PS2_LIBMPEG_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    int width;
    int height;
    int frameCount;
    long pts;
    long dts;
    unsigned long flags;
    long pts2nd;
    long dts2nd;
    unsigned long flags2nd;
    void* sys;
} sceMpeg;

typedef enum
{
    sceMpegCbError = 0,
    sceMpegCbNodata = 1,
    sceMpegCbStopDMA = 2,
    sceMpegCbRestartDMA = 3,
    sceMpegCbBackground = 4,
    sceMpegCbTimeStamp = 5,
    sceMpegCbStr = 6
} sceMpegCbType;

typedef enum
{
    sceMpegStrM2V = 0,
    sceMpegStrIPU = 1,
    sceMpegStrPCM = 2,
    sceMpegStrADPCM = 3,
    sceMpegStrDATA = 4
} sceMpegStrType;

typedef struct
{
    sceMpegCbType type;
} sceMpegCbData;

typedef struct
{
    sceMpegCbType type;
    unsigned char* header;
    unsigned char* data;
    unsigned int len;
    long pts;
    long dts;
} sceMpegCbDataStr;

typedef int (*sceMpegCallback)(sceMpeg* mp, sceMpegCbData* cbdata, void* anyData);

int sceMpegInit(void);
int sceMpegCreate(sceMpeg* mp, unsigned char* work_area, int work_area_size);
int sceMpegDelete(sceMpeg* mp);
int sceMpegReset(sceMpeg* mp);
int sceMpegIsEnd(sceMpeg* mp);
int sceMpegGetPicture(sceMpeg* mp, void* rgb32, int mbcount);
void sceMpegGetPictureAbort(sceMpeg* mp);
int sceMpegDemuxPssRing(sceMpeg* mp, unsigned char* pss, int pss_size, unsigned char* top, int size);
sceMpegCallback sceMpegAddCallback(sceMpeg* mp, sceMpegCbType type, sceMpegCallback callback, void* anyData);
sceMpegCallback sceMpegAddStrCallback(sceMpeg* mp,
                                      sceMpegStrType strType,
                                      int ch,
                                      sceMpegCallback callback,
                                      void* anyData);

#ifdef __cplusplus
}
#endif

#endif
