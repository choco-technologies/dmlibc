/*
 * dmlibc_stdio: streams.
 *
 * A FILE* is the DMOD file handle itself (or DMOD_STDIN/OUT/ERR/LOG), so this is
 * only the naming of <stdio.h> over the SAL (Dmod_File*) and dmvfs.
 */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"
#include "dmvfs.h"
#include "stdio.h"

static bool is_std_handle(const void* handle)
{
    return handle == DMOD_STDIN || handle == DMOD_STDOUT || handle == DMOD_STDERR || handle == DMOD_STDLOG;
}

/* Runs a dmvfs query on the file behind a stream (standard streams are resolved first). */
static int query(FILE* stream, int (*function)(void* fp), int unbound)
{
    void* file = Dmod_LockStdio(stream);
    int result = unbound;
    if (file != NULL)
    {
        result = function(file);
    }
    Dmod_UnlockStdio(stream);
    return result;
}

FILE* fopen ( const char* path, const char* mode )
{
    return (path != NULL && mode != NULL) ? Dmod_FileOpen(path, mode) : NULL;
}

int fclose ( FILE* stream )
{
    if (stream == NULL)
    {
        return EOF;
    }
    Dmod_FileClose(stream);
    return 0;
}

int fflush ( FILE* stream )
{
    return (stream == NULL || query(stream, dmvfs_fflush, 0) == 0) ? 0 : EOF;
}

size_t fread ( void* ptr, size_t size, size_t count, FILE* stream )
{
    return (ptr != NULL && stream != NULL) ? Dmod_FileRead(ptr, size, count, stream) : 0;
}

size_t fwrite ( const void* ptr, size_t size, size_t count, FILE* stream )
{
    return (ptr != NULL && stream != NULL) ? Dmod_FileWrite(ptr, size, count, stream) : 0;
}

int fgetc ( FILE* stream )
{
    uint8_t c = 0;
    return (stream != NULL && Dmod_FileRead(&c, 1, 1, stream) == 1) ? c : EOF;
}

int getc ( FILE* stream )
{
    return fgetc(stream);
}

int getchar ( void )
{
    return fgetc(stdin);
}

int ungetc ( int c, FILE* stream )
{
    /* Only a seekable file can take a byte back; the standard streams cannot. */
    if (c == EOF || stream == NULL || is_std_handle(stream) || Dmod_FileSeek(stream, -1, DMOD_SEEK_CUR) != 0)
    {
        return EOF;
    }
    return (uint8_t)c;
}

char* fgets ( char* s, int size, FILE* stream )
{
    return (s != NULL && stream != NULL) ? Dmod_FileReadLine(s, size, stream) : NULL;
}

int fputc ( int c, FILE* stream )
{
    uint8_t byte = (uint8_t)c;
    return (stream != NULL && Dmod_FileWrite(&byte, 1, 1, stream) == 1) ? byte : EOF;
}

int putc ( int c, FILE* stream )
{
    return fputc(c, stream);
}

int putchar ( int c )
{
    return fputc(c, stdout);
}

int fputs ( const char* s, FILE* stream )
{
    if (s == NULL || stream == NULL)
    {
        return EOF;
    }
    size_t length = 0;
    while (s[length] != '\0')
    {
        length++;
    }
    return (length == 0 || Dmod_FileWrite(s, 1, length, stream) == length) ? 0 : EOF;
}

int puts ( const char* s )
{
    return (fputs(s, stdout) == 0 && fputc('\n', stdout) != EOF) ? 0 : EOF;
}

int fseeko ( FILE* stream, off_t offset, int whence )
{
    return (stream != NULL && Dmod_FileSeek(stream, offset, whence) == 0) ? 0 : -1;
}

off_t ftello ( FILE* stream )
{
    return stream != NULL ? Dmod_FileTell(stream) : DMOD_FILE_OFFSET_ERROR;
}

int fseek ( FILE* stream, long offset, int whence )
{
    return fseeko(stream, offset, whence);
}

long ftell ( FILE* stream )
{
    off_t position = ftello(stream);
    return position == DMOD_FILE_OFFSET_ERROR ? -1L : (long)position;
}

void rewind ( FILE* stream )
{
    fseeko(stream, 0, SEEK_SET);
}

int fgetpos ( FILE* stream, fpos_t* pos )
{
    off_t position = ftello(stream);
    if (pos == NULL || position == DMOD_FILE_OFFSET_ERROR)
    {
        return -1;
    }
    pos->offset = position;
    return 0;
}

int fsetpos ( FILE* stream, const fpos_t* pos )
{
    return pos != NULL ? fseeko(stream, pos->offset, SEEK_SET) : -1;
}

int feof ( FILE* stream )
{
    return stream != NULL ? (query(stream, dmvfs_feof, 0) != 0) : 0;
}

int ferror ( FILE* stream )
{
    return stream != NULL ? (query(stream, dmvfs_error, 0) != 0) : 0;
}

int setvbuf ( FILE* stream, char* buffer, int mode, size_t size )
{
    (void)buffer;
    (void)size;
    return (stream != NULL && mode >= _IOFBF && mode <= _IONBF) ? 0 : -1;
}

void setbuf ( FILE* stream, char* buffer )
{
    setvbuf(stream, buffer, buffer != NULL ? _IOFBF : _IONBF, BUFSIZ);
}

int remove ( const char* path )
{
    if (path == NULL)
    {
        return -1;
    }
    return (Dmod_FileRemove(path) == 0 || Dmod_RemoveDir(path) == 0) ? 0 : -1;
}

int rename ( const char* old_path, const char* new_path )
{
    return (old_path != NULL && new_path != NULL && Dmod_Rename(old_path, new_path) == 0) ? 0 : -1;
}
