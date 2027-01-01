#include "PluginSelection.h"
#include "PluginRegistry.h"
#include "PluginChoice.h"
#include <string.h>
namespace SCPlugin {
namespace {
constexpr uint32_t MAGIC=0x53504331u;
uint32_t checksum(const SavedSelections& s) {
  // corruption check, not an authentication mechanism.
  uint32_t h=2166136261u;
  const uint8_t* p=reinterpret_cast<const uint8_t*>(&s);
  for(size_t i=0;i<offsetof(SavedSelections,checksum);++i){h^=p[i];h*=16777619u;}
  return h;
}
}
void initSelections(SavedSelections& s) {
  memset(&s,0,sizeof s);s.magic=MAGIC;s.schema=1;
  for(auto& slot:s.slots){strcpy(slot.id,"none");slot.legacyProfile=255;slot.legacyPin=-1;}
  sealSelections(s);
}
void sealSelections(SavedSelections& s){s.checksum=checksum(s);}
bool validSelections(const SavedSelections& s) {
  if(s.magic!=MAGIC||s.schema!=1||s.reserved||s.checksum!=checksum(s))return false;
  for(const auto& slot:s.slots)
    if(!memchr(slot.id,0,sizeof slot.id)||!validId(slot.id)||slot.config.length>CONFIG_BYTES)return false;
  return true;
}
namespace {
uint32_t compactHash(const uint8_t* data,size_t n) {
  uint32_t h=2166136261u;
  for(size_t i=0;i<n;++i){h^=data[i];h*=16777619u;}
  return h;
}
void putLE(uint8_t*& p,uint32_t v,uint8_t n) {
  for(uint8_t i=0;i<n;++i){*p++=static_cast<uint8_t>(v);v>>=8;}
}
uint32_t getLE(const uint8_t*& p,uint8_t n) {
  uint32_t value=0;
  for(uint8_t i=0;i<n;++i)value|=uint32_t(*p++)<<(8*i);
  return value;
}
}
size_t encodeSelections(const SavedSelections& s,uint8_t* out,size_t capacity) {
  if(!out||!validSelections(s))return 0;
  size_t need=10;
  for(const auto& slot:s.slots)need+=7+strlen(slot.id)+slot.config.length;
  if(capacity<need)return 0;
  uint8_t* p=out;
  putLE(p,MAGIC,4);putLE(p,2,2);
  for(const auto& slot:s.slots) {
    const size_t n=strlen(slot.id);
    *p++=static_cast<uint8_t>(n);
    memcpy(p,slot.id,n);p+=n;
    *p++=slot.legacyProfile;
    putLE(p,static_cast<uint16_t>(slot.legacyPin),2);
    putLE(p,slot.config.version,2);
    *p++=static_cast<uint8_t>(slot.config.length);
    memcpy(p,slot.config.data,slot.config.length);p+=slot.config.length;
  }
  putLE(p,compactHash(out,need-4),4);
  return need;
}
bool decodeSelections(const uint8_t* data,size_t length,SavedSelections& out,bool& oldFormat) {
  oldFormat=false;
  if(!data||length<10)return false;
  const uint8_t* p=data;
  if(getLE(p,4)!=MAGIC)return false;
  const auto schema=getLE(p,2);
  if(schema==1) {
    if(length!=sizeof(SavedSelections))return false;
    SavedSelections legacy;
    memcpy(&legacy,data,sizeof legacy);
    if(!validSelections(legacy))return false;
    out=legacy;oldFormat=true;return true;
  }
  if(schema!=2||length>COMPACT_SELECTION_MAX)return false;
  const uint8_t* end=data+length-4;
  const uint8_t* check=end;
  if(getLE(check,4)!=compactHash(data,length-4))return false;
  SavedSelections decoded;
  initSelections(decoded);
  for(auto& slot:decoded.slots) {
    if(p>=end)return false;
    const size_t n=*p++;
    if(n==0||n>32||size_t(end-p)<n+6||memchr(p,0,n))return false;
    memset(slot.id,0,sizeof slot.id);memcpy(slot.id,p,n);p+=n;
    if(!validId(slot.id))return false;
    slot.legacyProfile=*p++;
    const uint32_t pin=getLE(p,2);
    slot.legacyPin=static_cast<int16_t>(pin<=32767?int32_t(pin):int32_t(pin)-65536);
    slot.config.version=static_cast<uint16_t>(getLE(p,2));
    slot.config.length=*p++;
    if(slot.config.length>CONFIG_BYTES||size_t(end-p)<slot.config.length)return false;
    memcpy(slot.config.data,p,slot.config.length);p+=slot.config.length;
  }
  if(p!=end)return false;
  sealSelections(decoded);
  if(!validSelections(decoded))return false;
  out=decoded;return true;
}
bool selectOnlyPluginForFreshInstall(SavedSelections& s,Target target,bool fresh) {
  if(!fresh||!validSelections(s)||!registryValid())return false;
  for(const auto& slot:s.slots)
    if(strcmp(slot.id,"none")||slot.config.version!=0||slot.config.length!=0||slot.legacyProfile!=255)return false;
  const Descriptor* only=nullptr;
  for(uint8_t i=0;i<registryCount();++i) {
    const auto* d=registryAt(i);
    if(!compatible(d,target))continue;
    if(only)return false;
    only=d;
  }
  if(!only)return false;
  Config c{};const char* reason=nullptr;
  if(!only->defaults(0,c)||c.version!=only->configVersion||c.length>CONFIG_BYTES||
     !only->validateConfig(0,c,reason))return false;
  auto& slot=s.slots[0];
  strcpy(slot.id,only->id);slot.config=c;
  sealSelections(s);
  return true;
}
void importLegacy(SavedSelections& s,bool explicitProfiles,uint32_t profiles,bool legacyConfig,const int16_t (&pins)[SLOT_COUNT]) {
  initSelections(s);
  if(!explicitProfiles && !legacyConfig)return;
  for(uint8_t i=0;i<SLOT_COUNT;++i) {
    auto& slot=s.slots[i];
    uint8_t code=(explicitProfiles && (profiles>>24))?255:static_cast<uint8_t>(profiles>>(8*i));
    slot.legacyProfile=code;
    slot.legacyPin=pins[i];
    const char* id=code==0?"kemo_m240":((code==1||code==2||code==0xA2)?"robotdyn":"legacy_unknown");
    strcpy(slot.id,id);
    // Retain the legacy data until the registered driver can validate its conversion.
    slot.config.version=0;
  }
  sealSelections(s);
}
bool migrateLegacyConfigurations(SavedSelections& s,Target target) {
  if(!validSelections(s)||!registryValid())return false;
  bool changed=false;
  for(uint8_t i=0;i<SLOT_COUNT;++i) {
    auto& slot=s.slots[i];
    if(slot.config.version!=0||slot.config.length!=0||slot.legacyProfile==255)continue;
    const auto* d=findPlugin(slot.id);
    if(!compatible(d,target))continue;
    const auto* editor=findChoiceEditor(slot.id);
    Config converted{};int16_t selected=-1;
    if(!choiceProposal(d,editor,i,slot.config,true,slot.legacyProfile,slot.legacyPin,converted,selected))continue;
    slot.config=converted;
    changed=true;
  }
  if(changed)sealSelections(s);
  return changed;
}

}
