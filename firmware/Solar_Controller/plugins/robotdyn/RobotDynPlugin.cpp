#include "RobotDynController.h"
#include "../../plugin_api/PluginRegistry.h"
#include <sdkconfig.h>
#include <string.h>
#include <math.h>

#if defined(CONFIG_IDF_TARGET_ESP32)
namespace {
using namespace SCPlugin;
static_assert(EXTENSION_LEVEL>=2,"Requires Core 2027.01.01.01 or newer");
constexpr const char* ID="robotdyn";
constexpr uint16_t SCHEMA=1;
constexpr uint16_t SHARED=1;
bool stopFailure=false;
const Choice choices[]={{0,"Alleen diagnose (0%)"},{1,"Gecontroleerd en vrijgeven"}};

bool read(uint8_t slot,const Config& c,int16_t& value) {
  if(!robotDynPins(slot)||c.version!=SCHEMA||c.length!=1||c.data[0]>1)return false;
  value=c.data[0];return true;
}
bool write(uint8_t slot,int16_t value,Config& c) {
  if(!robotDynPins(slot)||(value!=0&&value!=1))return false;
  c={};c.version=SCHEMA;c.length=1;c.data[0]=static_cast<uint8_t>(value);return true;
}
const Choice* options(uint8_t slot,uint8_t& count){count=robotDynPins(slot)?2:0;return choices;}
bool defaults(uint8_t slot,Config& c){return write(slot,0,c);}
bool legacy(uint8_t slot,uint8_t profile,int16_t,Config& c) {
  // Preserve the original stored DIM release for the same supported hardware profile.
  // Historical profile 1 is not supported by the original current driver.
  return (profile==2||profile==0xA2)&&write(slot,profile==0xA2?1:0,c);
}
bool validate(uint8_t slot,const Config& c,const char*& reason) {
  int16_t v=0;
  if(!read(slot,c,v)){reason="Ongeldige RobotDyn-configuratie; controleer de keuze opnieuw.";return false;}
  reason="";return true;
}
bool resources(uint8_t slot,const Config& c,Claims& claims,const char*& reason) {
  if(!validate(slot,c,reason))return false;
  const auto* p=robotDynPins(slot);
  return claims.add({Resource::Gpio,p->dim,Direction::Output,0,0})&&
    claims.add({Resource::Gpio,p->zeroCross,Direction::Input,-1,0})&&
    claims.add({Resource::Gpio,p->temp,Direction::Input,-1,0})&&
    claims.add({Resource::Gpio,p->fan,Direction::Output,1,0})&&
    claims.add({Resource::RmtGlobal,0,Direction::Peripheral,-1,SHARED})&&
    claims.add({Resource::GpTimer,0,Direction::Peripheral,-1,SHARED});
}
bool prepare(uint8_t slot,const Config& c,const char*& reason) {
  if(!validate(slot,c,reason))return false;
  if(!robotDynPrepare(slot,c.data[0]!=0)){reason=robotDynReason(slot);return false;}
  reason="";return true;
}
bool begin(uint8_t slot,const Config&,const char*& reason) {
  if(!robotDynAttach(slot)){reason=robotDynReason(slot);return false;}
  reason="";return true;
}
Status status(uint8_t slot) {
  auto s=robotDynStatus(slot);
  if(stopFailure){s.ready=false;s.appliedPercent=NAN;s.reason="RobotDyn-resourcevrijgave mislukt.";}
  return s;
}
Status apply(uint8_t slot,const Command& cmd) {
  robotDynApply(slot,cmd.valid?cmd.allowedPercent:0,cmd.valid?cmd.validityMs:0);
  return status(slot);
}
void service(uint8_t,uint32_t){robotDynService();}
void stop(uint8_t slot,const char* why) {
  // Same original shutdown on OTA or reboot, using the existing Core stop reasons.
  if(why && (!strcmp(why,"OTA-update.")||!strcmp(why,"Herstart."))) {
    if(!robotDynShutdown())stopFailure=true;
    return;
  }
  robotDynApply(slot,0,0);
}
bool end(uint8_t slot){return robotDynDetach(slot);}
const char* diagnostics(uint8_t slot) {
  static String message;
  const auto* p=robotDynPins(slot);
  if(!p)return "Ongeldig RobotDyn-slot.";
  message="DIM GPIO"+String(p->dim)+" / Z-C GPIO"+String(p->zeroCross)+" / TEMP GPIO"+String(p->temp)+
    " (niet bewaakt) / FAN GPIO"+String(p->fan)+" (opdracht continu aan; geen gemeten toerental) | "+
    robotDynDiagnostics(slot)+
    " | Alleen diagnose (0%): geen DIM-pulsen. De echte DIM-puls kan pas bij een vermogensopdracht worden getest. Vrijgave blijft na herstart actief.";
  return message.c_str();
}
bool validateChange(uint8_t slot,const Config* previous,const Config& proposed,const char*& reason) {
  if(!validate(slot,proposed,reason))return false;
  int16_t prior=0;
  const bool previouslyReleased=previous&&read(slot,*previous,prior)&&prior==1;
  if(proposed.data[0]==1&&!previouslyReleased&&!robotDynCanRelease(slot)) {
    static String message;
    message="Vrijgave geweigerd voor controller "+String(slot+1)+". "+robotDynDiagnostics(slot);
    reason=message.c_str();return false;
  }
  reason="";return true;
}
const Descriptor descriptor={API_VERSION,sizeof(Descriptor),ID,"RobotDyn 16/24/40 A","1.0.3",SCHEMA,
  Target::ClassicESP32,SLOT_COUNT,defaults,validate,resources,prepare,begin,apply,service,stop,end,status};
const Registrar registered(descriptor);
const bool policyRegistered=registerOutputPolicy(&descriptor,255,0);
const bool defer=registerDeferredReady(&descriptor);
const ChoiceEditor editor={ID,"DIM-vrijgave na controle van print en beveiligingen",options,read,write,legacy};
const bool editorRegistered=registerChoiceEditor(&editor);
const PluginHooks hooks={&descriptor,diagnostics,validateChange};
const bool hooksRegistered=registerPluginHooks(&hooks);
}
#endif
