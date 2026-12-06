#include "../../include/patient_monitor/uart_bus.h"

#if defined(ARDUINO) || defined(__arm__)
#include <Arduino.h>
#endif

namespace patient_monitor {

HardwareUartBus::HardwareUartBus(uint8_t rx_pin, uint8_t tx_pin, uint32_t baud)
    : rx_pin_(rx_pin),
      tx_pin_(tx_pin),
      baud_(baud),
      initialized_(false) {}

bool HardwareUartBus::begin() {
#if defined(ARDUINO) || defined(__arm__)
    Serial1.setPins(rx_pin_, tx_pin_);
    Serial1.begin(baud_);
#endif
    initialized_ = true;
    return true;
}

size_t HardwareUartBus::writeBytes(const uint8_t* data, size_t len) {
    if (!initialized_ || !data || len == 0) {
        return 0;
    }
#if defined(ARDUINO) || defined(__arm__)
    return Serial1.write(data, len);
#else
    return 0;
#endif
}

size_t HardwareUartBus::readBytes(uint8_t* data, size_t max_len) {
    if (!initialized_ || !data || max_len == 0) {
        return 0;
    }
#if defined(ARDUINO) || defined(__arm__)
    size_t count = 0;
    while (count < max_len && Serial1.available() > 0) {
        int c = Serial1.read();
        if (c < 0) {
            break;
        }
        data[count++] = static_cast<uint8_t>(c);
    }
    return count;
#else
    return 0;
#endif
}

size_t HardwareUartBus::available() const {
    if (!initialized_) {
        return 0;
    }
#if defined(ARDUINO) || defined(__arm__)
    int avail = Serial1.available();
    return avail > 0 ? static_cast<size_t>(avail) : 0;
#else
    return 0;
#endif
}

} // namespace patient_monitor
