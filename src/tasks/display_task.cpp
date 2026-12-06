#include "../../include/patient_monitor/display_task.h"

#if defined(ARDUINO) || defined(__arm__)
#include <Arduino.h>
#endif

namespace patient_monitor {

DisplayTask::DisplayTask(ISpiBus& spi_bus, uint8_t cs_pin, uint8_t dc_pin, uint8_t reset_pin)
    : spi_bus_(spi_bus),
      cs_pin_(cs_pin),
      dc_pin_(dc_pin),
      reset_pin_(reset_pin),
      render_count_(0),
      deferred_count_(0) {}

bool DisplayTask::initialize() {
#if defined(ARDUINO) || defined(__arm__)
    pinMode(dc_pin_, OUTPUT);
    digitalWrite(dc_pin_, HIGH);
    pinMode(reset_pin_, OUTPUT);
    digitalWrite(reset_pin_, LOW);
    delayMicroseconds(20);
    digitalWrite(reset_pin_, HIGH);
#endif
    return true;
}

void DisplayTask::step(const StatusSnapshot& snapshot, bool bp_exclusive_active) {
    if (bp_exclusive_active) {
        deferred_count_++;
        return;
    }

    if (spi_bus_.lock(20)) {
        const uint8_t frame_payload[4] = {
            static_cast<uint8_t>(snapshot.heart_rate_valid ? (snapshot.heart_rate_bpm & 0xFF) : 0x00),
            static_cast<uint8_t>(snapshot.spo2_valid ? snapshot.spo2_percent : 0x00),
            static_cast<uint8_t>(snapshot.bp_valid ? (snapshot.last_systolic_mmhg & 0xFF) : 0x00),
            snapshot.battery_percent
        };
#if defined(ARDUINO) || defined(__arm__)
        digitalWrite(dc_pin_, HIGH);
#endif
        const bool ok = spi_bus_.transfer(cs_pin_, frame_payload, nullptr, sizeof(frame_payload));
        spi_bus_.unlock();
        if (ok) {
            render_count_++;
        }
    }
}

void startDisplayTask(void* /*pvParameters*/) {
}

} // namespace patient_monitor
