#pragma once
#include <stdint.h>
#include <stddef.h>

namespace SCPlugin {
constexpr uint16_t API_VERSION = 1;
// Additive source extensions; Descriptor ABI v1 remains unchanged.
constexpr uint16_t EXTENSION_LEVEL = 2;
constexpr uint8_t SLOT_COUNT = 3;
constexpr uint8_t MAX_PLUGINS = 16;
constexpr uint8_t MAX_CLAIMS = 12;
constexpr uint8_t CONFIG_BYTES = 128;
enum class Target : uint8_t { Unsupported = 0, ClassicESP32 = 1 };
enum class Resource : uint8_t { Gpio, LedcChannel, LedcTimer, RmtTx, RmtGlobal, GpTimer, I2cBus, I2cAddress };
enum class Direction : uint8_t { Input, Output, Peripheral };
struct Claim {
  Resource resource;
  uint8_t index; // GPIO number or logical resource reservation
  Direction direction;
  int8_t safeLevel; // -1 for input/peripheral; 0 or 1 for output
  uint16_t shareKey; // 0 = exclusive; nonzero only between instances of SAME driver
};
struct Claims {
  Claim items[MAX_CLAIMS];
  uint8_t count;
  bool add(Claim c) { if (count >= MAX_CLAIMS) { count=MAX_CLAIMS+1; return false; } items[count++] = c; return true; }
};
struct Config {
  uint16_t version;
  uint16_t length;
  uint8_t data[CONFIG_BYTES];
};
struct Selection {
  bool local;
  const char* id;
  Config config;
};
struct Command {
  float allowedPercent;
  uint32_t validityMs;
  uint32_t sequence;
  bool valid;
};
struct Status {
  bool ready;
  bool commandLive;
  bool interrupted; // consume event; invalidates old target
  float appliedPercent;
  uint32_t legacyDuty;
  int8_t pin; // diagnostic, -1 if not applicable
  uint8_t channel; // 255 if not applicable
  const char* reason; // static lifetime; no borrowed temporary string
};
struct Descriptor {
  uint16_t apiVersion;
  uint16_t structSize;
  const char* id;
  const char* name;
  const char* pluginVersion;
  uint16_t configVersion;
  Target target;
  uint8_t instanceLimit;
  bool (*defaults)(uint8_t slot, Config&);
  bool (*validateConfig)(uint8_t slot, const Config&, const char*& reason);
  bool (*describeResources)(uint8_t slot, const Config&, Claims&, const char*& reason);
  bool (*prepareSafe)(uint8_t slot, const Config&, const char*& reason);
  bool (*begin)(uint8_t slot, const Config&, const char*& reason);
  Status (*apply)(uint8_t slot, const Command&);
  void (*service)(uint8_t slot, uint32_t now);
  void (*stop)(uint8_t slot, const char* reason);
  bool (*end)(uint8_t slot); // must also support rollback after partial prepare/begin
  Status (*status)(uint8_t slot);
};
}
