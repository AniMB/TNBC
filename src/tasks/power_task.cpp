#include "../../include/patient_monitor/power_task.h"

#if defined(ARDUINO) || defined(__arm__)
#include <Arduino.h>
#endif

namespace patient_monitor {

PowerTask::PowerTask(uint8_t battery_adc_pin)
    : battery_adc_pin_(battery_adc_pin),
      battery_mv_(0),
      battery_percent_(0),
      battery_critical_(false) {}

bool PowerTask::initialize() {
#if defined(ARDUINO) || defined(__arm__)
    if (battery_adc_pin_ != 0xFF) {
        pinMode(battery_adc_pin_, INPUT);
        analogReadResolution(12);
    }
#endif
    return true;
}

void PowerTask::evaluateMillivolts(uint16_t mv) {
    battery_mv_ = mv;
    if (battery_mv_ < 3300) {
        battery_critical_ = true;
        battery_percent_ = 5;
    } else if (battery_mv_ < 3600) {
        battery_critical_ = false;
        battery_percent_ = 25;
    } else {
        battery_critical_ = false;
        battery_percent_ = 85;
    }
}

void PowerTask::step() {
#if defined(ARDUINO) || defined(__arm__)
    if (battery_adc_pin_ != 0xFF) {
        const uint32_t raw = static_cast<uint32_t>(analogRead(battery_adc_pin_));
        // 3.3V ADC reference with 12-bit resolution (0..4095) and 2:1 resistor divider
        const uint16_t mv = static_cast<uint16_t>((raw * 3300UL * 2UL) / 4095UL);
        evaluateMillivolts(mv);
    }
#endif
}

void startPowerTask(void* /*pvParameters*/) {
}

} // namespace patient_monitor
