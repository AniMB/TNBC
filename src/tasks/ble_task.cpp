#include "../../include/patient_monitor/ble_task.h"

#if defined(ARDUINO) || defined(__arm__)
#include <Arduino.h>
#include <bluefruit.h>
#endif

namespace patient_monitor {

#if defined(ARDUINO) || defined(__arm__)
static BLEUart s_ble_uart;
#endif

BleTask::BleTask(uint8_t conn_led_pin)
    : conn_led_pin_(conn_led_pin),
      initialized_(false),
      connected_(false),
      transmit_counter_(0) {}

bool BleTask::initialize() {
#if defined(ARDUINO) || defined(__arm__)
    if (conn_led_pin_ != 0xFF) {
        pinMode(conn_led_pin_, OUTPUT);
        digitalWrite(conn_led_pin_, LOW);
    }

    if (!Bluefruit.begin()) {
        return false;
    }
    Bluefruit.setName("PatientMonitor");
    s_ble_uart.begin();

    Bluefruit.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);
    Bluefruit.Advertising.addTxPower();
    Bluefruit.Advertising.addService(s_ble_uart);
    Bluefruit.ScanResponse.addName();
    Bluefruit.Advertising.restartOnDisconnect(true);
    Bluefruit.Advertising.start(0);
#endif
    initialized_ = true;
    return true;
}

void BleTask::step() {
#if defined(ARDUINO) || defined(__arm__)
    if (!initialized_) {
        return;
    }
    connected_ = (Bluefruit.connected() > 0);
    if (conn_led_pin_ != 0xFF) {
        digitalWrite(conn_led_pin_, connected_ ? HIGH : LOW);
    }
#endif
}

bool BleTask::transmitStatus(const StatusSnapshot& snapshot) {
    if (!initialized_ || !connected_) {
        return false;
    }
#if defined(ARDUINO) || defined(__arm__)
    const uint8_t payload[8] = {
        static_cast<uint8_t>(snapshot.heart_rate_valid ? (snapshot.heart_rate_bpm & 0xFF) : 0x00),
        static_cast<uint8_t>(snapshot.heart_rate_valid ? ((snapshot.heart_rate_bpm >> 8) & 0xFF) : 0x00),
        static_cast<uint8_t>(snapshot.spo2_valid ? snapshot.spo2_percent : 0x00),
        static_cast<uint8_t>(snapshot.bp_valid ? (snapshot.last_systolic_mmhg & 0xFF) : 0x00),
        static_cast<uint8_t>(snapshot.bp_valid ? (snapshot.last_diastolic_mmhg & 0xFF) : 0x00),
        snapshot.battery_percent,
        static_cast<uint8_t>(snapshot.active_mode),
        static_cast<uint8_t>(snapshot.battery_critical ? 0x01 : 0x00)
    };
    if (s_ble_uart.write(payload, sizeof(payload)) != sizeof(payload)) {
        return false;
    }
#else
    (void)snapshot;
#endif
    transmit_counter_++;
    return true;
}

void startBleTask(void* /*pvParameters*/) {
}

} // namespace patient_monitor
