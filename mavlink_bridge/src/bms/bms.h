#ifndef BMS_H
#define BMS_H

#include <stdint.h>
#include <stdbool.h>
#include <zephyr/device.h>

// Include MAVLink headers for battery status message
#include "mavlink_bridge.h"   // This includes common MAVLink types

typedef struct {
    float pack_voltage;      // V
    float pack_current;      // A (negative = discharge)
    float pack_power;        // W
    float cell_voltages[4];  // V (if BQ76940 is used)
    float temperature;       // °C
    float soc;               // State of Charge (%)
    uint8_t battery_remaining; // %
    bool fault;              // true if protection triggered
    uint8_t fault_reason;    // bitmask: bit0=low voltage, bit1=overcurrent, bit2=overtemp
} bms_data_t;

extern bms_data_t bms;

// Initialisation
bool bms_init(const struct device *i2c_dev);

// Update readings (call at BMS_UPDATE_INTERVAL_MS)
void bms_update(void);

// Protection check (call in main loop)
bool bms_check_faults(void);

// MAVLink telemetry helper
void bms_fill_mavlink_battery_status(mavlink_battery_status_t *status);

#endif // BMS_H
