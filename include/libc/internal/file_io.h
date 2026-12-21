#ifndef MSL_FILE_IO_H
#define MSL_FILE_IO_H
#include <revolution/types.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

struct __file_modes {
    u32 open_mode : 2;
    u32 io_mode : 3;
    u32 buffer_mode : 2;
    u32 file_kind : 3;
    u32 file_orientation : 2;
    u32 binary_io : 1;
};

struct __file_state {
    u32 io_state : 3;
    u32 free_buffer : 1;
    u8 eof;
    u8 error;
};

typedef int (*FileSeekFunc)(u32 handle, u32* position, int mode, void* context);
typedef int (*FileIoFunc)(u32 handle, u8* buffer, u32* count, void* context);
typedef int (*FileCloseFunc)(u32 handle);

typedef struct _FILE {
    u32 handle;
    struct __file_modes mode;
    struct __file_state state;
    u8 is_dynamically_allocated;
    u8 char_buffer;
    u8 char_buffer_overflow;
    u8 ungetc_buffer[2];
    u16 ungetwc_buffer[2];
    u32 position;
    u8* buffer;
    u32 buffer_size;
    u8* buffer_ptr;
    u32 buffer_len;
    u32 buffer_alignment;
    u32 saved_buffer_len;
    u32 buffer_pos;
    FileSeekFunc position_proc;
    FileIoFunc read_proc;
    FileIoFunc write_proc;
    FileCloseFunc close_proc;
    void* ref_con;
    struct _FILE* next_file_struct;
} FILE;

#ifdef __cplusplus
}
#endif
#endif
