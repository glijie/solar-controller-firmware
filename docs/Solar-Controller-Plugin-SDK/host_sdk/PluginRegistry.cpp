#include "PluginRegistry.h"
#include <string.h>
namespace SCPlugin {
namespace {
enum : uint8_t { Hold=1, Deferred=2, FieldKind=4, Policy=8, Legacy=16 };
struct Entry {
  const Descriptor* driver;
  const PluginHooks* hooks;
  union {const ChoiceEditor* choice;const FieldEditor* field;} editor;
  const NormalMeterFilter* filter;
  MeterSampleReader reader;
  uint16_t standalone, nearest;
  uint8_t flags;
};
struct Registry {Entry entries[MAX_PLUGINS];uint8_t count,pending;bool finalized;const char* error;};
Registry& registry() {static Registry r{};return r;}
bool reject(const char* reason) {if(!registry().error)registry().error=reason;return false;}
Entry* entry(const Descriptor* d) {
  if(!d)return nullptr;
  auto& r=registry();for(uint8_t i=0;i<r.count;++i)if(r.entries[i].driver==d)return &r.entries[i];return nullptr;
}
}
bool validId(const char* s) {
  if (!s || !*s) return false;
  size_t n = 0;
  for (; s[n]; ++n) {
    if (n >= 32 || !((s[n] >= 'a' && s[n] <= 'z') || (s[n] >= '0' && s[n] <= '9') || s[n] == '_')) return false;
  }
  return n > 0;
}
bool registerPlugin(const Descriptor* d) {
  auto& r = registry();
  if (r.finalized) return reject("Registratie na finalisatie.");
  if (!d || d->apiVersion != API_VERSION || d->structSize != sizeof(Descriptor))
    return reject("Plugin API of descriptorformaat ongeldig.");
  if (!validId(d->id) || !strcmp(d->id, "none") || !d->name || !*d->name ||
      !d->pluginVersion || !*d->pluginVersion || !d->configVersion ||
      !d->instanceLimit || d->instanceLimit > SLOT_COUNT ||
      !d->defaults || !d->validateConfig || !d->describeResources || !d->prepareSafe ||
      !d->begin || !d->apply || !d->service || !d->stop || !d->end || !d->status)
    return reject("Plugin descriptor onvolledig.");
  if (r.count >= MAX_PLUGINS) return reject("Pluginregister vol.");
  for (uint8_t i=0;i<r.count;++i)
    if (!strcmp(r.entries[i].driver->id,d->id)) return reject("Dubbel plugin-ID.");
  // Legacy ChoiceEditor registration is permitted before its descriptor.
  Entry next{};
  for(uint8_t i=MAX_PLUGINS-r.pending;i<MAX_PLUGINS;++i) {
    if(strcmp(r.entries[i].editor.choice->id,d->id))continue;
    next=r.entries[i];
    r.entries[i]=r.entries[MAX_PLUGINS-r.pending];
    r.entries[MAX_PLUGINS-r.pending]=Entry{};
    --r.pending;break;
  }
  if(r.count+r.pending>=MAX_PLUGINS)return reject("Pluginregister vol.");
  next.driver=d;r.entries[r.count++]=next;
  return true;
}
bool registerOutputPolicy(const Descriptor* d,uint16_t standalone,uint16_t nearest) {
  auto* e=entry(d);
  if(registry().finalized||!e||(e->flags&Policy)||(!standalone&&!nearest))return reject("Ongeldig of dubbel uitgangsbeleid.");
  e->standalone=standalone;e->nearest=nearest;e->flags|=Policy;return true;
}
bool registerLegacyPwm8(const Descriptor* d) {
  if(!registerOutputPolicy(d,255,255))return false;
  entry(d)->flags|=Legacy;return true;
}
bool legacyPwm8(const Descriptor* d){auto* e=entry(d);return e&&((e->flags&Legacy)||(e->standalone==255&&e->nearest==255&&(e->flags&Hold)));}
uint16_t standaloneSteps(const Descriptor* d){auto* e=entry(d);return e?e->standalone:0;}
uint16_t nearestOutputSteps(const Descriptor* d){auto* e=entry(d);return e?e->nearest:0;}
bool localHold(const Descriptor* d){auto* e=entry(d);return e&&(e->flags&Hold);}
bool registerLocalHold(const Descriptor* d){auto* e=entry(d);if(registry().finalized||!e||(e->flags&Hold))return reject("Ongeldige registratie voor lokaal vasthouden.");e->flags|=Hold;return true;}
bool deferredReady(const Descriptor* d){auto* e=entry(d);return e&&(e->flags&Deferred);}
bool registerDeferredReady(const Descriptor* d){auto* e=entry(d);if(registry().finalized||!e||(e->flags&Deferred))return reject("Ongeldige of dubbele registratie voor uitgestelde gereedheid.");e->flags|=Deferred;return true;}
const PluginHooks* findPluginHooks(const Descriptor* d){auto* e=entry(d);return e?e->hooks:nullptr;}
bool registerPluginHooks(const PluginHooks* h){auto* e=h?entry(h->driver):nullptr;if(registry().finalized||!e||e->hooks||(!h->diagnostics&&!h->validateChange))return reject("Ongeldige of dubbele plugin-koppeling.");e->hooks=h;return true;}
bool validatePluginChange(const Descriptor* d,uint8_t slot,const Config* previous,const Config& proposed,const char*& reason){const auto* h=findPluginHooks(d);return !h||!h->validateChange||h->validateChange(slot,previous,proposed,reason);}
void finalizeRegistry(){auto& r=registry();if(r.finalized)return;if(r.pending)reject("Configuratie-editor zonder plugin.");for(uint8_t i=0;i<r.count;++i)for(uint8_t j=i+1;j<r.count;++j)if(strcmp(r.entries[i].driver->id,r.entries[j].driver->id)>0){auto tmp=r.entries[i];r.entries[i]=r.entries[j];r.entries[j]=tmp;}for(uint8_t i=0;i<r.count;++i)if(r.entries[i].reader&&!r.entries[i].filter)reject("Meetbronuitbreiding zonder filter.");r.finalized=true;}
bool registryValid(){return registry().finalized&&!registry().error;}
const char* registryReason(){return registry().error?registry().error:(!registry().finalized?"Register niet gefinaliseerd.":"");}
uint8_t registryCount(){return registry().count;}
const Descriptor* registryAt(uint8_t i){return i<registry().count?registry().entries[i].driver:nullptr;}
const Descriptor* findPlugin(const char* id){if(!id)return nullptr;for(uint8_t i=0;i<registryCount();++i)if(!strcmp(id,registryAt(i)->id))return registryAt(i);return nullptr;}
bool registerChoiceEditor(const ChoiceEditor* c){
  auto& r=registry();
  if(r.finalized||!c||!validId(c->id)||!c->label||!c->options||!c->read||!c->write||!c->legacy||findChoiceEditor(c->id))return reject("Ongeldige of dubbele plugin-editor.");
  auto* e=entry(findPlugin(c->id));
  if(e){if(e->flags&FieldKind)return reject("Dubbele plugin-editor.");e->editor.choice=c;return true;}
  if(r.count+r.pending>=MAX_PLUGINS)return reject("Pluginregister vol.");
  r.entries[MAX_PLUGINS-(++r.pending)].editor.choice=c;return true;
}
const ChoiceEditor* findChoiceEditor(const char* id){
  if(!id)return nullptr;
  auto* e=entry(findPlugin(id));if(e)return (e->flags&FieldKind)?nullptr:e->editor.choice;
  auto& r=registry();
  for(uint8_t i=MAX_PLUGINS-r.pending;i<MAX_PLUGINS;++i)if(!strcmp(r.entries[i].editor.choice->id,id))return r.entries[i].editor.choice;
  return nullptr;
}
bool choiceAllowed(const ChoiceEditor* e,uint8_t slot,int16_t value) {
  if(!e||slot>=SLOT_COUNT)return false;
  uint8_t n=0;const Choice* options=e->options(slot,n);
  if(!options||!n||n>32)return false;
  for(uint8_t i=0;i<n;++i)if(options[i].value==value)return true;
  return false;
}
bool fieldAllowed(const Field& f,int32_t v) {
  if(v<f.minimum || v>f.maximum || f.step<=0 || (int64_t(v)-f.minimum)%f.step)return false;
  if(!f.choiceCount)return true;
  for(uint8_t i=0;i<f.choiceCount;++i)if(f.choices[i].value==v)return true;
  return false;
}
const FieldEditor* findFieldEditor(const Descriptor* d){auto* e=entry(d);return e&&(e->flags&FieldKind)?e->editor.field:nullptr;}
bool registerFieldEditor(const FieldEditor* f) {
  auto* e=f?entry(f->driver):nullptr;
  if(registry().finalized||!e||(e->flags&FieldKind)||e->editor.choice||!f->fields||!f->count||f->count>MAX_FIELDS||!f->read||!f->write)return reject("Ongeldige plugin-instelvelden.");
  for(uint8_t i=0;i<f->count;++i){const auto& v=f->fields[i];if(!validId(v.key)||!v.label||v.minimum>v.maximum||v.step<=0||v.choiceCount>32||(v.choiceCount&&!v.choices))return reject("Ongeldig plugin-instelveld.");for(uint8_t k=0;k<i;++k)if(!strcmp(v.key,f->fields[k].key))return reject("Dubbel plugin-instelveld.");for(uint8_t k=0;k<v.choiceCount;++k)if(!v.choices[k].label||!fieldAllowed(v,v.choices[k].value))return reject("Ongeldige veldkeuze.");}
  e->editor.field=f;e->flags|=FieldKind;return true;
}
bool fieldProposal(const FieldEditor* e,uint8_t slot,const Config& existing,bool same,Config& out) {
  if(!e||slot>=SLOT_COUNT)return false;
  out={};
  if(same && existing.version==e->driver->configVersion)out=existing;
  else if(same) {if(!e->migrate||!e->migrate(slot,existing,out))return false;}
  else if(!e->driver->defaults(slot,out))return false;
  const char* why=nullptr;
  if(out.version!=e->driver->configVersion||out.length>CONFIG_BYTES||!e->driver->validateConfig(slot,out,why))return false;
  for(uint8_t i=0;i<e->count;++i) {int32_t v;if(!e->read(slot,out,i,v)||!fieldAllowed(e->fields[i],v))return false;}
  return true;
}
bool applyFields(const FieldEditor* e,uint8_t slot,const Config& proposal,const int32_t* values,Config& out) {
  if(!e||!values||slot>=SLOT_COUNT)return false;
  Config c=proposal;
  for(uint8_t i=0;i<e->count;++i)
    if(!fieldAllowed(e->fields[i],values[i])||!e->write(slot,c,i,values[i]))return false;
  const char* why=nullptr;
  if(c.version!=e->driver->configVersion||c.length>CONFIG_BYTES||!e->driver->validateConfig(slot,c,why))return false;
  out=c;return true;
}
const NormalMeterFilter* findNormalMeterFilter(const Descriptor* d){auto* e=entry(d);return e?e->filter:nullptr;}
bool registerNormalMeterFilter(const NormalMeterFilter* f){auto* e=f?entry(f->driver):nullptr;if(registry().finalized||!e||e->filter||!f->enabled||!f->push)return reject("Ongeldige NORMAL-filterregistratie.");e->filter=f;return true;}
bool registerMeterSampleReader(const Descriptor* d,MeterSampleReader f){auto* e=entry(d);if(registry().finalized||!e||e->reader||!f)return reject("Ongeldige meetbronuitbreiding.");e->reader=f;return true;}
MeterSampleReader findMeterSampleReader(const Descriptor* d){auto* e=entry(d);return e?e->reader:nullptr;}
bool compatible(const Descriptor* d, Target target) { return d && target != Target::Unsupported && d->target == target; }
}
