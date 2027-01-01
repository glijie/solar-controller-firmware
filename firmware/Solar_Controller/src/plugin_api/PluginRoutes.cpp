#include "PluginRoutes.h"
#include "PluginManager.h"
#include "../MultiController.h"
#include <ArduinoJson.h>
#include <WebServer.h>

extern WebServer server;
namespace {
void handlePlugins() {
  // Bounded registry; per-field labels are trusted compiled descriptors.
  DynamicJsonDocument doc(8192);
  doc["api_version"]=SCPlugin::API_VERSION;
  doc["registry_ok"]=SCPlugin::registryValid();
  doc["registry_reason"]=SCPlugin::registryReason();
  doc["latched"]=SCPlugin::manager().latched();
  auto inventory=doc.createNestedArray("installed");
  for(uint8_t i=0;i<SCPlugin::registryCount();++i) {
    const auto* d=SCPlugin::registryAt(i);
    auto item=inventory.createNestedObject();
    item["id"]=d->id;item["name"]=d->name;item["version"]=d->pluginVersion;
    item["api"]=d->apiVersion;item["compatible"]=SCPlugin::compatible(d,SCPlugin::currentTarget());
  }
  auto slots=doc.createNestedArray("slots");
  for(uint8_t i=0;i<MC_MAX_SLOTS;++i) {
    auto item=slots.createNestedObject();
    item["slot"]=i+1;
    item["selected"]=mcSlots[i].pluginId;
    item["local_configured"]=multiControllerIsLocalPwmSlotConfigured(i);
    item["ready"]=multiControllerIsLocalPwmSlotActive(i);
    item["applied_percent"]=multiControllerGetLocalPwmSlotPercent(i);
    const auto runtime=SCPlugin::manager().state(i);
    item["gpio"]=runtime.status.pin;
    item["legacy_duty"]=runtime.status.legacyDuty;
    item["block_reason"]=multiControllerGetLocalPwmSlotBlockReason(i);
  }
  server.sendHeader("Cache-Control","no-store");
  if(doc.overflowed()) {server.send(503,"application/json","{\"error\":\"plugin_inventory_memory\"}");return;}
  String out;serializeJson(doc,out);
  server.send(200,"application/json; charset=utf-8",out);
}
}
void registerPluginRoutes() {server.on("/api/plugins",HTTP_GET,handlePlugins);}
