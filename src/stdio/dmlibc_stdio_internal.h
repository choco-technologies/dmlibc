#ifndef DMLIBC_STDIO_INTERNAL_H
#define DMLIBC_STDIO_INTERNAL_H

/* Bits of FILE::flags, shared by the stdio modules. */
#define DMLIBC_FILE_EOF     0x01u   /* a read ran out of data */
#define DMLIBC_FILE_ERROR   0x02u   /* a write or a seek failed */
#define DMLIBC_FILE_STATIC  0x04u   /* stdin/stdout/stderr: never freed */

#endif /* DMLIBC_STDIO_INTERNAL_H */
