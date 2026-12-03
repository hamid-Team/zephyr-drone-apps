#ifndef INA219_H
#define INA219_H

#include <stdint.h>
#include <stdbool.h>
#include <zephyr/device.h>
#include <zephyr/drivers/i2c.h>

#define INA219_I2C_ADDR 0x44	// was 0x40,0x41 

// Register map
#define INA219_REG_CONFIG    0x00
#define INA219_REG_SHUNT     0x01
#define INA219_REG_BUS       0x02
#define INA219_REG_POWER     0x03
#define INA219_REG_CURRENT   0x04
#define INA219_REG_CALIB     0x05

// Configuration bits
#define INA219_CONFIG_RESET        0x8000
#define INA219_CONFIG_BUS_RANGE    0x2000
#define INA219_CONFIG_PGA_8        0x1800
#define INA219_CONFIG_BADCRES_12BIT 0x0180
#define INA219_CONFIG_MODE_SHUNT_BUS_CONT 0x7000

typedef struct {
    float shunt_resistance;  // Ohms
    float max_current;       // Amps
    float current_lsb;
    float power_lsb;
    uint16_t calib_value;
} ina219_config_t;

bool ina219_init(const struct device *i2c_dev, ina219_config_t *config);
uint16_t ina219_read_register(const struct device *i2c_dev, uint8_t reg);
void ina219_write_register(const struct device *i2c_dev, uint8_t reg, uint16_t value);
float ina219_read_shunt_voltage(const struct device *i2c_dev);
float ina219_read_bus_voltage(const struct device *i2c_dev);
float ina219_read_current(const struct device *i2c_dev);
float ina219_read_power(const struct device *i2c_dev);

#endif // INA219_H
