/* Entry points shared by every dmlibc group: the groups keep no state of their own. */
#define DMOD_ENABLE_REGISTRATION ON
#include "dmod.h"

int dmod_init(const Dmod_Config_t *Config)
{
    (void)Config;
    return 0;
}

int dmod_deinit(void)
{
    return 0;
}
