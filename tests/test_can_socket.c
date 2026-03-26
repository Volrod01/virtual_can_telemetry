#include <asm-generic/errno.h>
#include <assert.h>
#include <linux/can.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "can_socket.h"

// BASIC STATE TESTS

static void test_can_socket_is_open(void)
{
    assert(!can_socket_is_open(NULL));

    can_socket_t ctx = {.fd = -1};
    assert(!can_socket_is_open(&ctx));

    ctx.fd = 3;
    assert(can_socket_is_open(&ctx));

    ctx.fd = 0;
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
    can_socket_t ctx = {.fd = -1};

    int rc = can_socket_set_filters(&ctx, NULL, 0);
    assert(rc == -EINVAL);

    rc = can_socket_set_loopback(&ctx, true);
    assert(rc == -EINVAL);
}

// INTEGRATION TESTS (require vcan0 interface)

static int has_vcan0(void)
{
    return access("/sys/class/net/vcan0", F_OK) == 0;
}

static void test_can_socket_open_close_real(void)
{
    if (!has_vcan0()) {
        printf("    SKIP: vcan0 not available\n");
        return;
    }

    can_socket_t ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.fd = -1;

    int rc = can_socket_open(&ctx, "vcan0");
    assert(rc == 0);
    assert(can_socket_is_open(&ctx));
    assert(strcmp(ctx.ifr.ifr_name, "vcan0") == 0);

    rc = can_socket_close(&ctx);
    assert(rc == 0);
    assert(!can_socket_is_open(&ctx));
}

static void test_can_socket_send_receive(void)
{
    if (!has_vcan0()) {
        printf("    SKIP: vcan0 not available\n");
        return;
    }

    // Open two sockets on vcan0
    can_socket_t tx_ctx, rx_ctx;
    memset(&tx_ctx, 0, sizeof(tx_ctx));
    memset(&rx_ctx, 0, sizeof(rx_ctx));
    tx_ctx.fd = -1;
    rx_ctx.fd = -1;

    assert(can_socket_open(&tx_ctx, "vcan0") == 0);
    assert(can_socket_open(&rx_ctx, "vcan0") == 0);

    // Enable loopback for the receiver to get its own messages
    assert(can_socket_set_loopback(&tx_ctx, true) == 0);
    assert(can_socket_set_loopback(&rx_ctx, true) == 0);

    // Prepare a CAN frame
    struct can_frame tx_frame;
    memset(&tx_frame, 0, sizeof(tx_frame));
    tx_frame.can_id = 0x123;
    tx_frame.can_dlc = 8;
    for (int i = 0; i < 8; i++) {
        tx_frame.data[i] = i;
    }

    // Send the frame
    ssize_t nbytes = can_socket_send(&tx_ctx, &tx_frame);
    assert(nbytes == sizeof(struct can_frame));

    // Receive the frame
    struct can_frame rx_frame;
    memset(&rx_frame, 0, sizeof(rx_frame));
    nbytes = can_socket_receive(&rx_ctx, &rx_frame);
    assert(nbytes == sizeof(struct can_frame));

    // Verify contents
    assert(rx_frame.can_id == tx_frame.can_id);
    assert(rx_frame.can_dlc == tx_frame.can_dlc);
    assert(memcmp(rx_frame.data, tx_frame.data, 8) == 0);

    can_socket_close(&tx_ctx);
    can_socket_close(&rx_ctx);
}

static void test_can_socket_filters(void)
{
    if (!has_vcan0()) {
        printf("    SKIP: vcan0 not available\n");
        return;
    }

    can_socket_t ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.fd = -1;

    assert(can_socket_open(&ctx, "vcan0") == 0);

    // Set filter for specific CAN ID
    struct can_filter filter;
    filter.can_id = 0x100;
    filter.can_mask = CAN_SFF_MASK;

    int rc = can_socket_set_filters(&ctx, &filter, 1);
    assert(rc == 0);

    // Clear filters (accept all)
    rc = can_socket_set_filters(&ctx, NULL, 0);
    assert(rc == 0);

    can_socket_close(&ctx);
}

static void test_can_socket_loopback(void)
{
    if (!has_vcan0()) {
        printf("    SKIP: vcan0 not available\n");
        return;
    }

    can_socket_t ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.fd = -1;

    assert(can_socket_open(&ctx, "vcan0") == 0);

    // Test enabling loopback
    assert(can_socket_set_loopback(&ctx, true) == 0);

    // Test disabling loopback
    assert(can_socket_set_loopback(&ctx, false) == 0);

    can_socket_close(&ctx);
}

static void test_can_socket_invalid_interface(void)
{
    can_socket_t ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.fd = -1;

    int rc = can_socket_open(&ctx, "nonexistent0");
    assert(rc < 0); // Should fail
    assert(!can_socket_is_open(&ctx));
}

static void test_can_socket_send_invalid(void)
{
    if (!has_vcan0()) {
        printf("    SKIP: vcan0 not available\n");
        return;
    }

    can_socket_t ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.fd = -1;

    assert(can_socket_open(&ctx, "vcan0") == 0);

    // NULL frame
    ssize_t nbytes = can_socket_send(&ctx, NULL);
    assert(nbytes == -EINVAL);

    // Closed socket
    can_socket_t closed_ctx = {.fd = -1};
    nbytes = can_socket_send(&closed_ctx, NULL);
    assert(nbytes == -EINVAL);

    can_socket_close(&ctx);
}

static void test_can_socket_receive_invalid(void)
{
    if (!has_vcan0()) {
        printf("    SKIP: vcan0 not available\n");
        return;
    }

    can_socket_t ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.fd = -1;

    assert(can_socket_open(&ctx, "vcan0") == 0);

    // NULL frame
    ssize_t nbytes = can_socket_receive(&ctx, NULL);
    assert(nbytes == -EINVAL);

    // Closed socket
    can_socket_t closed_ctx = {.fd = -1};
    nbytes = can_socket_receive(&closed_ctx, NULL);
    assert(nbytes == -EINVAL);

    can_socket_close(&ctx);
}

static void test_can_socket_various_frame_ids(void)
{
    if (!has_vcan0()) {
        printf("    SKIP: vcan0 not available\n");
        return;
    }

    can_socket_t ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.fd = -1;

    assert(can_socket_open(&ctx, "vcan0") == 0);
    assert(can_socket_set_loopback(&ctx, true) == 0);

    // Test various CAN ID patterns
    uint32_t ids[] = {0x000, 0x001, 0x100, 0x7FF, 0x123, 0x456, 0x789};
    for (size_t i = 0; i < sizeof(ids) / sizeof(ids[0]); i++) {
        struct can_frame tx_frame;
        memset(&tx_frame, 0, sizeof(tx_frame));
        tx_frame.can_id = ids[i];
        tx_frame.can_dlc = 8;

        ssize_t nbytes = can_socket_send(&ctx, &tx_frame);
        assert(nbytes == sizeof(struct can_frame));
    }

    can_socket_close(&ctx);
}

static void test_can_socket_various_dlc(void)
{
    if (!has_vcan0()) {
        printf("    SKIP: vcan0 not available\n");
        return;
    }

    can_socket_t ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.fd = -1;

    assert(can_socket_open(&ctx, "vcan0") == 0);
    assert(can_socket_set_loopback(&ctx, true) == 0);

    // Test various DLC values (0-8)
    for (int dlc = 0; dlc <= 8; dlc++) {
        struct can_frame tx_frame;
        memset(&tx_frame, 0, sizeof(tx_frame));
        tx_frame.can_id = 0x100 + dlc;
        tx_frame.can_dlc = dlc;
        for (int j = 0; j < dlc; j++) {
            tx_frame.data[j] = j;
        }

        ssize_t nbytes = can_socket_send(&ctx, &tx_frame);
        assert(nbytes == sizeof(struct can_frame));
    }

    can_socket_close(&ctx);
}

// MAIN

int main(void)
{
    printf("Running CAN socket tests...\n");

    if (!has_vcan0()) {
        printf("NOTE: vcan0 not available. Integration tests will be skipped.\n");
        printf("Run 'sudo modprobe vcan && sudo ip link add dev vcan0 type vcan && sudo ip link set up vcan0' to enable.\n\n");
    }

    // Basic state tests
    test_can_socket_is_open();
    printf("  can_socket_is_open passed\n");

    test_can_socket_open_invalid_params();
    printf("  can_socket_open_invalid_params passed\n");

    test_can_socket_open_already_open();
    printf("  can_socket_open_already_open passed\n");

    test_can_socket_close_null_and_reset();
    printf("  can_socket_close_null_and_reset passed\n");

    test_can_socket_setters_invalid_context();
    printf("  can_socket_setters_invalid_context passed\n");

    // Integration tests
    test_can_socket_open_close_real();
    printf("  can_socket_open_close_real passed\n");

    test_can_socket_send_receive();
    printf("  can_socket_send_receive passed\n");

    test_can_socket_filters();
    printf("  can_socket_filters passed\n");

    test_can_socket_loopback();
    printf("  can_socket_loopback passed\n");

    test_can_socket_invalid_interface();
    printf("  can_socket_invalid_interface passed\n");

    test_can_socket_send_invalid();
    printf("  can_socket_send_invalid passed\n");

    test_can_socket_receive_invalid();
    printf("  can_socket_receive_invalid passed\n");

    test_can_socket_various_frame_ids();
    printf("  can_socket_various_frame_ids passed\n");

    test_can_socket_various_dlc();
    printf("  can_socket_various_dlc passed\n");

    printf("\nAll CAN socket tests passed!\n");
    return 0;
}
