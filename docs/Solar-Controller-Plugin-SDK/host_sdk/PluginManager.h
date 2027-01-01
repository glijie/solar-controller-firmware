#pragma once
#include "PluginRegistry.h"
namespace SCPlugin {
Target currentTarget();
struct SlotState {
  bool bound;
  Status status;
};
class Manager {
 public:
  // preflight does not actuate any hardware. start repeats preflight before prepare/begin.
  bool preflight(const Selection (&slots)[SLOT_COUNT], Target target, const char*& reason) const;
  bool start(const Selection (&slots)[SLOT_COUNT], Target target, const char*& reason);
  bool endAll();
  void stop(uint8_t slot, const char* reason);
  void stopAll(const char* reason, bool latch);
  void service(uint32_t now);
  Status apply(uint8_t slot, float allowed, uint32_t ttl, uint32_t now, bool local = false);
  SlotState state(uint8_t slot) const;
  float standaloneRequest(float allowed) const;
  MeterSampleReader normalMeterReader() const {return hasNormalMeterFilter()?findMeterSampleReader(filter_->driver):nullptr;}
  bool latched() const { return latched_; }
  bool hasNormalMeterFilter() const { return filter_ && !latched_; }
  SampleResult normalMeterSample(const MeterSample& sample,long& controlWatts) const {
    controlWatts=sample.watts;
    return hasNormalMeterFilter()?filter_->push(filterSlot_,sample,controlWatts):SampleResult::New;
  }
 private:
  struct Binding {
    const Descriptor* driver;
    bool bound;
    Status status;
    uint32_t at;
    uint32_t ttl;
    bool expires;
    uint32_t sequence;
    float limit;
  };
  Binding bindings_[SLOT_COUNT]{};
  bool latched_ = false;
  const NormalMeterFilter* filter_=nullptr;
  uint8_t filterSlot_=0;
};
Manager& manager();
}
