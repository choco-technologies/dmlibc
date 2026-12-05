# dmlibc API reference

The functions are exported under their plain libc names; the module that provides
them is the group they belong to.

## dmlibc_stdio (`<stdio.h>`)

`stdin`, `stdout`, `stderr`, `stdlog` (macros for `DMOD_STDIN/OUT/ERR/LOG`), `fopen`, `fclose`, `fflush`, `fread`, `fwrite`,
`fgetc`, `getc`, `getchar`, `ungetc`, `fgets`, `fputc`, `putc`, `putchar`, `fputs`, `puts`,
`fseek`, `ftell`, `fseeko`, `ftello`, `rewind`, `fgetpos`, `fsetpos`, `feof`, `ferror`,
`setvbuf`, `setbuf`, `remove`, `rename`.

## dmlibc_stdio_fmt (`<stdio.h>`)

`printf`, `fprintf`, `sprintf`, `snprintf`, `vprintf`, `vfprintf`, `vsprintf`, `vsnprintf`.
Formatting is done by the SAL (`Dmod_VFPrintf`, `Dmod_VSnPrintf`).

## dmlibc_stdio_scan (`<stdio.h>`)

`scanf`, `sscanf`, `vscanf`, `vsscanf` - the SAL scanner (`Dmod_Vsscanf`, `Dmod_Vscanf`), strings and stdin only.
