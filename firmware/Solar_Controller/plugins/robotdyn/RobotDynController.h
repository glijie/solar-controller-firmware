#pragma once
#include <Arduino.h>
#include "../../plugin_api/PluginApi.h"

// Vaste aansluitingen per lokaal slot, onafhankelijk van netwerkrol.
struct RobotDynPins {
  uint8_t dim, zeroCross, temp, fan;
};

const RobotDynPins* robotDynPins(uint8_t slot);

bool robotDynPrepare(uint8_t slot, bool released);
bool robotDynAttach(uint8_t slot);
bool robotDynDetach(uint8_t slot);
bool robotDynDetachAll();
bool robotDynShutdown();
void robotDynService();
float robotDynApply(uint8_t slot, float allowed, uint32_t validMs);
bool robotDynHasCommand(uint8_t slot);
const char* robotDynReason(uint8_t slot);

bool robotDynReady(uint8_t slot);
bool robotDynCanRelease(uint8_t slot);
bool robotDynTakeInterruption(uint8_t slot);
String robotDynDiagnostics(uint8_t slot);
SCPlugin::Status robotDynStatus(uint8_t slot);
