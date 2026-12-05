# dmlibc API reference

The functions are exported under their plain libc names; the module that provides
them is the group they belong to.

## dmlibc_stdio (`<stdio.h>`)

`stdin`, `stdout`, `stderr`, `fopen`, `freopen`, `fclose`, `fflush`, `fread`, `fwrite`,
`fgetc`, `getc`, `getchar`, `ungetc`, `fgets`, `fputc`, `putc`, `putchar`, `fputs`, `puts`,
`fseek`, `ftell`, `fseeko`, `ftello`, `rewind`, `fgetpos`, `fsetpos`, `feof`, `ferror`,
`clearerr`, `setvbuf`, `setbuf`, `remove`, `rename`.

## dmlibc_stdio_fmt (`<stdio.h>`)

`printf`, `fprintf`, `sprintf`, `snprintf`, `vprintf`, `vfprintf`, `vsprintf`, `vsnprintf`.
Formatting is done by the SAL (`Dmod_VSnPrintf`): no `%e %g %a`, no `%n`.

## dmlibc_stdio_scan (`<stdio.h>`)

`scanf`, `fscanf`, `sscanf`, `vscanf`, `vfscanf`, `vsscanf`: `d i u o x X c s [set] e E f F g G p n %`,
the `*` flag, a width and the `hh h l ll j z t L` length modifiers. No `%a`.
Floating point is not correctly rounded (a few ulp).
