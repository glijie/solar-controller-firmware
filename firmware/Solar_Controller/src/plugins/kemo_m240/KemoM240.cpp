#include "../../plugin_api/PluginRegistry.h"
#include <math.h>
#if defined(ARDUINO_ARCH_ESP32)
#include <Arduino.h>
#include <sdkconfig.h>
#endif
#if defined(CONFIG_IDF_TARGET_ESP32) || defined(SC_KEMO_HOST_TEST)
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

namespace {
using namespace SCPlugin;
static_assert(EXTENSION_LEVEL>=2,"Requires Core 2027.01.01.01 or newer");
constexpr const char* ID="kemo_m240";
constexpr uint16_t SCHEMA=1;
constexpr uint8_t DEFAULT_PINS[]={25,26,27};
constexpr uint32_t FREQUENCY=1000;
constexpr uint8_t RESOLUTION=8;
constexpr uint16_t TIMER_SHARE=0x4b01;
const Choice fixed[]={{25,"GPIO25"}};
const Choice optional[]={{26,"GPIO26"},{27,"GPIO27"},{32,"GPIO32"}};
const Choice* options(uint8_t slot,uint8_t& n) {
  n=slot==0?1:slot<SLOT_COUNT?3:0;return slot==0?fixed:optional;
}
bool pinAllowed(uint8_t slot,int16_t pin) {
  uint8_t n=0;const auto* p=options(slot,n);
  for(uint8_t i=0;i<n;++i)if(p[i].value==pin)return true;
  return false;
}
bool configWrite(uint8_t slot,int16_t pin,Config& c) {
  if(!pinAllowed(slot,pin))return false;
  c={};c.version=SCHEMA;c.length=1;c.data[0]=static_cast<uint8_t>(pin);return true;
}
bool configRead(uint8_t slot,const Config& c,int16_t& pin) {
  if(c.version!=SCHEMA||c.length!=1||!pinAllowed(slot,c.data[0]))return false;
  pin=c.data[0];return true;
}
bool defaults(uint8_t slot,Config& c) {return slot<SLOT_COUNT&&configWrite(slot,DEFAULT_PINS[slot],c);}
bool legacy(uint8_t slot,uint8_t profile,int16_t pin,Config& c) {
  return profile==0&&configWrite(slot,pin,c);
}
bool validate(uint8_t slot,const Config& c,const char*& reason) {
  int16_t pin=-1; if(!configRead(slot,c,pin)){reason="Ongeldige Kemo GPIO-configuratie.";return false;}reason="";return true;
}
bool resources(uint8_t slot,const Config& c,Claims& claims,const char*& reason) {
  if(!validate(slot,c,reason))return false;
  return claims.add({Resource::Gpio,c.data[0],Direction::Output,0,0})&&
    claims.add({Resource::LedcChannel,slot,Direction::Peripheral,-1,0})&&
    claims.add({Resource::LedcTimer,static_cast<uint8_t>(slot/2),Direction::Peripheral,-1,TIMER_SHARE});
}
struct Slot {
  bool prepared=false,attached=false,ready=false,live=false,interrupted=false,uncertain=false;
  int8_t pin=-1;
  uint8_t duty=0;
  const char* reason="Niet gekoppeld.";
};
Slot slots[SLOT_COUNT];
StaticSemaphore_t mutexStorage;
SemaphoreHandle_t mutex=nullptr;
struct Guard {
  bool locked;
  Guard():locked(mutex && xSemaphoreTake(mutex,portMAX_DELAY)==pdTRUE){}
  ~Guard(){if(locked)xSemaphoreGive(mutex);}
};
float pct(uint8_t duty){return (static_cast<float>(duty)/255.0f)*100.0f;}
Status snapshot(uint8_t slot,bool consume=false) {
  auto& s=slots[slot];
  const Status out={s.ready,s.live,s.interrupted,s.uncertain?NAN:pct(s.duty),s.duty,s.pin,slot,s.reason};
  if(consume)s.interrupted=false;
  return out;
}
Status unavailable(){return {false,false,false,0,0,-1,255,"Kemo niet gekoppeld."};}
// Called only with mutex held. A failed write never leaves output intentionally active.
bool zero(uint8_t slot,const char* reason) {
  auto& s=slots[slot];s.live=false;s.reason=reason;
  if(!s.prepared)return !s.uncertain;
  if(s.attached&&!ledcWriteChannel(slot,0)) {
    s.ready=false;s.interrupted=true;s.reason="LEDC stop mislukt; uitgang losgekoppeld.";
    if(!ledcDetach(s.pin)){s.uncertain=true;s.reason="LEDC stop en detach mislukt.";return false;}
    s.attached=false;
    digitalWrite(s.pin,LOW);pinMode(s.pin,OUTPUT);digitalWrite(s.pin,LOW);
  }
  s.duty=0;s.uncertain=false;
  return true;
}
bool prepare(uint8_t slot,const Config& c,const char*& reason) {
  if(!validate(slot,c,reason))return false;
  if(!mutex)mutex=xSemaphoreCreateMutexStatic(&mutexStorage);
  if(!mutex){reason="Kemo mutex niet beschikbaar.";return false;}
  Guard lock;
  if(!lock.locked||slots[slot].prepared){reason="Kemo voorbereiding geweigerd.";return false;}
  auto& s=slots[slot];s=Slot{};s.pin=c.data[0];s.prepared=true;
  digitalWrite(s.pin,LOW);pinMode(s.pin,OUTPUT);digitalWrite(s.pin,LOW);
  reason="";return true;
}
bool begin(uint8_t slot,const Config& c,const char*& reason) {
  if(!validate(slot,c,reason))return false;
  Guard lock;
  if(!lock.locked||!slots[slot].prepared||slots[slot].pin!=c.data[0]){reason="Kemo niet voorbereid.";return false;}
  auto& s=slots[slot];
  if(!ledcAttachChannel(s.pin,FREQUENCY,RESOLUTION,slot)){reason="LEDC koppeling mislukt.";return false;}
  s.attached=true;
  if(!ledcWriteChannel(slot,0)){zero(slot,"LEDC initialisatie mislukt.");reason="LEDC initialisatie mislukt.";return false;}
  s.ready=true;s.reason="Kemo gereed (0%).";reason="";return true;
}
Status apply(uint8_t slot,const Command& cmd) {
  if(slot>=SLOT_COUNT)return unavailable();
  Guard lock;if(!lock.locked)return unavailable();
  auto& s=slots[slot];
  if(!s.ready||s.interrupted||!cmd.valid||!isfinite(cmd.allowedPercent)||cmd.allowedPercent<=0||cmd.allowedPercent>100||!cmd.validityMs) {
    zero(slot,"Kemo opdracht geweigerd.");return snapshot(slot);
  }
  // Identical to the original mcPercentToDuty for a valid 0..100% command.
  const unsigned duty=static_cast<unsigned>(lroundf((cmd.allowedPercent/100.0f)*255.0f));
  if(!ledcWriteChannel(slot,duty)) {
    s.ready=false;s.interrupted=true;zero(slot,"LEDC schrijfopdracht mislukt.");return snapshot(slot);
  }
  s.duty=static_cast<uint8_t>(duty);s.live=true;
  s.reason="";return snapshot(slot);
}
void service(uint8_t,uint32_t) {}
void stop(uint8_t slot,const char*) {
  if(slot>=SLOT_COUNT)return;
  Guard lock;if(lock.locked)zero(slot,"Kemo gestopt door Core.");
}
bool end(uint8_t slot) {
  if(slot>=SLOT_COUNT)return false;
  if(!mutex)return true;
  {
    Guard lock;if(!lock.locked)return false;
    auto& s=slots[slot];
    if(s.prepared) {
      if(!zero(slot,"Kemo loskoppelen."))return false;
      if(s.attached&&!ledcDetach(s.pin)){s.ready=false;s.uncertain=true;return false;}
      digitalWrite(s.pin,LOW);pinMode(s.pin,OUTPUT);digitalWrite(s.pin,LOW);
      // Release the GPIO; external fail-safe pull-down must hold the hardware off.
      pinMode(s.pin,INPUT);s=Slot{};
    }
  }
  return true;
}
Status status(uint8_t slot) {
  if(slot>=SLOT_COUNT)return unavailable();
  Guard lock;return lock.locked?snapshot(slot,true):unavailable();
}
const Descriptor descriptor={API_VERSION,sizeof(Descriptor),ID,"Kemo M240","1.0.3",SCHEMA,Target::ClassicESP32,SLOT_COUNT,
  defaults,validate,resources,prepare,begin,apply,service,stop,end,status};
const Registrar registered(descriptor);
const bool policyRegistered=registerOutputPolicy(&descriptor,255,255);
const bool holdRegistered=registerLocalHold(&descriptor);
const ChoiceEditor editor={ID,"Kemo PWM GPIO",options,configRead,configWrite,legacy};
const bool editorRegistered=registerChoiceEditor(&editor);
}
#endif
