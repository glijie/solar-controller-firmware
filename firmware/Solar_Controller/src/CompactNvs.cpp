#include "CompactNvs.h"
#include <Arduino.h>
#include <string.h>
#include <nvs.h>

namespace {
template<class T>
auto printAvailable(const T& stats,int)->decltype((void)stats.available_entries) {
  Serial.printf("[NVS] Beschikbaar=%u.\n",(unsigned)stats.available_entries);
}
template<class T> void printAvailable(const T&,long) {}
static_assert(sizeof(float)==sizeof(uint32_t),"32-bit float required");
const char* const floatKeys[]={
  "max_power",
  "target_export",
  "min_step",
  "max_out_pct",
  "n_sf",
  "n_dbw",
  "n_msp",
  "elec_fix_ct",
  "np_tax_eb",
  "np_tax_in",
  "np_tax_btw",
  "gas_fix",
  "gas_tax_eb",
  "gas_tax_in",
  "gas_tax_btw",
  "heat_kwhm3",
  "heat_geff",
  "heat_eeff",
  "heat_hyst",
  "sun_lat",
  "sun_lon",
  "pg_maxa",
  "pg_maxa_l1",
  "pg_maxa_l2",
  "pg_maxa_l3",
  "ss_start",
  "np_boost_thr",
  "leg_pct",
  "leg_tc",
  "ctg1_stop",
  "ctg1_start",
  "ctg2_stop",
  "ctg2_start",
  "ctg3_stop",
  "ctg3_start",
};
// Only keys absent from the current Core and plugin storage paths.
// mc_hw and mc1/2/3_pin intentionally remain for historical migration.
const char* const obsoleteKeys[]={
  "out1_addr","out2_addr","out3_addr","out1_type","out2_type","out3_type",
  "out1_min","out2_min","out3_min",
  "gp_p1_en","gp_p1_method","gp_p1_alpha","gp_p1_n","gp_p1_age","gp_imp_en","gp_imp_w",
  "ui_modern27","ui_theme","ui_dark"
};
bool keyFor(const char* old,char (&key)[16]) {
  const size_t n=strlen(old);
  if(n>13)return false;
  key[0]='f';key[1]='_';memcpy(key+2,old,n+1);
  return true;
}
uint32_t floatBits(float v){uint32_t b;memcpy(&b,&v,sizeof b);return b;}
float fromBits(uint32_t b){float v;memcpy(&v,&b,sizeof v);return v;}
bool readBits(Preferences& prefs,const char* key,uint32_t& bits) {
  if(!prefs.isKey(key)||prefs.getType(key)!=PT_U32)return false;
  // Two distinct default values detect read errors without reserving any bit pattern.
  const uint32_t a=prefs.getUInt(key,0),b=prefs.getUInt(key,UINT32_MAX);
  if(a!=b)return false;
  bits=a;return true;
}
bool writeBits(Preferences& prefs,const char* key,uint32_t bits) {
  uint32_t check;
  if(readBits(prefs,key,check)&&check==bits)return true;
  // Do not overwrite an unexpected type at a new-format key.
  if(prefs.isKey(key)&&prefs.getType(key)!=PT_U32)return false;
  return prefs.putUInt(key,bits)==sizeof bits && readBits(prefs,key,check)&&check==bits;
}
}
float compactGetFloat(Preferences& prefs,const char* key,float fallback) {
  char compact[16];uint32_t bits;
  if(keyFor(key,compact)&&readBits(prefs,compact,bits))return fromBits(bits);
  return prefs.getFloat(key,fallback);
}
bool compactPutFloat(Preferences& prefs,const char* key,float value) {
  char compact[16];
  if(!keyFor(key,compact)||!writeBits(prefs,compact,floatBits(value))) {
    Serial.printf("[NVS] Instelling niet compact opgeslagen: %s\n",key);
    // If migration did not yet occur, preserve the old-format saving path.
    if(keyFor(key,compact)&&!prefs.isKey(compact))
      return prefs.putFloat(key,value)==sizeof(float);
    return false;
  }
  if(prefs.isKey(key)&&prefs.getType(key)==PT_BLOB&&prefs.getBytesLength(key)==sizeof(float))
    prefs.remove(key); // new value is committed and verified
  return true;
}
void compactNvsMigrate() {
  Preferences prefs;
  // Do not create the namespace before legacy/fresh installation detection.
  if(!prefs.begin("boilerbox",true))return;
  prefs.end();
  if(!prefs.begin("boilerbox",false))return;
  unsigned removed=0,migrated=0,pending=0;
  for(const char* key:obsoleteKeys)if(prefs.isKey(key)&&prefs.remove(key))++removed;
  for(const char* key:floatKeys) {
    if(!prefs.isKey(key))continue;
    if(prefs.getType(key)!=PT_BLOB||prefs.getBytesLength(key)!=sizeof(float)){++pending;continue;}
    uint32_t oldBits;
    if(prefs.getBytes(key,&oldBits,sizeof oldBits)!=sizeof oldBits){++pending;continue;}
    char compact[16];uint32_t check;
    if(!keyFor(key,compact)){++pending;continue;}
    // A previous interrupted migration may already have the new authoritative value.
    if(!readBits(prefs,compact,check)&&!writeBits(prefs,compact,oldBits)){++pending;continue;}
    if(prefs.remove(key))++migrated;else ++pending;
  }
  prefs.end();
  Serial.printf("[NVS] Opruiming: %u oude sleutels; floats: %u gemigreerd, %u open.\n",removed,migrated,pending);
}
void printCompactNvsStats() {
  nvs_stats_t stats{};
  if(nvs_get_stats("nvs",&stats)==ESP_OK) {
    Serial.printf("[NVS] Entries: gebruikt=%u vrij=%u totaal=%u.\n",(unsigned)stats.used_entries,(unsigned)stats.free_entries,(unsigned)stats.total_entries);
    printAvailable(stats,0);
  }
}
