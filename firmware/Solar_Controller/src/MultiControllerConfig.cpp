#include "MultiController.h"
#include "MultiControllerInternal.h"
#include "MultiControllerTcpLink.h"
#include "app_globals.h"

#include <stdio.h>
#include "plugin_api/PluginManager.h"
#include "plugin_api/PluginSelection.h"
#include "plugin_api/PluginChoice.h"
#include <stdlib.h>
#include <errno.h>
#include <string.h>

namespace {
constexpr const char* PLUGIN_KEY = "pl_sel_v1";
bool pluginStorageValid = true;
bool pluginStorageExists = false;
bool pluginMigrationPending = false;
bool pluginSettingsValid = true;

void copyToSlots(const SCPlugin::SavedSelections& saved) {
  for (uint8_t i=0;i<MC_MAX_SLOTS;++i) {
    const auto& src=saved.slots[i];
    auto& dst=mcSlots[i];
    dst.pluginId=src.id;
    dst.pluginConfig=src.config;
    dst.legacyProfile=src.legacyProfile;
    dst.legacyPin=src.legacyPin;
  }
}
bool snapshot(SCPlugin::SavedSelections& saved) {
  SCPlugin::initSelections(saved);
  for (uint8_t i=0;i<MC_MAX_SLOTS;++i) {
    const auto& src=mcSlots[i];
    if(!SCPlugin::validId(src.pluginId.c_str()) || src.pluginConfig.length>SCPlugin::CONFIG_BYTES)return false;
    auto& dst=saved.slots[i];
    memcpy(dst.id,src.pluginId.c_str(),src.pluginId.length()+1);
    dst.config=src.pluginConfig;
    dst.legacyProfile=src.legacyProfile;
    dst.legacyPin=src.legacyPin;
  }
  SCPlugin::sealSelections(saved);
  return SCPlugin::validSelections(saved);
}
bool writePluginSelections() {
  if(!pluginStorageValid)return false; // never overwrite corrupt/future-format data silently
  SCPlugin::SavedSelections saved{};
  uint8_t encoded[SCPlugin::COMPACT_SELECTION_MAX],check[SCPlugin::COMPACT_SELECTION_MAX];
  if(!snapshot(saved))return false;
  const size_t size=SCPlugin::encodeSelections(saved,encoded,sizeof encoded);
  if(!size)return false;
  Preferences storage;
  if(!storage.begin("boilerbox",false))return false;
  // If the read-only load unexpectedly failed, never overwrite a marker found now.
  if(!pluginStorageExists && storage.isKey(PLUGIN_KEY)) {storage.end();pluginStorageValid=false;return false;}
  bool ok=storage.putBytes(PLUGIN_KEY,encoded,size)==size &&
    storage.getBytesLength(PLUGIN_KEY)==size &&
    storage.getBytes(PLUGIN_KEY,check,size)==size &&
    !memcmp(encoded,check,size);
  storage.end();
  if(ok){pluginStorageExists=true;pluginMigrationPending=false;
    Serial.printf("[NVS] Pluginopslag: %u bytes opgeslagen.\n",(unsigned)size);}
  else pluginStorageValid=false;
  return ok;
}
void mcLoadHardware(Preferences& prefs) {
  SCPlugin::SavedSelections saved{};
  pluginStorageExists=prefs.isKey(PLUGIN_KEY);
  pluginStorageValid=true;
  pluginMigrationPending=false;
  if(pluginStorageExists) {
    uint8_t encoded[sizeof(SCPlugin::SavedSelections)];
    const size_t size=prefs.getBytesLength(PLUGIN_KEY);
    bool oldFormat=false;
    if(size==0||size>sizeof encoded||
       prefs.getBytes(PLUGIN_KEY,encoded,size)!=size||
       !SCPlugin::decodeSelections(encoded,size,saved,oldFormat)) {
      pluginStorageValid=false;
      SCPlugin::initSelections(saved);
      for(auto& slot:saved.slots)strcpy(slot.id,"storage_invalid");
    } else pluginMigrationPending=oldFormat;
  } else {
    // Capture original legacy evidence BEFORE the new general settings can create keys.
    bool hasProfiles=prefs.isKey("mc_hw");
    bool legacy=prefs.isKey("mc_en") || prefs.isKey("max_power") || prefs.isKey("f_max_power") ||
      prefs.isKey("wifi_ssid") || prefs.isKey("device_name") || prefs.isKey("meter_type");
    uint32_t profiles=hasProfiles?prefs.getUInt("mc_hw",0xffffffffUL):0;
    int16_t pins[MC_MAX_SLOTS];
    const int defaults[MC_MAX_SLOTS]={25,26,27}; // historical migration data only
    for(uint8_t i=0;i<MC_MAX_SLOTS;++i) {
      char key[16];snprintf(key,sizeof key,"mc%u_pin",(unsigned)(i+1));
      int value=prefs.getInt(key,defaults[i]);
      pins[i]=(value>=0 && value<=39)?value:-1;
    }
    SCPlugin::importLegacy(saved,hasProfiles,profiles,legacy,pins);
    SCPlugin::selectOnlyPluginForFreshInstall(saved,SCPlugin::currentTarget(),!hasProfiles&&!legacy);
  }
  if(pluginStorageValid)pluginMigrationPending=SCPlugin::migrateLegacyConfigurations(saved,SCPlugin::currentTarget()) || pluginMigrationPending;
  copyToSlots(saved);
}
}
bool multiControllerEnsurePluginStorage() {
  return pluginStorageValid && ((pluginStorageExists && !pluginMigrationPending) || writePluginSelections());
}
bool multiControllerCanSaveGeneralConfig() {
  return (pluginStorageExists && !pluginMigrationPending) || multiControllerEnsurePluginStorage();
}
int multiControllerOutputPin(uint8_t slot) {
  return slot<MC_MAX_SLOTS?SCPlugin::manager().state(slot).status.pin:-1;
}
bool multiControllerHardwareChanged(const MultiControllerSlotConfig* previous) {
  for(uint8_t i=0;i<MC_MAX_SLOTS;++i)
    if(previous[i].pluginId != mcSlots[i].pluginId ||
       previous[i].slotType != mcSlots[i].slotType ||
       memcmp(&previous[i].pluginConfig,&mcSlots[i].pluginConfig,sizeof(SCPlugin::Config)))return true;
  return false;
}
static uint8_t mcDetermineModeFromSlots() {
  bool hasNetwork = false;
  bool hasExtraLocal = false;
  for (uint8_t i = 1; i < MC_MAX_SLOTS; i++) {
    if (i >= mcControllerCount) break;
    if (mcSlots[i].slotType == MC_SLOT_NETWORK_PEER) hasNetwork = true;
    else hasExtraLocal = true;
  }
  if (hasNetwork && hasExtraLocal) return MC_MODE_HYBRID;
  if (hasNetwork) return MC_MODE_NETWORK;
  return MC_MODE_LOCAL_PWM;
}

static int mcReadInt(WebServer& server, const String& key, int currentValue) {
  if (!server.hasArg(key)) return currentValue;
  return server.arg(key).toInt();
}

static bool mcReadBool(WebServer& server, const String& key, bool currentValue) {
  if (!server.hasArg(key)) return currentValue;
  String v = server.arg(key);
  v.trim();
  v.toLowerCase();
  return (v == "1" || v == "true" || v == "on" || v == "yes");
}

static String mcReadString(WebServer& server, const String& key, const String& currentValue) {
  if (!server.hasArg(key)) return currentValue;
  String v = server.arg(key);
  v.trim();
  return v;
}

static bool mcValidateNetworkSlotsOnlyAtEnd(String& reason) {
  reason = "";
  bool seenNetwork = false;

  for (uint8_t i = 1; i < MC_MAX_SLOTS; i++) {
    if (i >= mcControllerCount) break;

    const MultiControllerSlotConfig& s = mcSlots[i];
    const bool isNetwork = (s.slotType == MC_SLOT_NETWORK_PEER);
    const bool isLocal = (s.slotType == MC_SLOT_LOCAL_PWM);

    if (!isNetwork && !isLocal) {
      reason = "Onbekend controller-type in Multi Controller-configuratie.";
      return false;
    }

    if (isNetwork) {
      seenNetwork = true;
      continue;
    }

    if (seenNetwork) {
      reason = "Netwerk-controllers mogen alleen op de laatste actieve positie(s) staan. Combinaties zoals lokaal → netwerk → lokaal zijn niet toegestaan.";
      return false;
    }
  }

  return true;
}

bool multiControllerValidateCurrentConfig(String& reason) {
  if(!pluginSettingsValid) { reason="Ongeldige of niet beschikbare pluginselectie.";return false; }
  if(!pluginStorageValid) { reason="Pluginopslag beschadigd of onbekend formaat; niet overschreven.";return false; }
  return mcValidateConfig(reason);
}

bool mcValidateConfig(String& reason) {
  reason = "";

  if (mcSlots[0].slotType != MC_SLOT_LOCAL_PWM) {
    reason = "Controller 1 moet lokaal blijven; lokale uitgangen geblokkeerd.";
    return false;
  }

  if (!mcEnabled || mcRole == MC_ROLE_STANDALONE) {
    return true;
  }

  if (mcControllerCount < 1 || mcControllerCount > MC_MAX_SLOTS) {
    reason = "Aantal controllers valt buiten bereik; lokale uitgangen geblokkeerd.";
    return false;
  }

  if (mcLocalControllerId < 1 || mcLocalControllerId > mcControllerCount) {
    reason = "Eigen controller-ID valt buiten de groep; lokale uitgangen geblokkeerd.";
    return false;
  }

  String orderReason;
  if (!mcValidateNetworkSlotsOnlyAtEnd(orderReason)) {
    reason = orderReason + " Lokale uitgangen geblokkeerd.";
    return false;
  }

  for (uint8_t i = 1; i < MC_MAX_SLOTS; i++) {
    if (i >= mcControllerCount) break;
    const MultiControllerSlotConfig& s = mcSlots[i];

    if (s.slotType == MC_SLOT_NETWORK_PEER) {
      if (s.peerIp.length() == 0) {
        reason = "Netwerk-peer zonder IP-adres; lokale uitgangen geblokkeerd.";
        return false;
      }
      if (!mcIsValidIpv4(s.peerIp)) {
        reason = "Netwerk-peer heeft geen geldig IPv4-adres; lokale uitgangen geblokkeerd.";
        return false;
      }
      continue;
    }

    if (s.slotType != MC_SLOT_LOCAL_PWM) {
      reason = "Onbekend controller-type; lokale uitgangen geblokkeerd.";
      return false;
    }
  }

  return true;
}

void multiControllerSetDefaults() {
  mcEnabled = false;
  mcRole = MC_ROLE_STANDALONE;
  mcLastActiveRole = MC_ROLE_MASTER;
  mcMode = MC_MODE_DISABLED;
  mcControllerCount = 1;
  mcLocalControllerId = 1;
  mcGroupName = "solar-group";
  mcSlaveAllowLocalLegionellaOverride = false;

  for (uint8_t i = 0; i < MC_MAX_SLOTS; i++) {
    MultiControllerSlotConfig& s = mcSlots[i];
    s.pluginId = "none";
    s.pluginConfig = SCPlugin::Config{};
    s.legacyProfile = 255;
    s.legacyPin = -1;
    s.slotType = (i == 0) ? MC_SLOT_LOCAL_PWM : MC_SLOT_NETWORK_PEER;
    s.name = String("Controller ") + String(i + 1);
    s.peerIp = "";
    s.assignedPhase = phaseGuardPhase;
    s.rampUpOrder = i + 1;
    s.rampDownOrder = MC_MAX_SLOTS - i;
    s.startAfterPercent = (i == 0) ? 100 : 80;
    s.minPercent = 0;
    s.maxPercent = 100;
    s.useOnSurplus = true;
    s.useOnCheap = true;
    s.useOnNegative = true;
    s.allowManualForce = true;
    mcResetRuntimeSlot(i);
  }

  mcSlots[0].slotType = MC_SLOT_LOCAL_PWM;
  mcSlots[1].slotType = MC_SLOT_LOCAL_PWM;
  mcSlots[2].slotType = MC_SLOT_LOCAL_PWM;

  mcConfigValid = true;
  mcRuntimeValid = true;
  mcFallbackActive = false;
  mcFallbackReason = "Geen fallback actief";
  mcRequestedLocalPwmCount = 0;
  mcEffectiveLocalPwmCount = 0;
  mcRequestedGroupPercent = 0.0f;
  mcAssignedGroupPercent = 0.0f;
  mcCurrentScenario = MC_SCENARIO_IDLE;
  mcCurrentScenarioLabel = "idle";
  mcNegativePriorityOverrideActive = false;
  mcAppScenario = MC_SCENARIO_IDLE;
}

static void mcClampConfig(bool /*repairLegacyPins*/) {
  if (mcLastActiveRole != MC_ROLE_MASTER && mcLastActiveRole != MC_ROLE_SLAVE) mcLastActiveRole = MC_ROLE_MASTER;

  if (!mcEnabled) {
    mcRole = MC_ROLE_STANDALONE;
  } else {
    if (mcRole != MC_ROLE_MASTER && mcRole != MC_ROLE_SLAVE) mcRole = mcLastActiveRole;
    mcLastActiveRole = mcRole;
  }

  if (mcMode > MC_MODE_HYBRID) mcMode = MC_MODE_DISABLED;
  if (!mcEnabled || mcRole == MC_ROLE_STANDALONE) mcMode = MC_MODE_DISABLED;
  if (mcControllerCount < 1) mcControllerCount = 1;
  if (mcControllerCount > MC_MAX_SLOTS) mcControllerCount = MC_MAX_SLOTS;
  if (mcLocalControllerId < 1) mcLocalControllerId = 1;
  if (mcLocalControllerId > mcControllerCount) mcLocalControllerId = 1;

  mcGroupName.trim();
  if (mcGroupName.length() == 0) mcGroupName = "solar-group";
  if (mcGroupName.length() > 32) mcGroupName = mcGroupName.substring(0, 32);

  for (uint8_t i = 0; i < MC_MAX_SLOTS; i++) {
    MultiControllerSlotConfig& s = mcSlots[i];

    if (s.name.length() == 0) s.name = String("Controller ") + String(i + 1);
    if (s.name.length() > 32) s.name = s.name.substring(0, 32);
    s.peerIp.trim();
    if (s.peerIp.length() > 32) s.peerIp = s.peerIp.substring(0, 32);

    if (i == 0) {
      s.slotType = MC_SLOT_LOCAL_PWM;
    } else {
      if (s.slotType != MC_SLOT_LOCAL_PWM && s.slotType != MC_SLOT_NETWORK_PEER) {
        s.slotType = (mcMode == MC_MODE_NETWORK) ? MC_SLOT_NETWORK_PEER : MC_SLOT_LOCAL_PWM;
      }


    }

    if (s.rampUpOrder < 1) s.rampUpOrder = 1;
    if (s.rampUpOrder > MC_MAX_SLOTS) s.rampUpOrder = MC_MAX_SLOTS;
    if (s.rampDownOrder < 1) s.rampDownOrder = 1;
    if (s.rampDownOrder > MC_MAX_SLOTS) s.rampDownOrder = MC_MAX_SLOTS;
    s.assignedPhase = mcClampAssignedPhase(s.assignedPhase);
    if (s.startAfterPercent > 100) s.startAfterPercent = 100;
    if (s.minPercent > 100) s.minPercent = 100;
    if (s.maxPercent > 100) s.maxPercent = 100;
    if (s.maxPercent < s.minPercent) s.maxPercent = s.minPercent;
  }

  mcSlots[0].slotType = MC_SLOT_LOCAL_PWM;

  if (!mcEnabled) {
    mcMode = MC_MODE_DISABLED;
  } else if (mcRole == MC_ROLE_SLAVE) {
    mcControllerCount = 2;
    mcLocalControllerId = 1;
    mcSlots[1].slotType = MC_SLOT_NETWORK_PEER;
    mcMode = MC_MODE_NETWORK;
  } else if (mcRole == MC_ROLE_MASTER) {
    mcMode = mcDetermineModeFromSlots();
  } else {
    mcMode = MC_MODE_DISABLED;
  }
}

void multiControllerClamp() {
  mcClampConfig(true);
}

void multiControllerLoadConfig(Preferences& prefs) {
  if (!prefs.isKey("mc_en")) {
    multiControllerSetDefaults();
    mcLoadHardware(prefs);
    return;
  }

  mcLoadHardware(prefs);
  mcEnabled = prefs.getBool("mc_en", false);
  mcLastActiveRole = prefs.getUChar("mc_lastrole", MC_ROLE_MASTER);
  mcRole = prefs.isKey("mc_role") ? prefs.getUChar("mc_role", MC_ROLE_STANDALONE)
                                   : (mcEnabled ? mcLastActiveRole : MC_ROLE_STANDALONE);
  mcMode = prefs.getUChar("mc_mode", MC_MODE_DISABLED);
  mcControllerCount = prefs.getUChar("mc_cnt", 1);
  mcLocalControllerId = prefs.getUChar("mc_self", 1);
  mcGroupName = prefs.getString("mc_group", "solar-group");
  mcSlaveAllowLocalLegionellaOverride = prefs.getBool("mc_legovr", false);

  for (uint8_t i = 0; i < MC_MAX_SLOTS; i++) {
    MultiControllerSlotConfig& s = mcSlots[i];
    char key[16];

    snprintf(key, sizeof(key), "mc%u_type", (unsigned)(i + 1));
    s.slotType = prefs.getUChar(key, (i == 0) ? MC_SLOT_LOCAL_PWM : MC_SLOT_NETWORK_PEER);

    snprintf(key, sizeof(key), "mc%u_name", (unsigned)(i + 1));
    s.name = prefs.getString(key, String("Controller ") + String(i + 1));

    snprintf(key, sizeof(key), "mc%u_ip", (unsigned)(i + 1));
    s.peerIp = prefs.getString(key, "");

    snprintf(key, sizeof(key), "mc%u_ph", (unsigned)(i + 1));
    s.assignedPhase = prefs.getUChar(key, phaseGuardPhase);

    snprintf(key, sizeof(key), "mc%u_up", (unsigned)(i + 1));
    s.rampUpOrder = prefs.getUChar(key, i + 1);

    snprintf(key, sizeof(key), "mc%u_down", (unsigned)(i + 1));
    s.rampDownOrder = prefs.getUChar(key, MC_MAX_SLOTS - i);

    snprintf(key, sizeof(key), "mc%u_start", (unsigned)(i + 1));
    s.startAfterPercent = prefs.getUChar(key, (i == 0) ? 100 : 80);

    snprintf(key, sizeof(key), "mc%u_min", (unsigned)(i + 1));
    s.minPercent = prefs.getUChar(key, 0);

    snprintf(key, sizeof(key), "mc%u_max", (unsigned)(i + 1));
    s.maxPercent = prefs.getUChar(key, 100);

    snprintf(key, sizeof(key), "mc%u_sun", (unsigned)(i + 1));
    s.useOnSurplus = prefs.getBool(key, true);

    snprintf(key, sizeof(key), "mc%u_chp", (unsigned)(i + 1));
    s.useOnCheap = prefs.getBool(key, true);

    snprintf(key, sizeof(key), "mc%u_neg", (unsigned)(i + 1));
    s.useOnNegative = prefs.getBool(key, true);

    snprintf(key, sizeof(key), "mc%u_frc", (unsigned)(i + 1));
    s.allowManualForce = prefs.getBool(key, true);
  }

  multiControllerClamp();
  mcTcpLinkConfigChanged();
}

// Save only after topology and proposed plugin validation; keep the old legacy keys untouched.
bool multiControllerStoreProfiles(const MultiControllerSlotConfig* previous, String& reason) {
  bool changed=multiControllerHardwareChanged(previous);
  if(!pluginStorageValid) {reason="Pluginopslag ongeldig.";return false;}
  // Validate complete active claims also after a pin-only or topology change.
  bool complete=true, changedDriver=false;
  SCPlugin::Selection selections[MC_MAX_SLOTS]{};
  for(uint8_t i=0;i<MC_MAX_SLOTS;++i) {
    selections[i]={mcSlotUsesLocalPwmRequested(i),mcSlots[i].pluginId.c_str(),mcSlots[i].pluginConfig};
    if(!selections[i].local || mcSlots[i].pluginId=="none")continue;
    const auto* d=SCPlugin::findPlugin(selections[i].id);
    if(!d || mcSlots[i].pluginConfig.version!=d->configVersion) complete=false;
    if(previous[i].pluginId!=mcSlots[i].pluginId ||
        memcmp(&previous[i].pluginConfig,&mcSlots[i].pluginConfig,sizeof(SCPlugin::Config)))changedDriver=true;
  }
  if(complete || changedDriver) {
    const char* why=nullptr;
    if(!SCPlugin::manager().preflight(selections,SCPlugin::currentTarget(),why)) {
      reason=why?why:"Pluginvalidatie mislukt.";return false;
    }
  }
  // A plugin may validate an explicit proposed configuration before any stop or NVS write.
  for(uint8_t i=0;i<MC_MAX_SLOTS;++i) {
    if(!selections[i].local)continue;
    const auto* d=SCPlugin::findPlugin(selections[i].id);
    if(!d || selections[i].config.version!=d->configVersion)continue;
    const auto* old=previous[i].pluginId==mcSlots[i].pluginId?&previous[i].pluginConfig:nullptr;
    if(old && !memcmp(old,&selections[i].config,sizeof(SCPlugin::Config)))continue;
    const char* why=nullptr;
    if(!SCPlugin::validatePluginChange(d,i,old,selections[i].config,why)) {
      reason=why?why:"Pluginconfiguratie geweigerd.";return false;
    }
  }
  if(!changed) {
    if(multiControllerEnsurePluginStorage())return true;
    reason="Pluginopslag niet bevestigd.";return false;
  }
  // Old active binding uses its own immutable config. Stop before committing a change.
  SCPlugin::manager().stopAll("Configuratie gewijzigd.",false);
  if(writePluginSelections())return true;
  multiControllerStopPlugins("Pluginopslag schrijven mislukt.");
  reason="Pluginselectie niet opgeslagen; uitgangen geblokkeerd tot herstart.";
  return false;
}

void multiControllerSaveConfig(Preferences& prefs) {
  prefs.putBool("mc_en", mcEnabled);
  prefs.putUChar("mc_role", mcRole);
  prefs.putUChar("mc_lastrole", mcLastActiveRole);
  prefs.putUChar("mc_mode", mcMode);
  prefs.putUChar("mc_cnt", mcControllerCount);
  prefs.putUChar("mc_self", mcLocalControllerId);
  prefs.putString("mc_group", mcGroupName);
  prefs.putBool("mc_legovr", mcSlaveAllowLocalLegionellaOverride);

  for (uint8_t i = 0; i < MC_MAX_SLOTS; i++) {
    const MultiControllerSlotConfig& s = mcSlots[i];
    char key[16];

    snprintf(key, sizeof(key), "mc%u_type", (unsigned)(i + 1));
    prefs.putUChar(key, s.slotType);

    snprintf(key, sizeof(key), "mc%u_name", (unsigned)(i + 1));
    prefs.putString(key, s.name);

    snprintf(key, sizeof(key), "mc%u_ip", (unsigned)(i + 1));
    prefs.putString(key, s.peerIp);

    snprintf(key, sizeof(key), "mc%u_ph", (unsigned)(i + 1));
    prefs.putUChar(key, s.assignedPhase);

    snprintf(key, sizeof(key), "mc%u_up", (unsigned)(i + 1));
    prefs.putUChar(key, s.rampUpOrder);

    snprintf(key, sizeof(key), "mc%u_down", (unsigned)(i + 1));
    prefs.putUChar(key, s.rampDownOrder);

    snprintf(key, sizeof(key), "mc%u_start", (unsigned)(i + 1));
    prefs.putUChar(key, s.startAfterPercent);

    snprintf(key, sizeof(key), "mc%u_min", (unsigned)(i + 1));
    prefs.putUChar(key, s.minPercent);

    snprintf(key, sizeof(key), "mc%u_max", (unsigned)(i + 1));
    prefs.putUChar(key, s.maxPercent);

    snprintf(key, sizeof(key), "mc%u_sun", (unsigned)(i + 1));
    prefs.putBool(key, s.useOnSurplus);

    snprintf(key, sizeof(key), "mc%u_chp", (unsigned)(i + 1));
    prefs.putBool(key, s.useOnCheap);

    snprintf(key, sizeof(key), "mc%u_neg", (unsigned)(i + 1));
    prefs.putBool(key, s.useOnNegative);

    snprintf(key, sizeof(key), "mc%u_frc", (unsigned)(i + 1));
    prefs.putBool(key, s.allowManualForce);
  }
}

void multiControllerApplySettings(WebServer& server) {
  String section = server.hasArg("_section") ? server.arg("_section") : "";
  section.trim();
  section.toLowerCase();
  if (section != "multi") return;
  pluginSettingsValid=true;

  const uint8_t roleFallback = (mcLastActiveRole == MC_ROLE_SLAVE) ? MC_ROLE_SLAVE : MC_ROLE_MASTER;
  // Multi Controller aan/uit moet zich gedragen als een echte toggle binnen de
  // multi-sectie: checkbox aanwezig = aan, checkbox afwezig = uit. De generieke
  // mcReadBool()-helper houdt bij afwezige velden juist de oude waarde vast, wat
  // goed is voor verborgen/optionele checkboxes maar hier fout uitpakt. Daardoor
  // sprong de ESP na "uit + opslaan" direct terug naar de vorige master/slave-rol.
  mcEnabled = server.hasArg("mc_en");
  mcLastActiveRole = (uint8_t)mcReadInt(server, "mc_role", roleFallback);
  if (mcLastActiveRole != MC_ROLE_SLAVE) mcLastActiveRole = MC_ROLE_MASTER;
  mcRole = mcEnabled ? mcLastActiveRole : MC_ROLE_STANDALONE;
  if (mcRole == MC_ROLE_SLAVE) mcMode = MC_MODE_NETWORK;
  mcControllerCount = (uint8_t)mcReadInt(server, "mc_cnt", mcControllerCount);
  mcLocalControllerId = (uint8_t)mcReadInt(server, "mc_self", mcLocalControllerId);
  mcGroupName = mcReadString(server, "mc_group", mcGroupName);
  mcSlaveAllowLocalLegionellaOverride = mcReadBool(server, "mc_legovr", mcSlaveAllowLocalLegionellaOverride);

  for (uint8_t i = 0; i < MC_MAX_SLOTS; i++) {
    MultiControllerSlotConfig& s = mcSlots[i];
    String prefix = String("mc_s") + String(i + 1) + String("_");

    if (i > 0) s.slotType = (uint8_t)mcReadInt(server, prefix + "type", s.slotType);
    s.name = mcReadString(server, prefix + "name", s.name);
    s.peerIp = mcReadString(server, prefix + "ip", s.peerIp);
    const bool local = i == 0 || (mcEnabled && mcRole == MC_ROLE_MASTER &&
        i < mcControllerCount && s.slotType == MC_SLOT_LOCAL_PWM);
    if(local && server.hasArg(prefix+"hw")) {
      const String id=server.arg(prefix+"hw");
      if(id=="none") {s.pluginId=id;s.pluginConfig=SCPlugin::Config{};}
      else {
        const auto* d=SCPlugin::findPlugin(id.c_str());
        const auto e=SCPlugin::editorView(d);
        const bool same=id==s.pluginId;
        if(!SCPlugin::registryValid() || !SCPlugin::compatible(d,SCPlugin::currentTarget())) {
          // Keep an existing absent driver identifiable, never accept a new unknown one.
          if(!same)pluginSettingsValid=false;
        } else if(e.count()) {
          SCPlugin::Config c{};
          int32_t values[SCPlugin::MAX_FIELDS]{};
          bool any=false,all=true;
          for(uint8_t k=0;k<e.count();++k) {
            const auto f=e.field(i,k);
            const String key=e.choice?prefix+"choice_"+id:prefix+"field_"+id+"_"+String(f.key);
            if(!server.hasArg(key)){all=false;continue;}
            any=true;
            const String v=server.arg(key);char* end=nullptr;
            errno=0;
            const long number=strtol(v.c_str(),&end,10);
            if(errno==ERANGE||!v.length()||!end||*end||number<INT32_MIN||number>INT32_MAX||
               !SCPlugin::fieldAllowed(f,(int32_t)number))all=false;
            else values[k]=(int32_t)number;
          }
          if(any||!same) {
            if(!all||!e.write(i,s.pluginConfig,same,values,c))pluginSettingsValid=false;
            else {s.pluginId=id;s.pluginConfig=c;}
          }
        } else if(!same) {
          SCPlugin::Config c{};
          const char* why=nullptr;
          if(!d->defaults(i,c) || c.version!=d->configVersion || c.length>SCPlugin::CONFIG_BYTES ||
             !d->validateConfig(i,c,why))pluginSettingsValid=false;
          else {s.pluginId=id;s.pluginConfig=c;}
        }
      }
    }
    s.rampUpOrder = (uint8_t)mcReadInt(server, prefix + "up", s.rampUpOrder);
    s.rampDownOrder = (uint8_t)mcReadInt(server, prefix + "down", s.rampDownOrder);
    s.startAfterPercent = (uint8_t)mcReadInt(server, prefix + "start", s.startAfterPercent);
    s.minPercent = (uint8_t)mcReadInt(server, prefix + "min", s.minPercent);
    s.maxPercent = (uint8_t)mcReadInt(server, prefix + "max", s.maxPercent);
    s.useOnSurplus = mcReadBool(server, prefix + "sun", s.useOnSurplus);
    s.useOnCheap = mcReadBool(server, prefix + "cheap", s.useOnCheap);
    s.useOnNegative = mcReadBool(server, prefix + "neg", s.useOnNegative);
    s.allowManualForce = mcReadBool(server, prefix + "force", s.allowManualForce);
  }

  // Valideer een expliciete pinselectie voordat een oude automatische
  // correctie de gekozen bedrading kan wijzigen.
  mcClampConfig(false);
  mcTcpLinkConfigChanged();
}
