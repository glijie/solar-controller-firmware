#pragma once
#include "PluginApi.h"
namespace SCPlugin {
// In-memory and historical schema-1 representation. Old mc_hw/mcN_pin remain untouched.
// Legacy information is kept separately from usable config (version=0 means not migrated).
struct SavedSlot {
  char id[33];
  uint8_t legacyProfile;
  int16_t legacyPin;
  Config config;
};
struct SavedSelections {
  uint32_t magic;
  uint16_t schema;
  uint16_t reserved;
  SavedSlot slots[SLOT_COUNT];
  uint32_t checksum;
};
// Schema 2 stores only the declared ID and config bytes per slot; schema 1 remains readable.
constexpr size_t COMPACT_SELECTION_MAX = 10 + SLOT_COUNT * (7 + 32 + CONFIG_BYTES);
size_t encodeSelections(const SavedSelections&, uint8_t* out, size_t capacity);
bool decodeSelections(const uint8_t* data, size_t length, SavedSelections&, bool& oldFormat);
void initSelections(SavedSelections&);
// Choose the sole compatible driver for slot 0 only on an unconfigured installation.
// An existing stored selection (including none) is never replaced.
bool selectOnlyPluginForFreshInstall(SavedSelections&, Target, bool fresh);
void sealSelections(SavedSelections&);
bool validSelections(const SavedSelections&);
// Convert only pending historical selections using the registered plugin's legacy callback.
// Returns true if any configuration was converted; does not activate hardware.
bool migrateLegacyConfigurations(SavedSelections&, Target);
void importLegacy(SavedSelections&, bool explicitProfiles, uint32_t profiles, bool legacyConfig, const int16_t (&pins)[SLOT_COUNT]);
}
