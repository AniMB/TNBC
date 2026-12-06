#pragma once

#include <stdint.h>
#include "../../config/pins.h"
#include "i2c_bus.h"
#include "patient_session.h"

namespace patient_monitor {

class Spo2Task {
public:
    Spo2Task(II2cBus& i2c_bus,
             uint8_t device_addr = pins::SPO2_I2C_ADDR,
             uint8_t int_pin = pins::SPO2_INT_PIN);

    bool initialize();
    void step();
    bool getLatestSample(Spo2Sample& sample);

    uint8_t getDeviceAddr() const { return device_addr_; }
    uint8_t getIntPin() const { return int_pin_; }
    uint32_t getSampleCount() const { return sample_count_; }
    uint32_t getReadErrorCount() const { return read_error_count_; }

private:
    II2cBus& i2c_bus_;
    uint8_t device_addr_;
    uint8_t int_pin_;
    uint32_t sample_count_;
    uint32_t read_error_count_;
    Spo2Sample latest_sample_;
};

void startSpo2Task(void* pvParameters);

} // namespace patient_monitor
