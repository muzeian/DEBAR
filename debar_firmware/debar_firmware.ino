/*
 * (Updated: Force Recompile)
 * DEBAR / FM Baby-8 — Wemos D1 mini (ESP8266)
 *
 * Audio core: the proven two-oscillator Mozzi FM patch.
 *   A0          : global FM-depth maximum (clean -> deep FM)
 *   Web Baby-8  : eight stored depth values, read one per clock step
 *   GPIO3 / RX  : PDM audio output; do not call Serial.begin().
 *
 * Libraries: Mozzi 2.0.4+ and WebSockets by Markus Sattler 2.x.
 */

// Mozzi configuration must be present before Mozzi.h.
#include <MozziConfigValues.h>
#define MOZZI_AUDIO_MODE   MOZZI_OUTPUT_PDM_VIA_I2S
#define MOZZI_AUDIO_RATE   32768
#define MOZZI_CONTROL_RATE 64

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <WebSocketsServer.h>
#include <Mozzi.h>
#include <Oscil.h>
#include <tables/sin2048_int8.h>

#include "web_page.h"
#include "logo_asset.h"

// ---- Network -----------------------------------------------------------
static const char AP_SSID[] = "your-ssid-name";
static const char AP_PASS[] = "password-8-characters";
ESP8266WebServer http(80);
WebSocketsServer ws(81);

// ---- Baby-8 sequencer --------------------------------------------------
constexpr uint8_t STEP_COUNT = 8;
constexpr uint16_t MIN_BPM = 40;
constexpr uint16_t MAX_BPM = 800;
constexpr uint8_t MAX_DEPTH = 255;

struct Step {
  uint8_t depth;
  bool enabled;
};

enum PlaybackMode : uint8_t {
  PLAY_FORWARD,
  PLAY_REVERSE,
  PLAY_RANDOM
};

Step steps[STEP_COUNT];
uint16_t tempoBpm = 120;
bool isRunning = false;  // Boot silent; RUN is an explicit musical action.
int8_t currentStep = -1;
uint32_t nextStepAt = 0;
uint8_t sequencedDepth = 0;
bool stepGateOpen = false;
bool audioEngineActive = false;
bool audioStopRequested = false;
bool audioMuteComplete = false;
PlaybackMode playbackMode = PLAY_FORWARD;

static char playbackModeCode() {
  if (playbackMode == PLAY_REVERSE) return 'R';
  if (playbackMode == PLAY_RANDOM) return 'X';
  return 'F';
}

static uint32_t clockIntervalUs() {
  // One Baby-8 voltage/depth value is selected for each clock pulse.
  return 60000000UL / tempoBpm;
}

static void restartClock() {
  currentStep = -1;
  nextStepAt = mozziMicros();
}

static void triggerNextStep() {
  if (playbackMode == PLAY_REVERSE) {
    currentStep = currentStep <= 0 ? STEP_COUNT - 1 : currentStep - 1;
  } else if (playbackMode == PLAY_RANDOM) {
    const int8_t previousStep = currentStep;
    do {
      currentStep = random(STEP_COUNT);
    } while (STEP_COUNT > 1 && currentStep == previousStep);
  } else {
    currentStep = (currentStep + 1) % STEP_COUNT;
  }
  stepGateOpen = steps[currentStep].enabled;
  sequencedDepth = stepGateOpen ? steps[currentStep].depth : 0;
  // Do not broadcast the playhead here. Wi-Fi packets every step are exactly
  // what caused the previous audible timing problems.
}

static void serviceSequencer() {
  if (!isRunning) return;

  // Run from Mozzi's audio clock, not from a Wi-Fi-delayed loop timestamp.
  const uint32_t now = mozziMicros();
  if (static_cast<int32_t>(now - nextStepAt) < 0) return;

  triggerNextStep();
  const uint32_t interval = clockIntervalUs();
  nextStepAt += interval;
  // A delayed Wi-Fi operation may miss a clock. Resume cleanly instead of
  // bursting through old steps.
  if (static_cast<int32_t>(now - nextStepAt) >= 0) nextStepAt = now + interval;
}

// ---- FM oscillator: kept faithful to the supplied working patch --------
constexpr float CARRIER_HZ = 440.0f;
constexpr float MODULATOR_HZ = 110.0f;
Oscil<SIN2048_NUM_CELLS, MOZZI_AUDIO_RATE> aCarrier(SIN2048_DATA);
Oscil<SIN2048_NUM_CELLS, MOZZI_AUDIO_RATE> aModulator(SIN2048_DATA);

uint16_t filteredPot = 0;
uint8_t globalDepth = 0;

void updateControl() {
  // Physical pot is the global ceiling. Every web step is a 0–100% fraction
  // of it: effectiveDepth = A0 depth × stored step depth.
  const uint16_t raw = analogRead(A0);
  filteredPot = (filteredPot * 7u + raw) >> 3;
  globalDepth = map(filteredPot, 0, 1023, 0, MAX_DEPTH);
  serviceSequencer();
}

AudioOutput updateAudio() {
  const uint16_t targetDepth =
    (static_cast<uint32_t>(globalDepth) * sequencedDepth + 127u) / MAX_DEPTH;

  // Gentle slew prevents clicks when the clock chooses the next FM depth.
  static uint16_t smoothDepth = 0;
  if (smoothDepth < targetDepth) {
    smoothDepth += (targetDepth - smoothDepth + 15u) >> 4;
  } else if (smoothDepth > targetDepth) {
    smoothDepth -= (smoothDepth - targetDepth + 15u) >> 4;
  }

  const int32_t fmSignal = static_cast<int32_t>(aModulator.next()) * smoothDepth;
  const int16_t fmSample = aCarrier.phMod(fmSignal);

  // STOP must mute the carrier too. A short gain ramp avoids a hard click,
  // while still leaving no 440 Hz tone or RF-like residue at the jack.
  static uint16_t outputGain = 0;
  const uint16_t targetGain = (isRunning && stepGateOpen) ? 255 : 0;
  if (outputGain < targetGain) {
    const uint16_t difference = targetGain - outputGain;
    outputGain += difference > 2 ? 2 : difference;
  } else if (outputGain > targetGain) {
    outputGain = (outputGain > 2) ? outputGain - 2 : 0;
  }
  if (audioStopRequested && outputGain == 0) audioMuteComplete = true;
  const int8_t output = static_cast<int8_t>((fmSample * outputGain) >> 8);
  return MonoOutput::from8Bit(output);
}

// ---- WebSocket protocol ------------------------------------------------
static void sendStep(uint8_t client, uint8_t index) {
  char message[20];
  snprintf(message, sizeof(message), "STEP:%u:%u:%u", index, steps[index].depth,
           steps[index].enabled ? 1 : 0);
  ws.sendTXT(client, message);
}

static void sendState(uint8_t client) {
  char message[20];
  snprintf(message, sizeof(message), "TEMPO:%u", tempoBpm);
  ws.sendTXT(client, message);
  ws.sendTXT(client, isRunning ? "RUN:1" : "RUN:0");
  char modeMessage[8];
  snprintf(modeMessage, sizeof(modeMessage), "MODE:%c", playbackModeCode());
  ws.sendTXT(client, modeMessage);
  for (uint8_t i = 0; i < STEP_COUNT; ++i) sendStep(client, i);
}

static void broadcastTempo() {
  char message[20];
  snprintf(message, sizeof(message), "TEMPO:%u", tempoBpm);
  ws.broadcastTXT(message);
}

static void setStepDepth(uint8_t index, uint8_t depth) {
  steps[index].depth = depth;
}

static void setStepEnabled(uint8_t index, bool enabled) {
  steps[index].enabled = enabled;
  if (currentStep == static_cast<int8_t>(index)) {
    stepGateOpen = enabled;
    sequencedDepth = enabled ? steps[index].depth : 0;
  }
}

static void handleCommand(uint8_t client, const char* command) {
  if (strncmp(command, "TEMPO:", 6) == 0) {
    tempoBpm = constrain(atoi(command + 6), MIN_BPM, MAX_BPM);
    restartClock();
    return;
  }
  if (strncmp(command, "RUN:", 4) == 0) {
    const bool shouldRun = command[4] == '1';
    if (shouldRun) {
      // I2S/PDM does not even start until the user presses RUN. This keeps
      // GPIO3 quiet at boot instead of relying on a digital "zero" sample.
      if (!audioEngineActive) {
        startMozzi();
        audioEngineActive = true;
      }
      audioStopRequested = false;
      audioMuteComplete = false;
      isRunning = true;
      restartClock();
    } else {
      isRunning = false;
      sequencedDepth = 0;
      stepGateOpen = false;
      audioStopRequested = audioEngineActive;
    }
    return;
  }
  if (strncmp(command, "MODE:", 5) == 0) {
    switch (command[5]) {
      case 'R': playbackMode = PLAY_REVERSE; break;
      case 'X': playbackMode = PLAY_RANDOM;  break;
      default:  playbackMode = PLAY_FORWARD; break;
    }
    restartClock();
    return;
  }
  if (strncmp(command, "SET:", 4) == 0) {
    const char* separator = strchr(command + 4, ':');
    if (separator == nullptr) return;
    const int index = atoi(command + 4);
    if (index < 0 || index >= STEP_COUNT) return;
    setStepDepth(static_cast<uint8_t>(index),
                 constrain(atoi(separator + 1), 0, MAX_DEPTH));
    return;
  }
  if (strncmp(command, "ENABLE:", 7) == 0) {
    const char* separator = strchr(command + 7, ':');
    if (separator == nullptr) return;
    const int index = atoi(command + 7);
    if (index < 0 || index >= STEP_COUNT) return;
    setStepEnabled(static_cast<uint8_t>(index), atoi(separator + 1) != 0);
    return;
  }
  if (strcmp(command, "STATE") == 0) sendState(client);
}

static void onWebSocket(uint8_t client, WStype_t type, uint8_t* payload, size_t length) {
  if (type != WStype_TEXT) return;

  char command[32];
  const size_t commandLength = min(length, sizeof(command) - 1);
  memcpy(command, payload, commandLength);
  command[commandLength] = '\0';
  handleCommand(client, command);
}

// ---- HTTP --------------------------------------------------------------
static void serveRoot() {
  http.sendHeader("Cache-Control", "no-store, max-age=0");
  http.sendHeader("Pragma", "no-cache");
  // Stream the logo within the page rather than asking the phone to make a
  // second image request. That makes the centre mark reliable on the Wemos AP.
  http.setContentLength(CONTENT_LENGTH_UNKNOWN);
  http.send(200, PSTR("text/html; charset=utf-8"), "");
  http.sendContent_P(WEB_PAGE_HEAD);
  http.sendContent_P(LOGOTYPE_SVG);
  http.sendContent_P(WEB_PAGE_TAIL);
}

// ---- Arduino -----------------------------------------------------------
void setup() {
  // GPIO3/RX is reserved for PDM output.
  system_update_cpu_freq(160);

  // Stored pattern is silent until the user explicitly presses RUN.
  const uint8_t bootDepth[STEP_COUNT] = {128, 168, 220, 255, 144, 192, 240, 176};
  for (uint8_t i = 0; i < STEP_COUNT; ++i) {
    steps[i].depth = bootDepth[i];
    steps[i].enabled = true;
  }

  filteredPot = analogRead(A0);
  globalDepth = map(filteredPot, 0, 1023, 0, MAX_DEPTH);
  randomSeed(ESP.getChipId() ^ micros());
  aCarrier.setFreq(CARRIER_HZ);
  aModulator.setFreq(MODULATOR_HZ);

  // Start a known-good, local AP after clearing stale Wi-Fi state.
  WiFi.persistent(false);
  WiFi.mode(WIFI_OFF);
  delay(50);
  WiFi.mode(WIFI_AP);
  const IPAddress apIp(192, 168, 4, 1);
  const IPAddress gateway(192, 168, 4, 1);
  const IPAddress subnet(255, 255, 255, 0);
  WiFi.softAPConfig(apIp, gateway, subnet);
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
  // Lower RF power means substantially less hash in the PDM analog output.
  WiFi.setOutputPower(12.0f);
  WiFi.softAP(AP_SSID, AP_PASS);

  http.on("/", HTTP_GET, serveRoot);
  http.begin();
  ws.begin();
  ws.onEvent(onWebSocket);

  // Hold the PDM data pin at a known DC level while stopped. This avoids the
  // floating pin / ultrasonic PDM burst which previously sounded like static
  // immediately after plugging in the board.
  pinMode(3, OUTPUT);
  digitalWrite(3, LOW);
}

void loop() {
  // Fill I2S/PDM DMA before and after network work.  This is intentionally
  // not a normal HTTP-first Arduino loop: Mozzi is the real-time task.
  if (audioEngineActive) {
    for (uint16_t i = 0; i < 256; ++i) audioHook();
  }

  // Commands only update small state variables. The browser commits a step
  // only at the end of a drag, so network work never becomes modulation data.
  ws.loop();
  http.handleClient();

  if (audioEngineActive) {
    for (uint16_t i = 0; i < 256; ++i) audioHook();
  }

  // Once the in-audio fade has reached zero, turn I2S off entirely and park
  // GPIO3 low.  This is a physical silence rather than a PDM "silent sample".
  if (audioEngineActive && audioStopRequested && audioMuteComplete) {
    stopMozzi();
    audioEngineActive = false;
    audioStopRequested = false;
    pinMode(3, OUTPUT);
    digitalWrite(3, LOW);
  }
}
