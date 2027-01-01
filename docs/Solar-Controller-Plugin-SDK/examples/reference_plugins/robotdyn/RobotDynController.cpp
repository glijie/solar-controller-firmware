#include "RobotDynController.h"
#include "../../plugin_api/PluginApi.h"
#include <sdkconfig.h>

const RobotDynPins* robotDynPins(uint8_t slot) {
  static constexpr RobotDynPins pins[] = {
    {25, 23, 35, 21}, {26, 19, 34, 13}, {27, 4, 32, 14}
  };

  if (slot < sizeof(pins) / sizeof(pins[0])) return &pins[slot];
  return nullptr;
}

#include <driver/gptimer.h>
#include <esp_timer.h>
#include <soc/gpio_reg.h>
#include <math.h>

#include <esp32-hal-rmt.h>
#include <esp32-hal-cpu.h>
#include <soc/gpio_sig_map.h>
#include <soc/rmt_struct.h>

#if defined(CONFIG_IDF_TARGET_ESP32)
// Klassieke ESP32, RMTMEM uit het SoC-linkerscript. De Arduino-core reserveert
// het kanaal en de pin. Geen vaste kanaalnummers en geen RMT-transactiewachtrij.
extern "C" volatile uint32_t rdSymbols[] asm("RMTMEM");
static_assert(SOC_RMT_MEM_WORDS_PER_CHANNEL == 64, "Controleer ESP32 RMT-geheugen");
namespace {
constexpr uint32_t tickUs = 50;
constexpr uint32_t pulseUs = 100;
// 50 Hz. De bestaande tolerantie geldt ook tijdens het opnieuw synchroniseren.
constexpr uint32_t nominalHalfUs = 1000000U / (2U * 50U);
constexpr uint32_t minHalfUs = nominalHalfUs - 400, maxHalfUs = nominalHalfUs + 400;
constexpr uint32_t noiseUs = 3000, minDelayUs = 100, endGuardUs = 100;
constexpr uint32_t maxLateUs = 2 * tickUs;
static_assert(noiseUs < minHalfUs && minDelayUs >= tickUs, "Ongeldige timing");
constexpr uint8_t stableCycles = 8;
constexpr uint16_t off = 65535;

// De ISR leest uitsluitend interne RAM, GPIO-registers en de monotone klok.
// Tijdverschillen blijven geldig bij overloop van de 32-bit microsecondenteller.
struct Phase {
  uint32_t dim, zc, fan, muxReg, muxValue;
  uint8_t channel;
  bool pulseFault, interrupted;
  uint32_t edge, delayUs, firedAt, commandAt, lifetime;
  uint16_t fraction;
  uint32_t halfUs;
  uint32_t noiseEdges, syncLosses, missedPulses, tickGaps;
  uint8_t stable;
  bool active, previous, seen, pending, high, expired;
};
struct Monitor {
  const RobotDynPins* pins;
  uint32_t lastSample, lastRamp;
  float applied;
};
DRAM_ATTR Phase phases[SCPlugin::SLOT_COUNT] = {};
DRAM_ATTR portMUX_TYPE phaseMux = portMUX_INITIALIZER_UNLOCKED;
Monitor monitors[SCPlugin::SLOT_COUNT] = {};
bool released[SCPlugin::SLOT_COUNT] = {};
bool prepared[SCPlugin::SLOT_COUNT] = {};
bool pulseAllocated[SCPlugin::SLOT_COUNT] = {};
gptimer_handle_t clockHandle = nullptr;
bool running = false, enabled = false, shutdownLock = false;
DRAM_ATTR uint32_t lastTick = 0;
const char* attachFailure[SCPlugin::SLOT_COUNT] = {};
const char* clockFailure = "timer niet gestart";
const char* pulseFailure = "DIM-pulsgenerator niet gestart";

static void IRAM_ATTR cancel(Phase& c) {
  REG_WRITE(GPIO_OUT_W1TC_REG, c.dim);
  REG_WRITE(c.muxReg, SIG_GPIO_OUT_IDX | GPIO_FUNC0_OEN_SEL);
  if (c.lifetime) c.expired = true;
  c.pending = c.high = false;
  c.fraction = off;
  c.lifetime = 0;
}

// Het einde van de DIM-puls is een tweede RMT-niveau, geen tweede ISR.
// Bij stilvallende callbacks eindigt de laatste puls dus ook zonder CPU.
static void IRAM_ATTR triggerPulse(Phase& c) {
  const uint32_t ch = c.channel;
  RMT.int_clr.val = 5U << (3 * ch);
  RMT.conf_ch[ch].conf1.mem_rd_rst = 1;
  RMT.conf_ch[ch].conf1.mem_rd_rst = 0;
  REG_WRITE(c.muxReg, c.muxValue);
  RMT.conf_ch[ch].conf1.tx_start = 1;
}

static void IRAM_ATTR loseSignal(Phase& c) {
  // Bewaar het incident totdat de hoofdloop de oude opdracht heeft gewist.
  if (c.lifetime || c.stable == stableCycles) c.interrupted = true;
  cancel(c);
}

// Q16 maal de laatst gemeten halve periode. Geen float of deling in de ISR.
static uint32_t IRAM_ATTR firingDelay(uint32_t halfUs, uint16_t fraction) {
  const uint32_t delayUs = (halfUs * fraction + 65535U) >> 16;
  return delayUs < minDelayUs ? minDelayUs : delayUs;
}

static bool IRAM_ATTR onTick(gptimer_handle_t, const gptimer_alarm_event_data_t*, void*) {
  portENTER_CRITICAL_ISR(&phaseMux);
  const uint32_t now = (uint32_t)esp_timer_get_time();
  const bool missed = (uint32_t)(now - lastTick) > 3 * tickUs;
  lastTick = now;
  const uint32_t inputs = REG_READ(GPIO_IN_REG);
  for (uint8_t i = 0; i < SCPlugin::SLOT_COUNT; ++i) {
    Phase& c = phases[i];
    if (!c.active) continue;
    const bool level = (inputs & c.zc) != 0;
    const bool rising = level && !c.previous;
    c.previous = level;
    const uint32_t age = now - c.edge;
    if (missed || (c.seen && age > maxHalfUs)) {
      if (missed) ++c.tickGaps;
      if (c.seen) ++c.syncLosses;
      if (c.pending) ++c.missedPulses;
      loseSignal(c);
      c.seen = false;
      c.stable = 0;
    }
    if (c.lifetime && now - c.commandAt >= c.lifetime) {
      c.expired = true;
      loseSignal(c);
    }
    if (c.high && now - c.firedAt >= pulseUs + 2 * tickUs) {
      const uint32_t result = (RMT.int_raw.val >> (3 * c.channel)) & 5U;
      if (result != 1) {
        c.pulseFault = true;
        cancel(c);
      }
      c.high = false;
    }
    // Een extra flank kort na Z-C mag de referentietijd niet verschuiven.
    // Verwerk ook op die tick een eventueel verschuldigde DIM-puls.
    const bool noise = rising && c.seen && age < noiseUs;
    if (noise) ++c.noiseEdges;
    if (rising && !noise) {
      if (!c.seen || age < minHalfUs || age > maxHalfUs) {
        if (c.seen) ++c.syncLosses;
        loseSignal(c);
        c.stable = 0;
      } else if (c.stable < stableCycles) {
        ++c.stable;
      }
      if (c.seen && c.stable) c.halfUs = age;
      c.seen = true;
      c.edge = now;
      // Eén puls per geldige halve periode, nooit een oude puls inhalen.
      c.pending = !c.pulseFault && c.stable == stableCycles &&
                  c.lifetime && c.fraction != off;
      if (c.pending) c.delayUs = firingDelay(c.halfUs, c.fraction);
      continue;
    }
    if (!c.pending || age < c.delayUs) continue;
    c.pending = false;
    const uint32_t spent = (uint32_t)esp_timer_get_time() - now;
    if (spent > tickUs || age - c.delayUs + spent > maxLateUs ||
        age + spent + pulseUs + endGuardUs >= minHalfUs) {
      // Nooit een te late puls inhalen of met dezelfde opdracht doorstarten.
      ++c.missedPulses;
      ++c.syncLosses;
      loseSignal(c);
      c.stable = 0;
      continue;
    }
    triggerPulse(c);
    c.high = true;
    c.firedAt = now;
  }
  portEXIT_CRITICAL_ISR(&phaseMux);
  return false;
}

// P/Pmax = 1 - a/pi + sin(2a)/(2pi). Naar boven afronden in tijd.
// 0% geeft geen puls. Bij 100% blijft de minimale ontstekingsvertraging gelden.
static uint16_t phaseFraction(float percent, bool restart) {
  if (!isfinite(percent) || percent <= 0) return off;
  if (percent >= 100) return 0;
  constexpr float twoPi = 6.28318530718f;
  float lo = 0, hi = 1;
  for (uint8_t i = 0; i < 20; ++i) {
    const float f = (lo + hi) * 0.5f;
    if (1.0f - f + sinf(twoPi * f) / twoPi > percent * 0.01f) lo = f;
    else hi = f;
  }
  const uint32_t q = (uint32_t)ceilf(hi * 65536.0f);
  // Geen doel rapporteren als de puls bij de langste halve periode niet past.
  const uint32_t latest = ((maxHalfUs * q + 65535U) >> 16) + maxLateUs + pulseUs + endGuardUs;
  // Bij inschakelen één extra tick reserve om pendelen op de grens te beperken.
  const uint32_t reserve = restart ? tickUs : 0U;
  return q >= off || latest + reserve >= minHalfUs ? off : (uint16_t)q;
}

static bool startClock() {
  if (running) return true;
  if (clockHandle) {
    clockFailure = "timer heeft nog een onvolledig geïnitialiseerde handle";
    return false;
  }
  gptimer_config_t cfg = {};
  cfg.clk_src = GPTIMER_CLK_SRC_DEFAULT;
  cfg.direction = GPTIMER_COUNT_UP;
  cfg.resolution_hz = 1000000;
  if (gptimer_new_timer(&cfg, &clockHandle) != ESP_OK) {
    clockFailure = "timer aanmaken mislukt";
    return false;
  }
  gptimer_alarm_config_t alarm = {};
  alarm.alarm_count = tickUs;
  alarm.flags.auto_reload_on_alarm = true;
  gptimer_event_callbacks_t callbacks = {};
  callbacks.on_alarm = onTick;
  if (gptimer_register_event_callbacks(clockHandle, &callbacks, nullptr) != ESP_OK) {
    clockFailure = "timer-callback registreren mislukt";
    return false;
  }
  if (gptimer_set_alarm_action(clockHandle, &alarm) != ESP_OK) {
    clockFailure = "timer-alarm instellen mislukt";
    return false;
  }
  if (gptimer_enable(clockHandle) != ESP_OK) {
    clockFailure = "timer activeren mislukt";
    return false;
  }
  enabled = true;
  running = gptimer_start(clockHandle) == ESP_OK;
  if (!running) clockFailure = "timer starten mislukt";
  return running;
}

} // namespace

static bool preparePulse(uint8_t slot, uint8_t pin, Phase& phase) {
  if (getApbFrequency() != 80000000UL) {
    pulseFailure = "APB-klok is geen 80 MHz";
    return false;
  }
  if (!rmtInit(pin, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_1, 1000000)) {
    pulseFailure = "RMT-kanaal reserveren mislukt";
    return false;
  }
  pulseAllocated[slot] = true;
  const uint32_t reg = GPIO_FUNC0_OUT_SEL_CFG_REG + 4U * pin;
  const uint32_t route = REG_READ(reg);
  const uint32_t signal = route & GPIO_FUNC0_OUT_SEL;
  REG_WRITE(GPIO_OUT_W1TC_REG, 1UL << pin);
  REG_WRITE(reg, SIG_GPIO_OUT_IDX | GPIO_FUNC0_OEN_SEL);
  if (signal < RMT_SIG_OUT0_IDX || signal > RMT_SIG_OUT7_IDX) {
    pulseFailure = "RMT-pinroute ongeldig";
    if (rmtDeinit(pin)) pulseAllocated[slot] = false;
    return false;
  }
  const uint32_t ch = signal - RMT_SIG_OUT0_IDX;
  auto& config = RMT.conf_ch[ch];
  // De Arduino-core reserveert het kanaal; stel de voor onze directe
  // RMTMEM-puls benodigde registerwaarden zelf in voordat we ze verifiëren.
  config.conf1.ref_always_on = 1; // 80 MHz APB-bron
  config.conf0.div_cnt = 80;      // 1 MHz RMT-tick
  config.conf0.mem_size = 1;      // één gereserveerd geheugenblok
  config.conf1.mem_owner = 0;     // zender bezit het geheugen
  RMT.apb_conf.fifo_mask = 1;     // CPU-toegang tot RMTMEM
  const char* mismatch = nullptr;
  if (!config.conf1.ref_always_on) mismatch = "RMT APB-klokselectie blijft ongeldig";
  else if (config.conf0.div_cnt != 80) mismatch = "RMT-klokdeler blijft ongeldig";
  else if (config.conf0.mem_size != 1) mismatch = "RMT-geheugenblokgrootte blijft ongeldig";
  else if (config.conf1.mem_owner) mismatch = "RMT-geheugen is niet van de zender";
  else if (!RMT.apb_conf.fifo_mask) mismatch = "RMT-geheugentoegang blijft uit";
  if (mismatch) {
    pulseFailure = mismatch;
    if (rmtDeinit(pin)) pulseAllocated[slot] = false;
    return false;
  }
  // Uitsluitend dit gereserveerde kanaal. Geen doorlopende modus, geen
  // TX-callback uit flash. Het volgende nulsymbool stopt de zender.
  const uint32_t mask = (5U << (3 * ch)) | (1UL << (24 + ch));
  RMT.int_ena.val = RMT.int_ena.val & ~mask;
  RMT.int_clr.val = mask;
  config.conf0.carrier_en = 0;
  config.conf1.tx_conti_mode = 0;
  config.conf1.idle_out_lv = 0;
  config.conf1.idle_out_en = 1;
  volatile uint32_t* words = rdSymbols + ch * SOC_RMT_MEM_WORDS_PER_CHANNEL;
  const uint32_t symbol = pulseUs | (1UL << 15) | (10UL << 16);
  words[1] = 0;
  words[0] = symbol;
  if (words[0] != symbol || words[1] || (RMT.int_ena.val & mask)) {
    pulseFailure = "RMT-pulsgeheugen of interruptstatus ongeldig";
    if (rmtDeinit(pin)) pulseAllocated[slot] = false;
    return false;
  }
  phase.channel = ch;
  phase.muxReg = reg;
  phase.muxValue = route;
  return true;
}

bool robotDynPrepare(uint8_t slot, bool release) {
  const auto* pins = robotDynPins(slot);
  if (!pins || shutdownLock || prepared[slot]) return false;
  prepared[slot] = true;
  released[slot] = release;
  pinMode(pins->dim, OUTPUT);
  digitalWrite(pins->dim, LOW);
  pinMode(pins->fan, OUTPUT);
  digitalWrite(pins->fan, HIGH);
  pinMode(pins->zeroCross, INPUT);
  return true;
}

bool robotDynAttach(uint8_t slot) {
  const auto* pins = robotDynPins(slot);
  if (!pins || !prepared[slot]) return false;
  if (shutdownLock) {
    attachFailure[slot] = "RobotDyn na OTA gestopt tot herstart";
    return false;
  }
  attachFailure[slot] = nullptr;
  if (!startClock()) {
    attachFailure[slot] = clockFailure;
    return false;
  }
  Phase initial = {};
  if (!preparePulse(slot, pins->dim, initial)) {
    attachFailure[slot] = pulseFailure;
    pinMode(pins->dim, OUTPUT);
    digitalWrite(pins->dim, LOW);
    return false;
  }
  Monitor& m = monitors[slot];
  m = {};
  m.pins = pins;
  portENTER_CRITICAL(&phaseMux);
  Phase& c = phases[slot];
  c = initial;
  c.dim = 1UL << pins->dim;
  c.zc = 1UL << pins->zeroCross;
  c.fan = 1UL << pins->fan;
  c.fraction = off;
  c.active = true;
  portEXIT_CRITICAL(&phaseMux);
  attachFailure[slot] = nullptr;
  return true;
}

// The original all-slot shutdown sequence is retained. Per-slot end is the
// adapter for the plugin manager's existing resource lifecycle.
static bool releasePins(uint8_t slot) {
  if (!prepared[slot]) return true;
  const auto* pins=robotDynPins(slot);
  bool ok=true;
  if (pulseAllocated[slot]) {
    ok=rmtDeinit(pins->dim);
    if(ok)pulseAllocated[slot]=false;
  }
  pinMode(pins->dim, OUTPUT);
  digitalWrite(pins->dim, LOW);
  // As in the original driver, FAN remains commanded HIGH for cooling.
  if(ok){monitors[slot]={};prepared[slot]=false;released[slot]=false;}
  return ok;
}
static bool releaseClock() {
  if (!clockHandle) return true;
  if (running && gptimer_stop(clockHandle) == ESP_OK) running = false;
  if (!running && enabled && gptimer_disable(clockHandle) == ESP_OK) enabled = false;
  if (!enabled && gptimer_del_timer(clockHandle) == ESP_OK) clockHandle = nullptr;
  return !clockHandle;
}
bool robotDynDetach(uint8_t slot) {
  if(slot>=SCPlugin::SLOT_COUNT)return false;
  portENTER_CRITICAL(&phaseMux);
  auto& c=phases[slot];
  if(c.active){cancel(c);c.active=false;REG_WRITE(GPIO_OUT_W1TS_REG,c.fan);}
  portEXIT_CRITICAL(&phaseMux);
  const bool ok=releasePins(slot);
  for(uint8_t i=0;i<SCPlugin::SLOT_COUNT;++i)if(prepared[i])return ok;
  return releaseClock()&&ok;
}
bool robotDynDetachAll() {
  portENTER_CRITICAL(&phaseMux);
  for (auto& c : phases) {
    if (!c.active) continue;
    cancel(c);
    c.active = false;
    REG_WRITE(GPIO_OUT_W1TS_REG, c.fan);
  }
  portEXIT_CRITICAL(&phaseMux);
  bool ok=true;
  for(uint8_t i=0;i<SCPlugin::SLOT_COUNT;++i)if(!releasePins(i))ok=false;
  return releaseClock()&&ok;
}
bool robotDynShutdown() {
  shutdownLock = true;
  return robotDynDetachAll();
}

void robotDynService() {
  // FAN staat vanaf het koppelen continu HIGH; TEMP wordt niet uitgelezen.
}

static const char* reasonFor(uint8_t slot,const Phase& state) {
  if (state.pulseFault) return "RMT-pulsfout. Uitgang geblokkeerd.";
  if (state.interrupted) return "Synchronisatie onderbroken. Wacht op nieuwe stabiele nuldoorgangen.";
  if (state.stable < stableCycles) return "Geen stabiele nuldoorgang.";
  if (!released[slot]) return "Alleen diagnose. DIM geblokkeerd.";
  if (state.expired) return "Wacht op nieuwe vermogensopdracht.";
  return "";
}

const char* robotDynReason(uint8_t slot) {
  if (shutdownLock) return "RobotDyn gestopt tot herstart.";
  if (slot >= SCPlugin::SLOT_COUNT) return "Ongeldig RobotDyn-slot.";
  if (!monitors[slot].pins)
    return attachFailure[slot] ? attachFailure[slot] : "RobotDyn-driver nog niet gestart.";
  portENTER_CRITICAL(&phaseMux);
  const Phase state = phases[slot];
  portEXIT_CRITICAL(&phaseMux);
  return reasonFor(slot,state);
}

SCPlugin::Status robotDynStatus(uint8_t slot) {
  if(slot>=SCPlugin::SLOT_COUNT || !running || shutdownLock || !monitors[slot].pins)
    return {false,false,false,0,0,-1,255,robotDynReason(slot)};
  portENTER_CRITICAL(&phaseMux);
  const Phase state=phases[slot];
  phases[slot].interrupted=false;
  portEXIT_CRITICAL(&phaseMux);
  const bool ready=state.active && !state.interrupted && !state.pulseFault &&
      state.stable==stableCycles && released[slot];
  const bool live=state.active && state.lifetime!=0;
  return {ready,live,state.interrupted,live?monitors[slot].applied:0,0,
      static_cast<int8_t>(monitors[slot].pins->dim),255,reasonFor(slot,state)};
}

bool robotDynHasCommand(uint8_t slot) {
  if (slot >= SCPlugin::SLOT_COUNT || !running || shutdownLock) return false;
  portENTER_CRITICAL(&phaseMux);
  const bool live = phases[slot].active && phases[slot].lifetime != 0;
  portEXIT_CRITICAL(&phaseMux);
  return live;
}

float robotDynApply(uint8_t slot, float allowed, uint32_t validMs) {
  if (slot >= SCPlugin::SLOT_COUNT || !running || shutdownLock) return 0;
  Monitor& m = monitors[slot];
  if (!m.pins) return 0;
  Phase& c = phases[slot];
  const uint32_t now = millis();
  portENTER_CRITICAL(&phaseMux);
  const bool ready = c.active && !c.interrupted && !c.pulseFault && c.stable == stableCycles &&
                     released[slot];
  const bool restart = c.expired || !c.lifetime;
  portEXIT_CRITICAL(&phaseMux);
  if (!ready || !isfinite(allowed) || !validMs || allowed <= 0) allowed = 0;
  if (restart) m.applied = 0;
  // Na een stop alleen op een verse aanvraag stijgen. Terugregelen is direct.
  const uint32_t elapsed = now - m.lastRamp;
  m.lastRamp = now;
  const float cap = restart ? 1.0f : m.applied + min(elapsed, (uint32_t)500) * 0.02f;
  float target = min(100.0f, min(allowed, cap));
  const uint16_t fraction = phaseFraction(target, restart);
  portENTER_CRITICAL(&phaseMux);
  if (!c.active || c.interrupted || c.pulseFault || c.stable < stableCycles || fraction == off ||
      (c.expired && !restart)) {
    cancel(c);
    if (ready && allowed == 0) c.expired = false;
    target = 0;
  } else {
    if (fraction > c.fraction) cancel(c);
    // Een lopende halve golf nooit vervroegen na een nieuwe opdracht.
    c.fraction = fraction;
    c.commandAt = (uint32_t)esp_timer_get_time();
    c.lifetime = (validMs > 65000 ? 65000 : validMs) * 1000U;
    c.expired = false;
  }
  portEXIT_CRITICAL(&phaseMux);
  m.applied = target;
  return target;
}

bool robotDynTakeInterruption(uint8_t slot) {
  if (slot >= SCPlugin::SLOT_COUNT) return false;
  portENTER_CRITICAL(&phaseMux);
  const bool lost = phases[slot].interrupted;
  phases[slot].interrupted = false;
  portEXIT_CRITICAL(&phaseMux);
  return lost;
}

bool robotDynCanRelease(uint8_t slot) {
  if (slot >= SCPlugin::SLOT_COUNT || !running || shutdownLock) return false;
  portENTER_CRITICAL(&phaseMux);
  const Phase& c = phases[slot];
  const bool ready = c.active && !c.interrupted && !c.pulseFault && c.stable == stableCycles;
  portEXIT_CRITICAL(&phaseMux);
  return ready;
}

bool robotDynReady(uint8_t slot) {
  return slot < SCPlugin::SLOT_COUNT && released[slot] && robotDynCanRelease(slot);
}

String robotDynDiagnostics(uint8_t slot) {
  if (shutdownLock) return robotDynReason(slot);
  if (slot >= SCPlugin::SLOT_COUNT || !monitors[slot].pins) return robotDynReason(slot);
  portENTER_CRITICAL(&phaseMux);
  const Phase state = phases[slot];
  portEXIT_CRITICAL(&phaseMux);
  String msg = "Z-C GPIO" + String(monitors[slot].pins->zeroCross) + ": ";
  if (state.stable == stableCycles) msg += String(state.halfUs / 1000.0f, 2) + " ms stabiel";
  else msg += "geen stabiele nuldoorgang";
  msg += " | DIM GPIO" + String(monitors[slot].pins->dim) + " pulsgenerator: ";
  msg += state.pulseFault ? "fout" : "gekoppeld (testpuls nog niet gecontroleerd)";
  if (state.interrupted) msg += " | Synchronisatie onderbroken";
  msg += " | TEMP niet bewaakt | FAN-opdracht continu aan | ";
  const char* reason = robotDynReason(slot);
  msg += *reason ? reason : "Gereed";
  msg += " | Z-C gefilterd " + String(state.noiseEdges);
  msg += " | Syncverlies " + String(state.syncLosses);
  msg += " | Timergaten " + String(state.tickGaps);
  msg += " | DIM gemist " + String(state.missedPulses);
  return msg;
}
#else
bool robotDynPrepare(uint8_t,bool) { return false; }
bool robotDynAttach(uint8_t) { return false; }
bool robotDynDetach(uint8_t) { return true; }
bool robotDynDetachAll() { return true; }
bool robotDynShutdown() { return true; }
void robotDynService() {}
bool robotDynHasCommand(uint8_t) { return false; }
bool robotDynReady(uint8_t) { return false; }
bool robotDynCanRelease(uint8_t) { return false; }
bool robotDynTakeInterruption(uint8_t) { return false; }
float robotDynApply(uint8_t, float, uint32_t) { return 0; }
const char* robotDynReason(uint8_t) { return "RobotDyn vereist de klassieke ESP32."; }
String robotDynDiagnostics(uint8_t slot) { return robotDynReason(slot); }
SCPlugin::Status robotDynStatus(uint8_t slot) { return {false,false,false,0,0,-1,255,robotDynReason(slot)}; }
#endif
