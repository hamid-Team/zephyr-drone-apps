#ifndef BMS_CONFIG_H
#define BMS_CONFIG_H

// INA219 hardware settings
#define BMS_SHUNT_RESISTANCE_OHM      0.1f      // 0.1Ω typical
#define BMS_MAX_CURRENT_AMPS          3.2f      // max expected current

// Protection thresholds
#define BMS_LOW_VOLTAGE_THRESHOLD     12.0f     // V (for 4S: 3.0V/cell)
#define BMS_HIGH_CURRENT_THRESHOLD    2.5f      // A
#define BMS_OVER_TEMP_THRESHOLD       60.0f     // °C (if temperature sensor available)

// BMS update rate
#define BMS_UPDATE_INTERVAL_MS        100       // 10 Hz

#endif // BMS_CONFIG_H
