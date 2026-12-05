/*
 * dmlibc_stdio: streams.
 *
 * A FILE is a thin shell around a DMOD SAL handle. The SAL has no buffering, no
 * end-of-file query and no error query, so the shell keeps what <stdio.h> needs
 * on top of it: the end-of-file and error bits and one byte of ungetc().
 */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"
#include "stdio.h"
#include "dmlibc_stdio_internal.h"
#include <limits.h>
#include <string.h>

/* The three standard streams exist for the whole life of the module. */
static FILE g_std[3] =
{
    { DMOD_STDIN,  DMLIBC_FILE_STATIC, -1 },
    { DMOD_STDOUT, DMLIBC_FILE_STATIC, -1 },
    { DMOD_STDERR, DMLIBC_FILE_STATIC, -1 },
};

FILE* __dmlibc_stdstream ( int which )
{
    return (which >= 0 && which < 3) ? &g_std[which] : NULL;
}

/* ---------------------------------------------------------------------------
 *  Open / close
 * ------------------------------------------------------------------------- */

/* The standard streams are SAL pseudo handles; a closed static stream has none. */
static bool handle_is_standard(const void* handle)
{
    return handle == NULL || handle == DMOD_STDIN || handle == DMOD_STDOUT || handle == DMOD_STDERR;
}

static bool mode_is_valid(const char* mode)
{
    return mode != NULL && (mode[0] == 'r' || mode[0] == 'w' || mode[0] == 'a');
}

FILE* fopen ( const char* path, const char* mode )
{
    if (path == NULL || !mode_is_valid(mode))
    {
        return NULL;
    }
    void* handle = Dmod_FileOpen(path, mode);
    if (handle == NULL)
    {
        return NULL;
    }
    FILE* stream = Dmod_Malloc(sizeof(*stream));
    if (stream == NULL)
    {
        Dmod_FileClose(handle);
        return NULL;
    }
    stream->handle = handle;
    stream->flags  = 0;
    stream->unget  = -1;
    return stream;
}

FILE* freopen ( const char* path, const char* mode, FILE* stream )
{
    /* A new mode on the same file cannot be done through the SAL. */
    if (stream == NULL || path == NULL || !mode_is_valid(mode))
    {
        return NULL;
    }
    void* handle = Dmod_FileOpen(path, mode);
    if (handle == NULL)
    {
        /* Like the standard says: the old stream is closed even on failure. */
        fclose(stream);
        return NULL;
    }
    if (!handle_is_standard(stream->handle))
    {
        Dmod_FileClose(stream->handle);
    }
    stream->handle = handle;
    stream->flags &= DMLIBC_FILE_STATIC;
    stream->unget  = -1;
    return stream;
}

int fclose ( FILE* stream )
{
    if (stream == NULL)
    {
        return EOF;
    }
    if (!handle_is_standard(stream->handle))
    {
        Dmod_FileClose(stream->handle);
    }
    if ((stream->flags & DMLIBC_FILE_STATIC) != 0)
    {
        /* The object stays; a later freopen() can reuse it. */
        stream->handle = NULL;
        stream->flags  = DMLIBC_FILE_STATIC | DMLIBC_FILE_ERROR;
        return 0;
    }
    Dmod_Free(stream);
    return 0;
}

int fflush ( FILE* stream )
{
    /* Nothing is buffered here, so there is nothing to push out. */
    (void)stream;
    return 0;
}

/* ---------------------------------------------------------------------------
 *  Blocks
 * ------------------------------------------------------------------------- */

size_t fread ( void* ptr, size_t size, size_t count, FILE* stream )
{
    if (ptr == NULL || stream == NULL || stream->handle == NULL || size == 0 || count == 0)
    {
        return 0;
    }
    if (count > SIZE_MAX / size)
    {
        stream->flags |= DMLIBC_FILE_ERROR;
        return 0;
    }
    size_t items = 0;
    if (stream->unget >= 0)
    {
        /* The pushed back byte comes first; the rest is counted in bytes. */
        size_t total = size * count;
        uint8_t* bytes = ptr;
        bytes[0] = (uint8_t)stream->unget;
        stream->unget = -1;
        size_t got = 1;
        if (total > 1)
        {
            got += Dmod_FileRead(&bytes[1], 1, total - 1, stream->handle);
        }
        items = got / size;
    }
    else
    {
        items = Dmod_FileRead(ptr, size, count, stream->handle);
    }
    if (items < count)
    {
        stream->flags |= DMLIBC_FILE_EOF;
    }
    return items;
}

size_t fwrite ( const void* ptr, size_t size, size_t count, FILE* stream )
{
    if (ptr == NULL || stream == NULL || stream->handle == NULL || size == 0 || count == 0)
    {
        return 0;
    }
    size_t items = Dmod_FileWrite(ptr, size, count, stream->handle);
    if (items < count)
    {
        stream->flags |= DMLIBC_FILE_ERROR;
    }
    return items;
}

/* ---------------------------------------------------------------------------
 *  Characters and lines
 * ------------------------------------------------------------------------- */

int fgetc ( FILE* stream )
{
    if (stream == NULL || stream->handle == NULL)
    {
        return EOF;
    }
    if (stream->unget >= 0)
    {
        int c = stream->unget;
        stream->unget = -1;
        return c;
    }
    uint8_t c = 0;
    if (Dmod_FileRead(&c, 1, 1, stream->handle) != 1)
    {
        stream->flags |= DMLIBC_FILE_EOF;
        return EOF;
    }
    return c;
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
    if (c == EOF || stream == NULL || stream->handle == NULL || stream->unget >= 0)
    {
        return EOF;
    }
    stream->unget  = (uint8_t)c;
    stream->flags &= ~DMLIBC_FILE_EOF;
    return (uint8_t)c;
}

char* fgets ( char* s, int size, FILE* stream )
{
    if (s == NULL || size <= 0 || stream == NULL)
    {
        return NULL;
    }
    int length = 0;
    int c = 0;
    while (length < size - 1 && c != '\n')
    {
        c = fgetc(stream);
        if (c == EOF)
        {
            break;
        }
        s[length++] = (char)c;
    }
    if (length == 0 && c == EOF)
    {
        return NULL;
    }
    s[length] = '\0';
    return s;
}

int fputc ( int c, FILE* stream )
{
    uint8_t byte = (uint8_t)c;
    return fwrite(&byte, 1, 1, stream) == 1 ? byte : EOF;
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
    if (s == NULL)
    {
        return EOF;
    }
    size_t length = strlen(s);
    return (length == 0 || fwrite(s, 1, length, stream) == length) ? 0 : EOF;
}

int puts ( const char* s )
{
    FILE* out = stdout;
    return (fputs(s, out) == 0 && fputc('\n', out) == '\n') ? 0 : EOF;
}

/* ---------------------------------------------------------------------------
 *  Position
 * ------------------------------------------------------------------------- */

int fseeko ( FILE* stream, off_t offset, int whence )
{
    if (stream == NULL || stream->handle == NULL || whence < SEEK_SET || whence > SEEK_END)
    {
        return -1;
    }
    if (stream->unget >= 0 && whence == SEEK_CUR)
    {
        /* The pushed back byte was already read from the file. */
        offset -= 1;
    }
    if (Dmod_FileSeek(stream->handle, offset, whence) != 0)
    {
        stream->flags |= DMLIBC_FILE_ERROR;
        return -1;
    }
    stream->unget  = -1;
    stream->flags &= ~DMLIBC_FILE_EOF;
    return 0;
}

off_t ftello ( FILE* stream )
{
    if (stream == NULL || stream->handle == NULL)
    {
        return -1;
    }
    Dmod_FileOffset_t position = Dmod_FileTell(stream->handle);
    if (position == DMOD_FILE_OFFSET_ERROR)
    {
        return -1;
    }
    return stream->unget >= 0 && position > 0 ? position - 1 : position;
}

int fseek ( FILE* stream, long offset, int whence )
{
    return fseeko(stream, offset, whence);
}

long ftell ( FILE* stream )
{
    off_t position = ftello(stream);
    return (position < 0 || position > LONG_MAX) ? -1L : (long)position;
}

void rewind ( FILE* stream )
{
    if (fseeko(stream, 0, SEEK_SET) == 0 && stream != NULL)
    {
        stream->flags &= ~DMLIBC_FILE_ERROR;
    }
}

int fgetpos ( FILE* stream, fpos_t* pos )
{
    off_t position = ftello(stream);
    if (pos == NULL || position < 0)
    {
        return -1;
    }
    pos->offset = position;
    return 0;
}

int fsetpos ( FILE* stream, const fpos_t* pos )
{
    return pos == NULL ? -1 : fseeko(stream, pos->offset, SEEK_SET);
}

/* ---------------------------------------------------------------------------
 *  State
 * ------------------------------------------------------------------------- */

int feof ( FILE* stream )
{
    return (stream != NULL && (stream->flags & DMLIBC_FILE_EOF) != 0) ? 1 : 0;
}

int ferror ( FILE* stream )
{
    return (stream != NULL && (stream->flags & DMLIBC_FILE_ERROR) != 0) ? 1 : 0;
}

void clearerr ( FILE* stream )
{
    if (stream != NULL)
    {
        stream->flags &= ~(DMLIBC_FILE_EOF | DMLIBC_FILE_ERROR);
    }
}

int setvbuf ( FILE* stream, char* buffer, int mode, size_t size )
{
    /* Streams are unbuffered; only reject what the standard rejects. */
    (void)buffer;
    (void)size;
    return (stream != NULL && (mode == _IOFBF || mode == _IOLBF || mode == _IONBF)) ? 0 : -1;
}

void setbuf ( FILE* stream, char* buffer )
{
    (void)stream;
    (void)buffer;
}

/* ---------------------------------------------------------------------------
 *  Files by name
 * ------------------------------------------------------------------------- */

int remove ( const char* path )
{
    if (path == NULL)
    {
        return -1;
    }
    /* remove() deletes an empty directory too. */
    return (Dmod_FileRemove(path) == 0 || Dmod_RemoveDir(path) == 0) ? 0 : -1;
}

int rename ( const char* old_path, const char* new_path )
{
    return (old_path != NULL && new_path != NULL && Dmod_Rename(old_path, new_path) == 0) ? 0 : -1;
}
