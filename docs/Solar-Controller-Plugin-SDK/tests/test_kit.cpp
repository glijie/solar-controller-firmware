#include "PluginManager.h"
#include "PluginSelection.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
using namespace SCPlugin;
namespace {
struct State{bool ready,live;float applied;};
State state[SLOT_COUNT]{};
// Independent host-only fixture. Never install it as an Arduino plugin.
bool defaults(uint8_t,Config& c){c={};c.version=1;c.length=5;c.data[1]=25;return true;}
bool valid(uint8_t n,const Config& c,const char*& r){r="fixture config";return n<SLOT_COUNT&&c.version==1&&c.length==5;}
bool claims(uint8_t n,const Config& c,Claims& r,const char*& why){
 if(!valid(n,c,why))return false;
 switch(c.data[0]){
  case 0: return r.add({Resource::Gpio,c.data[1],Direction::Output,0,0});
  case 1: return r.add({Resource::Gpio,c.data[1],Direction::Peripheral,-1,1})&&
    r.add({Resource::Gpio,c.data[2],Direction::Peripheral,-1,1})&&
    r.add({Resource::I2cBus,c.data[3],Direction::Peripheral,-1,1})&&
    r.add({Resource::I2cAddress,uint8_t(c.data[3]*128+c.data[4]),Direction::Peripheral,-1,0});
  case 2: return r.add({Resource::LedcChannel,c.data[1],Direction::Peripheral,-1,0})&&
    r.add({Resource::LedcTimer,c.data[2],Direction::Peripheral,-1,c.data[3]});
  case 3: return r.add({Resource::RmtGlobal,0,Direction::Peripheral,-1,1});
  case 4: return r.add({Resource::RmtTx,c.data[1],Direction::Peripheral,-1,0});
  case 5: return r.add({Resource::GpTimer,c.data[1],Direction::Peripheral,-1,0});
  case 6: return r.add({Resource::Gpio,c.data[1],Direction::Input,-1,0});
  case 7: for(unsigned i=0;i<MAX_CLAIMS+1u;++i)r.add({Resource::Gpio,25,Direction::Output,0,0});return true;
  default:return false;
 }
}
bool prepare(uint8_t n,const Config&,const char*&){state[n]={};return true;}
bool begin(uint8_t n,const Config&,const char*&){state[n].ready=true;return true;}
void stop(uint8_t n,const char*){state[n].live=false;state[n].applied=0;}
bool end(uint8_t n){state[n]={};return true;}
Status status(uint8_t n){return {state[n].ready,state[n].live,false,state[n].applied,0,-1,255,""};}
bool roundNearest=false;
Status apply(uint8_t n,const Command& c){state[n].live=true;
 state[n].applied=roundNearest?float(std::lround((c.allowedPercent/100.f)*1023.f))/1023.f*100.f:c.allowedPercent;
 return status(n);
}
void service(uint8_t,uint32_t){}
bool filterEnabled(uint8_t,const Config& c){return c.data[0]==6&&c.data[2]==1;}
SampleResult filterPush(uint8_t,const MeterSample& s,long& v){v=s.watts/2;return SampleResult::New;}
const Descriptor a={API_VERSION,sizeof(Descriptor),"sdk_fixture_a","Fixture A","1",1,Target::ClassicESP32,3,defaults,valid,claims,prepare,begin,apply,service,stop,end,status};
const Registrar ra(a);
const Descriptor b={API_VERSION,sizeof(Descriptor),"sdk_fixture_b","Fixture B","1",1,Target::ClassicESP32,3,defaults,valid,claims,prepare,begin,apply,service,stop,end,status};
const Registrar rb(b);
const bool rbPolicy=registerOutputPolicy(&b,1023,1023);
const NormalMeterFilter filter={&a,filterEnabled,filterPush};
const bool rf=registerNormalMeterFilter(&filter);
Selection f(const Descriptor& d,uint8_t kind,uint8_t p1,uint8_t p2=0,uint8_t p3=0,uint8_t p4=0){
 Config c{};defaults(0,c);c.data[0]=kind;c.data[1]=p1;c.data[2]=p2;c.data[3]=p3;c.data[4]=p4;return {true,d.id,c};}
Selection none(){return {false,"none",{}};}
}
int main(){
 finalizeRegistry();assert(registryValid());const auto* d=findPlugin("sdk_demo");assert(d);
 auto* e=findFieldEditor(d);assert(e&&e->count==3);
 Config proposal{},c{};assert(fieldProposal(e,0,Config{},false,proposal));
 int32_t values[]={13,39,75};assert(applyFields(e,0,proposal,values,c));
 int32_t bad[]={34,39,75};assert(!applyFields(e,0,proposal,bad,c));
 int32_t duplicate[]={13,13,75};assert(!applyFields(e,0,proposal,duplicate,c));
 assert(applyFields(e,0,proposal,values,c));
 Config prior=c;prior.version=99;assert(!fieldProposal(e,0,prior,true,proposal));
 assert(fieldProposal(e,0,c,true,proposal)&&proposal.data[2]==75);
 const char* r=nullptr;assert(validatePluginChange(d,0,nullptr,c,r));
 Selection s[3]={{true,d->id,c},none(),none()};Manager m;
 assert(m.preflight(s,Target::ClassicESP32,r));assert(!m.preflight(s,Target::Unsupported,r));
 assert(m.start(s,Target::ClassicESP32,r));auto st=m.apply(0,90,100,10,false);
 assert(st.ready&&st.commandLive&&st.appliedPercent==0&&st.pin==13);
 const auto* hooks=findPluginHooks(d);assert(hooks&&std::strstr(hooks->diagnostics(0),"75.00%"));
 m.service(110);assert(!m.state(0).status.commandLive&&m.state(0).status.appliedPercent==0);assert(m.endAll());
 SavedSelections saved;initSelections(saved);std::strcpy(saved.slots[0].id,d->id);saved.slots[0].config=c;sealSelections(saved);assert(validSelections(saved));saved.slots[0].config.data[2]=42;assert(!validSelections(saved));
 puts("PASS template registry, multi-field values, config validation, schema rejection, status/diagnostics, TTL, shutdown, saved blob CRC");
 // Core GPIO policy tested independently of template field validation.
 for(uint8_t p:{uint8_t(18),uint8_t(22),uint8_t(34),uint8_t(35),uint8_t(36),uint8_t(39)}){s[0]=f(a,0,p);assert(!m.preflight(s,Target::ClassicESP32,r));}
 s[0]=f(a,6,39);assert(m.preflight(s,Target::ClassicESP32,r));
 s[0]=f(a,0,13);s[1]=f(b,0,13);assert(!m.preflight(s,Target::ClassicESP32,r));
 s[1]=none();s[0]=f(a,7,0);assert(!m.preflight(s,Target::ClassicESP32,r));
 puts("PASS reserved/input-only pins, duplicate GPIO, claim max, unsupported target");
 s[0]=f(a,1,21,23,0,0x58);s[1]=f(a,1,21,23,0,0x59);assert(m.preflight(s,Target::ClassicESP32,r));
 s[1]=f(a,1,21,23,0,0x58);assert(!m.preflight(s,Target::ClassicESP32,r));
 s[1]=f(b,1,21,23,0,0x59);assert(!m.preflight(s,Target::ClassicESP32,r));
 s[1]=f(a,1,23,21,0,0x59);assert(m.preflight(s,Target::ClassicESP32,r));
 puts("PASS shared I2C same driver, duplicate address and inter-driver refusal; KNOWN LIMIT: swapped SDA/SCL not caught by Core");
 s[0]=f(a,2,0,0,1);s[1]=f(a,2,1,0,1);assert(m.preflight(s,Target::ClassicESP32,r));
 s[1]=f(b,2,1,0,1);assert(!m.preflight(s,Target::ClassicESP32,r));
 s[0]=f(a,3,0);s[1]=f(b,4,0);assert(!m.preflight(s,Target::ClassicESP32,r));
 s[0]=f(a,5,0);s[1]=f(b,5,0);assert(!m.preflight(s,Target::ClassicESP32,r));
 puts("PASS LEDC timer sharing only same descriptor, timer conflict, RMT global exclusion, GPTimer conflict");
 s[0]=f(a,6,34,1);s[1]=f(a,6,35,1);assert(!m.preflight(s,Target::ClassicESP32,r));
 s[1]=none();assert(m.start(s,Target::ClassicESP32,r));assert(m.hasNormalMeterFilter());
 long v=0;assert(m.normalMeterSample({1000,"",false},v)==SampleResult::New&&v==500);
 assert(m.endAll()&&!m.hasNormalMeterFilter());puts("PASS opt-in group filter, one owner, reset on unbind");
 s[0]=f(b,0,25);assert(m.start(s,Target::ClassicESP32,r));roundNearest=true;
 st=m.apply(0,50,100,10,true);assert(!m.latched()&&st.appliedPercent==(512.f/1023.f)*100.f);
 assert(m.standaloneRequest(50.f)==(512.f/1023.f)*100.f);
 assert(m.endAll());
 puts("PASS registered 10-bit nearest-rounding and standalone quantization");
 s[0]=f(a,0,25);assert(m.start(s,Target::ClassicESP32,r));
 st=m.apply(0,50,100,10,true);assert(m.latched()&&st.appliedPercent==0);
 puts("PASS unregistered upward rounding still blocked");
 puts("ALL SDK HOST TESTS PASSED (NO physical hardware tested)");
}
