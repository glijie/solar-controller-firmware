#pragma once

#include <Arduino.h>

enum GpNetFilterSampleResult : uint8_t {
  GP_NET_FILTER_ERROR = 0,
  GP_NET_FILTER_NEW_SAMPLE = 1,
  GP_NET_FILTER_DUPLICATE = 2,
  GP_NET_FILTER_STALE = 3
};

enum GpNetFilterMethod : uint8_t {
  GP_NET_FILTER_MOVING_AVERAGE = 0,
  GP_NET_FILTER_EMA = 1
};

void gpNetFilterSetDefaults();
void gpNetFilterConfigure(bool enabled,uint8_t method,uint8_t window,uint8_t alpha,uint8_t age,bool fast,uint16_t threshold);
void gpNetFilterResetRuntime();

bool gpNetFilterEnabled();
uint8_t gpNetFilterMethod();
uint8_t gpNetFilterWindow();
uint8_t gpNetFilterEmaAlphaPercent();
uint8_t gpNetFilterMaxAgeSec();
bool gpNetFilterFastImportEnabled();
uint16_t gpNetFilterFastImportThresholdW();
bool gpNetFilterFastImportActive();
long gpNetFilterLastUsedPowerW();
uint8_t gpNetFilterSampleCount();
bool gpNetFilterHasValue();
long gpNetFilterLastRawPowerW();
long gpNetFilterLastControlPowerW();
String gpNetFilterLastSampleIdentity();
bool gpNetFilterLastSampleHadIdentity();
String gpNetFilterLastError();

// sampleIdentity/hasIdentity zijn bron-onafhankelijk:
// - als de geselecteerde meter een echte meettijd/telegram-ID levert, wordt die
//   gebruikt om dubbele samples te negeren en stale data te herkennen;
// - zonder zo'n ID telt iedere geslaagde bestaande meterpoll als nieuwe sample.
GpNetFilterSampleResult gpNetFilterPush(long rawPowerW,
                                        const String& sampleIdentity,
                                        bool hasIdentity,
                                        long& controlPowerW);
