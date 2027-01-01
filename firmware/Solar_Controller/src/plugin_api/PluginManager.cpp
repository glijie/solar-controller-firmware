#include "PluginManager.h"
#include <string.h>
#include <math.h>
#include <stdio.h>
#if defined(ARDUINO_ARCH_ESP32)
#include <sdkconfig.h>
#endif

namespace SCPlugin {
namespace {
Status idle(const char* reason) { return {false,false,false,0,0,-1,255,reason}; }
bool fail(const char*& reason,const char* why) { reason=why;return false; }
bool gpioAllowed(const Claim& c, Target target) {
  if(target != Target::ClassicESP32 || c.index > 39) return false;
  // Conservative first-board policy: flash, PSRAM, serial, straps and fixed Core resources.
  switch(c.index) {
    case 0:case 1:case 2:case 3:case 5:case 6:case 7:case 8:case 9:case 10:case 11:
    case 12:case 15:case 16:case 17:case 18:case 20:case 22:case 24:case 28:case 29:
    case 30:case 31:case 33:case 37:case 38: return false;
    default: break;
  }
  // Shared open-drain bus pins are declared peripheral, never GPIO outputs.
  if(c.shareKey) return c.direction==Direction::Peripheral && c.safeLevel==-1 && c.index<34;
  if(c.direction==Direction::Input) return c.safeLevel==-1;
  return c.direction==Direction::Output && c.index<34 && (c.safeLevel==0||c.safeLevel==1);
}
bool validClaim(const Claim& c,Target target) {
  if(c.resource==Resource::Gpio) return gpioAllowed(c,target);
  if(c.direction!=Direction::Peripheral||c.safeLevel!=-1) return false;
  switch(c.resource) {
    case Resource::LedcChannel:return c.index<16 && !c.shareKey;
    case Resource::LedcTimer:return c.index<8;
    case Resource::RmtTx:return c.index<8 && !c.shareKey;
    case Resource::RmtGlobal:return c.index==0;
    case Resource::GpTimer:return c.index<4;
    case Resource::I2cBus:return c.index<2 && c.shareKey;
    // index = bus*128 + 7-bit address, exclusive even within same driver.
    case Resource::I2cAddress:return (c.index%128)>=8 && (c.index%128)<=119 && !c.shareKey;
    default:return false;
  }
}
bool conflict(const Claim& a,const Descriptor* da,const Claim& b,const Descriptor* db) {
  // A driver with global RMT register access excludes every other RMT user.
  if(da!=db && ((a.resource==Resource::RmtGlobal && b.resource==Resource::RmtTx)||
                (b.resource==Resource::RmtGlobal && a.resource==Resource::RmtTx))) return true;
  if(a.resource!=b.resource || a.index!=b.index) return false;
  return !(da==db && a.shareKey && a.shareKey==b.shareKey &&
           a.direction==b.direction && a.safeLevel==b.safeLevel);
}
const char* resourceReason(const char* type,uint8_t slot,const Claim& claim,int other=-1) {
  static char buffer[128];
  const char* names[]={"GPIO","LEDC-kanaal","LEDC-timer","RMT-TX","RMT-globaal","GPTimer","I2C-bus","I2C-adres"};
  unsigned kind=static_cast<unsigned>(claim.resource);
  const char* name=kind<sizeof(names)/sizeof(names[0])?names[kind]:"onbekende resource";
  if(other<0)snprintf(buffer,sizeof buffer,"%s: slot %u, %s %u.",type,(unsigned)(slot+1),name,(unsigned)claim.index);
  else snprintf(buffer,sizeof buffer,"%s: slot %u / %u, %s %u.",type,(unsigned)(slot+1),(unsigned)(other+1),name,(unsigned)claim.index);
  return buffer;
}
struct Plan { const Descriptor* drivers[SLOT_COUNT]; Claims claims[SLOT_COUNT]; const NormalMeterFilter* filter; uint8_t filterSlot; };
bool makePlan(const Selection (&slots)[SLOT_COUNT],Target target,Plan& p,const char*& reason) {
  if(!registryValid()) return fail(reason,registryReason());
  for(uint8_t i=0;i<SLOT_COUNT;++i) {
    if(!slots[i].local) continue;
    if(!slots[i].id || !validId(slots[i].id)) return fail(reason,"Ongeldige opgeslagen pluginselectie.");
    if(!strcmp(slots[i].id,"none")) continue;
    const auto* d=findPlugin(slots[i].id);
    if(!d) return fail(reason,"Geselecteerde plugin ontbreekt.");
    if(!compatible(d,target)) return fail(reason,"Plugin niet compatibel met dit bord.");
    uint8_t instances=1;
    for(uint8_t j=0;j<i;++j) if(p.drivers[j]==d) ++instances;
    if(instances>d->instanceLimit) return fail(reason,"Te veel instanties van plugin.");
    const auto& c=slots[i].config;
    if(c.version!=d->configVersion || c.length>CONFIG_BYTES) return fail(reason,"Pluginconfiguratie vereist controle/migratie.");
    reason=nullptr;
    if(!d->validateConfig(i,c,reason)) return fail(reason,reason?reason:"Ongeldige pluginconfiguratie.");
    reason=nullptr;
    if(!d->describeResources(i,c,p.claims[i],reason)||p.claims[i].count>MAX_CLAIMS)
      return fail(reason,reason?reason:"Ongeldige resourceclaims.");
    const auto* filter=findNormalMeterFilter(d);
    if(filter && filter->enabled(i,c)) {
      if(p.filter)return fail(reason,"Kies maximaal een NORMAL-groepsfilter.");
      p.filter=filter;p.filterSlot=i;
    }
    p.drivers[i]=d;
    for(uint8_t k=0;k<p.claims[i].count;++k) {
      const auto& a=p.claims[i].items[k];
      if(!validClaim(a,target)) return fail(reason,resourceReason("Ongeldig of gereserveerd",i,a));
      if((a.resource==Resource::Gpio && a.shareKey) || a.resource==Resource::I2cAddress) {
        bool bus=false;
        for(uint8_t n=0;n<p.claims[i].count;++n) {
          const auto& r=p.claims[i].items[n];
          if(r.resource==Resource::I2cBus && (a.resource==Resource::Gpio?r.shareKey==a.shareKey:r.index==a.index/128))bus=true;
        }
        if(!bus)return fail(reason,"Gedeelde GPIO of I2C-adres zonder busclaim.");
      }
      if(a.resource==Resource::I2cBus) {
        uint64_t pins=0;uint8_t pinCount=0;
        for(uint8_t n=0;n<p.claims[i].count;++n) {
          const auto& r=p.claims[i].items[n];
          if(r.resource==Resource::Gpio && r.shareKey==a.shareKey && r.index<40) {pins|=uint64_t(1)<<r.index;++pinCount;}
        }
        if(pinCount!=2||!pins||(pins&(pins-1))==0)return fail(reason,"I2C-bus vereist twee verschillende gedeelde GPIO's.");
        for(uint8_t j=0;j<i;++j)for(uint8_t n=0;n<p.claims[j].count;++n) {
          const auto& b=p.claims[j].items[n];
          if(b.resource!=Resource::I2cBus||b.index!=a.index)continue;
          uint64_t otherPins=0;
          for(uint8_t q=0;q<p.claims[j].count;++q) {
            const auto& r=p.claims[j].items[q];
            if(r.resource==Resource::Gpio&&r.shareKey==b.shareKey&&r.index<40)otherPins|=uint64_t(1)<<r.index;
          }
          if(otherPins!=pins)return fail(reason,"I2C-bus heeft verschillende GPIO-reserveringen.");
        }
      }
      for(uint8_t j=0;j<=i;++j) {
        uint8_t end=(i==j?k:p.claims[j].count);
        for(uint8_t l=0;l<end;++l)
          if(conflict(a,d,p.claims[j].items[l],p.drivers[j])) return fail(reason,resourceReason("Resourceconflict",i,a,j));
      }
    }
  }
  reason=""; return true;
}
bool safeResult(const Status& s,float maxAllowed) {
  return isfinite(s.appliedPercent) && s.appliedPercent>=0 && s.appliedPercent<=maxAllowed &&
      ((s.ready && s.commandLive && !s.interrupted) || s.appliedPercent==0);
}
}
Target currentTarget() {
#if defined(CONFIG_IDF_TARGET_ESP32)
  return Target::ClassicESP32;
#else
  return Target::Unsupported;
#endif
}
Manager& manager() { static Manager m;return m; }
bool Manager::preflight(const Selection (&slots)[SLOT_COUNT],Target target,const char*& reason) const {
  Plan p{}; return makePlan(slots,target,p,reason);
}
bool Manager::start(const Selection (&slots)[SLOT_COUNT],Target target,const char*& reason) {
  if(!endAll()||latched_) return fail(reason,"Uitgangen geblokkeerd tot herstart.");
  Plan p{}; if(!makePlan(slots,target,p,reason)) return false;
  // All claims validated before the first prepareSafe call. Rollback includes partial prepare.
  for(uint8_t i=0;i<SLOT_COUNT;++i) {
    auto* d=p.drivers[i]; if(!d) continue;
    bindings_[i].driver=d;
    reason=nullptr;
    if(!d->prepareSafe(i,slots[i].config,reason)) {
      const char* why=reason?reason:"Veilige voorbereiding mislukt.";endAll();return fail(reason,why);
    }
  }
  for(uint8_t i=0;i<SLOT_COUNT;++i) {
    auto* d=p.drivers[i]; if(!d) continue;
    reason=nullptr;
    if(!d->begin(i,slots[i].config,reason)) {
      const char* why=reason?reason:"Plugin initialisatie mislukt.";endAll();return fail(reason,why);
    }
    bindings_[i].bound=true;
    d->stop(i,"Initialisatie op 0%.");
    bindings_[i].status=d->status(i);
    // Only opt-in drivers may stay bound at 0% while waiting for readiness.
    if((!bindings_[i].status.ready&&!deferredReady(d))||!safeResult(bindings_[i].status,0)||bindings_[i].status.commandLive) {
      endAll(); latched_=true; return fail(reason,"Plugin niet veilig gestart.");
    }
  }
  filter_=p.filter; filterSlot_=p.filterSlot;
  reason="";return true;
}
bool Manager::endAll() {
  filter_=nullptr;
  bool ok=true;
  for(uint8_t i=0;i<SLOT_COUNT;++i) if(bindings_[i].driver) {
    auto* d=bindings_[i].driver;
    d->stop(i,"Loskoppelen.");
    if(!d->end(i)) { ok=false; bindings_[i].bound=false; bindings_[i].status=idle("Resource vrijgave mislukt."); }
    else bindings_[i]=Binding{};
  }
  if(!ok)latched_=true;
  return ok;
}
void Manager::stop(uint8_t slot,const char* reason) {
  if(slot>=SLOT_COUNT)return;
  auto& b=bindings_[slot];
  if(!b.driver)return;
  b.driver->stop(slot,reason);
  b.ttl=0;b.limit=0;
  b.status=b.bound?b.driver->status(slot):idle(reason);
  if(!safeResult(b.status,0)||b.status.commandLive) {
    latched_=true;b.status=idle("Plugin stop niet bevestigd.");
  }
  b.status.appliedPercent=0;b.status.legacyDuty=0;
  b.status.commandLive=false;
  if(latched_) b.status.ready=false;
}
void Manager::stopAll(const char* reason,bool latch) {
  if(latch)latched_=true;
  for(uint8_t i=0;i<SLOT_COUNT;++i)stop(i,reason);
}
void Manager::service(uint32_t now) {
  for(uint8_t i=0;i<SLOT_COUNT;++i) {
    auto& b=bindings_[i];if(!b.bound)continue;
    if(latched_||!registryValid()||(b.ttl && b.expires && uint32_t(now-b.at)>=b.ttl))stop(i,"Opdracht verlopen of geblokkeerd.");
    b.driver->service(i,now);
    auto s=b.driver->status(i);
    s.interrupted=s.interrupted||b.status.interrupted;
    if(!safeResult(s,b.ttl?b.limit:0) || (!b.ttl && s.commandLive)) {
      stopAll("Plugin meldt ongeldige uitgang.",true);return;
    }
    if(s.interrupted||!s.ready||(!s.commandLive&&b.ttl)) {
      stop(i,"Plugin niet gereed of opdracht onderbroken.");
      b.status.interrupted=s.interrupted;
    } else b.status=s;
    if(latched_)b.status.ready=false;
  }
  if(latched_) stopAll("Uitgangen geblokkeerd tot herstart.",true);
}
float Manager::standaloneRequest(float allowed) const {
  const uint16_t steps=standaloneSteps(bindings_[0].driver);
  return steps?((float)lround((allowed/100.0f)*(float)steps)/(float)steps)*100.0f:allowed;
}
Status Manager::apply(uint8_t slot,float allowed,uint32_t ttl,uint32_t now,bool local) {
  if(slot>=SLOT_COUNT) return idle("Ongeldig slot.");
  auto& b=bindings_[slot];
  if(!b.bound) return idle("Geen gekoppelde plugin.");
  if(latched_||!registryValid()||!b.status.ready||!isfinite(allowed)||allowed<=0||allowed>100||!ttl) {
    stop(slot,"Geen geldige verwarmingsopdracht.");
    if(latched_)stopAll("Uitgangen geblokkeerd tot herstart.",true);
    return b.status;
  }
  b.at=now;b.ttl=ttl;b.limit=allowed;
  const uint16_t steps=nearestOutputSteps(b.driver);
  b.expires=!(local && (localHold(b.driver)||legacyPwm8(b.driver)));
  if(steps) {
    const float quantized=(float(lroundf((allowed/100.0f)*float(steps)))/float(steps))*100.0f;
    if(quantized>b.limit)b.limit=quantized;
  }
  Command cmd{allowed,ttl,++b.sequence,true};
  auto s=b.driver->apply(slot,cmd);
  if(!safeResult(s,b.limit)) {stopAll("Plugin overschrijdt toegestane opdracht.",true);return b.status;}
  b.status=s;
  if(!s.ready||!s.commandLive||s.interrupted) {
    stop(slot,"Plugin weigert opdracht.");
    b.status.interrupted=s.interrupted;
  }
  return b.status;
}
SlotState Manager::state(uint8_t i) const {
  if(i>=SLOT_COUNT||!bindings_[i].driver)return {false,idle("Geen gekoppelde plugin.")};
  return {bindings_[i].bound,bindings_[i].status};
}
}
