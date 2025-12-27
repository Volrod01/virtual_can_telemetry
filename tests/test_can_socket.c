#include <asm-generic/errno.h>
#include <assert.h>
#include <stdbool.h>
#include <string.h>

#include "can_socket.h"

static void test_can_socket_is_open(void)
{
    assert(!can_socket_is_open(NULL));

    can_socket_t ctx = { .fd = -1 };
    assert(!can_socket_is_open(&ctx));

    ctx.fd = 3;
    assert(can_socket_is_open(&ctx));
}

static void test_can_socket_open_invalid_params(void)
{
    can_socket_t ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.fd = -1;

    int rc = can_socket_open(NULL, "vcan0");
    assert(rc == -EINVAL);

    rc = can_socket_open(&ctx, NULL);
    assert(rc == -EINVAL);
}

static void test_can_socket_open_already_open(void)
{
    can_socket_t ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.fd = 0;
    strncpy(ctx.ifr.ifr_name, "can0", sizeof(ctx.ifr.ifr_name) - 1);
    ctx.ifr.ifr_name[sizeof(ctx.ifr.ifr_name) - 1] = '\0';

    int rc = can_socket_open(&ctx, "can1");
    assert(rc == -EALREADY);
}

static void test_can_socket_close_null_and_reset(void)
{
    int rc = can_socket_close(NULL);
    assert(rc == -EINVAL);

    can_socket_t ctx;
    memset(&ctx, 0xAB, sizeof(ctx));
    ctx.fd = -1;

    rc = can_socket_close(&ctx);
    assert(rc == 0);
    assert(ctx.fd == -1);

    struct sockaddr_can zero_addr;
    memset(&zero_addr, 0, sizeof(zero_addr));
    assert(memcmp(&ctx.addr, &zero_addr, sizeof(ctx.addr)) == 0);

    struct ifreq zero_ifr;
    memset(&zero_ifr, 0, sizeof(zero_ifr));
    assert(memcmp(&ctx.ifr, &zero_ifr, sizeof(ctx.ifr)) == 0);
}

static void test_can_socket_setters_invalid_context(void)
{
    can_socket_t ctx = { .fd = -1 };

    int rc = can_socket_set_filters(&ctx, NULL, 0);
    assert(rc == -EINVAL);

    rc = can_socket_set_loopback(&ctx, true);
    assert(rc == -EINVAL);
}

int main(void)
{
    test_can_socket_is_open();
    test_can_socket_open_invalid_params();
    test_can_socket_open_already_open();
    test_can_socket_close_null_and_reset();
    test_can_socket_setters_invalid_context();
    return 0;
}
