#include "../include/can_socket.h"

#include <errno.h>
#include <linux/can/raw.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "../include/logger.h"

#define CAN_SOCKET_INVALID_FD (-1)

/**
 * @brief Validate the CAN socket context.
 *
 * @param ctx Pointer to the CAN socket context.
 * @return 0 if valid, negative error code otherwise.
 */
static int validate_context(const can_socket_t *ctx)
{
    if (ctx == NULL)
    {
        LOG_ERROR("CAN socket context is NULL");
        return -EINVAL;
    }
    if (ctx->fd == CAN_SOCKET_INVALID_FD)
    {
        LOG_ERROR("CAN socket is not open");
        return -ENOTCONN;
    }
    return 0;
}

/**
 * @brief Reset the CAN socket context to its initial state.
 *
 * @param ctx Pointer to the CAN socket context.
 */
static void reset_context(can_socket_t *ctx)
{
    if (ctx == NULL)
        return;
    ctx->fd = CAN_SOCKET_INVALID_FD;
    memset(&ctx->addr, 0, sizeof(ctx->addr));
    memset(&ctx->ifr, 0, sizeof(ctx->ifr));
}

/**
 * @brief Open a CAN socket on the specified interface.
 *
 * @param ctx Pointer to the CAN socket context.
 * @param ifname Name of the CAN interface (e.g., "can0").
 * @return 0 on success, negative error code on failure.
 */
int can_socket_open(can_socket_t *ctx, const char *ifname)
{
    if (ctx == NULL || ifname == NULL)
    {
        LOG_ERROR("Invalid CAN socket parameters");
        return -EINVAL;
    }

    if (can_socket_is_open(ctx))
    {
        LOG_WARN("CAN socket already open on interface %s", ctx->ifr.ifr_name);
        return -EALREADY;
    }

    reset_context(ctx);

    ctx->fd = socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (ctx->fd < 0)
    {
        int err = -errno;
        LOG_ERROR("Failed to open CAN socket: %s", strerror(errno));
        reset_context(ctx);
        return err;
    }

    memset(&ctx->ifr, 0, sizeof(ctx->ifr));
    strncpy(ctx->ifr.ifr_name, ifname, IFNAMSIZ - 1);
    ctx->ifr.ifr_name[IFNAMSIZ - 1] = '\0';

    if (ioctl(ctx->fd, SIOCGIFINDEX, &ctx->ifr) < 0)
    {
        int err = -errno;
        LOG_ERROR("Failed to resolve interface index for %s: %s", ifname,
                  strerror(errno));
        can_socket_close(ctx);
        return err;
    }

    memset(&ctx->addr, 0, sizeof(ctx->addr));
    ctx->addr.can_family = AF_CAN;
    ctx->addr.can_ifindex = ctx->ifr.ifr_ifindex;

    if (bind(ctx->fd, (struct sockaddr *)&ctx->addr, sizeof(ctx->addr)) < 0)
    {
        int err = -errno;
        LOG_ERROR("Failed to bind CAN socket on %s: %s", ifname,
                  strerror(errno));
        can_socket_close(ctx);
        return err;
    }

    LOG_INFO("CAN socket open on interface %s (index %d)", ctx->ifr.ifr_name,
             ctx->ifr.ifr_ifindex);
    return 0;
}

/**
 * @brief Close the CAN socket.
 *
 * @param ctx Pointer to the CAN socket context.
 * @return 0 on success, negative error code on failure.
 */
int can_socket_close(can_socket_t *ctx)
{
    if (ctx == NULL)
        return -EINVAL;

    if (ctx->fd >= 0)
    {
        if (close(ctx->fd) < 0)
        {
            int err = -errno;
            LOG_ERROR("Failed to close CAN socket: %s", strerror(errno));
            return err;
        }
        ctx->fd = CAN_SOCKET_INVALID_FD;
    }
    memset(&ctx->addr, 0, sizeof(ctx->addr));
    memset(&ctx->ifr, 0, sizeof(ctx->ifr));
    return 0;
}

/**
 * @brief Check if the CAN socket is open.
 *
 * @param ctx Pointer to the CAN socket context.
 * @return true if open, false otherwise.
 */
bool can_socket_is_open(const can_socket_t *ctx)
{
    return ctx != NULL && ctx->fd >= 0;
}

/**
 * @brief Send a CAN frame.
 *
 * @param ctx Pointer to the CAN socket context.
 * @param frame Pointer to the CAN frame to send.
 * @return Number of bytes sent on success, negative error code on failure.
 */
ssize_t can_socket_send(const can_socket_t *ctx, const struct can_frame *frame)
{
    if (validate_context(ctx) != 0 || frame == NULL)
        return -EINVAL;

    ssize_t nbytes = write(ctx->fd, frame, sizeof(struct can_frame));
    if (nbytes != (ssize_t)sizeof(struct can_frame))
    {
        int err = errno;
        LOG_ERROR("Failed to send CAN frame: %s", strerror(err));
        return -err;
    }
    return nbytes;
}

/**
 * @brief Receive a CAN frame.
 *
 * @param ctx Pointer to the CAN socket context.
 * @param frame Pointer to the CAN frame to receive.
 * @return Number of bytes received on success, negative error code on failure.
 */
ssize_t can_socket_receive(const can_socket_t *ctx, struct can_frame *frame)
{
    if (validate_context(ctx) != 0 || frame == NULL)
        return -EINVAL;

    ssize_t nbytes = read(ctx->fd, frame, sizeof(struct can_frame));
    if (nbytes < 0)
    {
        int err = errno;
        LOG_ERROR("Failed to receive CAN frame: %s", strerror(err));
        return -err;
    }
    return nbytes;
}

/**
 * @brief Set CAN filters for the socket.
 *
 * @param ctx Pointer to the CAN socket context.
 * @param filters Pointer to an array of CAN filters.
 * @param filter_count Number of filters in the array.
 * @return 0 on success, negative error code on failure.
 */
int can_socket_set_filters(const can_socket_t *ctx,
                           const struct can_filter *filters,
                           size_t filter_count)
{
    if (validate_context(ctx) != 0)
        return -EINVAL;

    int ret;
    if (filters == NULL || filter_count == 0)
    {
        ret = setsockopt(ctx->fd, SOL_CAN_RAW, CAN_RAW_FILTER, NULL, 0);
    }
    else
    {
        ret = setsockopt(ctx->fd, SOL_CAN_RAW, CAN_RAW_FILTER, filters,
                         filter_count * sizeof(struct can_filter));
    }

    if (ret < 0)
    {
        int err = -errno;
        LOG_ERROR("Failed to configure CAN filters: %s", strerror(errno));
        return err;
    }
    return 0;
}

/**
 * @brief Enable or disable CAN loopback mode.
 *
 * @param ctx Pointer to the CAN socket context.
 * @param enable true to enable loopback, false to disable.
 * @return 0 on success, negative error code on failure.
 */
int can_socket_set_loopback(const can_socket_t *ctx, bool enable)
{
    if (validate_context(ctx) != 0)
        return -EINVAL;

    int loopback = enable ? 1 : 0;
    if (setsockopt(ctx->fd, SOL_CAN_RAW, CAN_RAW_LOOPBACK, &loopback,
                   sizeof(loopback))
        < 0)
    {
        int err = -errno;
        LOG_ERROR("Failed to set CAN loopback mode: %s", strerror(errno));
        return err;
    }
    return 0;
}
