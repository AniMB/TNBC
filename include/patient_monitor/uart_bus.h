#pragma once

#include <stdint.h>
#include <stddef.h>
#include "../../config/defaults.h"
#include "../../config/pins.h"

namespace patient_monitor {

/**
 * Interface for hardware UART communication.
 */
class IUartBus {
public:
    virtual ~IUartBus() = default;

    virtual bool begin() = 0;
    virtual size_t writeBytes(const uint8_t* data, size_t len) = 0;
    virtual size_t readBytes(uint8_t* data, size_t max_len) = 0;
    virtual size_t available() const = 0;
};

/**
 * Official hardware UART (Serial1) driver for nRF52840 using pins from config/pins.h.
 */
class HardwareUartBus : public IUartBus {
public:
    HardwareUartBus(uint8_t rx_pin = pins::UART_RX_PIN,
                    uint8_t tx_pin = pins::UART_TX_PIN,
                    uint32_t baud = config::UART_DEFAULT_BAUD);

    bool begin() override;
    size_t writeBytes(const uint8_t* data, size_t len) override;
    size_t readBytes(uint8_t* data, size_t max_len) override;
    size_t available() const override;

    bool isInitialized() const { return initialized_; }
    uint8_t getRxPin() const { return rx_pin_; }
    uint8_t getTxPin() const { return tx_pin_; }

private:
    uint8_t rx_pin_;
    uint8_t tx_pin_;
    uint32_t baud_;
    bool initialized_;
};

} // namespace patient_monitor
