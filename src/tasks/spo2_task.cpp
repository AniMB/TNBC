#include "../../include/patient_monitor/spo2_task.h"

#if defined(ARDUINO) || defined(__arm__)
#include <Arduino.h>
#endif

namespace patient_monitor {

namespace {
constexpr uint8_t SPO2_FIFO_DATA_REG = 0x07;
}

Spo2Task::Spo2Task(II2cBus& i2c_bus, uint8_t device_addr, uint8_t int_pin)
    : i2c_bus_(i2c_bus),
      device_addr_(device_addr),
      int_pin_(int_pin),
      sample_count_(0),
      read_error_count_(0),
      latest_sample_() {}

bool Spo2Task::initialize() {
#if defined(ARDUINO) || defined(__arm__)
    if (int_pin_ != 0xFF) {
        pinMode(int_pin_, INPUT_PULLUP);
    }
#endif
    return true;
}

void Spo2Task::step() {
    if (!i2c_bus_.lock(10)) {
        read_error_count_++;
        return;
    }

    uint8_t raw[6] = {0};
    const bool ok = i2c_bus_.readRegister(device_addr_, SPO2_FIFO_DATA_REG, raw, sizeof(raw));
    i2c_bus_.unlock();

    if (!ok) {
        read_error_count_++;
        return;
    }

#if defined(ARDUINO) || defined(__arm__)
    const uint64_t timestamp_us = static_cast<uint64_t>(micros());
#else
    const uint64_t timestamp_us = 40000ULL * sample_count_;
#endif

    const uint32_t red_raw =
        ((static_cast<uint32_t>(raw[0]) << 16) |
         (static_cast<uint32_t>(raw[1]) << 8) |
          static_cast<uint32_t>(raw[2])) & 0x03FFFFU;
    const uint32_t ir_raw =
        ((static_cast<uint32_t>(raw[3]) << 16) |
         (static_cast<uint32_t>(raw[4]) << 8) |
          static_cast<uint32_t>(raw[5])) & 0x03FFFFU;

    latest_sample_.envelope = SampleEnvelope(
        1, 1,
        timestamp_us,
        sample_count_,
        QualityFlags::VALID
    );
    latest_sample_.red_raw = red_raw;
    latest_sample_.ir_raw = ir_raw;
    latest_sample_.confidence_percent = (red_raw > 0 && ir_raw > 0) ? 100 : 0;

    sample_count_++;
}

bool Spo2Task::getLatestSample(Spo2Sample& sample) {
    if (sample_count_ == 0) {
        return false;
    }
    sample = latest_sample_;
    return true;
}

void startSpo2Task(void* /*pvParameters*/) {
}

} // namespace patient_monitor
