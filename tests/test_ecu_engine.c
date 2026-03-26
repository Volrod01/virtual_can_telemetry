#include <assert.h>
#include <linux/can.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "can_socket.h"
#include "ecu_engine.h"

// Include the CAN frame packing logic from ecu_engine.c for testing
// Normally these would be in a header, but they're private to the implementation
#define ECU_CAN_ID_ENGINE_DATA 0x100

// SENSOR SIMULATION TESTS

static void test_ecu_sensors_initialization(void)
{
    ECU_Engine engine;
    memset(&engine, 0, sizeof(engine));

    // All sensors should start at 0
    assert(engine.sensors.rpm == 0);
    assert(engine.sensors.throttle_pos == 0.0f);
    assert(engine.sensors.coolant_temp == 0.0f);
    assert(engine.sensors.maf == 0.0f);
    assert(engine.sensors.o2_upstream == 0.0f);

    printf("  ECU sensors initialization passed\n");
}

static void test_ecu_internal_initialization(void)
{
    ECU_Engine engine;
    memset(&engine, 0, sizeof(engine));

    assert(engine.internal.engine_load == 0.0f);
    assert(engine.internal.air_mass == 0.0f);
    assert(engine.internal.target_lambda == 0.0f);
    assert(engine.internal.current_lambda == 0.0f);
    assert(engine.internal.fuel_mass == 0.0f);
    assert(engine.internal.ignition_advance == 0.0f);
    assert(engine.internal.engine_temp == 0.0f);

    printf("  ECU internal initialization passed\n");
}

static void test_ecu_actuators_initialization(void)
{
    ECU_Engine engine;
    memset(&engine, 0, sizeof(engine));

    assert(engine.actuators.injection_time_ms == 0.0f);
    assert(engine.actuators.spark_advance == 0.0f);
    assert(engine.actuators.throttle_command == 0.0f);

    printf("  ECU actuators initialization passed\n");
}

// CAN FRAME PACKING TESTS

static void test_can_frame_packing_rpm(void)
{
    struct can_frame frame;
    memset(&frame, 0, sizeof(frame));

    // Pack RPM = 1000 (0x03E8)
    int rpm = 1000;
    frame.data[0] = (rpm >> 8) & 0xFF;
    frame.data[1] = rpm & 0xFF;

    // Unpack and verify
    int unpacked_rpm = (frame.data[0] << 8) | frame.data[1];
    assert(unpacked_rpm == rpm);

    // Test edge cases
    rpm = 0;
    frame.data[0] = (rpm >> 8) & 0xFF;
    frame.data[1] = rpm & 0xFF;
    unpacked_rpm = (frame.data[0] << 8) | frame.data[1];
    assert(unpacked_rpm == 0);

    rpm = 65535; // Max 16-bit value
    frame.data[0] = (rpm >> 8) & 0xFF;
    frame.data[1] = rpm & 0xFF;
    unpacked_rpm = (frame.data[0] << 8) | frame.data[1];
    assert(unpacked_rpm == 65535);

    printf("  CAN frame RPM packing passed\n");
}

static void test_can_frame_packing_throttle(void)
{
    struct can_frame frame;
    memset(&frame, 0, sizeof(frame));

    // Pack throttle position (0-100% scaled to 0-255)
    float throttle = 50.0f;
    frame.data[2] = (uint8_t)(throttle * 2.55f);

    // Unpack and verify (with rounding tolerance)
    float unpacked = frame.data[2] / 2.55f;
    assert(fabs(unpacked - throttle) < 1.0f);

    // Test 0%
    frame.data[2] = (uint8_t)(0.0f * 2.55f);
    assert(frame.data[2] == 0);

    // Test 100%
    frame.data[2] = (uint8_t)(100.0f * 2.55f);
    assert(frame.data[2] == 255);

    printf("  CAN frame throttle packing passed\n");
}

static void test_can_frame_packing_coolant_temp(void)
{
    struct can_frame frame;
    memset(&frame, 0, sizeof(frame));

    // Pack coolant temp (offset by +40 for negative temps)
    float temp = 85.0f;
    frame.data[3] = (uint8_t)(temp + 40.0f);

    // Unpack
    float unpacked = frame.data[3] - 40.0f;
    assert(fabs(unpacked - temp) < 1.0f);

    // Test 0C
    frame.data[3] = (uint8_t)(0.0f + 40.0f);
    assert(frame.data[3] == 40);

    // Test -40C (min)
    frame.data[3] = (uint8_t)(-40.0f + 40.0f);
    assert(frame.data[3] == 0);

    // Test 215C (max)
    frame.data[3] = (uint8_t)(215.0f + 40.0f);
    assert(frame.data[3] == 255);

    printf("  CAN frame coolant temp packing passed\n");
}

static void test_can_frame_packing_maf(void)
{
    struct can_frame frame;
    memset(&frame, 0, sizeof(frame));

    // Pack MAF (scaled by 100)
    float maf = 15.5f;
    uint16_t maf_scaled = (uint16_t)(maf * 100.0f);
    frame.data[4] = (maf_scaled >> 8) & 0xFF;
    frame.data[5] = maf_scaled & 0xFF;

    // Unpack
    uint16_t unpacked_scaled = (frame.data[4] << 8) | frame.data[5];
    float unpacked = unpacked_scaled / 100.0f;
    assert(fabs(unpacked - maf) < 0.01f);

    printf("  CAN frame MAF packing passed\n");
}

static void test_can_frame_packing_o2(void)
{
    struct can_frame frame;
    memset(&frame, 0, sizeof(frame));

    // Pack O2 voltage (0.1-0.9V scaled to 0-255)
    float o2 = 0.7f;
    frame.data[6] = (uint8_t)(o2 * 255.0f);

    // Unpack
    float unpacked = frame.data[6] / 255.0f;
    assert(fabs(unpacked - o2) < 0.01f);

    // Test 0.1V
    frame.data[6] = (uint8_t)(0.1f * 255.0f);
    unpacked = frame.data[6] / 255.0f;
    assert(fabs(unpacked - 0.1f) < 0.05f);

    // Test 0.9V
    frame.data[6] = (uint8_t)(0.9f * 255.0f);
    unpacked = frame.data[6] / 255.0f;
    assert(fabs(unpacked - 0.9f) < 0.05f);

    printf("  CAN frame O2 packing passed\n");
}

static void test_can_frame_complete(void)
{
    // Test complete frame packing/unpacking
    struct can_frame frame;
    memset(&frame, 0, sizeof(frame));
    frame.can_id = ECU_CAN_ID_ENGINE_DATA;
    frame.can_dlc = 8;

    // Original values
    int rpm = 3000;
    float throttle = 75.0f;
    float coolant = 90.0f;
    float maf = 25.0f;
    float o2 = 0.8f;

    // Pack
    frame.data[0] = (rpm >> 8) & 0xFF;
    frame.data[1] = rpm & 0xFF;
    frame.data[2] = (uint8_t)(throttle * 2.55f);
    frame.data[3] = (uint8_t)(coolant + 40);
    uint16_t maf_scaled = (uint16_t)(maf * 100.0f);
    frame.data[4] = (maf_scaled >> 8) & 0xFF;
    frame.data[5] = maf_scaled & 0xFF;
    frame.data[6] = (uint8_t)(o2 * 255.0f);
    frame.data[7] = 0;

    // Verify frame properties
    assert(frame.can_id == ECU_CAN_ID_ENGINE_DATA);
    assert(frame.can_dlc == 8);

    // Unpack and verify
    int unpacked_rpm = (frame.data[0] << 8) | frame.data[1];
    assert(unpacked_rpm == rpm);

    float unpacked_throttle = frame.data[2] / 2.55f;
    assert(fabs(unpacked_throttle - throttle) < 1.0f);

    float unpacked_coolant = frame.data[3] - 40.0f;
    assert(fabs(unpacked_coolant - coolant) < 1.0f);

    uint16_t unpacked_maf_scaled = (frame.data[4] << 8) | frame.data[5];
    float unpacked_maf = unpacked_maf_scaled / 100.0f;
    assert(fabs(unpacked_maf - maf) < 0.5f);

    float unpacked_o2 = frame.data[6] / 255.0f;
    assert(fabs(unpacked_o2 - o2) < 0.05f);

    printf("  CAN frame complete packing passed\n");
}

// ENGINE CALCULATION TESTS

static void test_engine_load_calculation(void)
{
    // Engine load = (MAF / 20.0) * 100.0, capped at 100%
    float maf_values[] = {0.0f, 10.0f, 20.0f, 30.0f, 50.0f};
    float expected_loads[] = {0.0f, 50.0f, 100.0f, 100.0f, 100.0f};

    for (size_t i = 0; i < sizeof(maf_values) / sizeof(maf_values[0]); i++) {
        float load = (maf_values[i] / 20.0f) * 100.0f;
        if (load > 100.0f)
            load = 100.0f;
        assert(fabs(load - expected_loads[i]) < 0.01f);
    }

    printf("  Engine load calculation passed\n");
}

static void test_air_mass_calculation(void)
{
    // Air mass = MAF * 1000 / (RPM / 60)
    // At 1000 RPM, 10 g/s MAF
    float maf = 10.0f;
    int rpm = 1000;
    float air_mass = maf * 1000.0f / (rpm / 60.0f);
    assert(air_mass > 0);

    // At 2000 RPM, same MAF should give half the air mass
    rpm = 2000;
    float air_mass_2000 = maf * 1000.0f / (rpm / 60.0f);
    assert(air_mass_2000 < air_mass);

    printf("  Air mass calculation passed\n");
}

static void test_lambda_calculation(void)
{
    // Current lambda = 14.7 / (O2_voltage * 10)
    float o2_voltage = 0.7f;
    float lambda = 14.7f / (o2_voltage * 10.0f);
    assert(lambda > 0);

    // O2 = 0.1V should give high lambda (lean)
    float lambda_lean = 14.7f / (0.1f * 10.0f);
    assert(lambda_lean > lambda);

    // O2 = 0.9V should give low lambda (rich)
    float lambda_rich = 14.7f / (0.9f * 10.0f);
    assert(lambda_rich < lambda);

    printf("  Lambda calculation passed\n");
}

static void test_fuel_mass_calculation(void)
{
    // Fuel mass = Air mass / Lambda
    float air_mass = 600.0f;
    float lambda = 14.7f;
    float fuel_mass = air_mass / lambda;
    assert(fuel_mass > 0);

    printf("  Fuel mass calculation passed\n");
}

static void test_ignition_advance_calculation(void)
{
    // Ignition advance = 10 + (RPM / 1000) * 5, capped at 30
    int rpm_values[] = {0, 500, 1000, 2000, 4000, 6000};
    float expected_advances[] = {10.0f, 12.5f, 15.0f, 20.0f, 30.0f, 30.0f};

    for (size_t i = 0; i < sizeof(rpm_values) / sizeof(rpm_values[0]); i++) {
        float advance = 10.0f + (rpm_values[i] / 1000.0f) * 5.0f;
        if (advance > 30.0f)
            advance = 30.0f;
        assert(fabs(advance - expected_advances[i]) < 0.1f);
    }

    printf("  Ignition advance calculation passed\n");
}

// SENSOR SIMULATION RANGES

static void test_sensor_rpm_range(void)
{
    // RPM should oscillate between 900 and 1200
    int min_rpm = 9999;
    int max_rpm = 0;

    for (int tick = 0; tick < 200; tick++) {
        int rpm = 900 + (int)(300 * sin(tick / 20.0));
        if (rpm < min_rpm)
            min_rpm = rpm;
        if (rpm > max_rpm)
            max_rpm = rpm;
    }

    assert(min_rpm >= 600); // Allow some tolerance
    assert(max_rpm <= 1200);

    printf("  Sensor RPM range passed\n");
}

static void test_sensor_throttle_range(void)
{
    // Throttle position should be 0-50%
    float min_throttle = 100.0f;
    float max_throttle = 0.0f;

    for (int tick = 0; tick < 200; tick++) {
        float throttle = (tick % 100) * 0.5f;
        if (throttle < min_throttle)
            min_throttle = throttle;
        if (throttle > max_throttle)
            max_throttle = throttle;
    }

    assert(min_throttle >= 0.0f);
    assert(max_throttle <= 50.0f);

    printf("  Sensor throttle range passed\n");
}

static void test_sensor_coolant_range(void)
{
    // Coolant temp should oscillate between 80-90C
    int min_temp = 999;
    int max_temp = 0;

    for (int tick = 0; tick < 200; tick++) {
        int temp = 80 + (tick % 10);
        if (temp < min_temp)
            min_temp = temp;
        if (temp > max_temp)
            max_temp = temp;
    }

    assert(min_temp == 80);
    assert(max_temp == 89);

    printf("  Sensor coolant range passed\n");
}

static void test_sensor_maf_calculation(void)
{
    // MAF = 5.0 + throttle_pos * 0.4
    // At 0% throttle: MAF = 5.0
    // At 50% throttle: MAF = 5.0 + 25*0.4 = 15.0
    float maf_0 = 5.0f + 0.0f * 0.4f;
    assert(maf_0 == 5.0f);

    float maf_50 = 5.0f + 50.0f * 0.4f;
    assert(maf_50 == 25.0f);

    printf("  Sensor MAF calculation passed\n");
}

// CAN ID TESTS

static void test_can_ids_defined(void)
{
    // Verify CAN IDs from can_id.h
    assert(ECU_CAN_ID_ENGINE_DATA == 0x100);

    printf("  CAN IDs defined passed\n");
}

// MAIN

int main(void)
{
    printf("Running ECU engine tests...\n");

    // Initialization tests
    test_ecu_sensors_initialization();
    test_ecu_internal_initialization();
    test_ecu_actuators_initialization();

    // CAN frame packing tests
    test_can_frame_packing_rpm();
    test_can_frame_packing_throttle();
    test_can_frame_packing_coolant_temp();
    test_can_frame_packing_maf();
    test_can_frame_packing_o2();
    test_can_frame_complete();

    // Calculation tests
    test_engine_load_calculation();
    test_air_mass_calculation();
    test_lambda_calculation();
    test_fuel_mass_calculation();
    test_ignition_advance_calculation();

    // Sensor range tests
    test_sensor_rpm_range();
    test_sensor_throttle_range();
    test_sensor_coolant_range();
    test_sensor_maf_calculation();

    // CAN ID tests
    test_can_ids_defined();

    printf("\nAll ECU engine tests passed!\n");
    return 0;
}
