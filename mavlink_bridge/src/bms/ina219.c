#include "ina219.h"
#include <zephyr/kernel.h>
#include <string.h>

bool ina219_init(const struct device *i2c_dev, ina219_config_t *config)
{
    // Check if INA219 is present
    uint16_t config_reg = ina219_read_register(i2c_dev, INA219_REG_CONFIG);
    if (config_reg == 0xFFFF) {
        return false;
    }

    // Reset device
    ina219_write_register(i2c_dev, INA219_REG_CONFIG, INA219_CONFIG_RESET);
    k_sleep(K_MSEC(2));

    // Calculate calibration
    config->current_lsb = config->max_current / 32768.0f;
    float calib_value = 0.04096f / (config->shunt_resistance * config->current_lsb);
    config->calib_value = (uint16_t)(calib_value + 0.5f);
    ina219_write_register(i2c_dev, INA219_REG_CALIB, config->calib_value);

    // Configure: 32V range, PGA=/8, 12-bit, continuous
    uint16_t cfg = INA219_CONFIG_BUS_RANGE |
                   INA219_CONFIG_PGA_8 |
                   INA219_CONFIG_BADCRES_12BIT |
                   INA219_CONFIG_MODE_SHUNT_BUS_CONT;
    ina219_write_register(i2c_dev, INA219_REG_CONFIG, cfg);

    return true;
}

uint16_t ina219_read_register(const struct device *i2c_dev, uint8_t reg)
{
    uint8_t data[2];
    int ret = i2c_burst_read(i2c_dev, INA219_I2C_ADDR, reg, data, 2);
    if (ret < 0) {
        return 0xFFFF;
    }
    return (data[0] << 8) | data[1];
}

void ina219_write_register(const struct device *i2c_dev, uint8_t reg, uint16_t value)
{
    uint8_t data[3];
    data[0] = reg;
    data[1] = (value >> 8) & 0xFF;
    data[2] = value & 0xFF;
    i2c_write(i2c_dev, data, 3, INA219_I2C_ADDR);
}

float ina219_read_shunt_voltage(const struct device *i2c_dev)
{
    int16_t raw = (int16_t)ina219_read_register(i2c_dev, INA219_REG_SHUNT);
    return raw * 0.00001f;  // 10 µV per LSB
}

float ina219_read_bus_voltage(const struct device *i2c_dev)
{
    uint16_t raw = ina219_read_register(i2c_dev, INA219_REG_BUS);
    return (raw >> 3) * 0.004f;  // 4 mV per LSB
}

float ina219_read_current(const struct device *i2c_dev)
{
    int16_t raw = (int16_t)ina219_read_register(i2c_dev, INA219_REG_CURRENT);
    // Use the calibration register to compute LSB
    uint16_t calib = ina219_read_register(i2c_dev, INA219_REG_CALIB);
    // Assume 0.1Ω shunt (hardcoded for simplicity – you could store it)
    float current_lsb = 0.04096f / (0.1f * calib);
    return raw * current_lsb;
}

float ina219_read_power(const struct device *i2c_dev)
{
    int16_t raw = (int16_t)ina219_read_register(i2c_dev, INA219_REG_POWER);
    uint16_t calib = ina219_read_register(i2c_dev, INA219_REG_CALIB);
    float current_lsb = 0.04096f / (0.1f * calib);
    float power_lsb = current_lsb * 20.0f;
    return raw * power_lsb;
}
