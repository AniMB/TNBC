#pragma once

#include <stdint.h>
#include "../../config/pins.h"

namespace patient_monitor {

class PowerTask {
public:
    explicit PowerTask(uint8_t battery_adc_pin = pins::BATTERY_ADC_PIN);

    bool initialize();
    void step(); // Read battery ADC pin, detect low/critical battery thresholds
    void evaluateMillivolts(uint16_t mv);

    uint8_t getBatteryAdcPin() const { return battery_adc_pin_; }
    uint16_t getBatteryMillivolts() const { return battery_mv_; }
    uint8_t getBatteryPercent() const { return battery_percent_; }
    bool isBatteryCritical() const { return battery_critical_; }

private:
    uint8_t battery_adc_pin_;
    uint16_t battery_mv_;
    uint8_t battery_percent_;
    bool battery_critical_;
};

void startPowerTask(void* pvParameters);

} // namespace patient_monitor
