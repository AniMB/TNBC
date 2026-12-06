#pragma once

#include <stdint.h>
#include <stddef.h>
#include "../../config/defaults.h"
#include "../../config/pins.h"

namespace patient_monitor {

/**
 * Interface for SPI Bus Arbitration and safe shared bus access.
 * Enforces single-owner serialization across ECG, Display, and SD Card.
 */
class ISpiBus {
public:
    virtual ~ISpiBus() = default;

    // Initialize SPI pins, default CS states, and bus mutex
    virtual bool begin() = 0;

    // Acquire exclusive access to the shared SPI bus (blocks up to timeout_ms)
    virtual bool lock(uint32_t timeout_ms = 100) = 0;

    // Release exclusive access to the shared SPI bus
    virtual void unlock() = 0;

    // Transfer buffer over SPI with specified chip select
    virtual bool transfer(uint8_t cs_pin, const uint8_t* tx_data, uint8_t* rx_data, size_t len) = 0;
};

/**
 * Official hardware SPI bus implementation for nRF52840 (Arduino SPIClass + FreeRTOS mutex).
 * Uses configurable pin assignments from config/pins.h.
 */
class HardwareSpiBus : public ISpiBus {
public:
    static constexpr size_t MAX_CS_PINS = 8;

    HardwareSpiBus(uint8_t sck_pin = pins::SPI_SCK_PIN,
                   uint8_t mosi_pin = pins::SPI_MOSI_PIN,
                   uint8_t miso_pin = pins::SPI_MISO_PIN,
                   uint32_t clock_hz = config::SPI_DEFAULT_CLOCK_HZ,
                   uint8_t spi_mode = 0);

    bool registerCsPin(uint8_t cs_pin);

    bool begin() override;
    bool lock(uint32_t timeout_ms = 100) override;
    void unlock() override;
    bool transfer(uint8_t cs_pin, const uint8_t* tx_data, uint8_t* rx_data, size_t len) override;

    bool isInitialized() const { return initialized_; }
    bool isLocked() const { return locked_; }
    size_t getTransferCount() const { return transfer_count_; }

    uint8_t getSckPin() const { return sck_pin_; }
    uint8_t getMosiPin() const { return mosi_pin_; }
    uint8_t getMisoPin() const { return miso_pin_; }

private:
    uint8_t sck_pin_;
    uint8_t mosi_pin_;
    uint8_t miso_pin_;
    uint32_t clock_hz_;
    uint8_t spi_mode_;
    uint8_t cs_pins_[MAX_CS_PINS];
    size_t cs_pin_count_;
    void* mutex_handle_;
    bool initialized_;
    bool locked_;
    size_t transfer_count_;
};

} // namespace patient_monitor
