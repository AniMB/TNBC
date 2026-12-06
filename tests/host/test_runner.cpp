#include <iostream>
#include <cassert>
#include <vector>
#include <string>
#include <cstring>

#include "../../include/patient_monitor/system_mode.h"
#include "../../include/patient_monitor/events.h"
#include "../../include/patient_monitor/patient_session.h"
#include "../../include/patient_monitor/profile_map.h"
#include "../../include/patient_monitor/status_snapshot.h"
#include "../../include/patient_monitor/spi_bus.h"
#include "../../include/patient_monitor/i2c_bus.h"
#include "../../include/patient_monitor/uart_bus.h"
#include "../../include/patient_monitor/bp.h"
#include "../../include/patient_monitor/app.h"
#include "../../include/patient_monitor/ecg_task.h"
#include "../../include/patient_monitor/spo2_task.h"
#include "../../include/patient_monitor/display_task.h"
#include "../../include/patient_monitor/status_task.h"
#include "../../include/patient_monitor/power_task.h"
#include "../../include/patient_monitor/sd_task.h"
#include "../../config/pins.h"

using namespace patient_monitor;

static int g_tests_run = 0;
static int g_tests_passed = 0;

#define TEST_ASSERT(cond, msg) \
    do { \
        if (!(cond)) { \
            std::cerr << "[-] ASSERTION FAILED: " << msg << " (" << __FILE__ << ":" << __LINE__ << ")" << std::endl; \
            return false; \
        } \
    } while (0)

#define RUN_TEST(fn) \
    do { \
        g_tests_run++; \
        std::cout << "[RUN ] " << #fn << " ... "; \
        if (fn()) { \
            std::cout << "PASS" << std::endl; \
            g_tests_passed++; \
        } else { \
            std::cout << "FAIL" << std::endl; \
        } \
    } while (0)

bool test_mode_coordinator() {
    ModeCoordinator coord;
    TEST_ASSERT(coord.getCurrentMode() == SystemMode::BOOT, "Initial mode must be BOOT");
    TEST_ASSERT(!coord.requestMode(SystemMode::BP_ACTIVE), "BOOT -> BP_ACTIVE must be rejected");
    TEST_ASSERT(coord.requestMode(SystemMode::IDLE), "BOOT -> IDLE must succeed");
    TEST_ASSERT(coord.requestMode(SystemMode::MONITORING), "IDLE -> MONITORING must succeed");
    TEST_ASSERT(coord.getCurrentMode() == SystemMode::MONITORING, "Current mode must be MONITORING");

    TEST_ASSERT(coord.requestMode(SystemMode::BP_PREPARE), "MONITORING -> BP_PREPARE must succeed");
    TEST_ASSERT(coord.isBpExclusive(), "BP_PREPARE must be reported as BP exclusive");
    TEST_ASSERT(coord.requestMode(SystemMode::BP_ACTIVE), "BP_PREPARE -> BP_ACTIVE must succeed");
    TEST_ASSERT(coord.isBpExclusive(), "BP_ACTIVE must be reported as BP exclusive");
    TEST_ASSERT(coord.requestMode(SystemMode::BP_RECOVER), "BP_ACTIVE -> BP_RECOVER must succeed");
    TEST_ASSERT(coord.requestMode(SystemMode::MONITORING), "BP_RECOVER -> MONITORING must succeed");
    TEST_ASSERT(!coord.isBpExclusive(), "MONITORING must not be BP exclusive");

    coord.tripError("Test fault");
    TEST_ASSERT(coord.getCurrentMode() == SystemMode::ERROR, "tripError must force ERROR mode");
    TEST_ASSERT(!coord.requestMode(SystemMode::MONITORING), "ERROR -> MONITORING must be rejected");

    return true;
}

bool test_ecg_ring_buffer() {
    constexpr size_t TEST_CAP = 8;
    EcgRingBuffer ring(TEST_CAP);

    TEST_ASSERT(ring.capacity() == TEST_CAP, "Capacity check");
    TEST_ASSERT(ring.size() == 0, "Initial size must be 0");
    TEST_ASSERT(ring.getOverrunCount() == 0, "Initial overrun count must be 0");

    for (size_t i = 0; i < TEST_CAP - 1; ++i) {
        EcgFrame f;
        f.envelope = SampleEnvelope(1, 1, 1000 * i, static_cast<uint32_t>(i));
        f.channel1_raw = static_cast<int32_t>(100 + i);
        TEST_ASSERT(ring.push(f), "Push should succeed within capacity");
    }

    TEST_ASSERT(ring.size() == TEST_CAP - 1, "Size should match items pushed");

    EcgFrame overflow_frame;
    overflow_frame.envelope = SampleEnvelope(1, 1, 99999, 999);
    TEST_ASSERT(!ring.push(overflow_frame), "Pushing to full ring buffer must fail");
    TEST_ASSERT(ring.getOverrunCount() == 1, "Overrun count must increment on dropped frame");

    for (size_t i = 0; i < TEST_CAP - 1; ++i) {
        EcgFrame out;
        TEST_ASSERT(ring.pop(out), "Pop should succeed");
        TEST_ASSERT(out.envelope.sequence == i, "FIFO sequence check");
        TEST_ASSERT(out.channel1_raw == static_cast<int32_t>(100 + i), "Data integrity check");
    }

    TEST_ASSERT(ring.size() == 0, "Size should be 0 after popping all");
    EcgFrame empty_pop;
    TEST_ASSERT(!ring.pop(empty_pop), "Pop on empty ring buffer must return false");

    return true;
}

class TestI2cBus : public II2cBus {
public:
    bool begin() override { begun_ = true; return true; }
    bool lock(uint32_t /*timeout_ms*/ = 100) override {
        if (!begun_ || locked_) return false;
        locked_ = true;
        return true;
    }
    void unlock() override { locked_ = false; }
    bool writeRegister(uint8_t /*dev_addr*/, uint8_t /*reg*/, const uint8_t* /*data*/, size_t /*len*/) override {
        return begun_ && locked_;
    }
    bool readRegister(uint8_t /*dev_addr*/, uint8_t /*reg*/, uint8_t* data, size_t len) override {
        if (!begun_ || !locked_ || !data || len < 6) return false;
        // Deterministic 18-bit optical sensor raw register payload
        data[0] = 0x01; data[1] = 0x23; data[2] = 0x45;
        data[3] = 0x02; data[4] = 0x34; data[5] = 0x56;
        return true;
    }

private:
    bool begun_ = false;
    bool locked_ = false;
};

bool test_spo2_task() {
    HardwareI2cBus hw_i2c;
    TEST_ASSERT(hw_i2c.begin(), "HardwareI2cBus begin must succeed");
    TEST_ASSERT(hw_i2c.getSdaPin() == pins::I2C_SDA_PIN, "I2C SDA pin must match pins.h");
    TEST_ASSERT(hw_i2c.getSclPin() == pins::I2C_SCL_PIN, "I2C SCL pin must match pins.h");

    Spo2Task hw_spo2(hw_i2c);
    TEST_ASSERT(hw_spo2.getDeviceAddr() == pins::SPO2_I2C_ADDR, "SpO2 I2C address must match pins.h");
    TEST_ASSERT(hw_spo2.getIntPin() == pins::SPO2_INT_PIN, "SpO2 INT pin must match pins.h");
    hw_spo2.step();
    TEST_ASSERT(hw_spo2.getSampleCount() == 0, "Without physical I2C sensor, no fake sample may be generated");
    TEST_ASSERT(hw_spo2.getReadErrorCount() == 1, "Read error count must increment when I2C read fails");

    TestI2cBus test_i2c;
    TEST_ASSERT(test_i2c.begin(), "TestI2cBus begin");
    Spo2Task spo2(test_i2c);
    spo2.step();
    TEST_ASSERT(spo2.getSampleCount() == 1, "Sample count must be 1 after valid I2C read");

    Spo2Sample sample;
    TEST_ASSERT(spo2.getLatestSample(sample), "getLatestSample should succeed");
    TEST_ASSERT((sample.envelope.quality_flags & QualityFlags::SYNTHETIC_MOCK) == 0, "Must not set SYNTHETIC_MOCK flag");
    TEST_ASSERT((sample.envelope.quality_flags & QualityFlags::VALID) != 0, "Must have VALID flag");
    TEST_ASSERT(sample.confidence_percent == 100, "Confidence check");

    return true;
}

bool test_status_task() {
    StatusTask status;
    const StatusSnapshot& snap1 = status.getSnapshot();
    TEST_ASSERT(!snap1.heart_rate_valid, "Heart rate should be invalid initially");
    TEST_ASSERT(!snap1.spo2_valid, "SpO2 should be invalid initially");

    EcgFrame f;
    f.envelope = SampleEnvelope(1, 1, 1000, 1, QualityFlags::VALID);
    status.updateEcgMetric(f);
    TEST_ASSERT(!status.getSnapshot().heart_rate_valid,
    "Heart rate must remain invalid without a configured R-peak detector");
    TEST_ASSERT(status.getSnapshot().heart_rate_bpm == 0,
    "Invalid heart rate must not publish a BPM value");

    Spo2Sample s_invalid;
    s_invalid.envelope = SampleEnvelope(1, 1, 1000, 1, QualityFlags::VALID);
    s_invalid.confidence_percent = 50;
    status.updateSpo2Metric(s_invalid);
    TEST_ASSERT(!status.getSnapshot().spo2_valid, "SpO2 with <70% confidence must be invalid");

    Spo2Sample s_valid;
    s_valid.envelope = SampleEnvelope(1, 1, 2000, 2, QualityFlags::VALID);
    s_valid.confidence_percent = 95;
    status.updateSpo2Metric(s_valid);
    TEST_ASSERT(status.getSnapshot().spo2_valid, "SpO2 with >=70% confidence must be valid");

    return true;
}

class FaultInjectedBpDriver : public HardwareBpDriver {
public:
    bool hasHardwareFault() override {
        return fault_tripped_ || HardwareBpDriver::hasHardwareFault();
    }
    void setFaultTripped(bool tripped) {
        fault_tripped_ = tripped;
        if (tripped) {
            emergencyDeflate();
        }
    }
private:
    bool fault_tripped_ = false;
};

bool test_bp_safety_invariants() {
    FaultInjectedBpDriver bp;
    TEST_ASSERT(bp.getPumpPin() == pins::BP_PUMP_ENABLE_PIN, "BP pump pin must match pins.h");
    TEST_ASSERT(bp.getValvePin() == pins::BP_VALVE_RELEASE_PIN, "BP valve pin must match pins.h");
    TEST_ASSERT(bp.getFaultPin() == pins::BP_FAULT_SENSE_PIN, "BP fault pin must match pins.h");
    TEST_ASSERT(bp.getPressureAdcPin() == pins::BP_PRESSURE_ADC_PIN, "BP pressure ADC pin must match pins.h");

    TEST_ASSERT(bp.initialize(), "HardwareBpDriver initialize must succeed");
    TEST_ASSERT(!bp.isPumpOn(), "Pump must be OFF after init");
    TEST_ASSERT(bp.isValveOpen(), "Valve must be OPEN (deflated) after init");

    bp.setFaultTripped(true);
    TEST_ASSERT(!bp.setPump(true), "Cannot turn on pump while hardware fault is tripped");
    TEST_ASSERT(!bp.isPumpOn(), "Pump must remain OFF");
    TEST_ASSERT(bp.isValveOpen(), "Valve must remain OPEN");

    bp.setFaultTripped(false);
    TEST_ASSERT(bp.setPump(true), "Set pump ON should succeed when no fault");
    TEST_ASSERT(bp.isPumpOn(), "Pump is ON");

    bp.emergencyDeflate();
    TEST_ASSERT(!bp.isPumpOn(), "Pump must be OFF after emergencyDeflate");
    TEST_ASSERT(bp.isValveOpen(), "Valve must be OPEN after emergencyDeflate");

    return true;
}

bool test_profile_map() {
    TEST_ASSERT(ProfileSelectionMap::MAP_SCHEMA_VERSION == 1, "Schema version must be 1");
    TEST_ASSERT(std::string(ProfileSelectionMap::genderToString(GenderCode::UNKNOWN)) == "Unknown", "Gender UNKNOWN string");
    TEST_ASSERT(std::string(ProfileSelectionMap::genderToString(GenderCode::PREFER_NOT_TO_SAY)) == "Prefer Not To Say", "Gender PREFER_NOT_TO_SAY string");
    TEST_ASSERT(std::string(ProfileSelectionMap::raceToString(RaceCategoryCode::UNKNOWN)) == "Unknown", "Race UNKNOWN string");
    TEST_ASSERT(std::string(ProfileSelectionMap::raceToString(RaceCategoryCode::PREFER_NOT_TO_SAY)) == "Prefer Not To Say", "Race PREFER_NOT_TO_SAY string");
    TEST_ASSERT(std::string(ProfileSelectionMap::ageRangeToString(AgeRangeCode::AGE_18_TO_29)) == "18 - 29", "AgeRange string");
    TEST_ASSERT(std::string(ProfileSelectionMap::ageRangeToString(AgeRangeCode::PREFER_NOT_TO_SAY)) == "Prefer Not To Say", "Age PREFER_NOT_TO_SAY string");

    GenderCode g = GenderCode::UNKNOWN;
    for (size_t i = 0; i < ProfileSelectionMap::genderOptionCount(); ++i) {
        g = ProfileSelectionMap::nextGender(g);
    }
    TEST_ASSERT(g == GenderCode::UNKNOWN, "Cycling through all genders should wrap around to UNKNOWN");

    return true;
}

bool test_profile_button_controller() {
    ProfileButtonController ctrl;
    TEST_ASSERT(ctrl.getState() == UiProfileState::VIEW, "Initial state VIEW");

    // Short press moves to EDIT_FIELD
    ctrl.onShortPress();
    TEST_ASSERT(ctrl.getState() == UiProfileState::EDIT_FIELD, "State EDIT_FIELD");
    TEST_ASSERT(ctrl.getActiveField() == ActiveEditField::GENDER, "Active field GENDER");

    // Short press cycles to RACE
    ctrl.onShortPress();
    TEST_ASSERT(ctrl.getActiveField() == ActiveEditField::RACE, "Active field RACE");

    // Short press cycles to AGE_RANGE
    ctrl.onShortPress();
    TEST_ASSERT(ctrl.getActiveField() == ActiveEditField::AGE_RANGE, "Active field AGE_RANGE");

    // Short press cycles back to GENDER
    ctrl.onShortPress();
    TEST_ASSERT(ctrl.getActiveField() == ActiveEditField::GENDER, "Active field back to GENDER");

    // Long press enters SELECT_OPTION for GENDER
    ctrl.onLongPress();
    TEST_ASSERT(ctrl.getState() == UiProfileState::SELECT_OPTION, "State SELECT_OPTION");

    // Short press changes gender from UNKNOWN to FEMALE
    ctrl.onShortPress();
    TEST_ASSERT(ctrl.getPendingProfile().gender == GenderCode::FEMALE, "Gender changed to FEMALE");

    // Long press advances to CONFIRM
    ctrl.onLongPress();
    TEST_ASSERT(ctrl.getState() == UiProfileState::CONFIRM, "State CONFIRM");

    // Short press cancels and reverts
    ctrl.onShortPress();
    TEST_ASSERT(ctrl.getState() == UiProfileState::VIEW, "Cancel returns to VIEW");
    TEST_ASSERT(ctrl.getProfile().gender == GenderCode::UNKNOWN, "Profile unchanged after cancel");

    // Edit and confirm:
    ctrl.onShortPress(); // -> EDIT_FIELD
    ctrl.onLongPress();  // -> SELECT_OPTION
    ctrl.onShortPress(); // GENDER -> FEMALE
    ctrl.onLongPress();  // -> CONFIRM
    ctrl.onLongPress();  // Commit! -> VIEW
    TEST_ASSERT(ctrl.getState() == UiProfileState::VIEW, "Committed returns to VIEW");
    TEST_ASSERT(ctrl.getProfile().gender == GenderCode::FEMALE, "Profile updated to FEMALE");
    TEST_ASSERT(ctrl.getProfile().version == 2, "Profile version incremented to 2");

    return true;
}

class TestSdStorageBackend : public ISdStorageBackend {
public:
    bool isCardPresent() override { return true; }
    bool openSessionDirectory(uint32_t /*patient_id*/, uint32_t /*session_id*/) override { return true; }
    bool appendRecord(StreamType /*stream*/, const uint8_t* /*data*/, size_t /*length*/) override {
        records_written++;
        return true;
    }
    bool sync() override { return true; }
    size_t getCurrentFileOffset(StreamType /*stream*/) override { return 0; }

    size_t records_written = 0;
};

bool test_sd_task_session_isolation() {
    TestSdStorageBackend backend;
    SdTask sd(backend);

    TEST_ASSERT(sd.getActivePatientId() == 1, "Initial patient ID should be 1");
    TEST_ASSERT(sd.getActiveSessionId() == 1, "Initial session ID should be 1");

    EcgFrame valid_frame;
    valid_frame.envelope = SampleEnvelope(1, 1, 1000, 1, QualityFlags::VALID);
    valid_frame.channel1_raw = 12345;
    TEST_ASSERT(sd.writeEcgBatch(&valid_frame, 1), "Writing matching session batch must succeed");
    TEST_ASSERT(sd.getWriteSuccessCount() == 1, "Write success count should be 1");
    TEST_ASSERT(sd.getMisattributionDrops() == 0, "No drops for matching session");

    EcgFrame rogue_frame;
    rogue_frame.envelope = SampleEnvelope(2, 1, 2000, 2, QualityFlags::VALID);
    TEST_ASSERT(!sd.writeEcgBatch(&rogue_frame, 1), "Writing mismatched patient ID must be strictly rejected");
    TEST_ASSERT(sd.getMisattributionDrops() == 1, "Misattribution drop counter must increment");

    TEST_ASSERT(sd.switchSession(2, 5), "Switching session should succeed");
    TEST_ASSERT(sd.getActivePatientId() == 2, "Active patient ID should be 2");
    TEST_ASSERT(sd.getActiveSessionId() == 5, "Active session ID should be 5");

    TEST_ASSERT(!sd.writeEcgBatch(&rogue_frame, 1), "Session ID mismatch must be rejected");
    TEST_ASSERT(sd.getMisattributionDrops() == 2, "Misattribution drop counter should be 2");

    EcgFrame new_session_frame;
    new_session_frame.envelope = SampleEnvelope(2, 5, 3000, 1, QualityFlags::VALID);
    TEST_ASSERT(sd.writeEcgBatch(&new_session_frame, 1), "Writing matching new session batch must succeed");
    TEST_ASSERT(sd.getWriteSuccessCount() == 2, "Write success count should be 2");

    return true;
}

bool test_power_task() {
    PowerTask power;
    TEST_ASSERT(power.getBatteryAdcPin() == pins::BATTERY_ADC_PIN, "Battery ADC pin must match pins.h");
    power.evaluateMillivolts(3800);
    TEST_ASSERT(!power.isBatteryCritical(), "3800mV is not critical");
    TEST_ASSERT(power.getBatteryPercent() == 85, "Percent check");

    power.evaluateMillivolts(3200);
    TEST_ASSERT(power.isBatteryCritical(), "3200mV must trigger critical battery");
    TEST_ASSERT(power.getBatteryPercent() == 5, "Percent should reflect critical low");

    return true;
}

bool test_hardware_bus_wiring() {
    HardwareSpiBus spi;
    TEST_ASSERT(spi.getSckPin() == pins::SPI_SCK_PIN, "SPI SCK pin must match pins.h");
    TEST_ASSERT(spi.getMosiPin() == pins::SPI_MOSI_PIN, "SPI MOSI pin must match pins.h");
    TEST_ASSERT(spi.getMisoPin() == pins::SPI_MISO_PIN, "SPI MISO pin must match pins.h");
    TEST_ASSERT(spi.registerCsPin(pins::ECG_CS_PIN), "Register ECG CS pin");
    TEST_ASSERT(spi.registerCsPin(pins::DISPLAY_CS_PIN), "Register Display CS pin");
    TEST_ASSERT(spi.registerCsPin(pins::SD_CS_PIN), "Register SD CS pin");
    TEST_ASSERT(spi.begin(), "SPI begin must succeed");

    uint8_t dummy_tx[2] = {0xAA, 0x55};
    TEST_ASSERT(!spi.transfer(pins::ECG_CS_PIN, dummy_tx, nullptr, 2), "SPI transfer must fail when unlocked");
    TEST_ASSERT(spi.lock(10), "SPI lock must succeed");
    TEST_ASSERT(!spi.lock(10), "Re-entrant SPI lock must fail");
    TEST_ASSERT(!spi.transfer(0xFF, dummy_tx, nullptr, 2), "SPI transfer with unassigned CS 0xFF must fail");
    TEST_ASSERT(spi.transfer(pins::ECG_CS_PIN, dummy_tx, nullptr, 2), "SPI transfer with ECG CS pin must succeed");
    spi.unlock();

    EcgRingBuffer ring(8);
    EcgTask ecg(spi, ring);
    TEST_ASSERT(ecg.getCsPin() == pins::ECG_CS_PIN, "EcgTask CS pin must match pins.h");
    ecg.onDataReady();
    ecg.step();
    TEST_ASSERT(ring.size() == 1, "EcgTask step should push 1 frame after DRDY");
    EcgFrame frame;
    TEST_ASSERT(ring.pop(frame), "Pop ECG frame");
    TEST_ASSERT((frame.envelope.quality_flags & QualityFlags::SYNTHETIC_MOCK) == 0, "ECG frame must not have SYNTHETIC_MOCK");

    DisplayTask display(spi);
    TEST_ASSERT(display.getCsPin() == pins::DISPLAY_CS_PIN, "Display CS pin must match pins.h");
    TEST_ASSERT(display.getDcPin() == pins::DISPLAY_DC_PIN, "Display DC pin must match pins.h");
    TEST_ASSERT(display.getResetPin() == pins::DISPLAY_RESET_PIN, "Display RESET pin must match pins.h");
    StatusSnapshot snap;
    display.step(snap, false);
    TEST_ASSERT(display.getRenderCount() == 1, "Display render count must increment");

    SdSpiStorageBackend sd_spi(spi);
    TEST_ASSERT(sd_spi.getCsPin() == pins::SD_CS_PIN, "SD CS pin must match pins.h");

    HardwareUartBus uart;
    TEST_ASSERT(uart.getRxPin() == pins::UART_RX_PIN, "UART RX pin must match pins.h");
    TEST_ASSERT(uart.getTxPin() == pins::UART_TX_PIN, "UART TX pin must match pins.h");
    TEST_ASSERT(uart.begin(), "UART begin must succeed");

    return true;
}

int main() {
    std::cout << "==========================================================" << std::endl;
    std::cout << "Running Patient Monitor Host Unit Tests" << std::endl;
    std::cout << "==========================================================" << std::endl;

    RUN_TEST(test_mode_coordinator);
    RUN_TEST(test_ecg_ring_buffer);
    RUN_TEST(test_spo2_task);
    RUN_TEST(test_status_task);
    RUN_TEST(test_bp_safety_invariants);
    RUN_TEST(test_profile_map);
    RUN_TEST(test_profile_button_controller);
    RUN_TEST(test_sd_task_session_isolation);
    RUN_TEST(test_power_task);
    RUN_TEST(test_hardware_bus_wiring);

    std::cout << "==========================================================" << std::endl;
    std::cout << "Test Summary: " << g_tests_passed << " / " << g_tests_run << " tests passed." << std::endl;
    std::cout << "==========================================================" << std::endl;

    return (g_tests_passed == g_tests_run) ? 0 : 1;
}
