#include "../../plugin_api/PluginRegistry.h"
#include "Gp8630nOutput.h"
#include "Gp8630nNetFilter.h"
#include "Gp8630nMeterSample.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
using namespace SCPlugin;
static_assert(EXTENSION_LEVEL>=2,"GP8630N requires Core 2027.01.01.01 or newer");
namespace {
constexpr char ID[]="gp8630n";
constexpr uint16_t SCHEMA=1;
constexpr uint8_t SDA_PIN=21,SCL_PIN=23;
constexpr uint16_t BUS_SHARE=1;
constexpr uint32_t RETRY_MS=5000;
constexpr uint8_t CONFIG_SIZE=10;
enum FieldIndex:uint8_t { ADDRESS,MIN_ON,FILTER,METHOD,WINDOW,ALPHA,AGE,FAST,THRESHOLD };
const Choice addresses[]={{0x58,"0x58"},{0x59,"0x59"},{0x5a,"0x5A"},{0x5b,"0x5B"},{0x5c,"0x5C"},{0x5d,"0x5D"},{0x5e,"0x5E"},{0x5f,"0x5F"}};
const Choice yesno[]={{0,"Uit"},{1,"Aan"}};
const Choice methods[]={{0,"Voortschrijdend gemiddelde"},{1,"EMA"}};
const Field fields[]={
  {"address","I2C-adres","SDA GPIO21 / SCL GPIO23. Elk adres op deze bus moet uniek zijn.",0x58,0x5f,1,addresses,8},
  {"min_on","Minimum inschakelpercentage [%]","0 = uit; hysterese 2 procentpunt zoals in de bestaande regeling.",0,100,1,nullptr,0},
  {"filter","NORMAL-groepsfilter","Optioneel; beïnvloedt de gezamenlijke NORMAL-regeling, ook bij gemengde regelaars. Maximaal één filter per ESP32. Dashboard blijft ruwe netwaarde tonen.",0,1,1,yesno,2},
  {"method","Filtermethode","",0,1,1,methods,2},
  {"window","Aantal metingen (gemiddelde)","",1,20,1,nullptr,0},
  {"alpha","EMA alpha [%]","",5,100,1,nullptr,0},
  {"age","Maximale meetpauze [s]","Alleen als de meter een echte unieke meet-ID levert.",1,30,1,nullptr,0},
  {"fast","Snelle importcorrectie","",0,1,1,yesno,2},
  {"threshold","Importgrens [W]","",100,20000,1,nullptr,0}
};
struct Slot {
  bool prepared=false,ready=false,live=false,minGateActive=false,uncertain=false;
  Config config{};
  float applied=0,milliamp=0;
  uint16_t raw=0;
  uint32_t nextProbe=0;
  bool retryScheduled=false;
  const char* reason="GP8630N niet gekoppeld.";
};
Slot slots[SLOT_COUNT];
bool format(const Config& c){return c.version==SCHEMA&&c.length==CONFIG_SIZE;}
int32_t get(const Config& c,uint8_t field){
  return field==THRESHOLD?(int32_t(c.data[8])|int32_t(c.data[9])<<8):c.data[field];
}
bool defaults(uint8_t slot,Config& c){
  if(slot>=SLOT_COUNT)return false;
  c={};c.version=SCHEMA;c.length=CONFIG_SIZE;
  c.data[ADDRESS]=0x58+slot;c.data[WINDOW]=5;c.data[ALPHA]=20;c.data[AGE]=3;
  c.data[8]=1500&255;c.data[9]=1500>>8;
  return true;
}
bool read(uint8_t slot,const Config& c,uint8_t field,int32_t& v){
  if(slot>=SLOT_COUNT||!format(c)||field>=sizeof(fields)/sizeof(fields[0]))return false;
  v=get(c,field);return true;
}
bool write(uint8_t slot,Config& c,uint8_t field,int32_t v){
  if(slot>=SLOT_COUNT||!format(c)||field>=sizeof(fields)/sizeof(fields[0])||!fieldAllowed(fields[field],v))return false;
  c.data[field]=v&255;
  if(field==THRESHOLD)c.data[9]=v>>8;
  return true;
}
bool validate(uint8_t slot,const Config& c,const char*& reason){
  if(slot>=SLOT_COUNT||!format(c)){reason="Ongeldig GP8630N-configuratieformaat.";return false;}
  for(uint8_t i=0;i<sizeof(fields)/sizeof(fields[0]);++i)if(!fieldAllowed(fields[i],get(c,i))){reason="Ongeldige GP8630N-instelling.";return false;}
  reason="";return true;
}
bool resources(uint8_t slot,const Config& c,Claims& claims,const char*& reason){
  if(!validate(slot,c,reason))return false;
  return claims.add({Resource::Gpio,SDA_PIN,Direction::Peripheral,-1,BUS_SHARE})&&
    claims.add({Resource::Gpio,SCL_PIN,Direction::Peripheral,-1,BUS_SHARE})&&
    claims.add({Resource::I2cBus,0,Direction::Peripheral,-1,BUS_SHARE})&&
    claims.add({Resource::I2cAddress,c.data[ADDRESS],Direction::Peripheral,-1,0});
}
void failed(Slot& s,const char* why){
  s.ready=false;s.live=false;s.applied=0;s.milliamp=NAN;s.raw=0;s.reason=why;
  s.retryScheduled=true;s.nextProbe=millis()+RETRY_MS;
}
bool initialize(Slot& s){
  const uint8_t address=s.config.data[ADDRESS];
  if(!Gp8630nOutput::beginBus()){failed(s,"I2C-bus kon niet worden gestart.");return false;}
  if(!Gp8630nOutput::probe(address)){failed(s,"GP8630N niet gevonden.");return false;}
  if(!Gp8630nOutput::configure20mA(address)){failed(s,"GP8630N 0-20 mA modus kon niet worden ingesteld.");return false;}
  uint16_t raw=0;
  if(!Gp8630nOutput::writeSafeZero(address,raw)){failed(s,"GP8630N veilige 4 mA startwaarde kon niet worden geschreven.");return false;}
  s.ready=true;s.live=false;s.minGateActive=false;s.uncertain=false;s.applied=0;s.milliamp=4;s.raw=raw;s.retryScheduled=false;s.reason="";
  return true;
}
bool prepare(uint8_t slot,const Config& c,const char*& reason){
  if(!validate(slot,c,reason))return false;
  if(slots[slot].prepared){reason="GP8630N al voorbereid.";return false;}
  auto& s=slots[slot];s=Slot{};s.prepared=true;s.config=c;
  if(get(c,FILTER))gpNetFilterConfigure(true,get(c,METHOD),get(c,WINDOW),get(c,ALPHA),get(c,AGE),get(c,FAST),get(c,THRESHOLD));
  return true;
}
bool begin(uint8_t slot,const Config&,const char*& reason){
  if(slot>=SLOT_COUNT||!slots[slot].prepared){reason="GP8630N niet voorbereid.";return false;}
  // Existing behavior: missing I2C device stays unavailable and retries every 5 s.
  initialize(slots[slot]);reason="";return true;
}
Status status(uint8_t slot){
  if(slot>=SLOT_COUNT)return {false,false,false,0,0,-1,255,"Ongeldige GP8630N-slot."};
  const auto& s=slots[slot];return {s.ready,s.live,false,s.applied,0,-1,255,s.reason};
}
void stop(uint8_t slot,const char*){
  if(slot>=SLOT_COUNT)return;
  auto& s=slots[slot];if(!s.prepared)return;
  s.live=false;s.minGateActive=false;
  if(!s.ready)return; // deferred recovery attempts write zero first.
  uint16_t raw=0;
  if(!Gp8630nOutput::writeSafeZero(s.config.data[ADDRESS],raw)){
    s.uncertain=s.uncertain||s.applied>0;failed(s,"GP8630N 4 mA stop niet bevestigd.");return;
  }
  s.applied=0;s.raw=raw;s.milliamp=4;s.uncertain=false;s.reason="";
}
Status apply(uint8_t slot,const Command& cmd){
  if(slot>=SLOT_COUNT)return status(slot);
  auto& s=slots[slot];
  if(!s.ready||!cmd.valid||!isfinite(cmd.allowedPercent)||cmd.allowedPercent<=0||cmd.allowedPercent>100||!cmd.validityMs){stop(slot,"");return status(slot);}
  const float percent=cmd.allowedPercent;
  // Original step325 minimum-on logic including 2 percentage point hysteresis.
  float gpPercent=percent;
  const uint8_t minOn=s.config.data[MIN_ON];
  if(minOn>0){
    const float offBelow=(minOn>2)?(float)(minOn-2):0.0f;
    if(!s.minGateActive){if(percent>=(float)minOn)s.minGateActive=true;}
    else if(percent<=0.0f||percent<offBelow)s.minGateActive=false;
    if(!s.minGateActive)gpPercent=0.0f;
  } else s.minGateActive=percent>0.0f;
  uint16_t raw=0;float current=0;
  if(!Gp8630nOutput::writePercent(s.config.data[ADDRESS],gpPercent,raw,current)){
    s.uncertain=s.uncertain||s.applied>0||gpPercent>0;
    failed(s,"GP8630N communicatie verloren.");return status(slot);
  }
  s.raw=raw;s.applied=gpPercent;s.milliamp=current;s.live=true;s.reason="";return status(slot);
}
void service(uint8_t slot,uint32_t now){
  if(slot>=SLOT_COUNT)return;
  auto& s=slots[slot];if(!s.prepared||s.ready)return;
  if(s.retryScheduled&&int32_t(now-s.nextProbe)<0)return;
  initialize(s);
}
bool end(uint8_t slot){
  if(slot>=SLOT_COUNT)return false;
  auto& s=slots[slot];if(!s.prepared)return true;
  stop(slot,"");
  // A device which may still hold a nonzero DAC command cannot be released as safe.
  // Normal retries recover by writing the original 4 mA start value first.
  if(s.uncertain)return false;
  bool other=false;for(uint8_t i=0;i<SLOT_COUNT;++i)if(i!=slot&&slots[i].prepared)other=true;
  if(!other&&!Gp8630nOutput::endBus())return false;
  if(get(s.config,FILTER))gpNetFilterResetRuntime();
  s=Slot{};return true;
}
const char* diagnostics(uint8_t slot){
  static char text[256];
  if(slot>=SLOT_COUNT||!slots[slot].prepared)return "GP8630N niet gekoppeld.";
  const auto& s=slots[slot];
  if(!s.ready)snprintf(text,sizeof(text),"GP8630N 0x%02X: %s%s",s.config.data[ADDRESS],s.reason,s.uncertain?" Laatste fysieke uitgang niet bevestigd.":"");
  else snprintf(text,sizeof(text),"GP8630N 0x%02X verbonden: %.1f%% / %.2f mA, raw %u.",s.config.data[ADDRESS],double(s.applied),double(s.milliamp),s.raw);
  if(get(s.config,FILTER)&&gpNetFilterHasValue()){
    size_t n=strlen(text);
    snprintf(text+n,sizeof(text)-n," NORMAL-filter: ruw %ld W, gefilterd %ld W, gebruikt %ld W.",gpNetFilterLastRawPowerW(),gpNetFilterLastControlPowerW(),gpNetFilterLastUsedPowerW());
  }
  return text;
}
bool filterEnabled(uint8_t,const Config& c){return format(c)&&get(c,FILTER);}
SampleResult filterPush(uint8_t,const MeterSample& sample,long& control){
  switch(gpNetFilterPush(sample.watts,String(sample.identity?sample.identity:""),sample.hasIdentity,control)){
    case GP_NET_FILTER_NEW_SAMPLE:return SampleResult::New;
    case GP_NET_FILTER_DUPLICATE:return SampleResult::Duplicate;
    case GP_NET_FILTER_STALE:return SampleResult::Stale;
    default:return SampleResult::Error;
  }
}
const Descriptor descriptor={API_VERSION,sizeof(Descriptor),ID,"GP8630N - 4-20 mA via I2C","1.0.2",SCHEMA,Target::ClassicESP32,SLOT_COUNT,
 defaults,validate,resources,prepare,begin,apply,service,stop,end,status};
const Registrar reg(descriptor);
const bool readyReg=registerDeferredReady(&descriptor);
const bool holdReg=registerLocalHold(&descriptor);
const FieldEditor editor={&descriptor,fields,sizeof(fields)/sizeof(fields[0]),read,write,nullptr};
const bool editorReg=registerFieldEditor(&editor);
const PluginHooks hooks={&descriptor,diagnostics,nullptr};
const bool hookReg=registerPluginHooks(&hooks);
const NormalMeterFilter filter={&descriptor,filterEnabled,filterPush};
const bool filterReg=registerNormalMeterFilter(&filter);
const bool readerReg=registerMeterSampleReader(&descriptor,gpReadMeterSample);
}
