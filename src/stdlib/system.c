/*
 * dmlibc_stdlib_system: system() - runs "<shell> -c <command>", where the shell is the module named by
 * the DMOD_SHELL environment variable (the one console starts on a terminal: dmell).
 */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"
#include "dmosi.h"
#include "stdlib.h"
#include "errno.h"

#define DMLIBC_SHELL_ENV    "DMOD_SHELL"

/* The shell as a process of its own, when there is not enough stack to run it in the caller's thread. */
static int spawn_and_wait ( const char* shell, int argc, char** argv )
{
    if (!Dmod_IsFunctionConnected((void*)Dmod_SpawnModule))
    {
        return -ENOMEM;
    }
    int pid = Dmod_SpawnModule(shell, argc, argv, NULL);
    if (pid < 0)
    {
        return pid;
    }
    dmosi_process_t process = dmosi_process_find_by_id((dmosi_process_id_t)pid);
    if (process == NULL)
    {
        return -ESRCH;
    }
    dmosi_process_wait(process, -1);
    int status = dmosi_process_get_exit_status(process);
    dmosi_process_destroy(process);
    return status;
}

int system ( const char* command )
{
    const char* shell = Dmod_GetEnv(DMLIBC_SHELL_ENV);
    if (command == NULL)
    {
        return (shell != NULL && shell[0] != '\0') ? 1 : 0;        /* is there a shell */
    }
    if (shell == NULL || shell[0] == '\0')
    {
        errno = ENOENT;
        return -1;
    }

    char* argv[3] = { (char*)shell, (char*)"-c", (char*)command };
    int status = Dmod_RunModule(shell, 3, argv);
    if (status == -ENOMEM)
    {
        status = spawn_and_wait(shell, 3, argv);
    }
    /* The status as wait() reports it: the exit code in the second byte. A negative one is an error
     * of the shell (or of its start): all that is left of it is that the command did not succeed. */
    return (status < 0 ? 1 : (status & 0xFF)) << 8;
}
