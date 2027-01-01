#pragma once

#include <Arduino.h>

namespace Gp8630nOutput {

bool beginBus();
bool endBus();
bool probe(uint8_t address);
bool configure20mA(uint8_t address);
bool writePercent(uint8_t address, float percent, uint16_t& rawOut, float& milliampOut);
bool writeSafeZero(uint8_t address, uint16_t& rawOut);

} // namespace Gp8630nOutput
