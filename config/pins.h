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
 *      constexpr uint8_t ECG_CS_PIN = 5;
 *    Note: Names avoid colliding with Arduino variant.h preprocessor macros
 *    (e.g., PIN_SPI_SCK, PIN_WIRE_SDA, PIN_LED1).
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
constexpr uint8_t BP_BUTTON_PIN            = 2;    // P0.02 - Blood pressure trigger button (falling edge ISR)
constexpr uint8_t PROFILE_BUTTON_PIN       = 4;    // P0.04 - Demographic profile cycle button (debounced)

// ============================================================================
// 2. Hardware SPI Bus (Shared between ECG, Display, and SD Card)
// ============================================================================
constexpr uint8_t SPI_SCK_PIN              = 30;   // P0.30 - Hardware SPI Clock
constexpr uint8_t SPI_MOSI_PIN             = 3;    // P0.03 - Hardware SPI MOSI
constexpr uint8_t SPI_MISO_PIN             = 31;   // P0.31 - Hardware SPI MISO

// ============================================================================
// 3. SPI Chip Select (CS) Lines (Active LOW, mutually exclusive)
// ============================================================================
constexpr uint8_t ECG_CS_PIN               = 5;    // P0.05 - ECG Front-End Chip Select
constexpr uint8_t DISPLAY_CS_PIN           = 6;    // P0.06 - Display Controller Chip Select
constexpr uint8_t SD_CS_PIN                = 12;   // P0.12 - MicroSD Card Chip Select

// ============================================================================
// 4. Display Control Lines
// ============================================================================
constexpr uint8_t DISPLAY_DC_PIN           = 26;   // P0.26 - Display Data/Command select
constexpr uint8_t DISPLAY_RESET_PIN        = 27;   // P0.27 - Display Hardware Reset

// ============================================================================
// 5. Hardware I2C Bus (SpO2 Optical Sensor & Fuel Gauge)
// ============================================================================
constexpr uint8_t I2C_SDA_PIN              = 8;    // P0.08 - Hardware I2C SDA
constexpr uint8_t I2C_SCL_PIN              = 11;   // P0.11 - Hardware I2C SCL
constexpr uint8_t SPO2_I2C_ADDR            = 0x57; // 7-bit I2C address for SpO2 sensor (adjustable)

// ============================================================================
// 6. Hardware UART / Serial1 Bus
// ============================================================================
constexpr uint8_t UART_RX_PIN              = 15;   // P0.15 - Hardware Serial1 RX
constexpr uint8_t UART_TX_PIN              = 17;   // P0.17 - Hardware Serial1 TX

// ============================================================================
// 7. Sensor Interrupt / Data-Ready Lines
// ============================================================================
constexpr uint8_t ECG_DRDY_PIN             = 13;   // P0.13 - ECG Data Ready Interrupt (triggers acquisition)
constexpr uint8_t SPO2_INT_PIN             = 20;   // P0.20 - SpO2 Sensor Interrupt

// ============================================================================
// 8. Blood Pressure Subsystem Actuation & Hardware Safety
// ============================================================================
constexpr uint8_t BP_PUMP_ENABLE_PIN       = 16;   // P0.16 - Pump motor drive (PWM / digital enable)
constexpr uint8_t BP_VALVE_RELEASE_PIN     = 18;   // P0.18 - Rapid deflation valve solenoid control
constexpr uint8_t BP_FAULT_SENSE_PIN       = 19;   // P0.19 - Hardware overpressure trip sense input
constexpr uint8_t BP_PRESSURE_ADC_PIN      = 29;   // P0.29 (A5) - Cuff pressure transducer analog input

// ============================================================================
// 9. Power & Battery Monitoring
// ============================================================================
constexpr uint8_t BATTERY_ADC_PIN          = 28;   // P0.28 (A4) - Battery divider analog voltage sense

// ============================================================================
// 10. Status Indicator LEDs
// ============================================================================
constexpr uint8_t STATUS_LED_PIN           = 7;    // P0.07 - Onboard Blue LED (PIN_LED1)
constexpr uint8_t CONN_LED_PIN             = 14;   // P0.14 - Onboard Red LED (PIN_LED2)

} // namespace pins
} // namespace patient_monitor
