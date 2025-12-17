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

    for (int i = 1; i < argc; ++i)
    {
        if (strcmp(argv[i], "--log-level") == 0)
        {
            if (i + 1 >= argc)
            {
                print_usage(argv[0]);
                return EINVAL;
            }
            logger_level_t parsed_level;
            if (parse_log_level(argv[i + 1], &parsed_level) != 0)
            {
                fprintf(stderr, "Invalid log level: %s\n", argv[i + 1]);
                print_usage(argv[0]);
                return EINVAL;
            }
            requested_level = parsed_level;
            ++i;
        }
        else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0)
        {
            print_usage(argv[0]);
            return 0;
        }
        else
        {
            fprintf(stderr, "Unknown argument: %s\n", argv[i]);
            print_usage(argv[0]);
            return EINVAL;
        }
    }

    if (logger_init(NULL, requested_level) != 0)
    {
        fprintf(stderr, "Failed to initialize logger\n");
        return EIO;
    }
}
