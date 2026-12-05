/* Entry points shared by every dmlibc group: the groups keep no state of their own. */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"

int dmod_init(const Dmod_Config_t *Config)
{
    (void)Config;
    /* Touches one import of the SAL: the tools that read a module for another
     * architecture (todmd) refuse a module that has none, and some groups are pure code. */
    return Dmod_IsFunctionConnected(Dmod_GetUptime) ? 0 : -1;
}

int dmod_deinit(void)
{
    return 0;
}
