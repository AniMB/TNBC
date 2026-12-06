#include <stdint.h>
#include "../../include/patient_monitor/events.h"
#include "../../include/patient_monitor/app.h"

#if defined(ARDUINO) || defined(__arm__)
#include <Arduino.h>
#endif

namespace patient_monitor {

static volatile bool s_bp_button_pressed = false;
static volatile uint64_t s_last_bp_isr_timestamp_us = 0;

void handleBpButtonIsr() {
    s_bp_button_pressed = true;
#if defined(ARDUINO) || defined(__arm__)
    s_last_bp_isr_timestamp_us = static_cast<uint64_t>(micros());
#else
    s_last_bp_isr_timestamp_us++;
#endif
}

bool checkAndClearBpButtonTrigger() {
    if (s_bp_button_pressed) {
        s_bp_button_pressed = false;
        return true;
    }
    return false;
}

} // namespace patient_monitor
