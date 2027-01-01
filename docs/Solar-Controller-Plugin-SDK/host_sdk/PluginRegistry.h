#pragma once
#include "PluginApi.h"
class String;
namespace SCPlugin {
bool validId(const char*);
bool registerPlugin(const Descriptor*);
class Registrar {
 public: explicit Registrar(const Descriptor& d) { registerPlugin(&d); }
};
void finalizeRegistry();
bool registryValid();
const char* registryReason();
uint8_t registryCount();
const Descriptor* registryAt(uint8_t);
const Descriptor* findPlugin(const char*);
bool compatible(const Descriptor*, Target);
// Hardware-independent number of intervals. Zero means native percentage.
// Standalone quantization is performed BEFORE the historical group planner;
// the output quantization limit is checked independently by the Core.
bool registerOutputPolicy(const Descriptor*,uint16_t standaloneSteps,uint16_t nearestOutputSteps);
uint16_t standaloneSteps(const Descriptor*);
uint16_t nearestOutputSteps(const Descriptor*);
// Opt-in local command hold without PWM quantization (remote TTL still enforced).
bool registerLocalHold(const Descriptor*);
bool localHold(const Descriptor*);
// Source compatibility with existing v1 PWM plugins; values are compiled in caller only.
bool registerLegacyPwm8(const Descriptor* d);
bool legacyPwm8(const Descriptor* d);
// Opt-in: begin() may succeed before the output is ready to accept power.
bool registerDeferredReady(const Descriptor*);
bool deferredReady(const Descriptor*);
// Optional plugin-owned read-only diagnostics and validation before a config change.
struct PluginHooks {
  const Descriptor* driver;
  const char* (*diagnostics)(uint8_t slot);
  bool (*validateChange)(uint8_t slot, const Config* previous, const Config& proposed, const char*& reason);
};
bool registerPluginHooks(const PluginHooks*);
const PluginHooks* findPluginHooks(const Descriptor*);
bool validatePluginChange(const Descriptor*, uint8_t slot, const Config* previous, const Config& proposed, const char*& reason);
// Optional first-stage choice field. Kept separate from Descriptor to preserve API v1 layout.
struct Choice { int16_t value; const char* label; };
struct ChoiceEditor {
  const char* id;
  const char* label;
  const Choice* (*options)(uint8_t slot, uint8_t& count);
  bool (*read)(uint8_t slot, const Config&, int16_t& value);
  bool (*write)(uint8_t slot, int16_t value, Config&);
  bool (*legacy)(uint8_t slot, uint8_t legacyProfile, int16_t legacyPin, Config&);
};
bool registerChoiceEditor(const ChoiceEditor*);
const ChoiceEditor* findChoiceEditor(const char* id);
bool choiceAllowed(const ChoiceEditor*, uint8_t slot, int16_t value);
// Additive extensions: API v1 Descriptor, Config and old ChoiceEditor are unchanged.
constexpr uint8_t MAX_FIELDS=16;
struct Field {
  const char* key;
  const char* label;
  const char* help;
  int32_t minimum, maximum, step;
  const Choice* choices; // optional select, otherwise integer input
  uint8_t choiceCount;
};
struct FieldEditor {
  const Descriptor* driver;
  const Field* fields;
  uint8_t count;
  bool (*read)(uint8_t slot,const Config&,uint8_t field,int32_t&);
  bool (*write)(uint8_t slot,Config&,uint8_t field,int32_t);
  // Optional explicit UI proposal for an older schema; never auto-activate.
  bool (*migrate)(uint8_t slot,const Config& older,Config& proposal);
};
bool registerFieldEditor(const FieldEditor*);
const FieldEditor* findFieldEditor(const Descriptor*);
bool fieldAllowed(const Field&,int32_t);
bool fieldProposal(const FieldEditor*,uint8_t,const Config&,bool same,Config&);
bool applyFields(const FieldEditor*,uint8_t,const Config& proposal,const int32_t* values,Config&);
enum class SampleResult : uint8_t { Error, New, Duplicate, Stale };
struct MeterSample { long watts; const char* identity; bool hasIdentity; };
struct NormalMeterFilter {
  const Descriptor* driver;
  bool (*enabled)(uint8_t,const Config&);
  SampleResult (*push)(uint8_t,const MeterSample&,long& controlWatts);
};
bool registerNormalMeterFilter(const NormalMeterFilter*);
const NormalMeterFilter* findNormalMeterFilter(const Descriptor*);
// Optional sample reader, called only for the owner of the active NORMAL filter.
// Core owns meter identity, transport and fallback; plugin supplies optional parsing.
using MeterTextReader=bool (*)(const char* path,String& text);
using MeterSampleReader=bool (*)(const char* meterType,MeterTextReader,long& watts,String& identity);
bool registerMeterSampleReader(const Descriptor*,MeterSampleReader);
MeterSampleReader findMeterSampleReader(const Descriptor*);

}
