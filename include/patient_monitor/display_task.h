#pragma once

#include <stdint.h>
#include "../../config/pins.h"
#include "spi_bus.h"
#include "status_snapshot.h"

namespace patient_monitor {

class DisplayTask {
public:
    explicit DisplayTask(ISpiBus& spi_bus,
                         uint8_t cs_pin = pins::DISPLAY_CS_PIN,
                         uint8_t dc_pin = pins::DISPLAY_DC_PIN,
                         uint8_t reset_pin = pins::DISPLAY_RESET_PIN);

    bool initialize();
    void step(const StatusSnapshot& snapshot, bool bp_exclusive_active);

    uint8_t getCsPin() const { return cs_pin_; }
    uint8_t getDcPin() const { return dc_pin_; }
    uint8_t getResetPin() const { return reset_pin_; }
    uint32_t getRenderCount() const { return render_count_; }
    uint32_t getDeferredCount() const { return deferred_count_; }

private:
    ISpiBus& spi_bus_;
    uint8_t cs_pin_;
    uint8_t dc_pin_;
    uint8_t reset_pin_;
    uint32_t render_count_;
    uint32_t deferred_count_;
};

void startDisplayTask(void* pvParameters);

} // namespace patient_monitor
