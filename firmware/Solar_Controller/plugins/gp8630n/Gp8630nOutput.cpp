#include "Gp8630nOutput.h"

#include <Wire.h>
#include <math.h>

static constexpr int OUTPUT_I2C_SDA_PIN=21;
static constexpr int OUTPUT_I2C_SCL_PIN=23;

namespace {

// GP8630N protocol values from DFRobot GP8XXX reference implementation.
static constexpr uint8_t kModelRegister = 0x01;
static constexpr uint8_t kDataRegister = 0x02;
static constexpr uint8_t kMode0To20mA = 0x24;
static constexpr float kMinCurrentMilliamp = 4.0f;
static constexpr float kMaxCurrentMilliamp = 20.0f;
static constexpr uint32_t kFullScale = 65535UL;

bool busStarted = false;

bool writeRegister(uint8_t address, uint8_t reg, const uint8_t* data, size_t len) {
  Wire.beginTransmission(address);
  Wire.write(reg);
  for (size_t i = 0; i < len; i++) Wire.write(data[i]);
  return Wire.endTransmission() == 0;
}

uint16_t milliampToRaw(float milliamp) {
  if (!isfinite(milliamp)) milliamp = kMinCurrentMilliamp;
  if (milliamp < 0.0f) milliamp = 0.0f;
  if (milliamp > kMaxCurrentMilliamp) milliamp = kMaxCurrentMilliamp;
  return (uint16_t)lroundf((milliamp / kMaxCurrentMilliamp) * (float)kFullScale);
}

bool writeRaw(uint8_t address, uint16_t raw) {
  const uint8_t payload[2] = {
    (uint8_t)(raw & 0xFF),
    (uint8_t)((raw >> 8) & 0xFF),
  };
  return writeRegister(address, kDataRegister, payload, sizeof(payload));
}

} // namespace

namespace Gp8630nOutput {

bool beginBus() {
  if (busStarted) return true;
  const bool ok = Wire.begin(OUTPUT_I2C_SDA_PIN, OUTPUT_I2C_SCL_PIN);
  if (!ok) return false;
  Wire.setClock(100000);
  busStarted = true;
  return true;
}

bool endBus() {
  if (!busStarted) return true;
  if (!Wire.end()) return false;
  busStarted=false;
  return true;
}

bool probe(uint8_t address) {
  if (!beginBus()) return false;
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

bool configure20mA(uint8_t address) {
  if (!probe(address)) return false;
  const uint8_t mode = kMode0To20mA;
  return writeRegister(address, kModelRegister, &mode, 1);
}

bool writePercent(uint8_t address, float percent, uint16_t& rawOut, float& milliampOut) {
  if (!beginBus()) return false;
  if (!isfinite(percent)) percent = 0.0f;
  if (percent < 0.0f) percent = 0.0f;
  if (percent > 100.0f) percent = 100.0f;

  const float current = kMinCurrentMilliamp + ((kMaxCurrentMilliamp - kMinCurrentMilliamp) * (percent / 100.0f));
  const uint16_t raw = milliampToRaw(current);
  if (!writeRaw(address, raw)) return false;

  rawOut = raw;
  milliampOut = current;
  return true;
}

bool writeSafeZero(uint8_t address, uint16_t& rawOut) {
  float current = 0.0f;
  return writePercent(address, 0.0f, rawOut, current);
}

} // namespace Gp8630nOutput
