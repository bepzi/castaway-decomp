#ifndef PS2_LIBCDVD_H
#define PS2_LIBCDVD_H

#ifdef __cplusplus
extern "C" {
#endif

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

int sceCdReadClock(sceCdCLOCK*);

#ifdef __cplusplus
}
#endif

#endif
