/*
 * dmlibc: the base module.
 *
 * It holds no code of its own. It carries the headers (<stdio.h> & co) and the
 * generated *_defs.h of every group, so that an application can simply
 * dmod_link_modules(app dmlibc) and call what it needs; the .dmd of the application
 * then lists only the groups whose functions it really uses.
 */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"

int dmod_init(const Dmod_Config_t *Config)
{
    (void)Config;
    /* Touches one import of the SAL: the tools that read a module for another
     * architecture (todmd) refuse a module that has none. */
    return Dmod_IsFunctionConnected(Dmod_GetUptime) ? 0 : -1;
}

int dmod_deinit(void)
{
    return 0;
}
