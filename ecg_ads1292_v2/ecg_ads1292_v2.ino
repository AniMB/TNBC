#include <SPI.h>

// ================================
// USER SETTINGS
// ================================

// true  = internal square-wave test signal (no electrodes needed)
// false = real ECG from the electrodes
#define TEST_MODE true

// SPI clock. If the ID reads wrong, try lowering this to 100000.
#define SPI_SPEED_HZ 500000

// ================================
// PIN CONFIGURATION (Pico W, SPI0)
// ================================

const int PIN_MISO  = 16;
const int PIN_CS    = 17;
const int PIN_SCK   = 18;
const int PIN_MOSI  = 19;
const int PIN_DRDY  = 20;
const int PIN_START = 21;
const int PIN_RESET = 22;

// ================================
// ADS1292 COMMANDS / REGISTERS
// ================================

const uint8_t CMD_SDATAC = 0x11;
const uint8_t CMD_RDATAC = 0x10;

const uint8_t REG_ID       = 0x00;
const uint8_t REG_CONFIG1  = 0x01;
const uint8_t REG_CONFIG2  = 0x02;
const uint8_t REG_CH1SET   = 0x04;
const uint8_t REG_CH2SET   = 0x05;
const uint8_t REG_RLD_SENS = 0x06;
const uint8_t REG_RESP2    = 0x0A;

const float VREF   = 2.42;
const float GAIN   = 6.0;
const float ADC_FS = 8388608.0;   // 2^23

SPISettings ecgSPI(SPI_SPEED_HZ, MSBFIRST, SPI_MODE1);

uint32_t badFrames = 0;

// ================================
// SPI HELPERS
// ================================

void sendCommand(uint8_t command) {
  SPI.beginTransaction(ecgSPI);
  digitalWrite(PIN_CS, LOW);
  delayMicroseconds(10);
  SPI.transfer(command);
  delayMicroseconds(10);
  digitalWrite(PIN_CS, HIGH);
  SPI.endTransaction();
  delayMicroseconds(10);
}

void writeRegister(uint8_t address, uint8_t value) {
  SPI.beginTransaction(ecgSPI);
  digitalWrite(PIN_CS, LOW);
  delayMicroseconds(10);
  SPI.transfer(0x40 | address);
  delayMicroseconds(10);
  SPI.transfer(0x00);
  delayMicroseconds(10);
  SPI.transfer(value);
  delayMicroseconds(10);
  digitalWrite(PIN_CS, HIGH);
  SPI.endTransaction();
  delayMicroseconds(10);
}

uint8_t readRegister(uint8_t address) {
  SPI.beginTransaction(ecgSPI);
  digitalWrite(PIN_CS, LOW);
  delayMicroseconds(10);
  SPI.transfer(0x20 | address);
  delayMicroseconds(10);
  SPI.transfer(0x00);
  delayMicroseconds(10);
  uint8_t value = SPI.transfer(0x00);
  delayMicroseconds(10);
  digitalWrite(PIN_CS, HIGH);
  SPI.endTransaction();
  delayMicroseconds(10);
  return value;
}

bool writeVerify(const char *name, uint8_t address, uint8_t value) {
  writeRegister(address, value);
  uint8_t rb = readRegister(address);
  bool ok = (rb == value);
  Serial.print(name);
  Serial.print(": wrote 0x");
  Serial.print(value, HEX);
  Serial.print(" read 0x");
  Serial.print(rb, HEX);
  Serial.println(ok ? "  OK" : "  MISMATCH");
  return ok;
}

int32_t toSigned24(uint8_t b0, uint8_t b1, uint8_t b2) {
  int32_t value = ((int32_t)b0 << 16) | ((int32_t)b1 << 8) | b2;
  if (value & 0x800000) value -= 0x1000000;
  return value;
}

float toMillivolts(int32_t raw) {
  return ((float)raw * VREF * 1000.0f) / (GAIN * ADC_FS);
}

// ================================
// DIAGNOSTICS
// ================================

void explainId(uint8_t id) {
  if (id == 0x53) {
    Serial.println("  -> ADS1292 detected. SPI link is working.");
  } else if (id == 0x73) {
    Serial.println("  -> ADS1292R detected. SPI link is working.");
  } else if (id == 0x00) {
    Serial.println("  -> Reads 0x00: chip not answering (MISO stuck low).");
    Serial.println("     Check: chip powered (AVDD/DVDD), PWDN pin HIGH, RESET pin HIGH,");
    Serial.println("     CLKSEL HIGH, GND shared with Pico, MISO wire on GP16.");
  } else if (id == 0xFF) {
    Serial.println("  -> Reads 0xFF: MISO floating or stuck high.");
    Serial.println("     Check: MISO (DOUT) wire, CS wire on GP17, chip powered.");
  } else {
    Serial.println("  -> Unexpected ID. Clock/timing or loose wire is likely.");
    Serial.println("     Try SPI_SPEED_HZ 100000 and re-check SCK/MOSI/MISO.");
  }
}

// ================================
// SETUP
// ================================

void setup() {
  Serial.begin(115200);
  delay(2000);

  Serial.println();
  Serial.println("=== ADS1292 start ===");
  Serial.println(TEST_MODE ? "Mode: INTERNAL TEST SIGNAL" : "Mode: ECG");

  pinMode(PIN_CS, OUTPUT);
  pinMode(PIN_DRDY, INPUT);
  pinMode(PIN_START, OUTPUT);
  pinMode(PIN_RESET, OUTPUT);

  digitalWrite(PIN_CS, HIGH);
  digitalWrite(PIN_START, LOW);
  digitalWrite(PIN_RESET, HIGH);

  SPI.setRX(PIN_MISO);
  SPI.setTX(PIN_MOSI);
  SPI.setSCK(PIN_SCK);
  SPI.begin();

  delay(1000);

  // Hardware reset
  digitalWrite(PIN_RESET, LOW);
  delay(2);
  digitalWrite(PIN_RESET, HIGH);
  delay(200);

  // Chip powers up in continuous-read mode; stop it before register access
  sendCommand(CMD_SDATAC);
  sendCommand(CMD_SDATAC);

  // Read ID a few times so a one-off glitch is visible
  uint8_t id = 0;
  for (int i = 0; i < 3; i++) {
    id = readRegister(REG_ID);
    Serial.print("ID read ");
    Serial.print(i + 1);
    Serial.print(": 0x");
    Serial.println(id, HEX);
    delay(50);
  }
  explainId(id);

  bool allOk = true;

  allOk &= writeVerify("CONFIG1", REG_CONFIG1, 0x01);            // 250 SPS

  if (TEST_MODE) {
    allOk &= writeVerify("CONFIG2", REG_CONFIG2, 0xA3);          // ref on + test signal
  } else {
    allOk &= writeVerify("CONFIG2", REG_CONFIG2, 0xA0);          // ref on, no test
  }

  delay(500);   // reference settling

  uint8_t chMode = TEST_MODE ? 0x05 : 0x00;                      // 0x05 = test signal
  allOk &= writeVerify("CH1SET", REG_CH1SET, chMode);
  allOk &= writeVerify("CH2SET", REG_CH2SET, chMode);

  if (!TEST_MODE) {
    allOk &= writeVerify("RLD_SENS", REG_RLD_SENS, 0x2C);
    allOk &= writeVerify("RESP2", REG_RESP2, 0x03);
  }

  if (!allOk) {
    Serial.println("WARNING: some registers did not read back correctly.");
    Serial.println("The SPI link is unreliable. Check wiring, power and PWDN.");
  }

  sendCommand(CMD_RDATAC);
  digitalWrite(PIN_START, HIGH);
  delay(100);

  Serial.print("DRDY pin state after start: ");
  Serial.println(digitalRead(PIN_DRDY) ? "HIGH" : "LOW");
  Serial.println("Streaming (CH1 / CH2 in mV)...");
}

// ================================
// MAIN LOOP
// ================================

void loop() {
  static bool previousDRDY = true;
  static uint32_t lastSampleMs = millis();
  static uint32_t lastWarnMs = 0;

  bool currentDRDY = digitalRead(PIN_DRDY);

  // Falling edge of DRDY = new sample ready
  if (previousDRDY && !currentDRDY) {
    uint8_t data[9];

    SPI.beginTransaction(ecgSPI);
    digitalWrite(PIN_CS, LOW);
    delayMicroseconds(10);
    for (int i = 0; i < 9; i++) {
      data[i] = SPI.transfer(0x00);
    }
    delayMicroseconds(10);
    digitalWrite(PIN_CS, HIGH);
    SPI.endTransaction();

    lastSampleMs = millis();

    // Status word must start with binary 1100
    if ((data[0] & 0xF0) != 0xC0) {
      badFrames++;
    } else {
      float ECG1 = toMillivolts(toSigned24(data[3], data[4], data[5]));
      float ECG2 = toMillivolts(toSigned24(data[6], data[7], data[8]));

      Serial.print("CH1:");
      Serial.print(ECG1, 4);
      Serial.print("\tCH2:");
      Serial.println(ECG2, 4);
    }
  }

  previousDRDY = currentDRDY;

  // If no samples arrive, say why
  if (millis() - lastSampleMs > 2000 && millis() - lastWarnMs > 2000) {
    lastWarnMs = millis();
    Serial.println("No DRDY pulses for 2 s. Check: START pin HIGH, PWDN HIGH,");
    Serial.println("CLKSEL HIGH (internal clock), DRDY wire on GP20.");
  }
}
