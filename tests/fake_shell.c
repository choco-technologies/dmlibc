/*
 * dmlibc_fake_shell: the shell of the test of system(), a module with no dependency but the SAL
 * (the tests run one after another and a nested module needs its own dependencies installed).
 * It is called as `<shell> -c <command>` and exits with the number after "exit " in the command, else 0.
 */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"

int main ( int argc, char** argv )
{
    if (argc != 3 || argv[1][0] != '-' || argv[1][1] != 'c' || argv[1][2] != '\0')
    {
        return 100;                         /* not called the way system() calls a shell */
    }
    const char* command = argv[2];
    if (command[0] == 'e' && command[1] == 'x' && command[2] == 'i' && command[3] == 't' && command[4] == ' ')
    {
        int code = 0;
        for (const char* p = command + 5; *p >= '0' && *p <= '9'; p++)
        {
            code = code * 10 + (*p - '0');
        }
        return code;
    }
    return 0;
}
