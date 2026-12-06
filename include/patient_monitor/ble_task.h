#pragma once

#include <stdint.h>
#include "../../config/pins.h"
#include "status_snapshot.h"

namespace patient_monitor {

class BleTask {
public:
    explicit BleTask(uint8_t conn_led_pin = pins::CONN_LED_PIN);

    bool initialize();
    void step();
    bool isConnected() const { return connected_; }
    void setConnected(bool conn) { connected_ = conn; }

    bool transmitStatus(const StatusSnapshot& snapshot);
    uint8_t getConnLedPin() const { return conn_led_pin_; }
    uint32_t getTransmitCount() const { return transmit_counter_; }

private:
    uint8_t conn_led_pin_;
    bool initialized_;
    bool connected_;
    uint32_t transmit_counter_;
};

void startBleTask(void* pvParameters);

} // namespace patient_monitor
