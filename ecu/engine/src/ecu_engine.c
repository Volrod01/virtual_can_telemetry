#include "../include/ecu_engine.h"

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
#include <time.h>
#include <unistd.h>

#include "../../can_id.h"
#include "../../utils/include/logger.h"

static int engine_socket = -1;
static struct sockaddr_can engine_addr;
static struct ifreq engine_ifr;
static struct can_frame engine_frame;
static int error = 0;
ECU_Engine engine;

static int parse_log_level(const char *value, logger_level_t *out_level)
{
    struct level_entry
    {
        const char *name;
        logger_level_t level;
    };

    static const struct level_entry levels[] = {
        { "debug", LOG_LEVEL_DEBUG }, { "info", LOG_LEVEL_INFO },
        { "warn", LOG_LEVEL_WARN },   { "warning", LOG_LEVEL_WARN },
        { "error", LOG_LEVEL_ERROR }, { "fatal", LOG_LEVEL_FATAL },
        { "off", LOG_LEVEL_OFF }
    };

    for (size_t i = 0; i < sizeof(levels) / sizeof(levels[0]); ++i)
    {
        if (strcasecmp(value, levels[i].name) == 0)
        {
            *out_level = levels[i].level;
            return 0;
        }
    }
    return -1;
}

static void print_usage(const char *progname)
{
    fprintf(stderr,
            "Usage: %s [--log-level <debug|info|warn|error|fatal|off>]\n",
            progname);
}

static int ecu_engine_open_socket(void)
{
    engine_socket = socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (engine_socket < 0)
    {
        error = errno;
        LOG_ERROR("Error while opening socket: %s", strerror(error));
        return error;
    }
    return 0;
}

static int ecu_engine_close_socket(void)
{
    if (engine_socket >= 0)
    {
        if (close(engine_socket) < 0)
        {
            error = errno;
            LOG_ERROR("Error while closing socket: %s", strerror(error));
            return error;
        }
        engine_socket = -1;
    }
    return 0;
}

static int ecu_engine_select_socket(const char *ifname)
{
    strcpy(engine_ifr.ifr_name, ifname);
    if (ioctl(engine_socket, SIOCGIFINDEX, &engine_ifr) < 0)
    {
        error = errno;
        LOG_ERROR("Error in ioctl: %s", strerror(error));
        return error;
    }
    return 0;
}

static int ecu_engine_bind_socket(void)
{
    engine_addr.can_family = AF_CAN;
    engine_addr.can_ifindex = engine_ifr.ifr_ifindex;
    if (bind(engine_socket, (struct sockaddr *)&engine_addr,
             sizeof(engine_addr))
        < 0)
    {
        error = errno;
        LOG_ERROR("Error in socket bind: %s", strerror(error));
        return error;
    }
    return 0;
}

static void ecu_sensor_simulate(ECU_Engine *e, int tick)
{
    // RPM simulation: oscillates between 900 and 1200 RPM
    e->sensors.rpm = 900 + (int)(300 * sin(tick / 20.0));

    // Throttle position simulation: oscillates between 0% and 50%
    e->sensors.throttle_pos = (tick % 100) * 0.5;

    // Coolant temperature simulation: oscillates between 80°C and 90°C
    e->sensors.coolant_temp = 80 + (tick % 10);

    // MAF simulation: simple linear relation with throttle position
    e->sensors.maf = 5.0 + e->sensors.throttle_pos * 0.4;

    // Upstream O2 sensor voltage simulation: oscillates between 0.1V and 0.9V
    e->sensors.o2_upstream = 0.7;
}

static void ecu_internal_calculate(ECU_Engine *e)
{
    // engine load calculation
    e->internal.engine_load = (e->sensors.maf / 20.0) * 100.0;
    if (e->internal.engine_load > 100.0)
        e->internal.engine_load = 100.0;
    LOG_DEBUG("Engine Load: %.2f", e->internal.engine_load);

    // air mass calculation
    e->internal.air_mass = e->sensors.maf * 1000.0 / (e->sensors.rpm / 60.0);
    LOG_DEBUG("Air Mass: %.2f mg/cycle", e->internal.air_mass);

    // target lambda calculation
    e->internal.target_lambda = 1.0;
    LOG_DEBUG("Target Lambda: %.2f", e->internal.target_lambda);

    // current lambda calculation
    e->internal.current_lambda = 14.7 / (e->sensors.o2_upstream * 10.0);
    LOG_DEBUG("Current Lambda: %.2f", e->internal.current_lambda);

    // fuel mass calculation
    e->internal.fuel_mass = e->internal.air_mass / e->internal.current_lambda;
    LOG_DEBUG("Fuel Mass: %.2f mg/cycle", e->internal.fuel_mass);

    // ignition advance calculation
    e->internal.ignition_advance = 10.0 + (e->sensors.rpm / 1000.0) * 5.0;
    if (e->internal.ignition_advance > 30.0)
        e->internal.ignition_advance = 30.0;
    LOG_DEBUG("Ignition Advance: %.2f °BTDC", e->internal.ignition_advance);

    // engine temperature calculation
    e->internal.engine_temp = e->sensors.coolant_temp;
    LOG_DEBUG("Engine Temperature: %.2f °C", e->internal.engine_temp);
}

static void ecu_engine_prepare_can_frame(ECU_Engine *e)
{
    // Example CAN ID for engine data
    engine_frame.can_id = ECU_CAN_ID_ENGINE_DATA;
    engine_frame.can_dlc = 8;

    // Pack RPM (2 bytes)
    engine_frame.data[0] = (e->sensors.rpm >> 8) & 0xFF;
    engine_frame.data[1] = e->sensors.rpm & 0xFF;

    // Pack Throttle Position (1 byte, scaled to 0-255)
    engine_frame.data[2] = (uint8_t)(e->sensors.throttle_pos * 2.55);

    // Pack Coolant Temperature (1 byte, offset by 40 for negative temps)
    engine_frame.data[3] = (uint8_t)(e->sensors.coolant_temp + 40);

    // Pack MAF (2 bytes, scaled to 0-65535)
    uint16_t maf_scaled = (uint16_t)(e->sensors.maf * 100.0);
    engine_frame.data[4] = (maf_scaled >> 8) & 0xFF;
    engine_frame.data[5] = maf_scaled & 0xFF;

    // Pack Upstream O2 Voltage (1 byte, scaled to 0-255)
    engine_frame.data[6] = (uint8_t)(e->sensors.o2_upstream * 255.0);

    // Reserved byte
    engine_frame.data[7] = 0;
}

static int can_send_frame(ECU_Engine *e)
{
    struct can_frame frame = engine_frame;
    LOG_DEBUG("Sending CAN frame with ID: 0x%X", frame.can_id);
    LOG_INFO("Sending CAN frame: ID=0x%X, DLC=%d, Data=[%02X %02X %02X %02X "
             "%02X %02X %02X %02X]",
             engine_frame.can_id, engine_frame.can_dlc, engine_frame.data[0],
             engine_frame.data[1], engine_frame.data[2], engine_frame.data[3],
             engine_frame.data[4], engine_frame.data[5], engine_frame.data[6],
             engine_frame.data[7]);
    int nbytes = write(engine_socket, &frame, sizeof(struct can_frame));
    if (nbytes != sizeof(struct can_frame))
    {
        error = errno;
        LOG_ERROR("Error in CAN frame write: %s", strerror(error));
        return error;
    }
    LOG_INFO("CAN frame sent successfully");
    return 0;
}

static void ecu_engine_task(void)
{
    while (1)
    {
        static int tick = 0;
        LOG_DEBUG("Engine Task Tick: %d", tick);

        ecu_sensor_simulate(&engine, tick);
        ecu_internal_calculate(&engine);

        // Prepare CAN frame
        ecu_engine_prepare_can_frame(&engine);

        // Send CAN frame
        if (can_send_frame(&engine) != 0)
        {
            LOG_ERROR("Failed to send CAN frame");
            break;
        }
        usleep(100); // 10_000Hz
        tick++;
    }
    return;
}

static void ecu_obd_task(void)
{
    // Placeholder for OBD task
    while (1)
    {
        // Simulate OBD data processing
        usleep(100000); // 10 Hz
    }
    return;
}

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
    // Create a CAN socket
    if (ecu_engine_open_socket() != 0)
    {
        return error;
    }
    // Select the CAN interface (e.g., vcan0)
    if (ecu_engine_select_socket("vcan0") != 0)
    {
        goto err;
    }
    // Bind the socket to the CAN interface
    if (ecu_engine_bind_socket() != 0)
    {
        goto err;
    }
    // Simulate engine data transmission
    pthread_t th_engine, th_obd;

    pthread_create(&th_engine, NULL, (void *)ecu_engine_task, NULL);
    pthread_create(&th_obd, NULL, (void *)ecu_obd_task, NULL);

    pthread_join(th_engine, NULL);
    pthread_join(th_obd, NULL);

    // Close the socket
    if (ecu_engine_close_socket() != 0)
    {
        goto err;
    }
    logger_close();
    return 0;
err:
    ecu_engine_close_socket();
    logger_close();
    return error;
}
