#pragma once

#include <stdint.h>

/**
 * ============================================================================
 * Patient Monitor — Hardware Pin Configuration (SparkFun Pro nRF52840 Mini)
 * ============================================================================
 * 
 * HOW TO ADD / ASSIGN PINS:
 * ----------------------------------------------------------------------------
 * 1. VERIFY LOGIC LEVELS:
 *    The Nordic nRF52840 SoC GPIOs operate strictly at 3.3V logic. Connecting
 *    5V peripherals directly to any GPIO will cause permanent silicon damage.
 *    Always use bidirectional level shifters for 5V peripherals.
 * 
 * 2. AVOID RESERVED ONBOARD PINS:
 *    Do NOT reassign the following pins unless you are deliberately bypassing
 *    the onboard features of the SparkFun Pro nRF52840 Mini:
 *      - PIN 7  (P0.07) : Onboard Blue LED (LED1 / LED_BUILTIN)
 *      - PIN 14 (P0.14) : Onboard Red LED (LED2 / LED_CONN)
 *      - PIN 30 (P0.30) : Hardware SPI Clock (SCK)
 *      - PIN 3  (P0.03) : Hardware SPI MOSI
 *      - PIN 31 (P0.31) : Hardware SPI MISO
 *      - PIN 8  (P0.08) : Hardware I2C SDA
 *      - PIN 11 (P0.11) : Hardware I2C SCL
 *      - PINS 32-37     : Dedicated QSPI Flash lines
 * 
 * 3. SELECTING VALID GPIOs:
 *    Pins on this board correspond to integer numbers 0 through 31 (Port 0).
 *    Valid digital I/O pins available on the breakout headers:
 *      2, 4, 5, 6, 12, 13, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27
 *    Analog input pins:
 *      A0 (2), A1 (3), A2 (4), A3 (5), A4 (28), A5 (29), A6 (30), A7 (31)
 * 
 * 4. ASSIGNING A PIN:
 *    Assign the pin number to the appropriate `constexpr uint8_t` below.
 *    For example, to route the ECG Chip Select to Pin 5:
 *      constexpr uint8_t PIN_CS_ECG = 5;
 * ============================================================================
 */

namespace patient_monitor {
namespace pins {

// Hardware confirmation gate: Set to 1 to enable confirmed hardware mappings
#ifndef HARDWARE_PINMAP_CONFIRMED
#define HARDWARE_PINMAP_CONFIRMED 1
#endif

// ============================================================================
// 1. User Input Buttons (Interrupt capable)
// ============================================================================
constexpr uint8_t PIN_BP_BUTTON            = 2;    // P0.02 - Blood pressure trigger button (falling edge ISR)
constexpr uint8_t PIN_PROFILE_BUTTON       = 4;    // P0.04 - Demographic profile cycle button (debounced)

// ============================================================================
// 2. Hardware SPI Bus (Shared between ECG, Display, and SD Card)
// ============================================================================
constexpr uint8_t PIN_SPI_SCK              = 30;   // P0.30 - SparkFun default SPI Clock
constexpr uint8_t PIN_SPI_MOSI             = 3;    // P0.03 - SparkFun default SPI MOSI
constexpr uint8_t PIN_SPI_MISO             = 31;   // P0.31 - SparkFun default SPI MISO

// ============================================================================
// 3. SPI Chip Select (CS) Lines (Active LOW, mutually exclusive)
// ============================================================================
constexpr uint8_t PIN_CS_ECG               = 5;    // P0.05 - ECG Front-End Chip Select
constexpr uint8_t PIN_CS_DISPLAY           = 6;    // P0.06 - Display Controller Chip Select
constexpr uint8_t PIN_CS_SD                = 12;   // P0.12 - MicroSD Card Chip Select

// ============================================================================
// 4. Display Control Lines
// ============================================================================
constexpr uint8_t PIN_DISPLAY_DC           = 26;   // P0.26 - Display Data/Command select
constexpr uint8_t PIN_DISPLAY_RESET        = 27;   // P0.27 - Display Hardware Reset

// ============================================================================
// 5. Sensor Interrupt / Data-Ready Lines
// ============================================================================
constexpr uint8_t PIN_ECG_DRDY             = 13;   // P0.13 - ECG Data Ready Interrupt (triggers acquisition)

// ============================================================================
// 6. Blood Pressure Subsystem Actuation & Hardware Safety
// ============================================================================
constexpr uint8_t PIN_BP_PUMP_ENABLE       = 16;   // P0.16 - Pump motor drive (PWM / digital enable)
constexpr uint8_t PIN_BP_VALVE_RELEASE     = 18;   // P0.18 - Rapid deflation valve solenoid control
constexpr uint8_t PIN_BP_FAULT_SENSE       = 19;   // P0.19 - Hardware overpressure trip sense input

// ============================================================================
// 7. Power & Battery Monitoring
// ============================================================================
constexpr uint8_t PIN_BATTERY_ADC          = 28;   // P0.28 (A4) - Battery divider analog voltage sense

// ============================================================================
// 8. Status Indicator LEDs
// ============================================================================
constexpr uint8_t PIN_LED_STATUS           = 7;    // P0.07 - Onboard Blue LED (PIN_LED1)
constexpr uint8_t PIN_LED_CONN             = 14;   // P0.14 - Onboard Red LED (PIN_LED2)

} // namespace pins
} // namespace patient_monitor
