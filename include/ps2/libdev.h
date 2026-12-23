#ifndef PS2_LIBDEV_H
#define PS2_LIBDEV_H

#ifdef __cplusplus
extern "C" {
#endif

int sceDevVif0Reset(void);
int sceDevVif1Reset(void);
int sceDevVu0Reset(void);
int sceDevVu1Reset(void);
int sceDevGifReset(void);

#ifdef __cplusplus
}
#endif

#endif
