#include "../../include/patient_monitor/i2c_bus.h"

#if defined(ARDUINO) || defined(__arm__)
#include <Arduino.h>
#include <Wire.h>
#include <FreeRTOS.h>
#include <semphr.h>
#endif

namespace patient_monitor {

HardwareI2cBus::HardwareI2cBus(uint8_t sda_pin, uint8_t scl_pin, uint32_t clock_hz)
    : sda_pin_(sda_pin),
      scl_pin_(scl_pin),
      clock_hz_(clock_hz),
      mutex_handle_(nullptr),
      initialized_(false),
      locked_(false) {}

bool HardwareI2cBus::begin() {
#if defined(ARDUINO) || defined(__arm__)
    if (mutex_handle_ == nullptr) {
        mutex_handle_ = static_cast<void*>(xSemaphoreCreateMutex());
    }
    if (mutex_handle_ == nullptr) {
        return false;
    }

    Wire.setPins(sda_pin_, scl_pin_);
    Wire.begin();
    Wire.setClock(clock_hz_);
#endif
    initialized_ = true;
    locked_ = false;
    return true;
}

bool HardwareI2cBus::lock(uint32_t timeout_ms) {
    if (!initialized_) {
        return false;
    }
#if defined(ARDUINO) || defined(__arm__)
    if (mutex_handle_ == nullptr) {
        return false;
    }
    SemaphoreHandle_t mtx = static_cast<SemaphoreHandle_t>(mutex_handle_);
    if (xSemaphoreTake(mtx, pdMS_TO_TICKS(timeout_ms)) != pdTRUE) {
        return false;
    }
    locked_ = true;
    return true;
#else
    (void)timeout_ms;
    if (locked_) {
        return false;
    }
    locked_ = true;
    return true;
#endif
}

void HardwareI2cBus::unlock() {
#if defined(ARDUINO) || defined(__arm__)
    if (mutex_handle_ != nullptr && locked_) {
        locked_ = false;
        xSemaphoreGive(static_cast<SemaphoreHandle_t>(mutex_handle_));
    }
#else
    locked_ = false;
#endif
}

bool HardwareI2cBus::writeRegister(uint8_t dev_addr, uint8_t reg, const uint8_t* data, size_t len) {
    if (!initialized_ || !locked_) {
        return false;
    }
#if defined(ARDUINO) || defined(__arm__)
    Wire.beginTransmission(dev_addr);
    Wire.write(reg);
    if (data && len > 0) {
        Wire.write(data, len);
    }
    return Wire.endTransmission() == 0;
#else
    (void)dev_addr;
    (void)reg;
    (void)data;
    (void)len;
    return false;
#endif
}

bool HardwareI2cBus::readRegister(uint8_t dev_addr, uint8_t reg, uint8_t* data, size_t len) {
    if (!initialized_ || !locked_ || !data || len == 0) {
        return false;
    }
#if defined(ARDUINO) || defined(__arm__)
    Wire.beginTransmission(dev_addr);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) {
        return false;
    }
    size_t received = Wire.requestFrom(dev_addr, static_cast<uint8_t>(len));
    if (received < len) {
        while (Wire.available()) {
            (void)Wire.read();
        }
        return false;
    }
    for (size_t i = 0; i < len; ++i) {
        int val = Wire.read();
        if (val < 0) {
            return false;
        }
        data[i] = static_cast<uint8_t>(val);
    }
    return true;
#else
    (void)dev_addr;
    (void)reg;
    return false;
#endif
}

} // namespace patient_monitor
