/* GPWS educacional: lógica determinística, sem alocação dinâmica. */

#include "gpws.h"

#include <limits.h>
#include <math.h>
#include <stddef.h>

static uint32_t gpws_saturating_increment(uint32_t value)
{
    return (value < UINT32_MAX) ? (value + UINT32_C(1)) : UINT32_MAX;
}

static void gpws_add_to_history(gpws_system_t *gpws, int32_t altitude)
{
    gpws->altitude_history[gpws->history_index] = altitude;
    gpws->history_index++;
    if (gpws->history_index >= GPWS_MAX_HISTORY_SAMPLES) {
        gpws->history_index = UINT8_C(0);
    }
    if (gpws->history_count < GPWS_MAX_HISTORY_SAMPLES) {
        gpws->history_count++;
    }
}

static bool gpws_check_rapid_descent_trend(const gpws_system_t *gpws)
{
    uint8_t current_idx;
    uint8_t previous_idx;
    int32_t altitude_diff;

    if (gpws->history_count < UINT8_C(2)) {
        return false;
    }

    current_idx = (gpws->history_index == UINT8_C(0))
                      ? (uint8_t)(GPWS_MAX_HISTORY_SAMPLES - 1)
                      : (uint8_t)(gpws->history_index - 1U);
    previous_idx = (current_idx == UINT8_C(0))
                       ? (uint8_t)(GPWS_MAX_HISTORY_SAMPLES - 1)
                       : (uint8_t)(current_idx - 1U);
    altitude_diff = gpws->altitude_history[previous_idx] -
                    gpws->altitude_history[current_idx];
    return altitude_diff > GPWS_RAPID_TREND_DELTA_M;
}

static bool gpws_validate_sensor_data(const gpws_sensor_data_t *sensor)
{
    if (sensor == NULL) {
        return false;
    }
    /* D-VAL-01 */
    if ((sensor->altitude_above_ground < GPWS_MIN_AGL_M) ||
        (sensor->altitude_above_ground > GPWS_MAX_AGL_M)) {
        return false;
    }
    /* D-VAL-02 */
    if ((!isfinite(sensor->descent_rate_mps)) ||
        (sensor->descent_rate_mps < -GPWS_MAX_VERTICAL_RATE_MPS) ||
        (sensor->descent_rate_mps > GPWS_MAX_VERTICAL_RATE_MPS)) {
        return false;
    }
    /* D-VAL-03 */
    if ((!isfinite(sensor->vertical_velocity_mps)) ||
        (sensor->vertical_velocity_mps < -GPWS_MAX_VERTICAL_RATE_MPS) ||
        (sensor->vertical_velocity_mps > GPWS_MAX_VERTICAL_RATE_MPS)) {
        return false;
    }
    if (sensor->airspeed_knots > GPWS_MAX_AIRSPEED_KNOTS) {
        return false;
    }
    if (sensor->aircraft_phase > GPWS_MAX_AIRCRAFT_PHASE) {
        return false;
    }
    /* D-VAL-04 */
    if ((sensor->terrain_altitude_feet < GPWS_MIN_TERRAIN_ALTITUDE_FT) ||
        (sensor->terrain_altitude_feet > GPWS_MAX_TERRAIN_ALTITUDE_FT)) {
        return false;
    }
    return true;
}

static int32_t gpws_calculate_height_above_terrain(
    int32_t aircraft_altitude_feet,
    int32_t terrain_altitude_feet)
{
    int64_t difference_feet =
        (int64_t)aircraft_altitude_feet - (int64_t)terrain_altitude_feet;
    int64_t height_meters;

    if (difference_feet <= INT64_C(0)) {
        return INT32_C(0);
    }
    height_meters = (difference_feet * INT64_C(3048)) / INT64_C(10000);
    return (int32_t)height_meters;
}

static float gpws_calculate_descent_limit(int32_t altitude_agl)
{
    if (altitude_agl < INT32_C(300)) {
        return 2.0f;
    }
    if (altitude_agl < INT32_C(600)) {
        return 3.0f;
    }
    if (altitude_agl < INT32_C(1000)) {
        return 4.0f;
    }
    return 5.0f;
}

static void gpws_set_sensor_fault(gpws_system_t *gpws)
{
    gpws->sensor_fault = true;
    gpws->fault_code = UINT8_C(1);
    gpws->output.system_state = GPWS_STATE_FAULT;
    gpws->output.alert_level = GPWS_ALERT_CRITICAL;
    gpws->output.alert_reason = GPWS_REASON_SENSOR_FAULT;
    gpws->output.alarm_active = true;
}

void gpws_init(gpws_system_t *gpws)
{
    uint8_t i;

    if (gpws == NULL) {
        return;
    }

    gpws->sensor_data = (gpws_sensor_data_t){0};
    gpws->output = (gpws_output_t){0};
    for (i = UINT8_C(0); i < GPWS_MAX_HISTORY_SAMPLES; i++) {
        gpws->altitude_history[i] = INT32_C(0);
    }
    gpws->history_index = UINT8_C(0);
    gpws->history_count = UINT8_C(0);
    gpws->alert_active_counter = UINT32_C(0);
    gpws->descent_rate_counter = UINT32_C(0);
    gpws->is_initialized = true;
    gpws->sensor_fault = false;
    gpws->fault_code = UINT8_C(0);
    gpws->output.system_state = GPWS_STATE_STANDBY;
}

void gpws_reset(gpws_system_t *gpws)
{
    gpws_init(gpws);
}

bool gpws_check_low_altitude(int32_t altitude_agl)
{
    return altitude_agl <= GPWS_LOW_ALTITUDE_M;
}

bool gpws_check_excessive_descent(float descent_rate, int32_t altitude_agl)
{
    float descent_magnitude = (descent_rate < 0.0f) ? -descent_rate : 0.0f;
    return descent_magnitude > gpws_calculate_descent_limit(altitude_agl);
}

gpws_alert_level_t gpws_determine_alert_level(const gpws_system_t *gpws)
{
    bool low_altitude;
    bool excessive_descent;

    if (gpws == NULL) {
        return GPWS_ALERT_NONE;
    }
    low_altitude = gpws_check_low_altitude(
        gpws->sensor_data.altitude_above_ground);
    excessive_descent = gpws_check_excessive_descent(
        gpws->sensor_data.descent_rate_mps,
        gpws->sensor_data.altitude_above_ground);

    /* D-LEVEL-01 */
    if (low_altitude && excessive_descent) {
        return GPWS_ALERT_CRITICAL;
    }
    if (low_altitude) {
        return GPWS_ALERT_WARNING;
    }
    if (excessive_descent) {
        return GPWS_ALERT_CAUTION;
    }
    return GPWS_ALERT_NONE;
}

void gpws_process(gpws_system_t *gpws, const gpws_sensor_data_t *sensor_data)
{
    bool low_altitude;
    bool excessive_descent;
    bool rapid_descent_trend;

    if (gpws == NULL) {
        return;
    }
    if (!gpws->is_initialized) {
        gpws_set_sensor_fault(gpws);
        return;
    }
    if (!gpws_validate_sensor_data(sensor_data)) {
        gpws_set_sensor_fault(gpws);
        return;
    }

    gpws->sensor_fault = false;
    gpws->fault_code = UINT8_C(0);
    gpws->sensor_data = *sensor_data;
    gpws_add_to_history(gpws, sensor_data->altitude_above_ground);
    gpws->output.height_above_terrain = gpws_calculate_height_above_terrain(
        sensor_data->altitude_feet, sensor_data->terrain_altitude_feet);
    gpws->output.descent_rate_limit =
        gpws_calculate_descent_limit(sensor_data->altitude_above_ground);

    low_altitude = gpws_check_low_altitude(sensor_data->altitude_above_ground);
    excessive_descent = gpws_check_excessive_descent(
        sensor_data->descent_rate_mps, sensor_data->altitude_above_ground);
    rapid_descent_trend = gpws_check_rapid_descent_trend(gpws);

    /* D-PROC-01 */
    if (low_altitude && excessive_descent) {
        gpws->output.system_state = GPWS_STATE_CRITICAL;
        gpws->output.alert_level = GPWS_ALERT_CRITICAL;
        gpws->output.alert_reason = GPWS_REASON_COMBINED;
        gpws->output.alarm_active = true;
        gpws->alert_active_counter =
            gpws_saturating_increment(gpws->alert_active_counter);
    } else if (low_altitude) {
        gpws->output.system_state = GPWS_STATE_WARNING;
        gpws->output.alert_level = GPWS_ALERT_WARNING;
        gpws->output.alert_reason = GPWS_REASON_LOW_ALTITUDE;
        gpws->output.alarm_active = true;
        gpws->alert_active_counter =
            gpws_saturating_increment(gpws->alert_active_counter);
    /* D-PROC-02 */
    } else if (excessive_descent &&
               (sensor_data->altitude_above_ground <
                GPWS_CAUTION_ALTITUDE_M)) {
        gpws->output.system_state = GPWS_STATE_WARNING;
        gpws->output.alert_level = GPWS_ALERT_CAUTION;
        gpws->output.alert_reason = GPWS_REASON_EXCESSIVE_DESCENT_RATE;
        gpws->output.alarm_active = true;
        gpws->descent_rate_counter =
            gpws_saturating_increment(gpws->descent_rate_counter);
    /* D-PROC-03 */
    } else if (rapid_descent_trend &&
               (sensor_data->altitude_above_ground <
                GPWS_TREND_ALERT_ALTITUDE_M)) {
        gpws->output.system_state = GPWS_STATE_WARNING;
        gpws->output.alert_level = GPWS_ALERT_CAUTION;
        gpws->output.alert_reason = GPWS_REASON_EXCESSIVE_DESCENT_RATE;
        gpws->output.alarm_active = true;
    } else {
        gpws->output.system_state = GPWS_STATE_STANDBY;
        gpws->output.alert_level = GPWS_ALERT_NONE;
        gpws->output.alert_reason = GPWS_REASON_NONE;
        gpws->output.alarm_active = false;
        gpws->alert_active_counter = UINT32_C(0);
        gpws->descent_rate_counter = UINT32_C(0);
    }

    if (gpws->output.alarm_active) {
        gpws->output.alert_counter =
            gpws_saturating_increment(gpws->output.alert_counter);
    } else {
        gpws->output.alert_counter = UINT32_C(0);
    }
}

gpws_output_t gpws_get_output(const gpws_system_t *gpws)
{
    return (gpws == NULL) ? (gpws_output_t){0} : gpws->output;
}

gpws_state_t gpws_get_state(const gpws_system_t *gpws)
{
    return (gpws == NULL) ? GPWS_STATE_INIT : gpws->output.system_state;
}

gpws_alert_level_t gpws_get_alert_level(const gpws_system_t *gpws)
{
    return (gpws == NULL) ? GPWS_ALERT_NONE : gpws->output.alert_level;
}

gpws_alert_reason_t gpws_get_alert_reason(const gpws_system_t *gpws)
{
    return (gpws == NULL) ? GPWS_REASON_NONE : gpws->output.alert_reason;
}

bool gpws_is_alarm_active(const gpws_system_t *gpws)
{
    /* D-API-01 */
    return (gpws != NULL) && gpws->output.alarm_active;
}

void gpws_acknowledge_alert(gpws_system_t *gpws)
{
    if (gpws != NULL) {
        gpws->output.alarm_active = false;
        gpws->alert_active_counter = UINT32_C(0);
    }
}

bool gpws_self_test(gpws_system_t *gpws)
{
    if (gpws == NULL) {
        return false;
    }
    /* D-BIT-01 */
    return gpws->is_initialized && (gpws->history_index < GPWS_MAX_HISTORY_SAMPLES) &&
           (gpws->history_count <= GPWS_MAX_HISTORY_SAMPLES);
}

void gpws_inject_fault(gpws_system_t *gpws, uint8_t fault_code)
{
    if (gpws != NULL) {
        gpws_set_sensor_fault(gpws);
        gpws->fault_code = fault_code;
    }
}
