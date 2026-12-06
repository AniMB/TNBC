#pragma once

#include <stdint.h>
#include "../../config/pins.h"
#include "patient_session.h"

namespace patient_monitor {

class IBpHardware {
public:
    virtual ~IBpHardware() = default;

    virtual bool initialize() = 0;
    virtual int16_t readPressureMmhg() = 0;
    virtual bool setPump(bool enable) = 0;
    virtual bool setValve(bool open) = 0;
    virtual bool hasHardwareFault() = 0;
    virtual void emergencyDeflate() = 0;
};

/**
 * Official hardware BP actuator and pressure driver wired to config/pins.h.
 */
class HardwareBpDriver : public IBpHardware {
public:
    HardwareBpDriver(uint8_t pump_pin = pins::BP_PUMP_ENABLE_PIN,
                     uint8_t valve_pin = pins::BP_VALVE_RELEASE_PIN,
                     uint8_t fault_pin = pins::BP_FAULT_SENSE_PIN,
                     uint8_t pressure_adc_pin = pins::BP_PRESSURE_ADC_PIN);

    bool initialize() override;
    int16_t readPressureMmhg() override;
    bool setPump(bool enable) override;
    bool setValve(bool open) override;
    bool hasHardwareFault() override;
    void emergencyDeflate() override;

    bool isPumpOn() const { return pump_on_; }
    bool isValveOpen() const { return valve_open_; }
    uint8_t getPumpPin() const { return pump_pin_; }
    uint8_t getValvePin() const { return valve_pin_; }
    uint8_t getFaultPin() const { return fault_pin_; }
    uint8_t getPressureAdcPin() const { return pressure_adc_pin_; }

private:
    uint8_t pump_pin_;
    uint8_t valve_pin_;
    uint8_t fault_pin_;
    uint8_t pressure_adc_pin_;
    bool pump_on_;
    bool valve_open_;
    bool fault_latched_;
};

} // namespace patient_monitor
