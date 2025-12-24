#include "../include/ecu_gearbox.h"

#include <bits/time.h>
#include <errno.h>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <math.h>
#include <net/if.h>
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

#include "../../can_id.h"
#include "../../utils/include/logger.h"

int main(int argc, char *argv[])
{
    logger_level_t requested_level = LOG_LEVEL_INFO;

    if (logger_parse_args(argc, argv, &requested_level) != 0)
    {
        print_usage(argv[0]);
        return EINVAL;
    }

    if (logger_init(NULL, requested_level) != 0)
    {
        fprintf(stderr, "Failed to initialize logger\n");
        return EIO;
    }
}
