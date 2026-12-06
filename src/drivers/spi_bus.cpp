#include "../../include/patient_monitor/spi_bus.h"

#if defined(ARDUINO) || defined(__arm__)
#include <Arduino.h>
#include <SPI.h>
#include <FreeRTOS.h>
#include <semphr.h>
#endif

namespace patient_monitor {

HardwareSpiBus::HardwareSpiBus(uint8_t sck_pin,
                               uint8_t mosi_pin,
                               uint8_t miso_pin,
                               uint32_t clock_hz,
                               uint8_t spi_mode)
    : sck_pin_(sck_pin),
      mosi_pin_(mosi_pin),
      miso_pin_(miso_pin),
      clock_hz_(clock_hz),
      spi_mode_(spi_mode),
      cs_pins_{},
      cs_pin_count_(0),
      mutex_handle_(nullptr),
      initialized_(false),
      locked_(false),
      transfer_count_(0) {}

bool HardwareSpiBus::registerCsPin(uint8_t cs_pin) {
    if (cs_pin == 0xFF) {
        return false;
    }
    for (size_t i = 0; i < cs_pin_count_; ++i) {
        if (cs_pins_[i] == cs_pin) {
            return true;
        }
    }
    if (cs_pin_count_ >= MAX_CS_PINS) {
        return false;
    }
    cs_pins_[cs_pin_count_++] = cs_pin;
#if defined(ARDUINO) || defined(__arm__)
    if (initialized_) {
        pinMode(cs_pin, OUTPUT);
        digitalWrite(cs_pin, HIGH);
    }
#endif
    return true;
}

bool HardwareSpiBus::begin() {
#if defined(ARDUINO) || defined(__arm__)
    if (mutex_handle_ == nullptr) {
        mutex_handle_ = static_cast<void*>(xSemaphoreCreateMutex());
    }
    if (mutex_handle_ == nullptr) {
        return false;
    }

    for (size_t i = 0; i < cs_pin_count_; ++i) {
        pinMode(cs_pins_[i], OUTPUT);
        digitalWrite(cs_pins_[i], HIGH);
    }

    SPI.setPins(miso_pin_, sck_pin_, mosi_pin_);
    SPI.begin();
#endif
    initialized_ = true;
    locked_ = false;
    return true;
}

bool HardwareSpiBus::lock(uint32_t timeout_ms) {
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

void HardwareSpiBus::unlock() {
#if defined(ARDUINO) || defined(__arm__)
    if (mutex_handle_ != nullptr && locked_) {
        locked_ = false;
        xSemaphoreGive(static_cast<SemaphoreHandle_t>(mutex_handle_));
    }
#else
    locked_ = false;
#endif
}

bool HardwareSpiBus::transfer(uint8_t cs_pin, const uint8_t* tx_data, uint8_t* rx_data, size_t len) {
    if (!initialized_ || !locked_ || cs_pin == 0xFF) {
        return false;
    }
    if (len == 0) {
        return true;
    }

#if defined(ARDUINO) || defined(__arm__)
    uint8_t mode = SPI_MODE0;
    switch (spi_mode_) {
        case 1: mode = SPI_MODE1; break;
        case 2: mode = SPI_MODE2; break;
        case 3: mode = SPI_MODE3; break;
        default: mode = SPI_MODE0; break;
    }

    pinMode(cs_pin, OUTPUT);
    SPI.beginTransaction(SPISettings(clock_hz_, MSBFIRST, mode));
    digitalWrite(cs_pin, LOW);
    SPI.transfer(tx_data, rx_data, len);
    digitalWrite(cs_pin, HIGH);
    SPI.endTransaction();
    transfer_count_++;
    return true;
#else
    (void)tx_data;
    (void)rx_data;
    transfer_count_++;
    return true;
#endif
}

} // namespace patient_monitor
