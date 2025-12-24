
#ifndef ECU_UTILS_CAN_SOCKET_H
#define ECU_UTILS_CAN_SOCKET_H

#include <linux/can.h>
#include <net/if.h>
#include <stdbool.h>
#include <stddef.h>
#include <sys/socket.h>
#include <sys/types.h>

typedef struct
{
    int fd;
    struct sockaddr_can addr;
    struct ifreq ifr;
} can_socket_t;

int can_socket_open(can_socket_t *ctx, const char *ifname);
int can_socket_close(can_socket_t *ctx);
bool can_socket_is_open(const can_socket_t *ctx);
ssize_t can_socket_send(const can_socket_t *ctx, const struct can_frame *frame);
ssize_t can_socket_receive(const can_socket_t *ctx, struct can_frame *frame);
int can_socket_set_filters(const can_socket_t *ctx,
                           const struct can_filter *filters,
                           size_t filter_count);
int can_socket_set_loopback(const can_socket_t *ctx, bool enable);

#endif
