// Solar Controller Developer Kit: NO physical output, no Arduino hardware calls.
// Copy only the sdk_demo directory into the Core's src/plugins.
// Change ID, version, fields and implementation when developing your own driver.
#include "../../plugin_api/PluginRegistry.h"
#include <cmath>
#include <cstdio>
using namespace SCPlugin;
static_assert(API_VERSION==1 && EXTENSION_LEVEL>=1,"Requires Core .07 / API v1 extension 1");
namespace {
constexpr char ID[]="sdk_demo";
constexpr uint16_t SCHEMA=1;
constexpr uint8_t CONFIG_SIZE=3;
const Choice OUTPUTS[]={{4,"GPIO4"},{13,"GPIO13"},{14,"GPIO14"},{19,"GPIO19"},{21,"GPIO21"},{23,"GPIO23"},{25,"GPIO25"},{26,"GPIO26"},{27,"GPIO27"},{32,"GPIO32"}};
const Choice INPUTS[]={{4,"GPIO4"},{13,"GPIO13"},{14,"GPIO14"},{19,"GPIO19"},{21,"GPIO21"},{23,"GPIO23"},{25,"GPIO25"},{26,"GPIO26"},{27,"GPIO27"},{32,"GPIO32"},{34,"GPIO34"},{35,"GPIO35"},{36,"GPIO36"},{39,"GPIO39"}};
const Field FIELDS[]={
 {"output","Voorbeeld uitgang GPIO","Alleen reservering; deze DEMO stuurt geen GPIO aan.",0,39,1,OUTPUTS,10},
 {"input","Voorbeeld ingang GPIO","Alleen reservering; deze DEMO leest geen GPIO.",0,39,1,INPUTS,14},
 {"cap","Simulatielimiet [%]","Begrenst de getoonde demo-opdracht; fysieke uitgang blijft 0%.",0,100,1,nullptr,0}
};
struct Slot {
 bool prepared=false,ready=false,live=false;
 uint8_t pin=0,cap=0;
 float requested=0;
};
Slot slots[SLOT_COUNT];
bool format(const Config& c){return c.version==SCHEMA&&c.length==CONFIG_SIZE;}
bool defaults(uint8_t slot,Config& c){
 if(slot>=SLOT_COUNT)return false;
 static const uint8_t out[]={13,14,19},in[]={34,35,39};
 c={};c.version=SCHEMA;c.length=CONFIG_SIZE;
 c.data[0]=out[slot];c.data[1]=in[slot];c.data[2]=100;return true;
}
bool read(uint8_t slot,const Config& c,uint8_t index,int32_t& v){
 if(slot>=SLOT_COUNT||!format(c)||index>=CONFIG_SIZE)return false;
 v=c.data[index];return true;
}
bool write(uint8_t slot,Config& c,uint8_t index,int32_t v){
 if(slot>=SLOT_COUNT||!format(c)||index>=CONFIG_SIZE||!fieldAllowed(FIELDS[index],v))return false;
 c.data[index]=static_cast<uint8_t>(v);return true;
}
bool validate(uint8_t slot,const Config& c,const char*& reason){
 if(slot>=SLOT_COUNT||!format(c)){reason="DEMO: ongeldige configuratieversie.";return false;}
 for(uint8_t i=0;i<CONFIG_SIZE;++i)if(!fieldAllowed(FIELDS[i],c.data[i])){reason="DEMO: ongeldige veldwaarde.";return false;}
 if(c.data[0]==c.data[1]){reason="DEMO: ingang en uitgang moeten verschillend zijn.";return false;}
 reason="";return true;
}
bool resources(uint8_t slot,const Config& c,Claims& claims,const char*& reason){
 if(!validate(slot,c,reason))return false;
 // Demonstration claims only. Actual drivers must claim every physical resource.
 if(!claims.add({Resource::Gpio,c.data[0],Direction::Output,0,0})||
    !claims.add({Resource::Gpio,c.data[1],Direction::Input,-1,0})){
  reason="DEMO: reservering mislukt.";return false;
 }
 return true;
}
bool prepare(uint8_t slot,const Config& c,const char*& reason){
 if(!validate(slot,c,reason))return false;
 auto& s=slots[slot];if(s.prepared){reason="DEMO: reeds voorbereid.";return false;}
 s=Slot{};s.prepared=true;s.pin=c.data[0];s.cap=c.data[2];reason="";return true;
}
bool begin(uint8_t slot,const Config&,const char*& reason){
 if(slot>=SLOT_COUNT||!slots[slot].prepared){reason="DEMO: niet voorbereid.";return false;}
 slots[slot].ready=true;reason="";return true;
}
Status status(uint8_t slot){
 if(slot>=SLOT_COUNT)return {false,false,false,0,0,-1,255,"DEMO: ongeldig slot."};
 const auto& s=slots[slot];
 // DO NOT report simulated power as real power: physical appliedPercent is always 0.
 return {s.ready,s.live,false,0,0,s.prepared?int8_t(s.pin):int8_t(-1),255,
   "DEMO: geen fysieke aansturing."};
}
void stop(uint8_t slot,const char*){
 if(slot>=SLOT_COUNT)return;
 slots[slot].live=false;slots[slot].requested=0;
}
Status apply(uint8_t slot,const Command& cmd){
 if(slot>=SLOT_COUNT)return status(slot);
 auto& s=slots[slot];
 if(!s.ready||!cmd.valid||!std::isfinite(cmd.allowedPercent)||cmd.allowedPercent<=0||cmd.allowedPercent>100||!cmd.validityMs){
  stop(slot,"DEMO: ongeldige opdracht.");return status(slot);
 }
 s.requested=cmd.allowedPercent>s.cap?float(s.cap):cmd.allowedPercent;
 s.live=true;return status(slot);
}
void service(uint8_t,uint32_t){} // Hardware-specific timed work goes here or in a properly managed timer.
bool end(uint8_t slot){
 if(slot>=SLOT_COUNT)return false;
 stop(slot,"");slots[slot]=Slot{};return true; // also handles partial initialization
}
const char* diagnostics(uint8_t slot){
 static char message[SLOT_COUNT][128];
 if(slot>=SLOT_COUNT)return "DEMO: ongeldig slot.";
 const auto& s=slots[slot];
 std::snprintf(message[slot],sizeof(message[slot]),"DEMO: gevraagde simulatie %.2f%%, echte uitgang 0%%; geen GPIO aangestuurd.",double(s.requested));
 return message[slot];
}
bool validateChange(uint8_t slot,const Config*,const Config& proposed,const char*& reason){
 return validate(slot,proposed,reason);
}
const Descriptor descriptor={API_VERSION,sizeof(Descriptor),ID,"SDK DEMO (GEEN hardware)","1.0.0",SCHEMA,
 Target::ClassicESP32,SLOT_COUNT,defaults,validate,resources,prepare,begin,apply,service,stop,end,status};
const Registrar registered(descriptor);
const FieldEditor editor={&descriptor,FIELDS,CONFIG_SIZE,read,write,nullptr};
const bool editorRegistered=registerFieldEditor(&editor);
const PluginHooks hooks={&descriptor,diagnostics,validateChange};
const bool hooksRegistered=registerPluginHooks(&hooks);
}
