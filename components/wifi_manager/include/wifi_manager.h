#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <stdbool.h>

void wifi_manager_init(void);

bool wifi_manager_is_connected(void);

void wifi_manager_wait_for_ip(void);

#endif