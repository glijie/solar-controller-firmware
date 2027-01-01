#include "Gp8630nNetFilter.h"

#include <math.h>

namespace {

static constexpr uint8_t kMaxSamples = 20;
static constexpr uint8_t kDefaultWindow = 5;
static constexpr uint8_t kDefaultEmaAlphaPercent = 20;
static constexpr uint8_t kDefaultMaxAgeSec = 3;
static constexpr uint16_t kDefaultFastImportThresholdW = 1500;

bool cfgEnabled = false;
uint8_t cfgMethod = GP_NET_FILTER_MOVING_AVERAGE;
uint8_t cfgWindow = kDefaultWindow;
uint8_t cfgEmaAlphaPercent = kDefaultEmaAlphaPercent;
uint8_t cfgMaxAgeSec = kDefaultMaxAgeSec;
bool cfgFastImportEnabled = false;
uint16_t cfgFastImportThresholdW = kDefaultFastImportThresholdW;

long samples[kMaxSamples] = {0};
uint8_t sampleCount = 0;
uint8_t writeIndex = 0;
double emaValue = 0.0;
bool emaInitialized = false;
String lastSampleIdentity;
bool lastSampleHadIdentity = false;
unsigned long lastUniqueSampleMs = 0;
long lastRawPowerW = 0;
long lastControlPowerW = 0;
long lastUsedPowerW = 0;
bool fastImportActive = false;
bool hasControlValue = false;
String lastError;
bool staleLatched = false;

long computeAverage() {
  if (sampleCount == 0) return 0;
  int64_t sum = 0;
  for (uint8_t i = 0; i < sampleCount; i++) sum += samples[i];
  const double avg = (double)sum / (double)sampleCount;
  return (long)lround(avg);
}

long computeEma(long rawPowerW) {
  const double alpha = (double)cfgEmaAlphaPercent / 100.0;
  if (!emaInitialized) {
    emaValue = (double)rawPowerW;
    emaInitialized = true;
  } else {
    emaValue = alpha * (double)rawPowerW + (1.0 - alpha) * emaValue;
  }
  return (long)lround(emaValue);
}

void clearSamples() {
  for (uint8_t i = 0; i < kMaxSamples; i++) samples[i] = 0;
  sampleCount = 0;
  writeIndex = 0;
  emaValue = 0.0;
  emaInitialized = false;
  hasControlValue = false;
}

} // namespace

void gpNetFilterSetDefaults() {
  cfgEnabled = false;
  cfgMethod = GP_NET_FILTER_MOVING_AVERAGE;
  cfgWindow = kDefaultWindow;
  cfgEmaAlphaPercent = kDefaultEmaAlphaPercent;
  cfgMaxAgeSec = kDefaultMaxAgeSec;
  cfgFastImportEnabled = false;
  cfgFastImportThresholdW = kDefaultFastImportThresholdW;
  gpNetFilterResetRuntime();
}

void gpNetFilterConfigure(bool enabled,uint8_t method,uint8_t window,uint8_t alpha,uint8_t age,bool fast,uint16_t threshold) {
  cfgEnabled=enabled;
  cfgMethod=method;
  cfgWindow=window;
  cfgEmaAlphaPercent=alpha;
  cfgMaxAgeSec=age;
  cfgFastImportEnabled=fast;
  cfgFastImportThresholdW=threshold;
  gpNetFilterResetRuntime();
}

void gpNetFilterResetRuntime() {
  clearSamples();
  lastSampleIdentity = "";
  lastSampleHadIdentity = false;
  lastUniqueSampleMs = 0;
  lastRawPowerW = 0;
  lastControlPowerW = 0;
  lastUsedPowerW = 0;
  fastImportActive = false;
  lastError = "";
  staleLatched = false;
}

bool gpNetFilterEnabled() { return cfgEnabled; }
uint8_t gpNetFilterMethod() { return cfgMethod; }
uint8_t gpNetFilterWindow() { return cfgWindow; }
uint8_t gpNetFilterEmaAlphaPercent() { return cfgEmaAlphaPercent; }
uint8_t gpNetFilterMaxAgeSec() { return cfgMaxAgeSec; }
bool gpNetFilterFastImportEnabled() { return cfgFastImportEnabled; }
uint16_t gpNetFilterFastImportThresholdW() { return cfgFastImportThresholdW; }
bool gpNetFilterFastImportActive() { return fastImportActive; }
long gpNetFilterLastUsedPowerW() { return lastUsedPowerW; }
uint8_t gpNetFilterSampleCount() { return sampleCount; }
bool gpNetFilterHasValue() { return hasControlValue; }
long gpNetFilterLastRawPowerW() { return lastRawPowerW; }
long gpNetFilterLastControlPowerW() { return lastControlPowerW; }
String gpNetFilterLastSampleIdentity() { return lastSampleIdentity; }
bool gpNetFilterLastSampleHadIdentity() { return lastSampleHadIdentity; }
String gpNetFilterLastError() { return lastError; }

GpNetFilterSampleResult gpNetFilterPush(long rawPowerW,
                                        const String& sampleIdentity,
                                        bool hasIdentity,
                                        long& controlPowerW) {
  const unsigned long now = millis();
  lastRawPowerW = rawPowerW;

  // Exacte deduplicatie alleen als de geselecteerde bron een echte meet-ID levert.
  if (hasIdentity) {
    if (sampleIdentity.length() == 0) {
      lastError = "Meet-ID ontbreekt terwijl de geselecteerde meter deze zou leveren.";
      controlPowerW = hasControlValue ? lastUsedPowerW : rawPowerW;
      return GP_NET_FILTER_ERROR;
    }

    if (lastSampleHadIdentity && lastSampleIdentity.length() > 0 && sampleIdentity == lastSampleIdentity) {
      controlPowerW = hasControlValue ? lastUsedPowerW : rawPowerW;
      if (lastUniqueSampleMs != 0 && (now - lastUniqueSampleMs) > ((unsigned long)cfgMaxAgeSec * 1000UL)) {
        lastError = "Geen nieuwe unieke meterwaarde binnen de ingestelde maximale meetpauze.";
        staleLatched = true;
        return GP_NET_FILTER_STALE;
      }
      lastError = "";
      return GP_NET_FILTER_DUPLICATE;
    }
  }

  lastSampleIdentity = hasIdentity ? sampleIdentity : "";
  lastSampleHadIdentity = hasIdentity;
  lastUniqueSampleMs = now;

  if (staleLatched) {
    clearSamples();
    staleLatched = false;
  }

  if (cfgMethod == GP_NET_FILTER_EMA) {
    if (sampleCount < 255) sampleCount++;
    lastControlPowerW = computeEma(rawPowerW);
  } else {
    if (sampleCount < cfgWindow) {
      samples[sampleCount++] = rawPowerW;
      writeIndex = sampleCount % cfgWindow;
    } else {
      samples[writeIndex] = rawPowerW;
      writeIndex = (uint8_t)((writeIndex + 1) % cfgWindow);
    }
    lastControlPowerW = computeAverage();
  }

  hasControlValue = true;

  // Optionele snelle importcorrectie: alleen op een NIEUWE ruwe meting.
  // Hiermee kan NORMAL direct terugregelen bij een echte grote netimport, zonder
  // meerdere seconden op het gefilterde gemiddelde te wachten. De drempel moet
  // bewust boven normale SCA/burst-sprongen worden gekozen; daarom staat deze
  // functie standaard UIT en is 1500 W alleen een veilig startpunt.
  fastImportActive = cfgFastImportEnabled && rawPowerW >= (long)cfgFastImportThresholdW;
  lastUsedPowerW = fastImportActive ? rawPowerW : lastControlPowerW;
  controlPowerW = lastUsedPowerW;
  lastError = "";
  return GP_NET_FILTER_NEW_SAMPLE;
}
