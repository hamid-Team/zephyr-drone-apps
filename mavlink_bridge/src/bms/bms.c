#include "bms.h"
#include "ina219.h"
#include "bms_config.h"
#include <zephyr/kernel.h>
#include <string.h>

static const struct device *i2c_dev = NULL;
static ina219_config_t ina_config;
static uint64_t last_update = 0;

bms_data_t bms = {0};

bool bms_init(const struct device *i2c_device)
{
    i2c_dev = i2c_device;

    // Initialise INA219
    ina_config.shunt_resistance = BMS_SHUNT_RESISTANCE_OHM;
    ina_config.max_current = BMS_MAX_CURRENT_AMPS;

    if (!ina219_init(i2c_dev, &ina_config)) {
        return false;
    }

    return true;
}

void bms_update(void)
{
    uint64_t now = k_uptime_get();
    if (now - last_update < BMS_UPDATE_INTERVAL_MS) {
        return;
    }
    last_update = now;

    // Read from INA219
    bms.pack_voltage = ina219_read_bus_voltage(i2c_dev);
    bms.pack_current = ina219_read_current(i2c_dev);
    bms.pack_power = ina219_read_power(i2c_dev);

    // Simple voltage-based SoC (for 4S Li-Ion: 16.8V=100%, 12.0V=0%)
    float v_min = 12.0f, v_max = 16.8f;
    float soc = (bms.pack_voltage - v_min) / (v_max - v_min) * 100.0f;
    if (soc < 0) soc = 0;
    if (soc > 100) soc = 100;
    bms.soc = soc;
    bms.battery_remaining = (uint8_t)soc;

    // Fault detection
    bms.fault = false;
    bms.fault_reason = 0;

    if (bms.pack_voltage < BMS_LOW_VOLTAGE_THRESHOLD) {
        bms.fault = true;
        bms.fault_reason |= 0x01;
    }
    if (bms.pack_current > BMS_HIGH_CURRENT_THRESHOLD) {
        bms.fault = true;
        bms.fault_reason |= 0x02;
    }
    // Temperature fault (if temperature sensor is available)
    // if (bms.temperature > BMS_OVER_TEMP_THRESHOLD) {
    //     bms.fault = true;
    //     bms.fault_reason |= 0x04;
    // }
}

bool bms_check_faults(void)
{
    return bms.fault;
}

void bms_fill_mavlink_battery_status(mavlink_battery_status_t *status)
{
    // Zero the struct
    memset(status, 0, sizeof(mavlink_battery_status_t));

    // Fill with BMS data
    status->id = 0;
    status->battery_function = 0;  // 0 = unknown
    status->type = 0;             // 0 = unknown
    status->temperature = 0;      // Not measured (×10 °C)
    // Cell voltages: we only have pack voltage, so put it in first cell
    status->voltages[0] = (uint16_t)(bms.pack_voltage * 1000.0f); // mV
    for (int i = 1; i < 10; i++) {
        status->voltages[i] = 0xFFFF; // Unknown
    }
    status->current_battery = bms.pack_current * -1.0f; // negative = discharge
    status->current_consumed = -1;    // unknown mAh
    status->energy_consumed = -1;     // unknown mWh
    status->battery_remaining = bms.battery_remaining;
    status->time_remaining = -1;
    status->charge_state = MAV_BATTERY_CHARGE_STATE_OK;
    // Extended voltages – not used
    for (int i = 0; i < 10; i++) {
        status->voltages_ext[i] = 0xFFFF;
    }
    status->mode = MAV_BATTERY_MODE_UNKNOWN;
    status->fault_bitmask = 0;
}
