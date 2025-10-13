#ifndef DEAUTH_H
#define DEAUTH_H

#include "common.h"

void deauth_attack_start(uint8_t *target_mac);
void deauth_attack_stop(void);

#endif