#include "../../include/patient_monitor/bp.h"
#include "../../include/patient_monitor/app.h"
#include "../../include/patient_monitor/events.h"
#include "../../config/pins.h"
#include <stdint.h>

#if defined(ARDUINO) || defined(__arm__)
#include <Arduino.h>
#endif

namespace patient_monitor {

bool checkAndClearBpButtonTrigger();

HardwareBpDriver::HardwareBpDriver(uint8_t pump_pin,
                                   uint8_t valve_pin,
                                   uint8_t fault_pin,
                                   uint8_t pressure_adc_pin)
    : pump_pin_(pump_pin),
      valve_pin_(valve_pin),
      fault_pin_(fault_pin),
      pressure_adc_pin_(pressure_adc_pin),
      pump_on_(false),
      valve_open_(true),
      fault_latched_(false) {}

bool HardwareBpDriver::initialize() {
#if defined(ARDUINO) || defined(__arm__)
    if (pump_pin_ != 0xFF) {
        pinMode(pump_pin_, OUTPUT);
    }
    if (valve_pin_ != 0xFF) {
        pinMode(valve_pin_, OUTPUT);
    }
    if (fault_pin_ != 0xFF) {
        pinMode(fault_pin_, INPUT);
    }
    if (pressure_adc_pin_ != 0xFF) {
        pinMode(pressure_adc_pin_, INPUT);
        analogReadResolution(12);
    }
#endif
    emergencyDeflate();
    return true;
}

int16_t HardwareBpDriver::readPressureMmhg() {
#if defined(ARDUINO) || defined(__arm__)
    if (pressure_adc_pin_ == 0xFF) {
        return 0;
    }
    const int raw = analogRead(pressure_adc_pin_);
    return static_cast<int16_t>((raw * 300L) / 4095L);
#else
    return 0;
#endif
}

bool HardwareBpDriver::setPump(bool enable) {
    if (hasHardwareFault() && enable) {
        emergencyDeflate();
        return false;
    }
    pump_on_ = enable;
#if defined(ARDUINO) || defined(__arm__)
    if (pump_pin_ != 0xFF) {
        digitalWrite(pump_pin_, enable ? HIGH : LOW);
    }
#endif
    return true;
}

bool HardwareBpDriver::setValve(bool open) {
    valve_open_ = open;
#if defined(ARDUINO) || defined(__arm__)
    if (valve_pin_ != 0xFF) {
        digitalWrite(valve_pin_, open ? HIGH : LOW);
    }
#endif
    return true;
}

bool HardwareBpDriver::hasHardwareFault() {
#if defined(ARDUINO) || defined(__arm__)
    if (fault_pin_ != 0xFF && digitalRead(fault_pin_) == HIGH) {
        fault_latched_ = true;
    }
#endif
    return fault_latched_;
}

void HardwareBpDriver::emergencyDeflate() {
    pump_on_ = false;
    valve_open_ = true;
#if defined(ARDUINO) || defined(__arm__)
    if (pump_pin_ != 0xFF) {
        digitalWrite(pump_pin_, LOW);
    }
    if (valve_pin_ != 0xFF) {
        digitalWrite(valve_pin_, HIGH);
    }
#endif
}

enum class BpState : uint8_t {
    IDLE = 0,
    CHECK_SAFETY,
    PREPARING,
    INFLATING,
    MEASURING,
    DEFLATING,
    COMPLETE,
    FAULT
};

class BpWorker {
public:
    explicit BpWorker(IBpHardware& hardware, ModeCoordinator& coordinator)
        : hardware_(hardware), coordinator_(coordinator), state_(BpState::IDLE), step_counter_(0) {}

    BpState getState() const { return state_; }

    void step() {
        switch (state_) {
            case BpState::IDLE:
                if (checkAndClearBpButtonTrigger()) {
                    state_ = BpState::CHECK_SAFETY;
                }
                break;

            case BpState::CHECK_SAFETY:
                if (hardware_.hasHardwareFault()) {
                    hardware_.emergencyDeflate();
                    state_ = BpState::FAULT;
                    break;
                }
                if (!coordinator_.requestMode(SystemMode::BP_PREPARE)) {
                    state_ = BpState::IDLE;
                    break;
                }
                step_counter_ = 0;
                state_ = BpState::PREPARING;
                break;

            case BpState::PREPARING:
                step_counter_++;
                if (step_counter_ >= 2) {
                    if (coordinator_.requestMode(SystemMode::BP_ACTIVE)) {
                        hardware_.setValve(false);
                        hardware_.setPump(true);
                        state_ = BpState::INFLATING;
                        step_counter_ = 0;
                    } else {
                        state_ = BpState::FAULT;
                    }
                }
                break;

            case BpState::INFLATING:
                if (hardware_.hasHardwareFault()) {
                    hardware_.emergencyDeflate();
                    coordinator_.requestMode(SystemMode::BP_RECOVER);
                    state_ = BpState::FAULT;
                    break;
                }
                step_counter_++;
                if (step_counter_ >= 3) {
                    hardware_.setPump(false);
                    state_ = BpState::MEASURING;
                    step_counter_ = 0;
                }
                break;

            case BpState::MEASURING:
                step_counter_++;
                if (step_counter_ >= 3) {
                    state_ = BpState::DEFLATING;
                }
                break;

            case BpState::DEFLATING:
                hardware_.emergencyDeflate();
                state_ = BpState::COMPLETE;
                break;

            case BpState::COMPLETE:
                coordinator_.requestMode(SystemMode::BP_RECOVER);
                coordinator_.requestMode(SystemMode::MONITORING);
                state_ = BpState::IDLE;
                break;

            case BpState::FAULT:
                hardware_.emergencyDeflate();
                coordinator_.requestMode(SystemMode::BP_RECOVER);
                coordinator_.requestMode(SystemMode::MONITORING);
                state_ = BpState::IDLE;
                break;
        }
    }

private:
    IBpHardware& hardware_;
    ModeCoordinator& coordinator_;
    BpState state_;
    uint32_t step_counter_;
};

static HardwareBpDriver s_bp_hardware(
    pins::BP_PUMP_ENABLE_PIN,
    pins::BP_VALVE_RELEASE_PIN,
    pins::BP_FAULT_SENSE_PIN,
    pins::BP_PRESSURE_ADC_PIN
);
static BpWorker s_bp_worker(s_bp_hardware, getModeCoordinator());

IBpHardware& getBpHardware() {
    return s_bp_hardware;
}

BpWorker& getBpWorker() {
    return s_bp_worker;
}

void startBpWorkerTask(void* /*pvParameters*/) {
}

} // namespace patient_monitor
