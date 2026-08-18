#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "gpws.h"
#include "unity.h"

static gpws_system_t gpws;

static gpws_sensor_data_t valid_sensor(void)
{
    gpws_sensor_data_t sensor = {
        .altitude_feet = INT32_C(5000),
        .altitude_above_ground = INT32_C(1500),
        .descent_rate_mps = -1.0f,
        .vertical_velocity_mps = -1.0f,
        .airspeed_knots = UINT32_C(200),
        .aircraft_phase = UINT8_C(2),
        .landing_gear_down = false,
        .flaps_deployed = false,
        .terrain_altitude_feet = INT32_C(0)
    };
    return sensor;
}

void setUp(void)
{
    (void)memset(&gpws, 0, sizeof(gpws));
    gpws_init(&gpws);
}

void tearDown(void)
{
}

void test_initialization_reset_and_null_safety(void)
{
    gpws_init(NULL);
    gpws_reset(NULL);
    TEST_ASSERT_EQUAL_INT(GPWS_STATE_STANDBY, gpws.output.system_state);
    TEST_ASSERT_TRUE(gpws.is_initialized);
    TEST_ASSERT_EQUAL_INT(0, gpws.history_count);
    gpws_inject_fault(&gpws, UINT8_C(9));
    gpws_reset(&gpws);
    TEST_ASSERT_EQUAL_INT(GPWS_STATE_STANDBY, gpws.output.system_state);
    TEST_ASSERT_FALSE(gpws.sensor_fault);
}

void test_process_null_and_uninitialized(void)
{
    gpws_sensor_data_t sensor = valid_sensor();
    gpws_process(NULL, &sensor);
    gpws_process(&gpws, NULL);
    TEST_ASSERT_EQUAL_INT(GPWS_STATE_FAULT, gpws.output.system_state);
    gpws_reset(&gpws);
    gpws.is_initialized = false;
    gpws_process(&gpws, &sensor);
    TEST_ASSERT_EQUAL_INT(GPWS_REASON_SENSOR_FAULT, gpws.output.alert_reason);
}

void test_sensor_validation_altitude_mcdc(void)
{
    gpws_sensor_data_t sensor = valid_sensor();
    sensor.altitude_above_ground = GPWS_MIN_AGL_M - INT32_C(1);
    gpws_process(&gpws, &sensor);
    TEST_ASSERT_TRUE(gpws.sensor_fault);
    gpws_reset(&gpws);
    sensor = valid_sensor();
    sensor.altitude_above_ground = GPWS_MAX_AGL_M + INT32_C(1);
    gpws_process(&gpws, &sensor);
    TEST_ASSERT_TRUE(gpws.sensor_fault);
    gpws_reset(&gpws);
    sensor = valid_sensor();
    sensor.altitude_above_ground = GPWS_MIN_AGL_M;
    gpws_process(&gpws, &sensor);
    TEST_ASSERT_FALSE(gpws.sensor_fault);
    gpws_reset(&gpws);
    sensor.altitude_above_ground = GPWS_MAX_AGL_M;
    gpws_process(&gpws, &sensor);
    TEST_ASSERT_FALSE(gpws.sensor_fault);
}

void test_sensor_validation_descent_rate_mcdc(void)
{
    gpws_sensor_data_t sensor = valid_sensor();
    sensor.descent_rate_mps = NAN;
    gpws_process(&gpws, &sensor);
    TEST_ASSERT_TRUE(gpws.sensor_fault);
    gpws_reset(&gpws);
    sensor = valid_sensor();
    sensor.descent_rate_mps = -101.0f;
    gpws_process(&gpws, &sensor);
    TEST_ASSERT_TRUE(gpws.sensor_fault);
    gpws_reset(&gpws);
    sensor = valid_sensor();
    sensor.descent_rate_mps = 101.0f;
    gpws_process(&gpws, &sensor);
    TEST_ASSERT_TRUE(gpws.sensor_fault);
    gpws_reset(&gpws);
    sensor = valid_sensor();
    sensor.descent_rate_mps = 100.0f;
    gpws_process(&gpws, &sensor);
    TEST_ASSERT_FALSE(gpws.sensor_fault);
}

void test_sensor_validation_vertical_rate_mcdc(void)
{
    gpws_sensor_data_t sensor = valid_sensor();
    sensor.vertical_velocity_mps = INFINITY;
    gpws_process(&gpws, &sensor);
    TEST_ASSERT_TRUE(gpws.sensor_fault);
    gpws_reset(&gpws);
    sensor = valid_sensor();
    sensor.vertical_velocity_mps = -101.0f;
    gpws_process(&gpws, &sensor);
    TEST_ASSERT_TRUE(gpws.sensor_fault);
    gpws_reset(&gpws);
    sensor = valid_sensor();
    sensor.vertical_velocity_mps = 101.0f;
    gpws_process(&gpws, &sensor);
    TEST_ASSERT_TRUE(gpws.sensor_fault);
    gpws_reset(&gpws);
    sensor = valid_sensor();
    sensor.vertical_velocity_mps = -100.0f;
    gpws_process(&gpws, &sensor);
    TEST_ASSERT_FALSE(gpws.sensor_fault);
}

void test_sensor_validation_other_ranges(void)
{
    gpws_sensor_data_t sensor = valid_sensor();
    sensor.airspeed_knots = GPWS_MAX_AIRSPEED_KNOTS + UINT32_C(1);
    gpws_process(&gpws, &sensor);
    TEST_ASSERT_TRUE(gpws.sensor_fault);
    gpws_reset(&gpws);
    sensor = valid_sensor();
    sensor.aircraft_phase = GPWS_MAX_AIRCRAFT_PHASE + UINT8_C(1);
    gpws_process(&gpws, &sensor);
    TEST_ASSERT_TRUE(gpws.sensor_fault);
    gpws_reset(&gpws);
    sensor = valid_sensor();
    sensor.terrain_altitude_feet = GPWS_MIN_TERRAIN_ALTITUDE_FT - INT32_C(1);
    gpws_process(&gpws, &sensor);
    TEST_ASSERT_TRUE(gpws.sensor_fault);
    gpws_reset(&gpws);
    sensor = valid_sensor();
    sensor.terrain_altitude_feet = GPWS_MAX_TERRAIN_ALTITUDE_FT + INT32_C(1);
    gpws_process(&gpws, &sensor);
    TEST_ASSERT_TRUE(gpws.sensor_fault);
}

void test_sensor_validation_other_boundaries(void)
{
    gpws_sensor_data_t sensor = valid_sensor();
    sensor.airspeed_knots = GPWS_MAX_AIRSPEED_KNOTS;
    sensor.aircraft_phase = GPWS_MAX_AIRCRAFT_PHASE;
    sensor.terrain_altitude_feet = GPWS_MIN_TERRAIN_ALTITUDE_FT;
    gpws_process(&gpws, &sensor);
    TEST_ASSERT_FALSE(gpws.sensor_fault);
    sensor.terrain_altitude_feet = GPWS_MAX_TERRAIN_ALTITUDE_FT;
    gpws_process(&gpws, &sensor);
    TEST_ASSERT_FALSE(gpws.sensor_fault);
}

void test_low_altitude_boundaries(void)
{
    TEST_ASSERT_TRUE(gpws_check_low_altitude(INT32_C(300)));
    TEST_ASSERT_FALSE(gpws_check_low_altitude(INT32_C(301)));
}

void test_descent_limit_boundaries(void)
{
    TEST_ASSERT_TRUE(gpws_check_excessive_descent(-2.1f, INT32_C(299)));
    TEST_ASSERT_FALSE(gpws_check_excessive_descent(-3.0f, INT32_C(300)));
    TEST_ASSERT_TRUE(gpws_check_excessive_descent(-3.1f, INT32_C(599)));
    TEST_ASSERT_FALSE(gpws_check_excessive_descent(-4.0f, INT32_C(600)));
    TEST_ASSERT_TRUE(gpws_check_excessive_descent(-4.1f, INT32_C(999)));
    TEST_ASSERT_FALSE(gpws_check_excessive_descent(-5.0f, INT32_C(1000)));
    TEST_ASSERT_FALSE(gpws_check_excessive_descent(10.0f, INT32_C(100)));
}

void test_decision_low_and_excessive_mcdc(void)
{
    gpws_sensor_data_t sensor = valid_sensor();
    sensor.altitude_above_ground = INT32_C(250);
    sensor.descent_rate_mps = -3.0f;
    gpws_process(&gpws, &sensor); /* T,T -> true */
    TEST_ASSERT_EQUAL_INT(GPWS_STATE_CRITICAL, gpws.output.system_state);
    gpws_reset(&gpws);
    sensor.descent_rate_mps = -1.0f;
    gpws_process(&gpws, &sensor); /* T,F -> false */
    TEST_ASSERT_EQUAL_INT(GPWS_ALERT_WARNING, gpws.output.alert_level);
    gpws_reset(&gpws);
    sensor.altitude_above_ground = INT32_C(600);
    sensor.descent_rate_mps = -5.0f;
    gpws_process(&gpws, &sensor); /* F,T -> false */
    TEST_ASSERT_EQUAL_INT(GPWS_ALERT_CAUTION, gpws.output.alert_level);
}

void test_decision_excessive_and_caution_altitude_mcdc(void)
{
    gpws_sensor_data_t sensor = valid_sensor();
    sensor.altitude_above_ground = INT32_C(600);
    sensor.descent_rate_mps = -5.0f;
    gpws_process(&gpws, &sensor); /* T,T -> true */
    TEST_ASSERT_EQUAL_INT(GPWS_ALERT_CAUTION, gpws.output.alert_level);
    gpws_reset(&gpws);
    sensor.descent_rate_mps = -1.0f;
    gpws_process(&gpws, &sensor); /* F,T -> false */
    TEST_ASSERT_EQUAL_INT(GPWS_ALERT_NONE, gpws.output.alert_level);
    gpws_reset(&gpws);
    sensor.altitude_above_ground = INT32_C(1000);
    sensor.descent_rate_mps = -6.0f;
    gpws_process(&gpws, &sensor); /* T,F -> false */
    TEST_ASSERT_EQUAL_INT(GPWS_ALERT_NONE, gpws.output.alert_level);
}

void test_decision_trend_and_altitude_mcdc(void)
{
    gpws_sensor_data_t sensor = valid_sensor();
    sensor.altitude_above_ground = INT32_C(1500);
    gpws_process(&gpws, &sensor); /* F,T -> false */
    TEST_ASSERT_EQUAL_INT(GPWS_STATE_STANDBY, gpws.output.system_state);
    sensor.altitude_above_ground = INT32_C(1400);
    gpws_process(&gpws, &sensor); /* T,T -> true */
    TEST_ASSERT_EQUAL_INT(GPWS_ALERT_CAUTION, gpws.output.alert_level);

    gpws_reset(&gpws);
    sensor.altitude_above_ground = INT32_C(2100);
    gpws_process(&gpws, &sensor);
    sensor.altitude_above_ground = INT32_C(2000);
    gpws_process(&gpws, &sensor); /* T,F -> false */
    TEST_ASSERT_EQUAL_INT(GPWS_STATE_STANDBY, gpws.output.system_state);
}

void test_history_wrap_and_count(void)
{
    gpws_sensor_data_t sensor = valid_sensor();
    int32_t sample;
    for (sample = INT32_C(0); sample < INT32_C(11); sample++) {
        sensor.altitude_above_ground = INT32_C(4000) + sample;
        gpws_process(&gpws, &sensor);
    }
    TEST_ASSERT_EQUAL_INT(1, gpws.history_index);
    TEST_ASSERT_EQUAL_INT(GPWS_MAX_HISTORY_SAMPLES, gpws.history_count);
}

void test_height_above_terrain(void)
{
    gpws_sensor_data_t sensor = valid_sensor();
    sensor.altitude_feet = INT32_C(5000);
    sensor.terrain_altitude_feet = INT32_C(1000);
    gpws_process(&gpws, &sensor);
    TEST_ASSERT_EQUAL_INT(1219, gpws.output.height_above_terrain);
    sensor.altitude_feet = INT32_C(500);
    sensor.terrain_altitude_feet = INT32_C(1000);
    gpws_process(&gpws, &sensor);
    TEST_ASSERT_EQUAL_INT(0, gpws.output.height_above_terrain);
}

void test_alert_counters_and_saturation(void)
{
    gpws_sensor_data_t sensor = valid_sensor();
    sensor.altitude_above_ground = INT32_C(250);
    sensor.descent_rate_mps = -1.0f;
    gpws.alert_active_counter = UINT32_MAX;
    gpws.output.alert_counter = UINT32_MAX;
    gpws_process(&gpws, &sensor);
    TEST_ASSERT_EQUAL_INT(UINT32_MAX, gpws.alert_active_counter);
    TEST_ASSERT_EQUAL_INT(UINT32_MAX, gpws.output.alert_counter);

    gpws_reset(&gpws);
    sensor.altitude_above_ground = INT32_C(600);
    sensor.descent_rate_mps = -5.0f;
    gpws.descent_rate_counter = UINT32_MAX;
    gpws_process(&gpws, &sensor);
    TEST_ASSERT_EQUAL_INT(UINT32_MAX, gpws.descent_rate_counter);
}

void test_normal_resets_counters_and_fault_recovers(void)
{
    gpws_sensor_data_t sensor = valid_sensor();
    gpws_inject_fault(&gpws, UINT8_C(7));
    gpws.alert_active_counter = UINT32_C(2);
    gpws.descent_rate_counter = UINT32_C(3);
    gpws.output.alert_counter = UINT32_C(4);
    gpws_process(&gpws, &sensor);
    TEST_ASSERT_FALSE(gpws.sensor_fault);
    TEST_ASSERT_EQUAL_INT(0, gpws.fault_code);
    TEST_ASSERT_EQUAL_INT(0, gpws.alert_active_counter);
    TEST_ASSERT_EQUAL_INT(0, gpws.descent_rate_counter);
    TEST_ASSERT_EQUAL_INT(0, gpws.output.alert_counter);
}

void test_determine_alert_level_and_null(void)
{
    TEST_ASSERT_EQUAL_INT(GPWS_ALERT_NONE, gpws_determine_alert_level(NULL));
    gpws.sensor_data.altitude_above_ground = INT32_C(250);
    gpws.sensor_data.descent_rate_mps = -3.0f;
    TEST_ASSERT_EQUAL_INT(GPWS_ALERT_CRITICAL, gpws_determine_alert_level(&gpws));
    gpws.sensor_data.descent_rate_mps = -1.0f;
    TEST_ASSERT_EQUAL_INT(GPWS_ALERT_WARNING, gpws_determine_alert_level(&gpws));
    gpws.sensor_data.altitude_above_ground = INT32_C(600);
    gpws.sensor_data.descent_rate_mps = -5.0f;
    TEST_ASSERT_EQUAL_INT(GPWS_ALERT_CAUTION, gpws_determine_alert_level(&gpws));
    gpws.sensor_data.descent_rate_mps = -1.0f;
    TEST_ASSERT_EQUAL_INT(GPWS_ALERT_NONE, gpws_determine_alert_level(&gpws));
}

void test_getters_and_acknowledgement(void)
{
    gpws_sensor_data_t sensor = valid_sensor();
    gpws_output_t output;
    sensor.altitude_above_ground = INT32_C(250);
    gpws_process(&gpws, &sensor);
    output = gpws_get_output(&gpws);
    TEST_ASSERT_EQUAL_INT(GPWS_STATE_WARNING, output.system_state);
    TEST_ASSERT_EQUAL_INT(GPWS_STATE_WARNING, gpws_get_state(&gpws));
    TEST_ASSERT_EQUAL_INT(GPWS_ALERT_WARNING, gpws_get_alert_level(&gpws));
    TEST_ASSERT_EQUAL_INT(GPWS_REASON_LOW_ALTITUDE, gpws_get_alert_reason(&gpws));
    TEST_ASSERT_TRUE(gpws_is_alarm_active(&gpws));
    gpws_acknowledge_alert(&gpws);
    TEST_ASSERT_FALSE(gpws_is_alarm_active(&gpws));
    gpws_acknowledge_alert(NULL);
    TEST_ASSERT_EQUAL_INT(GPWS_STATE_INIT, gpws_get_state(NULL));
    TEST_ASSERT_EQUAL_INT(GPWS_ALERT_NONE, gpws_get_alert_level(NULL));
    TEST_ASSERT_EQUAL_INT(GPWS_REASON_NONE, gpws_get_alert_reason(NULL));
    TEST_ASSERT_FALSE(gpws_is_alarm_active(NULL));
    output = gpws_get_output(NULL);
    TEST_ASSERT_EQUAL_INT(GPWS_STATE_INIT, output.system_state);
}

void test_fault_injection_and_null(void)
{
    gpws_inject_fault(NULL, UINT8_C(1));
    gpws_inject_fault(&gpws, UINT8_C(42));
    TEST_ASSERT_EQUAL_INT(GPWS_STATE_FAULT, gpws.output.system_state);
    TEST_ASSERT_EQUAL_INT(42, gpws.fault_code);
    TEST_ASSERT_TRUE(gpws.output.alarm_active);
}

void test_self_test_mcdc(void)
{
    TEST_ASSERT_FALSE(gpws_self_test(NULL));
    TEST_ASSERT_TRUE(gpws_self_test(&gpws));
    gpws.is_initialized = false;
    TEST_ASSERT_FALSE(gpws_self_test(&gpws));
    gpws.is_initialized = true;
    gpws.history_index = GPWS_MAX_HISTORY_SAMPLES;
    TEST_ASSERT_FALSE(gpws_self_test(&gpws));
    gpws.history_index = UINT8_C(0);
    gpws.history_count = GPWS_MAX_HISTORY_SAMPLES + UINT8_C(1);
    TEST_ASSERT_FALSE(gpws_self_test(&gpws));
}

int main(void)
{
    struct test_case tests[] = {
        {"initialization/reset/null", test_initialization_reset_and_null_safety},
        {"process null/uninitialized", test_process_null_and_uninitialized},
        {"validation altitude MC/DC", test_sensor_validation_altitude_mcdc},
        {"validation descent MC/DC", test_sensor_validation_descent_rate_mcdc},
        {"validation vertical MC/DC", test_sensor_validation_vertical_rate_mcdc},
        {"validation other ranges", test_sensor_validation_other_ranges},
        {"validation boundaries", test_sensor_validation_other_boundaries},
        {"low altitude boundaries", test_low_altitude_boundaries},
        {"descent limit boundaries", test_descent_limit_boundaries},
        {"D1 low and excessive", test_decision_low_and_excessive_mcdc},
        {"D2 excessive and altitude", test_decision_excessive_and_caution_altitude_mcdc},
        {"D3 trend and altitude", test_decision_trend_and_altitude_mcdc},
        {"history wrap", test_history_wrap_and_count},
        {"height above terrain", test_height_above_terrain},
        {"counter saturation", test_alert_counters_and_saturation},
        {"normal recovery", test_normal_resets_counters_and_fault_recovers},
        {"determine alert", test_determine_alert_level_and_null},
        {"getters/ack", test_getters_and_acknowledgement},
        {"fault injection", test_fault_injection_and_null},
        {"self test MC/DC", test_self_test_mcdc}
    };
    int number_of_tests = (int)(sizeof(tests) / sizeof(tests[0]));
    int i;

    for (i = 0; i < number_of_tests; i++) {
        setUp();
        printf("[%02d/%02d] %s\n", i + 1, number_of_tests, tests[i].name);
        tests[i].func();
        tearDown();
    }
    unity_print_summary();
    return (test_failed == 0) ? 0 : 1;
}
