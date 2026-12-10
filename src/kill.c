#include "kill.h"

#include <stddef.h>

int kill_seconds(const Kill *kill)
{
    if (kill == NULL || kill->damage_per_second <= 0) {
        return -1;
    }
    return kill->health / kill->damage_per_second;
}
