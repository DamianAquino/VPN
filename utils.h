#ifndef UTILS_H_INCLUDED
#define UTILS_H_INCLUDED

#include <stdarg.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h>
#include <errno.h>
#include <stdbool.h>
#include "vpn.h"

#define LEN_MAX_LOG 512

typedef enum {
    LOG_INFO,
    LOG_WARNING,
    LOG_ERROR,
    LOG_DEBUG
} log_t;

void log_message (log_t, const char*);
void load_config (vpn_config_t);

#endif // UTILS_H_INCLUDED
