#pragma once

#include <stdint.h>
#include <stddef.h>
#include "../../config/defaults.h"
#include "../../config/pins.h"

namespace patient_monitor {

/**
 * Interface for I2C Bus Arbitration and register-level device communication.
 */
class II2cBus {
public:
    virtual ~II2cBus() = default;

    virtual bool begin() = 0;
    virtual bool lock(uint32_t timeout_ms = 100) = 0;
    virtual void unlock() = 0;

    virtual bool writeRegister(uint8_t dev_addr, uint8_t reg, const uint8_t* data, size_t len) = 0;
    virtual bool readRegister(uint8_t dev_addr, uint8_t reg, uint8_t* data, size_t len) = 0;
};

/**
 * Official hardware I2C (TWI) bus implementation for nRF52840 (Arduino TwoWire + FreeRTOS mutex).
 * Uses configurable pin assignments from config/pins.h.
 */
class HardwareI2cBus : public II2cBus {
public:
    HardwareI2cBus(uint8_t sda_pin = pins::I2C_SDA_PIN,
                   uint8_t scl_pin = pins::I2C_SCL_PIN,
                   uint32_t clock_hz = config::I2C_DEFAULT_CLOCK_HZ);

    bool begin() override;
    bool lock(uint32_t timeout_ms = 100) override;
    void unlock() override;

    bool writeRegister(uint8_t dev_addr, uint8_t reg, const uint8_t* data, size_t len) override;
    bool readRegister(uint8_t dev_addr, uint8_t reg, uint8_t* data, size_t len) override;

    bool isInitialized() const { return initialized_; }
    bool isLocked() const { return locked_; }
    uint8_t getSdaPin() const { return sda_pin_; }
    uint8_t getSclPin() const { return scl_pin_; }

private:
    uint8_t sda_pin_;
    uint8_t scl_pin_;
    uint32_t clock_hz_;
    void* mutex_handle_;
    bool initialized_;
    bool locked_;
};

} // namespace patient_monitor
