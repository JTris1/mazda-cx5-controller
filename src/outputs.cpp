#include <Arduino.h>
#include <Wire.h>
#include "outputs.h"
#include "config.h"
#include "log.h"

Adafruit_MCP23X17 mcp;
bool expanderOk = false;

// The outputs are written directly, never through mcp.digitalWrite(). The library does a
// read-modify-write and does not check the read: a failed read comes back as all ones, so it would
// drive every other pin of that port HIGH (every button held) and keep them there.
// Here the whole 16-bit value is always written from scratch (bit n = expander pin n) and read back.
static constexpr uint8_t REG_IODIRA = 0x00;
static constexpr uint8_t REG_GPPUA = 0x0C;
static constexpr uint8_t REG_OLATA = 0x14;
static constexpr int I2C_TRIES = 3;

static uint16_t directions = 0xFFFF;  // IODIR: 0 = output
static bool fault = false;            // a press could not be written since outputsTakeFault()

// Both ports of a register pair in one transfer (the address auto-increments).
static bool writePair(uint8_t reg, uint16_t value) {
  Wire.beginTransmission(MCP_ADDR);
  Wire.write(reg);
  Wire.write(value & 0xFF);
  Wire.write(value >> 8);
  return Wire.endTransmission() == 0;
}

static bool readPair(uint8_t reg, uint16_t& value) {
  Wire.beginTransmission(MCP_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)MCP_ADDR, (uint8_t)2) != 2) return false;
  uint8_t low = Wire.read();
  uint8_t high = Wire.read();
  value = low | (high << 8);
  return true;
}

// A transfer cut off half way can leave the expander holding SDA low. Clocking SCL frees it.
static void recoverBus() {
  Wire.end();
  pinMode(PIN_I2C_SCL, OUTPUT_OPEN_DRAIN);
  for (int i = 0; i < 9; i++) {
    digitalWrite(PIN_I2C_SCL, LOW);
    delayMicroseconds(5);
    digitalWrite(PIN_I2C_SCL, HIGH);
    delayMicroseconds(5);
  }
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
}

// Latches first, so a pin never becomes an output while its latch is still HIGH.
static bool writeState(uint16_t latches) {
  for (int i = 0; i < I2C_TRIES; i++) {
    uint16_t olat, iodir;
    if (writePair(REG_OLATA, latches) && writePair(REG_GPPUA, 0) && writePair(REG_IODIRA, directions) &&
        readPair(REG_OLATA, olat) && readPair(REG_IODIRA, iodir) && olat == latches && iodir == directions) {
      return true;
    }
    recoverBus();
  }
  return false;
}

bool outputsSet(uint8_t pin, bool high) {
  return writeState(high ? (1u << pin) : 0);
}

void outputsBegin() {
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  expanderOk = mcp.begin_I2C(MCP_ADDR, &Wire);

  if (!expanderOk) {
    Log(ERROR, "MCP23017 not found. Outputs have been disabled.");
    return;
  }

  // Outputs start LOW so no optocoupler is ever driven at boot.
  for (uint8_t pin : {
    TEMP_UP_PIN,
    TEMP_DOWN_PIN,
    DRIVER_SEAT_HEATER_PIN,
    PASSENGER_SEAT_HEATER_PIN,
    FRONT_DEFROST_PIN,
    REAR_DEFROST_PIN,
    FAN_UP_PIN,
    FAN_DOWN_PIN
  }) {
    directions &= ~(1u << pin);
  }
  if (CLIMATE_POWER_ENABLED) {
    directions &= ~(1u << CLIMATE_POWER_PIN);
  } else {
    Log(INFO, "Climate power button is disabled (CLIMATE_POWER_ENABLED); its pin is left undriven.");
  }
  if (!writeState(0)) Log(ERROR, "Could not set up the expander outputs.");
  Log(INFO, "MCP23017 intialized.");
}

void outputsCheck() {
  static bool unreachable = false;  // log a lost expander once, not twice a second
  if (!expanderOk) return;

  uint16_t olat, iodir;
  bool readOk = readPair(REG_OLATA, olat) && readPair(REG_IODIRA, iodir);
  if (readOk && olat == 0 && iodir == directions) {
    if (unreachable) Log(WARN, "Expander is answering again.");
    unreachable = false;
    return;
  }
  if (readOk) {
    Logf(WARN, "Expander state wrong while idle: latches 0x%04X (want 0), directions 0x%04X (want 0x%04X)",
         olat, iodir, directions);
  } else {
    recoverBus();
  }
  if (writeState(0)) {
    Log(WARN, "Expander outputs rewritten, all LOW.");
    unreachable = false;
  } else if (!unreachable) {
    Log(ERROR, "The expander does not answer: a button may be stuck pressed.");
    unreachable = true;
  }
}

bool outputsTakeFault() {
  bool f = fault;
  fault = false;
  return f;
}

void pressButton(uint8_t pin) {
  bool pressed = outputsSet(pin, true);
  if (pressed) delay(cfg.holdMs);
  bool released = writeState(0);
  if (!pressed || !released) {
    fault = true;
    Logf(ERROR, "Expander I2C error on pin %d (%s failed)", pin, released ? "press" : "release");
  }
  delay(cfg.gapMs);
}

void pressButton(uint8_t pin, int times) {
  for (int i = 0; i < times; i++) pressButton(pin);
}

// --- read-only diagnostics ------------------------------------------------------------
// MCP23017 registers (BANK=0, the power-on default).
static bool readReg(uint8_t reg, uint8_t& value) {
  Wire.beginTransmission(MCP_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)MCP_ADDR, (uint8_t)1) != 1) return false;
  value = Wire.read();
  return true;
}

void outputsPrintStatus() {
  Logf(INFO, "I2C: SDA GPIO %d, SCL GPIO %d, expander address 0x%02X", PIN_I2C_SDA, PIN_I2C_SCL, MCP_ADDR);
  static const char* names[] = {"Direction A", "Direction B", "Latch A", "Latch B", "Pins A", "Pins B"};
  static const uint8_t regs[] = {0x00, 0x01, 0x14, 0x15, 0x12, 0x13};
  uint8_t v[6];
  for (int i = 0; i < 6; i++) {
    if (!readReg(regs[i], v[i])) {
      Log(ERROR, "The expander does not answer on the I2C bus.");
      return;
    }
  }
  Logf(INFO, "%s = 0x%02X, %s = 0x%02X   (direction: 0 = output, 1 = input)", names[0], v[0], names[1], v[1]);
  Logf(INFO, "%s = 0x%02X, %s = 0x%02X   (what was last written to each output)", names[2], v[2], names[3], v[3]);
  Logf(INFO, "%s = 0x%02X, %s = 0x%02X   (what is on the pins right now)", names[4], v[4], names[5], v[5]);
  Log(INFO, "Expect direction 0x00 for bank A and bit 0 clear for bank B (pin 8 = GPB0).");
}
