#include "FarewellArt.h"
#include <Arduino.h>
#include <SPI.h>
#include <Bluepad32.h>
#include <GxEPD2_BW.h>
#include <Fonts/FreeSerifBold12pt7b.h>
#include <Fonts/FreeSerif9pt7b.h>
#include <LittleFS.h>
#include <SD.h>
#include "Engine.h"
#include "GameStorage.h"
#include "UI.h"
#include "EndlessNative.h"
#include "CodexPlates.h"
#include "RefreshPolicy.h"
#include "HKRefreshPanel.h"
#include "PhysicalController.h"
#include "BatteryMonitor.h"
GxEPD2_BW<HKRefreshPanel, HKRefreshPanel::HEIGHT> display(HKRefreshPanel(45, 46, 47, 48));
using namespace hk;
#include "RuntimeMemory.h"
#include "Recency.h"
#include "AudioRuntime.h"
#ifndef ARDUINO_ARCH_ESP32
// Host tests use the same allocated objects through these aliases.
static Engine &engine = runtime().engine;
static Game &game = runtime().game;
static UI &ui = runtime().ui;
static EndlessWorld &endless = runtime().endless;
static auto &saveBytes = workspace().saveBytes;
static auto &floorBuf = workspace().floorBuf;
static auto &floorBest = workspace().floorBest;
static auto &draftBuf = workspace().draftBuf;
static auto &templateBuf = workspace().templateBuf;
static auto &probeState = workspace().probeState;
static auto &probeGame = workspace().probeGame;
static auto &checkedDraft = workspace().checkedDraft;
#endif
ControllerPtr pad = nullptr;
static PhysicalController physical;
static BatteryMonitor battery;
static AudioRuntime gameAudio;
static uint32_t emittedSounds=0;static AudioPrefs persistedAudio, sentAudio;
static AudioPlace sentPlace=AudioPlace::Silent;
static bool audioStarted=false;
static void routeSound(SoundEvent e){++emittedSounds;gameAudio.post(e);}

bool armed = false, mapView = false, powered = false, fsReady = false, dirty = false, gameLoaded = false;
static AudioPlace currentAudioPlace(){
  if(!gameLoaded)return AudioPlace::Title;
  if(runtime().game.combat())return AudioPlace::Combat;
  if(!runtime().game.alive())return AudioPlace::Silent;
  return runtime().game.g.town?AudioPlace::Town:AudioPlace::Dungeon;
}
static void syncAudio(){
  auto p=runtime().ui.audioPrefs;auto place=currentAudioPlace();
  if(!p.equals(sentAudio)||place!=sentPlace){sentAudio=p;sentPlace=place;gameAudio.update(p,place);}
}
uint32_t seq = 0;
int activeSlot = -1;
unsigned partialCount = 0;
unsigned long lastActivity = 0, lastMs = 0;

const char *headings[] = {"NORTH", "EAST", "SOUTH", "WEST"};
struct DisplaySink {
  void line(int x, int y, int a, int b) { display.drawLine(x, y, a, b, GxEPD_BLACK); }
  void clear(int x, int y, int a, int b) {
    if (a >= x && b >= y)
      display.fillRect(x, y, a - x + 1, b - y + 1, GxEPD_WHITE);
  }
} sink;
void connected(ControllerPtr p) {
  if (!pad) {
    pad = p;
    armed = false;
  }
  Serial.println("Controller connected");
}
void disconnected(ControllerPtr p) {
  if (pad == p) {
    pad = nullptr;
    armed = false;
  }
  Serial.println("Controller disconnected");
}
// ESP32-S3 global SPI (display) uses FSPI. Keep SD on the other controller.
SPIClass sdSPI(HSPI);
bool sdReady = false;
int activeSD = 0; // 0 legacy internal, positive SD slot, negative managed internal slot
char routeBuffer[100];
const char *route(const char *p) {
  if (!activeSD)
    return p;
  if (activeSD > 0)
    snprintf(routeBuffer, sizeof(routeBuffer), "/HollowKeep/Saves/%d%s", activeSD, p);
  else
    snprintf(routeBuffer, sizeof(routeBuffer), "/hk-exp-%d-%s", -activeSD, p + 1);
  return routeBuffer;
}
File expeditionOpen(const char *p, const char *m) {
  const char *path = route(p);
  return activeSD > 0 ? SD.open(path, m) : LittleFS.open(path, m);
}
bool expeditionExists(const char *p) {
  const char *path = route(p);
  return activeSD > 0 ? SD.exists(path) : LittleFS.exists(path);
}
bool expeditionReady() { return activeSD > 0 ? sdReady : fsReady; }
void sdStatus() {
  Serial.printf("SD: mounted=%d; bus=HSPI; CS=10 SCK=39 MISO=13 MOSI=40 power=42\n", sdReady);
  if (sdReady)
    Serial.printf("SD capacity=%llu MiB, filesystem=%llu MiB, used=%llu MiB\n",
                  (unsigned long long)(SD.cardSize() / 1048576ULL),
                  (unsigned long long)(SD.totalBytes() / 1048576ULL),
                  (unsigned long long)(SD.usedBytes() / 1048576ULL));
}
void mountSD() {
  if (activeSD || gameLoaded) {
    Serial.println("SD retry refused during active expedition");
    return;
  }
  if (sdReady)
    SD.end();
  sdReady = false;
  pinMode(10, OUTPUT);
  digitalWrite(10, HIGH);
  pinMode(42, OUTPUT);
  digitalWrite(42, HIGH);
  delay(250);
  sdSPI.begin(39, 13, 40, 10);
  for (int hz : {4000000, 1000000}) {
    Serial.printf("SD mount attempt: HSPI %d Hz\n", hz);
    sdReady = SD.begin(10, sdSPI, hz, "/sd", 5, false);
    if (sdReady) {
      Serial.println("SD mounted");
      break;
    }
    SD.end();
    delay(100);
  }
  if (!sdReady)
    Serial.println("SD unavailable; no format");
  sdStatus();
}
const char *slotPath(int slot) {
  return runtime().engine.depth ? (slot ? "/hk-endless-b.bin" : "/hk-endless-a.bin")
                                : (slot ? "/hk-native-b.bin" : "/hk-native-a.bin");
}
// File APIs receive internal stack buffers, never external-RAM pointers.
static size_t readStaged(File &f, uint8_t *dest, size_t n) {
  uint8_t chunk[512];
  size_t done = 0;
  while (done < n) {
    size_t k = std::min(sizeof(chunk), n - done);
    if (f.read(chunk, k) != k)
      break;
    memcpy(dest + done, chunk, k);
    done += k;
  }
  return done;
}
static size_t writeStaged(File &f, const uint8_t *source, size_t n) {
  uint8_t chunk[512];
  size_t done = 0;
  while (done < n) {
    size_t k = std::min(sizeof(chunk), n - done);
    memcpy(chunk, source + done, k);
    if (f.write(chunk, k) != k)
      break;
    done += k;
  }
  return done;
}
bool readRecord(const char *path, State &s, GameData &g, uint32_t &q, uint32_t *meta = nullptr) {
  File f = expeditionOpen(path, "r");
  if (!f)
    return false;
  size_t size = f.size();
  if (size > MaxRecord + 20 || size < SaveSize + (meta ? 20 : 0)) {
    f.close();
    return false;
  }
  size_t n = readStaged(f, workspace().saveBytes, size);
  f.close();
  if (n != size)
    return false;
  if (meta) {
    const uint8_t *p = workspace().saveBytes + size - 20;
    for (int i = 0; i < 4; i++)
      meta[i] = get32(p);
    if (get32(p) != crc32(workspace().saveBytes, size - 4) || !meta[0] || !meta[1] || meta[1] > meta[2] ||
        meta[3] > meta[2])
      return false;
    n = size - 20;
  }
  bool ok = decodeGame(workspace().saveBytes, n, s, g, q, meta != nullptr);
  if(ok && meta && g.legacyDepthBoundary>meta[2]+1)ok=false;
  if (!ok)
    Serial.printf("Rejected save %s: validation failed\n", path);
  return ok;
}
bool writeRecord(const char *path, uint32_t q, bool procedural) {
  size_t n = encodeGame(runtime().engine, runtime().game, q, workspace().saveBytes);
  if (!n)
    return false;
  if (procedural) {
    uint8_t *p = workspace().saveBytes + n;
    for (uint32_t v : {runtime().endless.seed, runtime().endless.depth, runtime().endless.furthest,
                       runtime().endless.unlocked})
      put32(p, v);
    put32(p, crc32(workspace().saveBytes, n + 16));
    n += 20;
  }
  File f = expeditionOpen(path, "w");
  if (!f)
    return false;
  size_t wrote = writeStaged(f, workspace().saveBytes, n);
  f.flush();
  f.close();
  State &check = workspace().check;
  GameData &cg = workspace().cg;
  uint32_t cq, meta[4];
  return wrote == n && readRecord(path, check, cg, cq, procedural ? meta : nullptr) && cq == q;
}
static void indexArchives(uint32_t seed, uint32_t current, uint32_t last);
bool loadState() {
  if (!expeditionReady())
    return false;
  auto failures = memoryCounters().failures;
  State &a = workspace().a;
  State &b = workspace().b;
  GameData &ga = workspace().ga;
  GameData &gb = workspace().gb;
  uint32_t qa = 0, qb = 0, ma[4], mb[4];
  bool proc = runtime().engine.depth != 0;
  bool va = readRecord(slotPath(0), a, ga, qa, proc ? ma : nullptr),
       vb = readRecord(slotPath(1), b, gb, qb, proc ? mb : nullptr);
  if (memoryCounters().failures != failures) {
    runtime().game.say("Not enough PSRAM to open saves.");
    return false;
  }
  activeSlot = -1;
  bool chooseA = va && (!vb || (int32_t)(qa - qb) > 0);
  if (chooseA || vb) {
    runtime().engine.s = chooseA ? a : b;
    runtime().game.g.adopt(chooseA ? ga : gb);
    seq = chooseA ? qa : qb;
    activeSlot = chooseA ? 0 : 1;
    if (proc) {
      runtime().engine.s.l = 0;
      auto m = chooseA ? ma : mb;
      if (runtime().game.g.needsIndex)
        indexArchives(m[0], m[1], m[2]);
      if(!runtime().game.g.legacyDepthBoundary)runtime().game.g.legacyDepthBoundary=m[2]+1;
      runtime().endless.prepare(m[0], m[1],m[1]>=runtime().game.g.legacyDepthBoundary);
      runtime().endless.furthest = m[2];
      runtime().endless.unlocked = m[3];
      runtime().endless.bind(runtime().game);
      if (runtime().engine.blocked(runtime().engine.s.x, runtime().engine.s.y)) {
        runtime().engine.s.x = runtime().endless.floor.entranceX;
        runtime().engine.s.y = runtime().endless.floor.entranceY;
      }
    }
    if (runtime().game.g.town) {
      runtime().engine.s.l = 0;
      runtime().engine.s.x = proc ? runtime().endless.floor.entranceX : 1;
      runtime().engine.s.y = proc ? runtime().endless.floor.entranceY : 8;
      runtime().engine.s.facing = 1;
    }
    if (runtime().game.g.needsIndex) {
      for (int l = 0; l < (proc ? 1 : Floors); l++)
        for (int y = 0; y < H; y++)
          for (int x = 0; x < W; x++)
            if (runtime().engine.s.opened[l][y][x])
              runtime().game.rememberOpening(proc ? runtime().endless.floor.cells[y][x] : maps[l][y][x]);
      runtime().game.g.needsIndex = false;
    }
    runtime().game.rememberFloor();
    bool rejected = (expeditionExists(slotPath(0)) && !va) || (expeditionExists(slotPath(1)) && !vb);
    runtime().game.say(rejected ? "Expedition restored from verified slot; another slot was invalid."
                                : "Expedition restored.");
    Serial.printf("Loaded slot %d sequence %lu\n", activeSlot, (unsigned long)seq);
  }
  runtime().ui.go(runtime().game.g.town ? Town : Explore);
  runtime().ui.sync();
  return activeSlot >= 0;
}
bool saveState() {
  if (runtime().game.combat()) {
    runtime().game.say("Finish combat before saving.");
    return false;
  }
  if (!expeditionReady()) {
    Serial.println("Save unavailable: LittleFS mount failed. Send D for status or use Save storage menu.");
    runtime().engine.message = "Flash unavailable. Return to Main Menu for Save storage.";
    return false;
  }
  int slot = activeSlot == 0 ? 1 : 0;
  auto &g = runtime().game.g;
  uint64_t oldDomain = g.recencyDomain, oldStamp = g.recency;
  if (initRecency() && g.recencyDomain == recencyClock.domain && g.recency > recencyClock.high)
    recencyClock.high = g.recency;
  if (!reserveRecency(g.recencyDomain, g.recency)) {
    g.recencyDomain = recencyClock.domain ? recencyClock.domain : UINT64_MAX;
    g.recency = 0;
    Serial.println("Recency clock unavailable; save may require manual selection.");
  }
  if (!writeRecord(slotPath(slot), seq + 1, runtime().engine.depth != 0)) {
    g.recencyDomain = oldDomain;
    g.recency = oldStamp;
    runtime().engine.message = "Save verification failed. Previous slot kept.";
    return false;
  }
  seq++;
  activeSlot = slot;
  dirty = false;
  if (!activeSD) {
    if (runtime().engine.depth)
      runtime().ui.endlessSaved = true;
    else
      runtime().ui.mainSaved = true;
  }
  Serial.printf("Save verified: slot %d sequence %lu\n", slot, (unsigned long)seq);
  return true;
}
void floorPath(char *b, int slot, uint32_t d) {
  snprintf(b, 64, "/hk-f-%08lx-%lu-%d.bin", (unsigned long)runtime().endless.seed, (unsigned long)d, slot);
}

bool readFloorFor(const char *path, uint32_t seed, uint32_t depth, uint32_t &q) {
  q = 0;
  File f = expeditionOpen(path, "r");
  if (!f || (f.size() != FloorBytes && f.size() != OldFloorBytes))
    return false;
  size_t bytes = f.size();
  bool old = bytes == OldFloorBytes;
  size_t n = readStaged(f, workspace().floorBuf, bytes);
  f.close();
  if (n != bytes)
    return false;
  const uint8_t *p = workspace().floorBuf;
  if (get32(p) != (old ? 0x32464b48 : 0x33464b48) || get32(p) != seed || get32(p) != depth)
    return false;
  uint32_t sequence = get32(p);
  if (get32(p) != (crc32(workspace().floorBuf, 16) ^ crc32(workspace().floorBuf + 20, n - 20)))
    return false;
  for (int i = 0; i < 3 * H * W + EncounterCount; i++)
    if (*p++ > 1)
      return false;
  for (int i = 0; i < ChestCount; i++)
    if (*p++ > 15)
      return false;
  for (int i = 0; i < 2 * FeatureCount; i++)
    if (*p++ > 1)
      return false;
  auto *vendor = workspace().floorBuf + n - 4 * FeatureCount * (old ? 1 : 2);
  for (int i = 0; i < 4 * FeatureCount; i++) {
    uint16_t v = *p++;
    if (!old)
      v |= uint16_t(*p++) << 8;
    if (v > (old ? 123 : ItemCount) && v != 255)
      return false;
  }
  // Normalize old vendor entries in place only after verifying the old CRC.
  if (old)
    for (int i = 4 * FeatureCount - 1; i >= 0; i--) {
      vendor[i * 2] = vendor[i];
      vendor[i * 2 + 1] = 0;
    }
  q = sequence;
  return true;
}
bool readFloor(const char *path, uint32_t &q) {
  return readFloorFor(path, runtime().endless.seed, runtime().endless.depth, q);
}
// Legacy progression visits each depth on the way down. Current depth is in the party record.
static constexpr uint32_t ArchiveDepthLimit = 4096;
static void archivePath(char *out, uint32_t seed, uint32_t depth, int slot) {
  snprintf(out, 64, "/hk-f-%08lx-%lu-%d.bin", (unsigned long)seed, (unsigned long)depth, slot);
}
// Rebuild only on upgrade. Use the existing generator before binding the live floor.
static void indexArchives(uint32_t seed, uint32_t current, uint32_t last) {
  auto &world = runtime().endless;
  auto &gm = runtime().game;
  for (uint32_t d = 1; d <= last && d <= ArchiveDepthLimit; d++) {
    if (d == current)
      continue;
    char path[64];
    bool found = false;
    uint32_t best = 0;
    for (int slot = 0; slot < 2; slot++) {
      archivePath(path, seed, d, slot);
      uint32_t q = 0;
      if (readFloorFor(path, seed, d, q) && (!found || int32_t(q - best) > 0)) {
        found = true;
        best = q;
        memcpy(workspace().floorBest, workspace().floorBuf, FloorBytes);
      }
    }
    if (!found)
      continue;
    world.prepare(seed, d);
    auto opened = workspace().floorBest + 20;
    auto known = opened + 3 * H * W + EncounterCount + ChestCount + FeatureCount;
    for (int i = 0; i < world.fn; i++)
      if (known[i])
        gm.discover(world.fixtures[i].kind, world.fixtures[i].text);
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++)
        if (opened[y * W + x])
          gm.rememberOpening(world.floor.cells[y][x]);
  }
}
static bool archiveValid(uint32_t seed, uint32_t depth, bool required) {
  char path[64];
  uint32_t q;
  bool exists = false, valid = false;
  for (int i = 0; i < 2; i++) {
    archivePath(path, seed, depth, i);
    exists |= expeditionExists(path);
    valid |= readFloorFor(path, seed, depth, q);
  }
  return valid || (!exists && !required);
}
static bool archivesValid(const uint32_t *m) {
  if (!m[1] || m[1] > m[2] || m[2] > ArchiveDepthLimit)
    return false;
  for (uint32_t d = 1; d <= m[2]; d++)
    if (!archiveValid(m[0], d, d != m[1]))
      return false;
  return true;
}
bool snapshotFloor() {
  char a[64], b[64];
  floorPath(a, 0, runtime().endless.depth);
  floorPath(b, 1, runtime().endless.depth);
  uint32_t qa = 0, qb = 0;
  bool va = readFloor(a, qa), vb = readFloor(b, qb);
  bool useA = !va || (vb && (int32_t)(qb - qa) > 0);
  uint32_t q = std::max(qa, qb) + 1;
  uint8_t *p = workspace().floorBuf;
  put32(p, 0x33464b48);
  put32(p, runtime().endless.seed);
  put32(p, runtime().endless.depth);
  put32(p, q);
  put32(p, 0);
  for (auto bitmap : {&runtime().engine.s.opened[0][0][0], &runtime().engine.s.discovered[0][0][0],
                      &runtime().engine.s.seen[0][0][0]}) {
    memcpy(p, bitmap, H * W);
    p += H * W;
  }
  for (auto v : runtime().game.g.defeated)
    *p++ = v;
  for (auto v : runtime().game.g.chest)
    *p++ = v;
  for (auto v : runtime().game.g.used)
    *p++ = v;
  for (auto v : runtime().game.g.lore)
    *p++ = v;
  for (auto &a : runtime().game.g.vendor)
    for (auto v : a) {
      *p++ = v;
      *p++ = v >> 8;
    }
  p = workspace().floorBuf + 16;
  put32(p, crc32(workspace().floorBuf, 16) ^ crc32(workspace().floorBuf + 20, FloorPayload));
  const char *path = useA ? a : b;
  File f = expeditionOpen(path, "w");
  if (!f)
    return false;
  size_t n = writeStaged(f, workspace().floorBuf, FloorBytes);
  f.flush();
  f.close();
  uint32_t check;
  return n == FloorBytes && readFloor(path, check) && check == q;
}
void restoreFloor() {
  char a[64], b[64];
  floorPath(a, 0, runtime().endless.depth);
  floorPath(b, 1, runtime().endless.depth);
  uint32_t qa = 0, qb = 0;
  bool va = readFloor(a, qa);
  if (va)
    memcpy(workspace().floorBest, workspace().floorBuf, FloorBytes);
  bool vb = readFloor(b, qb);
  if (!va && !vb)
    return;
  const uint8_t *p =
      (va && (!vb || (int32_t)(qa - qb) > 0) ? workspace().floorBest : workspace().floorBuf) + 20;
  for (auto bitmap : {&runtime().engine.s.opened[0][0][0], &runtime().engine.s.discovered[0][0][0],
                      &runtime().engine.s.seen[0][0][0]}) {
    memcpy(bitmap, p, H * W);
    p += H * W;
  }
  for (auto &v : runtime().game.g.defeated)
    v = *p++;
  for (auto &v : runtime().game.g.chest)
    v = *p++;
  for (auto &v : runtime().game.g.used)
    v = *p++;
  for (auto &v : runtime().game.g.lore)
    v = *p++;
  runtime().game.rememberFloor();
  for (auto &a : runtime().game.g.vendor)
    for (auto &v : a) {
      v = *p++;
      v |= uint16_t(*p++) << 8;
    }
}
void modeMarker() {
  if (activeSD)
    return;
  File f = LittleFS.open("/hk-mode", "w");
  if (f) {
    uint8_t m = runtime().engine.depth ? 1 : 0;
    f.write(&m, 1);
    f.close();
  }
}
void resetRuntime() {
  runtime().ui.resetSession();
  runtime().endless.unbind(runtime().game);
  runtime().engine.s.~State();
  new (&runtime().engine.s) State();
  memset(runtime().engine.removed, 0, sizeof(runtime().engine.removed));
  runtime().game.reset();
  seq = 0;
  activeSlot = -1;
  mapView = false;
  dirty = false;
  gameLoaded = false;
}

void scanSaves() {
  int previous = activeSD;
  activeSD = 0;
  uint32_t q, m[4];
  runtime().ui.mainSaved =
      fsReady && (readRecord("/hk-native-a.bin", workspace().probeState, workspace().probeGame, q) ||
                  readRecord("/hk-native-b.bin", workspace().probeState, workspace().probeGame, q));
  runtime().ui.endlessSaved =
      fsReady && (readRecord("/hk-endless-a.bin", workspace().probeState, workspace().probeGame, q, m) ||
                  readRecord("/hk-endless-b.bin", workspace().probeState, workspace().probeGame, q, m));
  activeSD = previous;
  Serial.printf("Valid saves: main=%d endless=%d\n", runtime().ui.mainSaved, runtime().ui.endlessSaved);
}

void expeditionAction(int req) {
  if (gameLoaded && activeSD) {
    runtime().game.say("Return to title and save before switching expeditions.");
    return;
  }
  activeSD = 0;
  if (!fsReady) {
    runtime().game.say("Internal storage unavailable. Retry mount before playing.");
    return;
  }
  if (req == 1) {
    scanSaves();
    if (!runtime().ui.mainSaved &&
        (LittleFS.exists("/hk-native-a.bin") || LittleFS.exists("/hk-native-b.bin"))) {
      runtime().game.say("Campaign files invalid; preserved. Restore backup before playing.");
      return;
    }
  }
  uint32_t qa = 0, qb = 0, ma[4] = {}, mb[4] = {};
  bool va = fsReady &&
            readRecord("/hk-endless-a.bin", workspace().probeState, workspace().probeGame, qa, ma),
       vb = fsReady &&
            readRecord("/hk-endless-b.bin", workspace().probeState, workspace().probeGame, qb, mb);
  bool exists = va || vb;
  bool bestA = va && (!vb || (int32_t)(qa - qb) > 0);
  uint32_t oldSeed = exists ? (bestA ? ma[0] : mb[0]) : 0;
  if (req == 2 && !exists) {
    runtime().game.say("No endless expedition. Create one first.");
    return;
  }
  if ((req == 3 || req == 4 || req == 5) && !exists &&
      (LittleFS.exists("/hk-endless-a.bin") || LittleFS.exists("/hk-endless-b.bin"))) {
    runtime().game.say("Endless files invalid; preserved. Restore backup first.");
    return;
  }
  if ((req == 3 || req == 4) && exists) {
    runtime().game.say("An endless expedition already exists. Resume it instead.");
    return;
  }
  if (gameLoaded && dirty && runtime().ui.view != Title && runtime().ui.view != Expeditions && !saveState())
    return;
  resetRuntime();
  if (req == 4 || req == 5) {
    bool loaded = loadState();
    if (!loaded || !runtime().game.g.won || !runtime().game.g.town) {
      const char *why = !loaded ? "No valid campaign save to import."
                        : !runtime().game.g.won
                            ? "Campaign victory is not in the latest valid save."
                            : "Return your victorious party to Greyhaven and save first.";
      resetRuntime();
      runtime().ui.go(Expeditions);
      runtime().game.say("%s", why);
      return;
    }
    seq = req == 5 && exists ? (bestA ? qa : qb) : 0;
    activeSlot = req == 5 && exists ? (bestA ? 0 : 1) : -1;
  }
  if (req == 1) {
    if (!loadState()) {
      if (expeditionExists(slotPath(0)) || expeditionExists(slotPath(1))) {
        runtime().ui.go(Title);
        runtime().game.say("Save could not be loaded. Files kept.");
        return;
      }
      runtime().ui.go(Town);
      runtime().game.say("Welcome to Greyhaven.");
    }
  } else if (req == 2) {
    runtime().engine.depth = 1;
    if (!loadState()) {
      resetRuntime();
      runtime().ui.go(Expeditions);
      runtime().game.say("No valid endless save.");
      return;
    }
  } else {
    uint32_t seed = runtime().ui.worldSeed ? runtime().ui.worldSeed : runtime().game.roll(99999999);
    if (seed == oldSeed)
      seed = seed == 99999999 ? 1 : seed + 1;
    char archive[64];
    for (;;) {
      snprintf(archive, sizeof(archive), "/hk-f-%08lx-1-0.bin", (unsigned long)seed);
      if (!LittleFS.exists(archive)) {
        snprintf(archive, sizeof(archive), "/hk-f-%08lx-1-1.bin", (unsigned long)seed);
        if (!LittleFS.exists(archive))
          break;
      }
      seed = seed == 99999999 ? 1 : seed + 1;
    }
    if (!runtime().game.importGear()) {
      resetRuntime();
      runtime().ui.go(Expeditions);
      runtime().game.say("No room to recover plate items.");
      return;
    }
    runtime().endless.furthest = runtime().endless.unlocked = 1;
    runtime().game.g.legacyDepthBoundary=1;
    runtime().endless.prepare(seed, 1,true);
    runtime().endless.freshFloor(runtime().game);
    runtime().game.g.town = 1;
    runtime().game.g.won = 0;
    runtime().game.say("The Endless Descent awaits.");
    runtime().ui.go(Town);
  }
  gameLoaded = true;
  if (req >= 3) {
    dirty = true;
    if (!saveState()) {
      resetRuntime();
      scanSaves();
      runtime().ui.go(Expeditions);
      runtime().game.say("Endless creation failed to save. Existing expedition kept.");
      return;
    }
  }
  Serial.printf("Expedition opened: mode=%lu town=%lu slot=%d\n", (unsigned long)runtime().engine.depth,
                (unsigned long)runtime().game.g.town, activeSlot);
}
static void refreshResume(bool full = false);
void returnTitle() {
  if (gameLoaded && !saveState())
    return;
  activeSD = 0;
  gameLoaded = false;
  dirty = false;
  mapView = false;
  runtime().ui.browseMode = -1;
  refreshResume();
  runtime().ui.go(Title);
  runtime().game.say(fsReady || sdReady ? "Choose an expedition." : "Storage unavailable; check System.");
}

static void encodeDraft() {
  runtime().ui.rememberDraft();
  uint8_t *p = workspace().draftBuf;
  put32(p, 0x32444b48);
  put32(p, runtime().ui.draftCount);
  put32(p, runtime().ui.draftFloor);
  put32(p, 0);
  for (int i = 0; i < UI::DraftLimit; i++) {
    auto &d = runtime().ui.draftFloors[i];
    put32(p, d.seed);
    put32(p, d.depth);
    *p++ = d.entranceX;
    *p++ = d.entranceY;
    *p++ = d.exitX;
    *p++ = d.exitY;
    for (int y = 0; y < H; y++) {
      memcpy(p, d.cells[y], W);
      p += W;
    }
  }
  put32(p, crc32(workspace().draftBuf, DraftBytes - 4));
}

static bool decodeDraft(uint32_t &count, uint32_t &active) {
  const uint8_t *crc = workspace().draftBuf + DraftBytes - 4;
  if (get32(crc) != crc32(workspace().draftBuf, DraftBytes - 4))
    return false;
  const uint8_t *p = workspace().draftBuf;
  if (get32(p) != 0x32444b48)
    return false;
  count = get32(p);
  active = get32(p);
  get32(p);
  if (!count || count > UI::DraftLimit || active >= count)
    return false;
  for (int i = 0; i < UI::DraftLimit; i++) {
    auto &d = workspace().checkedDraft[i];
    d.seed = get32(p);
    d.depth = get32(p);
    d.entranceX = *p++;
    d.entranceY = *p++;
    d.exitX = *p++;
    d.exitY = *p++;
    if (!d.interior(d.entranceX, d.entranceY) || !d.interior(d.exitX, d.exitY))
      return false;
    for (int y = 0; y < H; y++) {
      for (int x = 0; x < W; x++) {
        char c = *p++;
        if (!c || !strchr(".#+?rVSMACEO", c) || (!d.interior(x, y) && c != '#'))
          return false;
        d.cells[y][x] = c;
      }
      d.cells[y][W] = 0;
    }
  }
  for (uint32_t i = 0; i < count; i++)
    if (!workspace().checkedDraft[i].validate())
      return false;
  return true;
}
static void applyDraft(uint32_t count, uint32_t active) {
  for (int i = 0; i < UI::DraftLimit; i++)
    runtime().ui.draftFloors[i] = workspace().checkedDraft[i];
  runtime().ui.draftCount = count;
  runtime().ui.draftFloor = active;
  runtime().game.g.draft = runtime().ui.draftFloors[active];
  memset(runtime().ui.draftOpened, 0, sizeof(runtime().ui.draftOpened));
}
static bool readDraftFile(const char *path, bool card) {
  if (card ? !sdReady : !fsReady)
    return false;
  File f = card ? SD.open(path, "r") : LittleFS.open(path, "r");
  if (!f || f.size() != DraftBytes)
    return false;
  bool ok = readStaged(f, workspace().draftBuf, DraftBytes) == DraftBytes;
  f.close();
  return ok;
}
static bool ensureSDDirs();
bool writeDraft(const char *path = "/HollowKeep/Adventures/Working.hkdraft", bool card = true) {
  if (!card || !ensureSDDirs()) {
    runtime().game.say("SD unavailable. Draft not saved.");
    return false;
  }
  encodeDraft();
  File f = card ? SD.open(path, "w") : LittleFS.open(path, "w");
  if (!f)
    return false;
  size_t n = writeStaged(f, workspace().draftBuf, DraftBytes);
  f.flush();
  f.close();
  if (n != DraftBytes)
    return false;
  File verify = card ? SD.open(path, "r") : LittleFS.open(path, "r");
  if (!verify || verify.size() != DraftBytes)
    return false;
  uint8_t chunk[128];
  for (size_t offset = 0; offset < DraftBytes;) {
    size_t k = std::min(sizeof(chunk), DraftBytes - offset);
    if (verify.read(chunk, k) != k || memcmp(chunk, workspace().draftBuf + offset, k))
      return false;
    offset += k;
  }
  verify.close();
  return true;
}
bool loadDraft(const char *path = "/HollowKeep/Adventures/Working.hkdraft", bool card = true) {
  uint32_t count, active;
  if (!readDraftFile(path, card) || !decodeDraft(count, active))
    return false;
  applyDraft(count, active);
  return true;
}
#include "CardStorage.h"
#include "SaveManager.h"
#include "TemplateManager.h"
bool gameFile(const char *path) {
  if (*path == '/')
    path++;
  return !strncmp(path, "hk-native-", 10) || !strncmp(path, "hk-endless-", 11) ||
         !strncmp(path, "hk-f-", 5) || !strcmp(path, "hk-mode") || !strcmp(path, "hk-workshop.bin") ||
         !strcmp(path, "id-c") || !strcmp(path, "id-e") || !strncmp(path, "name-c-", 7) ||
         !strncmp(path, "name-e-", 7);
}
bool resetSaves() {
  if (!fsReady) {
    runtime().game.say("Mount or initialize flash first.");
    return false;
  }
  bool ok = true;
  while (true) {
    File root = LittleFS.open("/", "r");
    if (!root) {
      ok = false;
      break;
    }
    char path[96] = {};
    File f = root.openNextFile();
    while (f) {
      const char *name = f.name();
      if (name && gameFile(name)) {
        snprintf(path, sizeof(path), "%s%s", *name == '/' ? "" : "/", name);
        f.close();
        break;
      }
      f.close();
      f = root.openNextFile();
    }
    root.close();
    if (!path[0])
      break;
    if (!LittleFS.remove(path)) {
      ok = false;
      break;
    }
  }
  if (!ok) {
    runtime().game.say("Reset incomplete. Retry storage reset.");
    return false;
  }
  resetRuntime();
  runtime().ui.resetDraftBook();
  runtime().ui.worldSeed = 0;
  scanSaves();
  refreshResume();
  runtime().ui.go(Title);
  runtime().game.say("All Hollow Keep saves erased. Start a new expedition.");
  return true;
}
void travelAction(int req) {
  if (!runtime().engine.depth)
    return;
  if (req == 2) {
    if (!runtime().endless.canLift(runtime().game)) {
      runtime().game.say("Defeat the depth sentinel first.");
      return;
    }
    if (runtime().endless.depth >
        (runtime().endless.unlocked == 1 ? 10 : runtime().endless.unlocked + 10)) {
      runtime().game.say("Activate the preceding elevator station first.");
      return;
    }
    runtime().endless.unlocked = std::max(runtime().endless.unlocked, runtime().endless.depth);
    runtime().ui.liftUnlocked = runtime().endless.unlocked;
    runtime().ui.go(Lift);
    runtime().game.say("Choose an unlocked station.");
    return;
  }
  uint32_t d = req == 3   ? runtime().ui.liftTarget
               : req == 4 ? 1
               : req == 1 ? runtime().endless.depth + 1
                          : runtime().endless.depth - 1;
  if (!d || d == runtime().endless.depth && req != 4) {
    runtime().ui.go(Explore);
    return;
  }
  if (req == 3 && (d > runtime().endless.unlocked || d != 1 && d % 10))
    return;
  if (d > ArchiveDepthLimit ||
      !archiveValid(runtime().endless.seed, d,
                    d <= runtime().endless.furthest && d != runtime().endless.depth)) {
    runtime().game.say("Destination archive missing or corrupt. Travel cancelled.");
    return;
  }
  if (!expeditionReady() || !snapshotFloor()) {
    runtime().game.say("Cannot archive this depth. Resolve storage before travel.");
    return;
  }
  sound(req==3||req==4?SoundEvent::Lift:SoundEvent::Stairs);
  runtime().endless.furthest = std::max(runtime().endless.furthest, d);
  runtime().endless.prepare(runtime().endless.seed, d,d>=runtime().game.g.legacyDepthBoundary && runtime().game.g.legacyDepthBoundary!=0);
  runtime().endless.freshFloor(runtime().game, req == -1);
  restoreFloor();
  runtime().engine.observe();
  if (req == 4) {
    runtime().game.surface();
    runtime().ui.go(Town);
  } else {
    runtime().ui.go(Explore);
    runtime().game.say("You reach depth %lu.", (unsigned long)d);
  }
  runtime().ui.sync();
  dirty = true;
  saveState();
}
void storageStatus() {
  if (fsReady) {
    runtime().game.say("Internal flash: %lu/%lu KiB free.",
                       (unsigned long)((LittleFS.totalBytes() - LittleFS.usedBytes()) / 1024),
                       (unsigned long)(LittleFS.totalBytes() / 1024));
    Serial.printf("LittleFS total %lu, used %lu bytes.\n", (unsigned long)LittleFS.totalBytes(),
                  (unsigned long)LittleFS.usedBytes());
    if (LittleFS.totalBytes() != 0x80000)
      Serial.println("Check partition: expected 524288 LittleFS bytes.");
  } else {
    runtime().game.say(
        "Flash not mounted. Retry; if new flash, initialize. Check 512 KiB filesystem partition.");
    Serial.println("LittleFS unavailable. Check bundled partitions.csv and 8 MB flash size. Retry mount "
                   "first; initialize only if no saves needed.");
  }
}
void storageAction(int req) {
  if (req >= 100) {
    templateAction(req);
    return;
  }
  if (req >= 50) {
    managerAction(req);
    return;
  }
  if (req >= 10) {
    cardAction(req);
    return;
  }
  if (req == 4) {
    runtime().game.say("Global reset disabled. Saves kept.");
    return;
  }
  if (req == 1) {
    storageStatus();
    return;
  }
  if (fsReady) {
    storageStatus();
    return;
  }
  if (req == 2)
    fsReady = LittleFS.begin(false);
  else if (req == 3) {
    fsReady = LittleFS.begin(true);
    runtime().game.say(fsReady ? "Internal flash initialized." : "Flash initialization failed.");
  }
  scanSaves();
  storageStatus();
}
void textAt(int x, int y, const char *s) {
  display.setFont(nullptr);
  display.setCursor(x, y);
  display.print(s);
}
void wrapped(const char *s, int x, int y, int cols, int lines) {
  char buf[70];
  while (*s && lines--) {
    int n = 0, last = -1;
    while (s[n] && n < cols) {
      if (s[n] == ' ')
        last = n;
      n++;
    }
    if (s[n] && last > 0)
      n = last;
    memcpy(buf, s, n);
    buf[n] = 0;
    textAt(x, y, buf);
    s += n;
    while (*s == ' ')
      s++;
    y += 12;
  }
}
void drawMap(int ax, int ay, int aw, int ah) {
  auto &e = runtime().engine;
  int minx = e.s.x, maxx = e.s.x, miny = e.s.y, maxy = e.s.y;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++)
      if (e.s.seen[e.s.l][y][x]) {
        minx = std::min(minx, x);
        maxx = std::max(maxx, x);
        miny = std::min(miny, y);
        maxy = std::max(maxy, y);
      }
  double cell = std::min(double(aw) / (maxx - minx + 1), double(ah) / (maxy - miny + 1));
  cell = std::min(cell, 18.0);
  double ox = ax + (aw - cell * (maxx - minx + 1)) / 2 - minx * cell,
         oy = ay + (ah - cell * (maxy - miny + 1)) / 2 - miny * cell;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++)
      if (e.s.seen[e.s.l][y][x]) {
        double a = ox + x * cell, b = oy + y * cell;
        for (int d = 0; d < 4; d++) {
          int nx = x + dx[d], ny = y + dy[d];
          if (valid({e.s.l, nx, ny}) && e.s.seen[e.s.l][ny][nx] && !e.wall(nx, ny) && !e.wall(x, y))
            continue;
          double x1 = a, y1 = b, x2 = a + cell, y2 = b;
          if (d == 1) {
            x1 = x2 = a + cell;
            y2 = b + cell;
          } else if (d == 2) {
            y1 = y2 = b + cell;
          } else if (d == 3) {
            x2 = a;
            y2 = b + cell;
          }
          clipped(sink, x1, y1, x2, y2, ax, ax + aw, ay, ay + ah);
        }
        if (x != e.s.x || y != e.s.y)
          for (auto &f : e.fixtures())
            if (eq(f.at, {e.s.l, x, y}) && strcmp(f.kind, "Switch") &&
                !(e.removed[e.s.l][y][x] && (!strcmp(f.kind, "Chest") || !strcmp(f.kind, "Sarcophagus")))) {
              art(sink, e.featureArt(f), a + cell * .12, b + cell * .12, cell * .76, cell * .76, ax,
                  ax + aw, ay, ay + ah, true);
              break;
            }
      }
  // Solid disk with white directional arrow, drawn last. Minimum size keeps minimap readable.
  int cx = int(ox + (e.s.x + .5) * cell + .5), cy = int(oy + (e.s.y + .5) * cell + .5),
      r = std::max(2, int(cell * .43));
  int d = e.s.facing;
  for (int yy = -r; yy <= r; yy++)
    for (int xx = -r; xx <= r; xx++)
      if (xx * xx + yy * yy <= r * r) {
        int px = cx + xx, py = cy + yy;
        if (px >= ax && px < ax + aw && py >= ay && py < ay + ah)
          display.fillRect(px, py, 1, 1, GxEPD_BLACK);
      }
  int ar=std::max(1,r*2/3);
  for (int f = -ar; f <= ar; f++)
    for (int side = -ar; side <= ar; side++) {
      bool arrow = (f >= 0 && abs(side) <= ar - f) || (f < 0 && abs(side) <= ar / 3);
      if (!arrow)
        continue;
      int px = cx + dx[d] * f + dy[d] * side, py = cy + dy[d] * f - dx[d] * side;
      if (px >= ax && px < ax + aw && py >= ay && py < ay + ah)
        display.fillRect(px, py, 1, 1, GxEPD_WHITE);
    }
}
const char *screenTitle() {
  switch (runtime().ui.view) {
  case Casters:
    return "Choose caster";
  case PotionMode:
    return "Potion";
  case CoatWeapon: return "Choose weapon";
  case CoatConfirm: return "Confirm coating";
  case FountainConfirm: return "No empty flask";
  case Ritual:
    return "Altar";
  case RitualWeapon:
    return runtime().ui.lifting ? "Choose bound gear" : "Choose weapon";
  case RitualBlessing:
    return "Choose blessing";
  case RitualName:
    return "Inscription";
  case RitualConfirm:
    return "Confirm ritual";
  case Offering:
    return "Offer a valuable";
  case WeaponInfo:
    return "Weapon history";
  case PortraitPick:
    return "Choose portrait";
  case InnVisit:
    return "The Weary Lantern";
  case LodgingsVisit:
    return "Lodgings";
  case GateVisit:
    return "Town Gate";
  case MemoryStatus:
    return "System Status";
  case Guild:
    return "Adventurers' Guild";
  case GuildMember:
    return "Adventurer details";
  case GuildSwap:
    return "Choose party slot";
  case GuildDismiss:
    return "Dismiss adventurer?";
  case PlateMenu:
    return "Pressure plate";
  case PlateItems:
    return "Choose weight";
  case Vending:
    return "Vending machine";
  case SellConfirm: return "Confirm sale";
  case ShutdownConfirm: return "Shutdown";
  case Spinning: return "Slot machine";
  case Slots:
    return "Slot machine";
  case CompanyMenu:
    return "Party";
  case Title:
    return "The Hollow Keep";
  case ShopMenu:
    return "Osric's Provisioner";
  case TempleMenu:
    return "Temple of Greyhaven";
  case ResetConfirm:
    return "Erase game saves?";
  case Town:
    return runtime().engine.depth ? "Greyhaven" : "Greyhaven";
  case Expeditions:
    return "Expeditions";
  case ImportConfirm:
    return "Replace Endless?";
  case Lift:
    return "Elevator";
  case IdentifyShop:
    return "Identify item";
  case SeedEdit:
    return "World seed";
  case Ledger:
    return "Party ledger";
  case MemberMenu:
    return runtime().game.g.party[runtime().ui.focus].name;
  case AudioOptions:
    return "Audio Settings";
  case StorageMenu:
    return "System";
  case CardMenu:
    return "SD expeditions";
  case SaveManager:
    return runtime().ui.browseMode == 2   ? "Import victorious party"
           : runtime().ui.browseMode == 0 ? "Choose campaign"
           : runtime().ui.browseMode == 1 ? "Choose Endless"
                                          : "Save Manager";
  case NewSaveMode:
    return "New expedition";
  case NewSaveMedium:
    return "Choose storage";
  case SaveDetail:
    return "Expedition details";
  case SaveName:
    return runtime().ui.templateNameMode == 1   ? "Dungeon title"
           : runtime().ui.templateNameMode == 2 ? "Dungeon author"
                                                : "Name expedition";
  case SaveConfirm:
    return "Confirm storage action";
  case DraftArchive:
    return "Dungeon Save Manager";
  case DraftMedium:
    return "Archive destination";
  case DraftDetail:
    return "Dungeon archive";
  case DraftDelete:
    return "Delete archive?";
  case StorageConfirm:
    return "Initialize flash?";
  case Journal:
    return "Expedition journal";
  case Jewelry:
    return "Jewelry";
  case Formation:
    return "Swap formation";
  case Workshop:
    return "Dungeon workshop";
  case DraftEdit:
    return "Edit floor";
  case DraftBrush:
    return "Choose tile brush";
  case DraftPlay:
    return "Test walk";
  case SpellItems:
    return "Choose item";
  case Lore:
    return runtime().ui.which == 5 ? "Dungeon Features" : "Lore";
  case CodexCategory:
    return "Codex";
  case Combat:
    return "Encounter";
  case Interact:
    return "Interact";
  case Chest:
    return "Container";
  case Inventory:
    return runtime().ui.unknownOnly ? "Unknown items" : "Inventory";
  case Buy:
    return "Merchant / buy";
  case Sell:
    return "Merchant / pawn";
  case Party:
    return "Party";
  case Temple:
    return "Temple";
  case Codex:
    return "Codex";
  case CodexDetail:
    return "Codex / entry";
  case Spells:
    return "Grimoire";
  case Targets:
    return "Choose target";
  case CreateRole:
    return "Recruit / class";
  case CreateName:
    return runtime().ui.editingWeapon ? "Name your weapon" : "Name your companion";
  case Dead:
    return "The party has fallen";
  default:
    return "The Hollow Keep";
  }
}
void hpBar(int x, int y, int w, int h, int hp, int maxhp) {
  if (w < 3 || h < 3)
    return;
  display.drawRect(x, y, w, h, GxEPD_BLACK);
  int fill = maxhp > 0 ? int(int64_t(w - 2) * std::max(0, std::min(hp, maxhp)) / maxhp) : 0;
  if (fill)
    display.fillRect(x + 1, y + 1, fill, h - 2, GxEPD_BLACK);
}
void party(int x, int y) {
  auto &gm = runtime().game;
  for (int i = 0; i < 4; i++, y += 38) {
    auto &p = gm.g.party[i];
    const char *codes[18];
    int n = 0;
    auto add = [&](bool on, const char *code) {
      if (on)
        codes[n++] = code;
    };
    if (!p.hp)
      add(true, "DEAD");
    else {
      add(p.paralyzed, "PAR");
      add(p.curse, "CUR");
      add(p.ward, "WAR");
      add(p.poison, "POI");
      add(p.blind, "BLD");
      add(p.burning, "BRN");
      add(p.bless, "BLS");
      add(p.haste, "HST");
      add(p.veil, "VEL");
      add(p.mirror, "MIR");
      add(p.shield, "SHD");
      add(p.prayer, "PRY");
      add(p.protection, "PRO");
      add(p.ice, "ICE");
      add(p.acid, "ACD");
      add(p.water, "WTR");
      add(p.healing, "REG");
      add(gm.parry[i], "DEF");
    }
    char b[64];
    bool active = i == gm.actor && gm.combat();
    if (active)
      display.fillRect(x - 1, y - 1, 148, 10, GxEPD_BLACK);
    display.setTextColor(active ? GxEPD_WHITE : GxEPD_BLACK);
    if (n > 12)
      snprintf(b, sizeof(b), "%.8s HP%lu MP%lu", p.name, (unsigned long)p.hp, (unsigned long)p.mp);
    else
      snprintf(b, sizeof(b), "%s", p.name);
    textAt(x + 1, y, b);
    display.setTextColor(GxEPD_BLACK);
    int top = y + 10;
    if (n <= 12) {
      snprintf(b, sizeof(b), "%lu/%lu HP  %lu MP", (unsigned long)p.hp, (unsigned long)p.maxhp,
               (unsigned long)p.mp);
      textAt(x, top, b);
      top += 9;
    }
    for (int j = 0; j < n; j += 6) {
      b[0] = 0;
      for (int k = j; k < std::min(n, j + 6); k++) {
        if (k > j)
          strcat(b, " ");
        strcat(b, codes[k]);
      }
      textAt(x, top, b);
      top += 9;
    }
    if (n <= 6)
      hpBar(x, y + 29, 146, 5, p.hp, p.maxhp);
  }
}
void menuItem(int x, int y, int w, int h, const hk::MenuRow &row, bool selected) {
  bool invert = selected && (row.enabled || runtime().ui.view == Sell || runtime().ui.view == PlateItems);
  if (invert)
    display.fillRect(x, y, w, h, GxEPD_BLACK);
  display.setTextColor(invert ? GxEPD_WHITE : GxEPD_BLACK);
  char b[70];
  snprintf(b, sizeof(b), "%s%s", row.label, row.enabled ? "" : " -");
  int limit = (w - 8) / 6;
  if (limit < 0)
    limit = 0;
  if (limit < int(sizeof(b)))
    b[limit] = 0;
  textAt(x + 4, y + (h - 8) / 2, b);
  if (runtime().ui.view == Spells && !row.enabled) {
    for (int j = 0; j < 8; j += 2)
      for (int i = j % 4; i < w - 8; i += 4)
        display.drawLine(x + 4 + i, y + (h - 8) / 2 + j, x + 4 + i, y + (h - 8) / 2 + j, GxEPD_WHITE);
    if (selected)
      display.drawRect(x, y, w, h, GxEPD_BLACK);
  }
  display.setTextColor(GxEPD_BLACK);
}
void serialMemory() {
  auto r = memoryReport();
  Serial.printf("Memory: internal heap total=%lu free=%lu min=%lu largest=%lu bytes\n",
                (unsigned long)r.internalTotal, (unsigned long)r.internalFree,
                (unsigned long)r.internalMinimum, (unsigned long)r.internalLargest);
  Serial.printf(
      "PSRAM heap total=%lu free=%lu largest=%lu; game allocations=%lu bytes in %u blocks; failures=%u\n",
      (unsigned long)r.psramTotal, (unsigned long)r.psramFree, (unsigned long)r.psramLargest,
      (unsigned long)r.gameBytes, r.blocks, r.failures);
  Serial.printf("Application flash used=%lu capacity=%lu bytes\n", (unsigned long)r.appUsed,
                (unsigned long)r.appCapacity);
  gameAudio.report();
}
void memoryBar(int y, const char *name, size_t used, size_t total) {
  char b[66];
  snprintf(b, sizeof(b), "%s: %lu / %lu KiB used", name, (unsigned long)(used / 1024),
           (unsigned long)(total / 1024));
  textAt(9, y, b);
  display.drawRect(9, y + 12, 382, 12, GxEPD_BLACK);
  if (total) {
    int w = int((uint64_t)std::min(used, total) * 380 / total);
    if (w)
      display.fillRect(10, y + 13, w, 10, GxEPD_BLACK);
  }
}
void memoryScene() {
  auto r = memoryReport();
  char b[70];
  memoryBar(42, "Internal heap", r.internalTotal - r.internalFree, r.internalTotal);
  memoryBar(83, "External PSRAM", r.psramTotal - r.psramFree, r.psramTotal);
  memoryBar(124, "Application flash", r.appUsed, r.appCapacity);
  snprintf(b, sizeof(b), "Internal min free: %lu KiB; largest: %lu KiB",
           (unsigned long)(r.internalMinimum / 1024), (unsigned long)(r.internalLargest / 1024));
  textAt(9, 168, b);
  snprintf(b, sizeof(b), "PSRAM largest free: %lu KiB", (unsigned long)(r.psramLargest / 1024));
  textAt(9, 184, b);
  snprintf(b, sizeof(b), "Game workspace: %lu KiB / %u blocks", (unsigned long)(r.gameBytes / 1024),
           r.blocks);
  textAt(9, 200, b);
  snprintf(b, sizeof(b), "PSRAM: %s   Allocation failures: %u", r.psramTotal ? "YES" : "NO", r.failures);
  textAt(9, 216, b);
  if(battery.valid){snprintf(b,sizeof(b),"Battery: %u%% / %u mV%s",battery.percent,battery.millivolts,battery.charging?" (charging inferred)":"");textAt(9,234,b);}
  else textAt(9,234,"Battery gauge unavailable");
  textAt(9, 273, "A Refresh    X Serial report    B Back");
}
void townLabel(int index) {
  auto &u = runtime().ui;
  const auto &spot = townSpots[index];
  int w = int(strlen(spot.label)) * 6 + 14, x = spot.x - w / 2, y = spot.y - 2;
  bool active = u.selected == index;
  if (active)
    display.fillRect(x, y, w, 13, GxEPD_BLACK);
  else
    display.drawRect(x, y, w, 13, GxEPD_BLACK);
  display.setTextColor(active ? GxEPD_WHITE : GxEPD_BLACK);
  textAt(x + 7, y + 3, spot.label);
  display.setTextColor(GxEPD_BLACK);
  if (!u.rows[index].enabled)
    textAt(x + w + 3, y + 3, "-");
}
void townScene() {
  auto &u = runtime().ui;
  townLandscape(sink);
  for (int i = 0; i < TownCount; i++)
    townHouse(sink, townSpots[i].x, townSpots[i].y - 6, i);
  for (int i = 0; i < TownCount; i++)
    townLabel(i);
  sink.line(7, 243, 393, 243);
  textAt(8, 249, townSpots[u.selected].hint);
  wrapped(runtime().engine.message, 8, 265, 63, 1);
  textAt(8, 287, "D-pad Move   A Visit   START Journal   SELECT Party");
}
const char *const innRumors[] = {
    "A mason said some monastery walls were built to keep things in, not out.",
    "The seven revenants were not always enemies, or so the old songs claim.",
    "A thief once told me to search where a corridor seems to end too neatly.",
    "Some doors answer to a lever elsewhere. Keep your eyes open.",
    "The old monastery bells have been silent longer than anyone remembers.",
    "A traveler claimed the depths rearrange themselves. I suspect too much ale.",
    "A locked chest may conceal more than treasure. Take care with the latch.",
    "The Warden has no name in the stories my grandmother told.",
    "A little rest below ground may help, but the dark rarely stays quiet.",
    "The temple keeps a candle for those who never return.",
    "A merchant swears an unmarked ring saved his life. Ask before trusting it.",
    "The Guild remembers every company that walks through its doors."};
const char *townGreeting(Screen view) {
  auto &g = runtime().game.g;
  bool fallen = false, hurt = false;
  for (auto &p : g.party) {
    fallen |= !p.hp;
    hurt |= p.hp && p.hp < p.maxhp / 2;
  }
  if (view == InnVisit) {
    if (runtime().ui.rumorIndex >= 0)
      return innRumors[runtime().ui.rumorIndex % 12];
    if (fallen)
      return "Bram: I'll light a candle for your fallen friend. Five gold for a night's shelter?";
    if (g.gold < 5)
      return "Bram: A bed and supper cost five gold, friend. Come back when your purse is fuller.";
    if (hurt)
      return "Bram: By the gods, what happened below? Warm beds await for five gold.";
    if (g.won)
      return "Bram: The heroes of Greyhaven return! Five gold for beds and a hearty stew?";
    if (runtime().engine.depth > 3)
      return "Bram: How deep does that cursed place go? Five gold for your usual beds?";
    return "Bram: Back from the depths? Warm beds and supper await. Will your company stay the night for "
           "five gold?";
  }
  if (view == TempleMenu) {
    if (fallen)
      return "Sister Elspeth: Lay your fallen companion before the altar. We shall tend to the wounded.";
    if (hurt)
      return "Sister Elspeth: Your wounds speak of hard trials. May we offer relief?";
    return "Sister Elspeth: May the light guide you. What aid does your company seek?";
  }
  if (view == Guild)
    return g.won ? "Captain Harlan: Heroes of the Keep! Who will join your company?"
                 : "Captain Harlan: Steel and courage. Who will answer the call?";
  if (view == CodexCategory)
    return g.won ? "Archivist Edwin: Your deeds deserve a place in these chronicles."
                 : "Archivist Edwin: Knowledge is a lantern in the dark.";
  if (view == LodgingsVisit)
    return "Your company gathers in familiar quarters. Review your companions or sort your equipment.";
  if (view == GateVisit)
    return "The road stretches beyond Greyhaven. Record your journey or return to the main menu.";
  if (g.gold < 5)
    return "Osric: A light purse, eh? Perhaps you have something to pawn.";
  if (g.treasure)
    return "Osric: Back with spoils, I see. Let's strike a bargain.";
  return "Osric: Welcome, travelers. Need provisions for the depths, or have spoils to sell?";
}
void serviceScene() {
  auto &u = runtime().ui;
  int kind = u.view == InnVisit        ? 1
             : u.view == TempleMenu    ? 2
             : u.view == LodgingsVisit ? 4
             : u.view == GateVisit     ? 7
                                       : 3;
  if (u.view == LodgingsVisit || u.view == GateVisit)
    townHouse(sink, 83, 130, kind);
  else
    townPortrait(sink, 8, 43, kind);
  wrapped(townGreeting(u.view), 170, 45, 36, 7);
  if (u.view == InnVisit)
    wrapped("Living adventurers recover HP and MP; eligible heroes advance.", 170, 141, 36, 3);
  for (int i = 0; i < u.n; i++)
    menuItem(169, 185 + i * 17, 224, 17, u.rows[i], i == u.selected);
  sink.line(7, 241, 393, 241);
  wrapped(runtime().engine.message, 8, 247, 63, 3);
  textAt(8, 287, "D-pad Select   A Confirm   B Back");
}
void townRosterScene() {
  auto &u = runtime().ui;
  bool guild = u.view == Guild;
  townPortrait(sink, 243, 43, guild ? 7 : 6);
  wrapped(townGreeting(u.view), 245, 186, 24, 4);
  int start = std::max(0, u.selected - 8);
  for (int i = start; i < u.n && i < start + 11; i++)
    menuItem(7, 38 + (i - start) * 17, 230, 17, u.rows[i], i == u.selected);
  if (u.n > 11)
    textAt(8, 228, "More...");
  sink.line(7, 241, 393, 241);
  wrapped(runtime().engine.message, 8, 247, 63, 3);
  textAt(8, 287, "D-pad Select   A Confirm   B Back");
}
void bagScene() {
  auto &u = runtime().ui;
  int j = u.bagGroup(), top = u.bagTop(), end = u.bagEnd();
  bool compact = runtime().game.combat();
  int page = 1 + (top - u.bagStart[j]) / u.bagSize(), total = 0;
  for (int i = 0; i < 5; i++) {
    total += u.bagPages(i);
    if (i < j)
      page += u.bagPages(i);
  }
  const char *names[] = {"Dungeon supplies", "Wands and staves", "Equipment", "Spellbooks",
                         "Treasure and collectibles"};
  char title[64];
  snprintf(title, sizeof(title), "%s%s  %d/%d", u.unknownOnly ? "Unknown / " : "", u.n ? names[j] : "Empty",
           u.n ? page : 0, total);
  int bar = compact ? 222 : 209;
  if (!u.n) {
    textAt(10, compact ? 194 : 52,
           u.unknownOnly ? "No unknown items. X returns to all." : "No usable items.");
    return;
  }
  for (int i = top; i < end; i++) {
    int pos = i - top;
    menuItem(7 + (pos % 2) * 195, (compact ? 191 : 56) + pos / 2 * (compact ? 15 : 18), 191,
             compact ? 15 : 18, u.rows[i], !u.pager && u.selected == i);
  }
  MenuRow prev = {"< Previous", 0, true, -1}, next = {"Next >", 0, true, -1};
  menuItem(7, bar, 75, 15, prev, u.pager < 0);
  menuItem(319, bar, 74, 15, next, u.pager > 0);
  if (compact)
    textAt(200 - 3 * strlen(title), bar + 3, title);
  else {
    textAt(9, 41, title);
    textAt(113, bar + 3, "Left/right at edge turns page");
  }
}
void menuScene() {
  display.setFont(&FreeSerifBold12pt7b);
  display.setCursor(8, 24);
  display.print(runtime().ui.combatPanel() ? "Encounter" : screenTitle());
  sink.line(7, 32, 393, 32);
  if (runtime().ui.view == MemoryStatus) {
    memoryScene();
    return;
  }
  if(runtime().ui.view==AudioOptions){
    auto& u=runtime().ui;u.build();
    for(int i=0;i<u.n;i++){
      auto& row=u.rows[i];menuItem(9,42+i*29,382,25,row,u.selected==i);
    }
    textAt(9,263,"Left/Right adjusts   A changes/toggles");
    textAt(9,279,"B Done / save device settings");
    return;
  }
  char b[70];
  snprintf(b, sizeof(b), "%lu G + %lu loot", (unsigned long)runtime().game.g.gold,
           (unsigned long)runtime().game.g.treasure);
  if (runtime().ui.view == InnVisit || runtime().ui.view == Vending || runtime().ui.view == Slots ||
      runtime().ui.view == Town || runtime().ui.view == Buy || runtime().ui.view == Sell ||
      runtime().ui.view == IdentifyShop || runtime().ui.view == TempleMenu ||
      runtime().ui.view == ShopMenu || runtime().ui.view == Temple)
    textAt(285, 9, b);
  if (runtime().ui.view == Title){
    textAt(315, 10, "v0.2.9");textAt(183,22,"The Dungeon Has A Voice");
  }
  if (runtime().ui.view == Town && runtime().engine.depth) {
    snprintf(b, sizeof(b), "Endless / seed %lu", (unsigned long)runtime().endless.seed);
    textAt(170, 21, b);
  }
  runtime().ui.build();
  if (runtime().ui.view == Town) {
    townScene();
    return;
  }
  if (runtime().ui.view == InnVisit || runtime().ui.view == TempleMenu || runtime().ui.view == ShopMenu ||
      runtime().ui.view == LodgingsVisit || runtime().ui.view == GateVisit) {
    serviceScene();
    return;
  }
  if (runtime().ui.view == Guild ||
      (runtime().ui.view == CodexCategory && runtime().ui.codexOrigin == Town)) {
    townRosterScene();
    return;
  }
  if (runtime().ui.view == DraftPlay) {
    auto &preview = runtime().engine;
    auto oldMap = preview.generated;
    uint32_t oldDepth = preview.depth;
    int oldCount = preview.featureCount, oldL = preview.s.l, oldX = preview.s.x, oldY = preview.s.y,
        oldFacing = preview.s.facing;
    uint8_t oldOpened[H][W];
    memcpy(oldOpened, preview.s.opened[0], sizeof(oldOpened));
    for (int yy = 0; yy < H; yy++)
      for (int xx = 0; xx < W; xx++)
        preview.s.opened[0][yy][xx] = runtime().ui.draftOpened[runtime().ui.draftFloor][yy][xx];
    preview.generated = runtime().game.g.draft.cells;
    preview.depth = 1;
    preview.featureCount = 0;
    preview.s.l = 0;
    preview.s.x = runtime().ui.draftX;
    preview.s.y = runtime().ui.draftY;
    preview.s.facing = runtime().ui.draftFacing;
    display.drawRect(5, 37, 284, 166, GxEPD_BLACK);
    // Offset the renderer into the preview panel; use the normal viewport geometry.
    struct PreviewSink {
      void line(int x, int y, int a, int b) {
        sink.line(x, 37 + (y - 5) * 165 / 196, a, 37 + (b - 5) * 165 / 196);
      }
      void clear(int x, int y, int a, int b) {
        sink.clear(x, 37 + (y - 5) * 165 / 196, a, 37 + (b - 5) * 165 / 196);
      }
    } ps;
    render(preview, ps);
    memcpy(preview.s.opened[0], oldOpened, sizeof(oldOpened));
    preview.generated = oldMap;
    preview.depth = oldDepth;
    preview.featureCount = oldCount;
    preview.s.l = oldL;
    preview.s.x = oldX;
    preview.s.y = oldY;
    preview.s.facing = oldFacing;
    snprintf(b, sizeof(b), "FLOOR %d/%d", runtime().ui.draftFloor + 1, runtime().ui.draftCount);
    textAt(294, 44, b);
    textAt(294, 62, headings[runtime().ui.draftFacing]);
    textAt(294, 80, "D-pad move");
    textAt(294, 92, "and turn");
    textAt(294, 110, "A descend/open");
    textAt(294, 122, "X ascend");
    textAt(294, 134, "B returns");
    textAt(8, 213, "Sandbox preview / no campaign changes");
  } else if (runtime().ui.view == DraftEdit) {
    auto &f = runtime().game.g.draft;
    const int ox = 10, oy = 42, cell = 10;
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) {
        int px = ox + x * cell, py = oy + y * cell;
        if (f.cells[y][x] == '#')
          display.fillRect(px, py, cell, cell, GxEPD_BLACK);
        else {
          display.drawRect(px, py, cell, cell, GxEPD_BLACK);
          if (f.cells[y][x] != '.') {
            char symbol[2] = {f.cells[y][x], 0};
            textAt(px + 2, py + 1, symbol);
          }
        }
      }
    textAt(ox + f.entranceX * cell + 2, oy + f.entranceY * cell + 1, "U");
    textAt(ox + f.exitX * cell + 2, oy + f.exitY * cell + 1, "D");
    uint16_t ink = f.cells[runtime().ui.draftY][runtime().ui.draftX] == '#' ? GxEPD_WHITE : GxEPD_BLACK;
    display.drawRect(ox + runtime().ui.draftX * cell + 1, oy + runtime().ui.draftY * cell + 1, 8, 8, ink);
    display.fillRect(ox + runtime().ui.draftX * cell + 3, oy + runtime().ui.draftY * cell + 3, 4, 4, ink);
    snprintf(b, sizeof(b), "FLOOR %d/%d", runtime().ui.draftFloor + 1, runtime().ui.draftCount);
    textAt(288, 48, b);
    textAt(288, 66, "U: Entry");
    textAt(288, 78, "D: Exit");
    snprintf(b, sizeof(b), "A: %s",
             runtime().ui.draftBrush == '#'   ? "Toggle"
             : runtime().ui.draftBrush == '+' ? "Door"
             : runtime().ui.draftBrush == '?' ? "Secret"
             : runtime().ui.draftBrush == 'V' ? "Vending"
             : runtime().ui.draftBrush == 'S' ? "Slot"
             : runtime().ui.draftBrush == 'r' ? "Rubble"
             : runtime().ui.draftBrush == 'M' ? "Fungi"
             : runtime().ui.draftBrush == 'A' ? "Alchemy"
             : runtime().ui.draftBrush == 'C' ? "Crystal"
             : runtime().ui.draftBrush == 'E' ? "Mirror"
                                              : "Bowl");
    textAt(288, 102, b);
    textAt(288, 114, "X: Entry");
    textAt(288, 126, "Y: Exit");
    textAt(288, 150, "B: Back");
  } else if (runtime().ui.view == WeaponInfo) {
    auto &c = runtime().game.g.copies[runtime().ui.inspected];
    char details[200];
    snprintf(b, sizeof(b), "%s / %s / %u rites", runtime().game.copyLabel(runtime().ui.inspected),
             items[c.type].name, unsigned(c.total));
    textAt(8, 40, b);
    runtime().game.describeItem(c.type, details, sizeof(details));
    wrapped(details, 8, 54, 63, 2);
    snprintf(b, sizeof(b), "First bearer %.15s   Deepest floor %u", c.first[0] ? c.first : "-",
             unsigned(c.deepest));
    textAt(8, 81, b);
    snprintf(b, sizeof(b), "Slain %u   Boss final blows %u", unsigned(c.kills), unsigned(c.bosses));
    textAt(8, 94, b);
    snprintf(b, sizeof(b), "ID %08x%08x   Origin %08x%08x", unsigned(c.uid >> 32), unsigned(c.uid),
             unsigned(c.origin >> 32), unsigned(c.origin));
    textAt(8, 107, b);
    sink.line(8, 120, 391, 120);
    for (int i = 0; i < 14; i++) {
      snprintf(b, sizeof(b), "%s %u %.16s", blessings[i], unsigned(c.level[i]), blessingInfo[i]);
      b[30] = 0;
      textAt(i < 7 ? 8 : 206, 126 + 15 * (i % 7), b);
    }
    if(c.coatUses){const char *coats[]={"Poison","Acid","Paralysis","Fire"}; snprintf(b,sizeof(b),"%s coating: %u %s left",coats[c.coating-13],unsigned(c.coatUses),items[c.type].reach==2?"shots":"hits");textAt(8,236,b);}
    textAt(8, 250, "B Back");
    return;
  } else if (runtime().ui.view == CodexDetail) {
    int id = runtime().ui.detailID;
    const Art *plate = nullptr;
    const char *name = "";
    const char *description = "";
    char info[100], detail[480], itemName[64];
    if (id >= 3000) {
      bool guide = id >= 4000;
      auto &entry = guide ? guides[id - 4000] : stories[id - 3000];
      name = entry.title;
      description = entry.body;
      plate = findArt(artTable, sizeof(artTable) / sizeof(Art), entry.art);
      snprintf(info, sizeof(info), "%s", guide ? "Dungeon feature" : entry.art);
    } else if (id >= 2000) {
      auto &sp = spells[id - 2000];
      name = sp.name;
      description = sp.description;
      plate = findArt(spellPlates, sizeof(spellPlates) / sizeof(Art), name);
      snprintf(info, sizeof(info), "%s / Level %d", sp.school, sp.level);
    } else if (id >= 1000) {
      int mid = id - 1000;
      name = monsterNames[mid];
      description = monsterDescriptions[mid];
      plate = findArt(monsterartTable, sizeof(monsterartTable) / sizeof(Art), name);
      snprintf(info, sizeof(info), "Bestiary");
    } else {
      if (items[id].kind == 5)
        runtime().game.displayLabel(id, itemName, sizeof(itemName));
      else
        snprintf(itemName, sizeof(itemName), "%s", items[id].name);
      name = itemName;
      if (!runtime().game.g.found[id]) {
        description = "Unidentified item. Seek a cleric or the town appraiser.";
        snprintf(info, sizeof(info), "Unknown");
      } else {
        plate = findArt(itemPlates, sizeof(itemPlates) / sizeof(Art), items[id].name);
        snprintf(info, sizeof(info), "Value: %u gold", items[id].price);
        runtime().game.describeItem(id, detail, sizeof(detail));
        description = detail;
      }
    }
    snprintf(b, sizeof(b), "%d / %d", runtime().ui.detailIndex + 1, runtime().ui.detailCount);
    textAt(330, 45, b);
    textAt(10, 45, name);
    display.drawRect(10, 65, 142, 153, GxEPD_BLACK);
    if (plate)
      for (int j = 0; j < plate->n; j++) {
        auto z = plate->seg[j];
        sink.line(16 + 130 * z.x / 100, 76 + 130 * z.y / 100, 16 + 130 * z.u / 100, 76 + 130 * z.v / 100);
      }
    else
      textAt(50, 135, "Unknown");
    textAt(164, 70, info);
    wrapped(description, 164, 88, 37, 10);
  } else if (runtime().ui.view == PortraitPick) {
    auto &u = runtime().ui;
    int base = ((u.portraitChoice - 1) / 8) * 8;
    snprintf(b, sizeof(b), "%s collection   %d / 32", roles[base / 8], u.portraitChoice);
    textAt(8, 36, b);
    for (int i = 0; i < 8; i++) {
      int x = 7 + (i % 4) * 98, y = 50 + (i / 4) * 91;
      display.drawRect(x, y, 94, 88, GxEPD_BLACK);
      adventurerPortrait(sink, x + 11, y + 3, 72, 71, base + i + 1);
      bool active = base + i + 1 == u.portraitChoice;
      if (active)
        display.fillRect(x + 1, y + 75, 92, 12, GxEPD_BLACK);
      display.setTextColor(active ? GxEPD_WHITE : GxEPD_BLACK);
      snprintf(b, sizeof(b), "Portrait %02d", base + i + 1);
      textAt(x + 12, y + 77, b);
      display.setTextColor(GxEPD_BLACK);
    }
    sink.line(7, 239, 393, 239);
    textAt(8, 251, "All portraits are cosmetic; any class can use any.");
    textAt(8, 269, "D-pad Choose   X/Y Class   A Confirm   B Cancel");
    return;
  } else if (runtime().ui.view == Ledger) {
    auto &u = runtime().ui;
    auto &p = runtime().game.g.party[u.focus];
    display.drawRect(8, 40, 111, 122, GxEPD_BLACK);
    adventurerPortrait(sink, 12, 43, 103, 116, portraitId(p));
    display.setFont(&FreeSerifBold12pt7b);
    display.setCursor(129, 56);
    display.print(p.name);
    snprintf(b, sizeof(b), "%s / L%lu / %d of 4", roles[p.role], (unsigned long)p.level, u.focus + 1);
    textAt(129, 62, b);
    snprintf(b, sizeof(b), "HP %lu/%lu", (unsigned long)p.hp, (unsigned long)p.maxhp);
    textAt(129, 76, b);
    hpBar(129, 86, 263, 7, p.hp, p.maxhp);
    snprintf(b, sizeof(b), "MP %lu/%lu", (unsigned long)p.mp, (unsigned long)p.maxmp);
    textAt(129, 97, b);
    hpBar(129, 107, 263, 7, p.mp, p.maxmp);
    uint32_t next = runtime().game.threshold(p), prev = 0;
    if (p.level > 1) {
      Member last = p;
      last.level--;
      prev = runtime().game.threshold(last);
    }
    uint32_t progress = p.xp > prev ? p.xp - prev : 0;
    snprintf(b, sizeof(b), "XP %lu / %lu", (unsigned long)p.xp, (unsigned long)next);
    textAt(129, 118, b);
    hpBar(129, 128, 263, 7, p.level >= 20 ? 1 : std::min(progress, next - prev),
          p.level >= 20 ? 1 : next - prev);
    if (p.level >= 20)
      textAt(129, 139, "Maximum level");
    else {
      snprintf(b, sizeof(b), "%lu XP to next level", (unsigned long)(p.xp >= next ? 0 : next - p.xp));
      textAt(129, 139, b);
    }
    snprintf(b, sizeof(b), "AC %d / %s", runtime().game.armor(p),
             runtime().game.front(u.focus) ? "Front rank" : "Rear rank");
    textAt(129, 151, b);
    snprintf(b, sizeof(b), "%s%s%s%s%s%s%s", p.hp ? "" : "Dead ", p.poison ? "Poison " : "",
             p.paralyzed ? "Paralysis " : "", p.blind ? "Blind " : "", p.curse ? "Curse " : "",
             p.haste ? "Haste " : "", p.burning ? "Burning" : "");
    textAt(8, 165, b[0] ? b : "Healthy / no listed status");
    const char *tabs[] = {"Attributes", "Equipment", "Abilities"};
    for (int i = 0; i < 3; i++) {
      int x = 8 + i * 129;
      bool active = u.ledgerTab == i;
      if (active)
        display.fillRect(x, 179, 125, 13, GxEPD_BLACK);
      else
        display.drawRect(x, 179, 125, 13, GxEPD_BLACK);
      display.setTextColor(active ? GxEPD_WHITE : GxEPD_BLACK);
      textAt(x + 5, 182, tabs[i]);
      display.setTextColor(GxEPD_BLACK);
    }
    if (u.ledgerTab == 0) {
      const char *ab[] = {"STR", "INT", "WIS", "DEX", "CON", "CHA"};
      for (int i = 0; i < 6; i++) {
        int x = 8 + i * 64;
        display.drawRect(x, 198, 61, 36, GxEPD_BLACK);
        textAt(x + 4, 202, ab[i]);
        snprintf(b, sizeof(b), "%d %+d", ability(p, i), mod(ability(p, i)));
        textAt(x + 4, 218, b);
      }
    } else if (u.ledgerTab == 1) {
      const char *labels[] = {"Weapon", "Armor", "Neck", "Ring I", "Ring II"};
      int ids[] = {int(p.weapon), int(p.armor), int(p.neck) - 1, int(p.ring[0]) - 1, int(p.ring[1]) - 1};
      for (int i = 0; i < 5; i++) {
        int x = i < 3 ? 8 : 205, y = 198 + (i < 3 ? i : i - 3) * 12;
        snprintf(b, sizeof(b), "%s: %.22s", labels[i],
                 !i && p.copies[0]                   ? runtime().game.copyLabel(p.copies[0] - 1)
                 : ids[i] >= 0 && ids[i] < ItemCount ? items[ids[i]].name
                                                     : "-");
        textAt(x, y, b);
      }
      if(p.copies[0] && runtime().game.g.copies[p.copies[0]-1].coatUses){
        auto &c=runtime().game.g.copies[p.copies[0]-1];
        const char *coats[]={"Poison","Acid","Paralysis","Fire"};
        snprintf(b,sizeof(b),"%s coat: %u left",coats[c.coating-13],unsigned(c.coatUses));
        textAt(205,222,b);
      }
    } else {
      snprintf(b, sizeof(b), "Hit die d%d / Base attack +%d / Base save %d+", hd[p.role],
               attackBase[p.role], std::max(5, saveBase[p.role] - int(p.level) + 1));
      textAt(8, 198, b);
      if (p.role == 3) {
        snprintf(b, sizeof(b), "Locks %d%% / Traps %d%%", runtime().game.skill(u.focus, true),
                 runtime().game.skill(u.focus, false));
        textAt(8, 211, b);
      } else if (p.role == 1 || p.role == 2) {
        int known = 0;
        for (int i = 0; i < SpellCount; i++)
          if (runtime().game.knows(p, i))
            known++;
        snprintf(b, sizeof(b), "%d known spells / %s magic", known, p.role == 1 ? "Divine" : "Arcane");
        textAt(8, 211, b);
      } else
        textAt(8, 211, "Martial training / frontline combat");
      textAt(8, 224, "A Actions: spells, jewelry and formation");
    }
  } else if (runtime().ui.view == SeedEdit) {
    textAt(10, 49, "Choose an eight-digit seed for the next expedition.");
    display.setFont(&FreeSerifBold12pt7b);
    display.setCursor(10, 90);
    display.print(runtime().ui.seedDigits);
    sink.line(10 + 13 * runtime().ui.seedCursor, 96, 22 + 13 * runtime().ui.seedCursor, 96);
    textAt(10, 122, "UP/DOWN digit  LEFT/RIGHT position");
    textAt(10, 140, "A accept  B cancel");
    textAt(10, 166, "Replacement requires explicit confirmation.");
  } else if (runtime().ui.view == ImportConfirm) {
    for (int i = 0; i < runtime().ui.n; i++)
      menuItem(7, 38 + i * 17, 386, 17, runtime().ui.rows[i], i == runtime().ui.selected);
    textAt(9, 104, "Your main campaign remains untouched.");
    textAt(9, 118, "The current Endless expedition will be replaced.");
  } else if (runtime().ui.view == CreateName || runtime().ui.view == SaveName) {
    display.drawRect(8, 42, 384, 30, GxEPD_BLACK);
    textAt(14, 53, runtime().ui.name);
    for (int r = 0; r < 5; r++) {
      int n = runtime().ui.keyCount(r), w = r == 4 ? 72 : 35, ox = (400 - n * w) / 2;
      for (int c = 0; c < n; c++) {
        int x = ox + c * w, y = 82 + r * 25;
        bool sel = r == runtime().ui.keyRow && c == runtime().ui.keyCol;
        if (sel) {
          display.fillRect(x, y, w - 3, 22, GxEPD_BLACK);
          display.setTextColor(GxEPD_WHITE);
        } else
          display.drawRect(x, y, w - 3, 22, GxEPD_BLACK);
        textAt(x + 5, y + 7, runtime().ui.keyLabel(r, c));
        display.setTextColor(GxEPD_BLACK);
      }
    }
    textAt(8, 212,
           runtime().ui.editingWeapon ? "A Select / X Delete / Y Space / Done / B Cancel"
                                      : "A Select / X Delete / Y Space / Start Done / B Cancel");
  } else if (runtime().ui.view == DraftArchive) {
    for (int i = 0; i < runtime().ui.n; i++) {
      int x = 8 + (i % 2) * 194, y = 39 + (i / 2) * 95;
      display.drawRect(x, y, 188, 91, GxEPD_BLACK);
      if (i == runtime().ui.selected) {
        display.drawRect(x + 1, y + 1, 186, 89, GxEPD_BLACK);
        display.drawRect(x + 2, y + 2, 184, 87, GxEPD_BLACK);
      }
      if (!i) {
        textAt(x + 8, y + 12, "+ Archive current dungeon");
        textAt(x + 8, y + 30, "Create named snapshot");
        continue;
      }
      auto &t = runtime().ui.templates[i - 1];
      wrapped(t.title, x + 7, y + 7, 28, 2);
      if (t.valid) {
        for (int yy = 0; yy < H; yy++)
          for (int xx = 0; xx < W; xx++)
            if (t.map[yy][xx])
              display.fillRect(x + 7 + xx * 2, y + 34 + yy * 2, 2, 2, GxEPD_BLACK);
      }
      snprintf(b, sizeof(b), "%d floors / %s", t.floors, t.card ? "SD" : "FLASH");
      textAt(x + 67, y + 35, b);
      wrapped(t.author, x + 67, y + 49, 18, 2);
    }
    textAt(8, 231,
           runtime().ui.templateNext   ? (runtime().ui.templatePrev ? "X Previous / Y Next" : "Y Next")
           : runtime().ui.templatePrev ? "X Previous"
                                       : "A Select / B Back");
  } else if (runtime().ui.view == SaveManager) {
    int start = 0;
    for (int i = start; i < runtime().ui.n && i < UI::ManagedPageSize + 1; i++) {
      int j = i - start, x = 8 + (j % 2) * 194, y = 40 + (j / 2) * 63;
      bool sel = i == runtime().ui.selected;
      display.drawRect(x, y, 188, 58, GxEPD_BLACK);
      if (sel) {
        display.drawRect(x + 1, y + 1, 186, 56, GxEPD_BLACK);
        display.drawRect(x + 2, y + 2, 184, 54, GxEPD_BLACK);
      }
      const char *label = runtime().ui.rows[i].label;
      const char *split = strstr(label, ": ");
      if (split) {
        char loc[24];
        size_t n = std::min(size_t(split - label), sizeof(loc) - 1);
        memcpy(loc, label, n);
        loc[n] = 0;
        wrapped(split + 2, x + 7, y + 8, 28, 2);
        textAt(x + 7, y + 36, loc);
      } else
        textAt(x + 7, y + 8, label);
    }
    snprintf(b, sizeof(b), "%s%s", runtime().ui.managedPrev ? "X Previous   " : "",
             runtime().ui.managedNext ? "Y Next" : "");
    textAt(8, 230, b);
  }

  else if (runtime().ui.combatPanel()) {
    int n = runtime().game.nfoes;
    for (int i = 0; i < n; i++) {
      auto &f = runtime().game.foes[i];
      int x = 8 + i * (237 / n), w = 237 / n - 6;
      display.drawRect(x, 42, w, 101, GxEPD_BLACK);
      const Art *a = findArt(monsterartTable, sizeof(monsterartTable) / sizeof(Art), monsterNames[f.id]);
      int side = std::min(w - 8, 71), ax = x + (w - side) / 2, ay = 46;
      if (a && f.hp > 0)
        for (int j = 0; j < a->n; j++) {
          auto z = a->seg[j];
          sink.line(ax + side * z.x / 100, ay + side * z.y / 100, ax + side * z.u / 100,
                    ay + side * z.v / 100);
        }
      hpBar(x + 4, 120, w - 8, 7, f.hp, f.maxhp);
      snprintf(b, sizeof(b), "%d/%d HP", std::max(0, f.hp), f.maxhp);
      textAt(x + 2, 130, b);
      snprintf(b, sizeof(b), "%d. %s", i + 1, monsterNames[f.id]);
      wrapped(b, x, 146, std::max(5, w / 6), 3);
    }
    party(248, 36);
    snprintf(b, sizeof(b), "Round %d / %s", runtime().game.round,
             runtime().game.g.party[runtime().game.actor].name);
    textAt(8, 180, b);
    if (runtime().ui.view == Inventory)
      bagScene();
    else {
      int cols = runtime().ui.columns(), width = cols == 3 ? 130 : 195;
      int start = runtime().ui.view == Combat ? 0 : std::max(0, (runtime().ui.selected / cols - 1) * cols);
      int end = std::min(runtime().ui.n, start + cols * 2);
      for (int i = start; i < end; i++) {
        int j = i - start, x = 8 + (j % cols) * width, y = 191 + (j / cols) * 15;
        menuItem(x, y, width - 6, 15, runtime().ui.rows[i], i == runtime().ui.selected);
      }
      if (runtime().ui.view != Combat) {
        const char *label = runtime().ui.view == Targets      ? "Choose target"
                            : runtime().ui.view == Spells     ? "Choose spell"
                            : runtime().ui.view == PotionMode ? "Choose action"
                            : runtime().ui.view == CoatWeapon ? "Choose weapon"
                            : runtime().ui.view == CoatConfirm ? "Confirm coating"
                                                              : "Choose implement";
        snprintf(b, sizeof(b), "%s  %d/%d", label, runtime().ui.n ? runtime().ui.selected + 1 : 0,
                 runtime().ui.n);
        textAt(8, 224, b);
      }
    }
  } else if (runtime().ui.view == Inventory)
    bagScene();
  else {
    int start = std::max(0, runtime().ui.selected - 8);
    for (int i = start; i < runtime().ui.n && i < start + 11; i++) {
      int y = 42 + (i - start) * 17;
      menuItem(7, y - 4, 386, 17, runtime().ui.rows[i], i == runtime().ui.selected);
    }
    if (!runtime().ui.n)
      textAt(9, 46, "Nothing available.");
    if (runtime().ui.n > 11)
      textAt(335, 226, "More...");
  }
  sink.line(7, 239, 393, 239);
  auto &menu = runtime().ui;
  if (menu.n && (menu.view == Buy || menu.view == Sell || menu.view == Inventory || menu.view == Vending)) {
    auto &row = menu.rows[menu.selected];
    int id = menu.view == Vending ? int(runtime().game.g.vendor[menu.which][row.id]) - 1 : row.id;
    char info[260] = {};
    if (id >= 0 && id < ItemCount) {
      bool hidden = menu.view != Buy && menu.view != Vending &&
                    (row.copy >= 0 ? !runtime().game.g.copies[row.copy].known : runtime().game.unknown(id));
      if (hidden)
        snprintf(info, sizeof(info), "Unknown. Identify at the Temple or with a spell.");
      else {
        runtime().game.describeItem(id, info, sizeof(info));
        if(row.dose>0 && row.dose<4){char full[260];snprintf(full,sizeof(full),"%s",info);snprintf(info,sizeof(info),"%d/4 bottle: scaled effect. %.190s",row.dose,full);}
      }
    }
    wrapped(info, 8, 243, 63, 2);
    wrapped(runtime().engine.message, 8, 269, 63, 1);
    textAt(8, 287,
           menu.view == Inventory ? (menu.pager ? "A Turn page   Left/right Choose   Up/down Items   B Back"
                                                : "X Unknown/all   Y Weapon   A Use   B Back")
                                  : "Y Weapon   A Confirm   B Back");
    return;
  }
  if (menu.view == Spells && menu.n) {
    auto &r = menu.rows[menu.selected];
    snprintf(b, sizeof(b), "%.28s / %.32s", r.label, spells[r.id].description);
    wrapped(b, 8, 247, 63, 3);
  } else
    wrapped(runtime().engine.message, 8, 247, 63, 3);
  textAt(8, 287,
         runtime().ui.view == Title         ? "A Select    X Endless options / seed / import"
         : runtime().ui.view == CodexDetail ? "LEFT/RIGHT Page    B Back"
         : runtime().ui.view == Ledger
             ? (runtime().game.g.town ? "U/D Hero L/R Tab A Actions Y Weapon X Portrait B Back"
                                      : "U/D Hero L/R Tab A Actions Y Weapon X Spells B Back")
         : runtime().ui.view == Party ? "A Select companion  B Back"
                                      : "D-pad Select   A Confirm   B Back");
}
void batteryIcon() {
  if (!battery.valid)
    return;
  const int x = 366, y = 286;
  display.drawRect(x, y, 25, 11, GxEPD_BLACK);
  display.fillRect(x + 25, y + 3, 3, 5, GxEPD_BLACK);
  for (unsigned i = 0; i < battery.bars(); i++)
    display.fillRect(x + 2 + i * 6, y + 2, 4, 7, GxEPD_BLACK);
  if (battery.percent <= 10)
    textAt(357, 287, "!");
  if(battery.charging){sink.line(351,285,346,291);sink.line(346,291,351,291);sink.line(351,291,347,297);}
}
static bool shutDown=false, draftPending=false;
void farewellScene(){
  display.setFont(&FreeSerifBold12pt7b);
  display.setCursor(117,30);display.print("HOLLOW KEEP");
  for(int y=0;y<farewellHeight;y++) for(int x=0;x<farewellWidth;){
    auto black=[&](int i){return farewellInk[y*(farewellWidth/8)+i/8]&(0x80>>(i%8));};
    if(!black(x)){++x;continue;}
    int start=x++;while(x<farewellWidth && black(x))++x;
    display.fillRect(start,y+34,x-start,1,GxEPD_BLACK);
  }
  textAt(137,264,"The dungeon will wait.");
  textAt(143,281,"Safe to power off.");
}
void scene() {
  display.fillScreen(GxEPD_WHITE);
  display.setTextColor(GxEPD_BLACK);
  display.setTextSize(1);
  display.setTextWrap(false);
  auto &e = runtime().engine;
  if(runtime().ui.view==Farewell){farewellScene();return;}
  if(runtime().ui.view==Spinning){display.setFont(&FreeSerifBold12pt7b);display.setCursor(118,140);display.print("Spinning...");return;}
  if (mapView) {
    display.setFont(&FreeSerifBold12pt7b);
    display.setCursor(8, 24);
    display.print(e.depth ? runtime().endless.title : floorNames[e.s.l]);
    drawMap(9, 37, 379, 219);
    textAt(8, 271, "Explored passages");
    textAt(8, 285, "Y / B Return");
    batteryIcon();
    return;
  }
  if (runtime().ui.view != Explore) {
    menuScene();
    batteryIcon();
    return;
  }
  display.drawRect(5, 5, 284, 196, GxEPD_BLACK);
  render(e, sink);
  if (e.dark()) {
    display.fillRect(6, 6, 282, 194, GxEPD_BLACK);
    display.setTextColor(GxEPD_WHITE);
    textAt(65, 90, "Darkness surrounds you,");
    textAt(65, 105, "and you need to light a torch.");
    display.setTextColor(GxEPD_BLACK);
  }
  display.drawRect(295, 5, 99, 84, GxEPD_BLACK);
  textAt(299, 9, "MAP");
  drawMap(299, 21, 90, 63);
  textAt(297, 96, "PARTY");
  char cb[40];
  for (int i = 0; i < 4; i++) {
    auto &p = runtime().game.g.party[i];
    textAt(297, 108 + i * 28, p.name);
    snprintf(cb, sizeof(cb), "%lu/%lu HP", (unsigned long)p.hp, (unsigned long)p.maxhp);
    textAt(297, 117 + i * 28, cb);
    if (p.maxmp) {
      snprintf(cb, sizeof(cb), "%lu/%lu MP", (unsigned long)p.mp, (unsigned long)p.maxmp);
      textAt(297, 126 + i * 28, cb);
    }
    hpBar(357, 119 + i * 28, 34, 5, p.hp, p.maxhp);
  }
  textAt(5, 209, headings[e.s.facing]);
  snprintf(cb, sizeof(cb), "%.30s", e.depth ? runtime().endless.title : floorNames[e.s.l]);
  textAt(97, 209, cb);
  sink.line(5, 222, 394, 222);
  wrapped(e.message, 5, 230, 64, 3);
  char b[65];
  snprintf(b, sizeof(b), "Floor %lu  Torch %u  /  %u in pack",
           (unsigned long)(e.depth ? e.depth : e.s.l + 1), e.s.torch, e.s.torches);
  textAt(5, 267, b);
  textAt(5, 280, "A Interact X Search Y Map B Bag");
  textAt(5, 291, "D-pad Move/Turn START Journal SELECT Party");
  batteryIcon();
}
static char navQueue[8];
static bool navPhysical[8];
static int navCount = 0;
static bool captureNav = false, busyArmed = false;
void queueNav(char c, bool physicalSource) {
  if (c && navCount < 8) {
    navQueue[navCount] = c;
    navPhysical[navCount++] = physicalSource;
  }
}
void discardNav(bool physicalSource) {
  int n = 0;
  for (int i = 0; i < navCount; i++)
    if (navPhysical[i] != physicalSource) {
      navQueue[n] = navQueue[i];
      navPhysical[n++] = navPhysical[i];
    }
  navCount = n;
}
bool padReady() { return pad && pad->isConnected() && pad->isGamepad(); }
char pollPhysical(bool busy, bool force = false) {
  uint16_t mask = physical.poll(busy, force);
  if (!physical.ready)
    discardNav(true);
  if (!busy &&
      (runtime().ui.view == SaveName || (runtime().ui.view == CreateName && !runtime().ui.editingWeapon)) &&
      mask == 0x100)
    return 'k';
  if (!busy && !mapView && runtime().ui.gameplay()) {
    if (mask == 256)
      return 'j';
    if (mask == 512)
      return 'u';
  }
  return physicalCommand(mask, runtime().ui.view == Explore, runtime().ui.view == Town, busy, mapView);
}
void duringBusy(const void *) {
  BP32.update();
  char pc = pollPhysical(true);
  if (captureNav)
    queueNav(pc, true);
  if (!padReady()) {
    busyArmed = false;
    discardNav(false);
    return;
  }
  uint16_t b = pad->buttons();
  uint8_t d = pad->dpad(), m = pad->miscButtons();
  int x = pad->axisX(), y = pad->axisY();
  bool neutral =
      !b && !d && !(m & 6) && abs(x) < 80 && abs(y) < 80 && pad->brake() < 100 && pad->throttle() < 100;
  if (neutral) {
    busyArmed = true;
    return;
  }
  if (!busyArmed)
    return;
  busyArmed = false;
  armed = false;
  if (!captureNav || b || m || pad->brake() > 100 || pad->throttle() > 100)
    return;
  char c = d == 1 ? 'w' : d == 2 ? 's' : d == 8 ? 'l' : d == 4 ? 'r' : 0;
  if (!c && !d && (abs(x) > 180 || abs(y) > 180))
    c = abs(x) > abs(y) ? (x < 0 ? 'l' : 'r') : (y < 0 ? 'w' : 's');
  queueNav(c, false);
}
int displayedTown = -1;
RefreshWindow menuWindow(int old, int current) {
  auto &u = runtime().ui;
  if (u.view == Town) {
    int prev = displayedTown >= 0 ? displayedTown : old;
    int y = std::min(townSpots[prev].y, townSpots[current].y) - 5;
    return {0, y, 400, 261 - y};
  }
  if (u.view == InnVisit || u.view == TempleMenu || u.view == ShopMenu || u.view == LodgingsVisit ||
      u.view == GateVisit)
    return {0, 0, 400, 300};
  if (u.view == Inventory && u.combatPanel())
    return {0, 191, 400, 109};
  if (u.view == Buy || u.view == Inventory || u.view == Sell || u.view == Spells || u.view == Vending)
    return {0, 38, 400, 262};
  if (u.combatPanel() && u.view != Combat)
    return {0, 191, 400, 47};
  return selectionWindow(u.view == Combat, old, current);
}
void refreshWindow(bool full, int x, int y, int w, int h) {
  if (full || (x == 0 && y == 0 && w == 400 && h == 300))
    battery.poll(millis());
  if (!display.epd2.hasPartialUpdate)
    full = true;
  if (full)
    display.setFullWindow();
  else
    display.setPartialWindow(x, y, w, h);
  captureNav = !mapView && runtime().ui.view != Explore && runtime().ui.view != CreateName &&
               runtime().ui.view != SaveName && runtime().ui.view != SaveManager &&
               runtime().ui.view != DraftArchive && runtime().ui.view != Guild &&
               runtime().ui.view != DraftEdit && runtime().ui.view != DraftPlay &&
               runtime().ui.view != Ledger && runtime().ui.view != PortraitPick &&
               runtime().ui.view != SeedEdit && runtime().ui.view != CodexDetail &&
               runtime().ui.view != MemoryStatus && runtime().ui.view != AudioOptions && runtime().ui.view != Farewell && runtime().ui.view != Spinning;
  busyArmed = false;
  pollPhysical(true, true);
  physical.gate.blockHeld();
  unsigned long t = millis();
  display.firstPage();
  do {
    scene();
  } while (display.nextPage());
  displayedTown = runtime().ui.view == Town ? runtime().ui.selected : -1;
  char trailing = pollPhysical(true, true);
  if (captureNav)
    queueNav(trailing, true);
  physical.gate.blockHeld();
  captureNav = false;
  lastMs = millis() - t;
  if (full)
    partialCount = 0;
  else
    partialCount++;
  powered = !full;
  lastActivity = millis();
  Serial.printf("%s %lu ms | window %d,%d %dx%d | partials %u | floor %d pos %d,%d %s\n",
                full ? "FULL" : "PARTIAL", lastMs, x, y, w, h, partialCount,
                int(runtime().engine.depth ? runtime().engine.depth : runtime().engine.s.l + 1),
                runtime().engine.s.x, runtime().engine.s.y, headings[runtime().engine.s.facing]);
}
void refresh(bool full) { refreshWindow(full, 0, 0, 400, 300); }
void action(char c) {
  if(shutDown)return;
  if (runtime().ui.view == MemoryStatus && c == 'x') {
    serialMemory();
    return;
  }
  if (c == 'f') {
    refresh(true);
    return;
  }
  if (c == 'v') {
    if (gameLoaded && saveState())
      runtime().engine.message = "Expedition saved.";
    if (!mapView)
      refresh(false);
    return;
  }
  if ((c == 'm' && runtime().ui.view == Explore) || ((c == 'b' || c == 'm') && mapView)) {
    mapView = !mapView;
    refresh(false);
    return;
  }
  if (mapView)
    return;
  Screen before = runtime().ui.view;
  int oldFloor = runtime().engine.s.l, oldSelected = runtime().ui.selected;
  bool wasTown = runtime().game.g.town, wasCombat = runtime().game.combat();
  uint32_t oldGold = runtime().game.g.gold;
  uint32_t oldSounds=emittedSounds;
  int oldFocus=runtime().ui.focus,oldTab=runtime().ui.ledgerTab;
  AudioPrefs oldAudio=runtime().ui.audioPrefs;
  runtime().ui.action(c);
  if(before==AudioOptions&&runtime().ui.view!=AudioOptions&&!runtime().ui.audioPrefs.equals(persistedAudio)){
    if(writeAudioPrefs(runtime().ui.audioPrefs))persistedAudio=runtime().ui.audioPrefs;
    else runtime().game.say("Audio preferences could not be saved.");
  }
  syncAudio();
  if(before==AudioOptions&&runtime().ui.view==AudioOptions&&!oldAudio.equals(runtime().ui.audioPrefs))sound(SoundEvent::Confirm);
  if(runtime().ui.shutdownRequest){
    runtime().ui.shutdownRequest=false;
    if(gameLoaded && !saveState()){
      runtime().game.say("Shutdown cancelled: save failed. Resolve storage.");
      refresh(false);return;
    }
    if(draftPending && !writeDraft()){runtime().game.say("Shutdown cancelled: draft save failed.");refresh(false);return;}
    draftPending=false;
    gameAudio.shutdown();soundSink()=nullptr;
    if(sdReady)SD.end();
    if(fsReady)LittleFS.end();
    sdReady=fsReady=false;gameLoaded=dirty=false;
    navCount=0;mapView=false;
    runtime().ui.go(Farewell);refresh(true);
    display.epd2.hibernate();powered=false;shutDown=true;return;
  }
  if(runtime().ui.spinRequest){
    runtime().ui.spinRequest=false;
    if(runtime().game.gamble()){
      sound(SoundEvent::Spin);
      runtime().ui.go(Spinning);refresh(false);
      delay(950);navCount=0;
      while(Serial.available())Serial.read();
      physical.gate.blockHeld();armed=false;
      runtime().ui.go(Slots);
      sound(runtime().game.g.gold>oldGold?SoundEvent::SpinWin:SoundEvent::SpinLoss);
    }
  }
  if (!runtime().game.g.town && wasTown)
    runtime().game.depthHistory();
  if (gameLoaded && expeditionReady() && !runtime().game.combat() &&
      ((!wasTown && runtime().game.g.town) || (before == Temple && runtime().game.g.gold != oldGold))) {
    dirty = true;
    saveState();
  }
  if (before == Temple && c == 'a')
    Serial.printf("Temple: town=%lu floor=%d position=%d,%d view=%d gold=%lu\n",
                  (unsigned long)runtime().game.g.town, runtime().engine.s.l + 1, runtime().engine.s.x,
                  runtime().engine.s.y, int(runtime().ui.view), (unsigned long)runtime().game.g.gold);
  if (runtime().ui.titleRequest) {
    runtime().ui.titleRequest = false;
    returnTitle();
  }
  if (runtime().ui.draftSaveRequest) {
    runtime().ui.draftSaveRequest = false;
    if (before == Title && runtime().ui.view == Workshop) {
      if (!sdReady)
        runtime().game.say("SD unavailable; draft cannot be saved.");
      else
        loadDraft();
    } else {
      draftPending=!writeDraft();
      runtime().game.say(draftPending?"Draft not saved to SD; check card.":"Workshop draft saved to SD.");
    }
  }
  if (runtime().ui.expeditionRequest) {
    int req = runtime().ui.expeditionRequest;
    runtime().ui.expeditionRequest = 0;
    if (req == 1 || req == 2)
      continueExpedition(req);
    else
      expeditionAction(req);
    runtime().ui.requestFull = true;
  }
  if (runtime().ui.travelRequest) {
    int req = runtime().ui.travelRequest;
    runtime().ui.travelRequest = 0;
    travelAction(req);
    if (req != 2)
      runtime().ui.requestFull = true;
  }
  if (runtime().ui.storageRequest) {
    int req = runtime().ui.storageRequest;
    runtime().ui.storageRequest = 0;
    storageAction(req);
  }
  if (!gameLoaded && runtime().ui.view == Title && before != Title)
    refreshResume();
  bool full = needsFull(wasTown, runtime().game.g.town, oldFloor, runtime().engine.s.l, wasCombat,
                        runtime().game.combat(), runtime().ui.requestFull);
  runtime().ui.requestFull = false;
  if (runtime().ui.requestSave) {
    runtime().ui.requestSave = false;
    if (gameLoaded && saveState())
      runtime().engine.message = "Expedition saved.";
  }
  syncAudio();
  bool changed=before!=runtime().ui.view||oldSelected!=runtime().ui.selected||oldFocus!=runtime().ui.focus||oldTab!=runtime().ui.ledgerTab;
  if(emittedSounds==oldSounds&&changed&&before!=Explore){
    if(c=='w'||c=='s'||c=='l'||c=='r')sound(SoundEvent::Navigate);
    else if(c=='a'||c=='b'||c=='j'||c=='u')sound(SoundEvent::Confirm);
  }
  bool nav = before == runtime().ui.view && before != Explore && before != CreateName &&
             before != SaveName && before != SaveManager && before != DraftArchive && before != Guild &&
             before != DraftEdit && before != DraftPlay && before != Ledger && before != PortraitPick &&
             before != SeedEdit && before != CodexDetail && before != AudioOptions && (c == 'w' || c == 's' || c == 'l' || c == 'r');
  if (nav && !full) {
    if (oldSelected == runtime().ui.selected && before != Inventory)
      return;
    auto win = menuWindow(oldSelected, runtime().ui.selected);
    refreshWindow(false, win.x, win.y, win.w, win.h);
    return;
  }
  if (gameLoaded)
    dirty = true;
  refresh(full);
}
void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("Hollow Keep Native 0.2.9 - The Dungeon Has A Voice");
  memoryReady = initializeGameMemory();
  if (!memoryReady) {
    Serial.println(
        "FATAL: PSRAM game allocation failed. No storage mounted or written. Enable OPI PSRAM and reboot.");
    return;
  }
  serialMemory();
  fsReady = LittleFS.begin(false);
  if (!fsReady)
    Serial.println("LittleFS not mounted. Open System in Main Menu. D for diagnostic; use confirmed "
                   "Initialize flash if needed.");
  else {
    Serial.printf("LittleFS %u bytes total, %u used\n", (unsigned)LittleFS.totalBytes(),
                  (unsigned)LittleFS.usedBytes());
    if (LittleFS.totalBytes() != 0x80000)
      Serial.println("Check partition: expected 524288 LittleFS bytes.");
  }
  scanSaves();
  runtime().ui.go(Title);
  runtime().game.say("Choose an expedition.");
  pinMode(41, OUTPUT);
  digitalWrite(41, HIGH);
  pinMode(7, OUTPUT);
  digitalWrite(7, HIGH);
  delay(100);
  SPI.begin(12, -1, 11, 45);
  display.epd2.selectSPI(SPI, SPISettings(8000000, MSBFIRST, SPI_MODE0));
  display.init(115200, true, 2, false);
  display.epd2.selectSPI(SPI, SPISettings(8000000, MSBFIRST, SPI_MODE0));
  display.setRotation(0);
  display.epd2.setPhase(12);
  runtime().engine.observe();
  physical.begin();
  mountSD();
  refreshResume();
  refresh(true);
  BP32.setup(&connected, &disconnected);
  BP32.enableNewBluetoothConnections(true);
  readAudioPrefs(runtime().ui.audioPrefs);persistedAudio=sentAudio=runtime().ui.audioPrefs;
  sentPlace=currentAudioPlace();
  audioStarted=gameAudio.begin(sentAudio,sentPlace);
  if(audioStarted)soundSink()=routeSound;
  else Serial.println("Audio unavailable; continuing silently.");
  serialMemory();
  display.epd2.setBusyCallback(duringBusy, nullptr);
  Serial.println("w/s move, l/r turn, q/e strafe, a confirm, b back, x search, t torch, m map, z rest, u "
                 "party, j journal, v save, f full.");
}
void loop() {
  if (!memoryReady) {
    delay(1000);
    return;
  }
  if(shutDown){delay(1000);return;}
  BP32.update();
  if (!padReady())
    discardNav(false);
  if (!physical.ready)
    discardNav(true);
  if (navCount) {
    pollPhysical(true);
    if (!navCount)
      return;
    int old = runtime().ui.selected;
    for (int i = 0; i < navCount; i++)
      runtime().ui.action(navQueue[i]);
    navCount = 0;
    armed = false;
    if (old != runtime().ui.selected || runtime().ui.view == Inventory) {
      if(old!=runtime().ui.selected)sound(SoundEvent::Navigate);
      auto w = menuWindow(old, runtime().ui.selected);
      refreshWindow(false, w.x, w.y, w.w, w.h);
    }
    return;
  }
  char cmd = 0;
  if (Serial.available())
    cmd = Serial.read();
  if (cmd == 'M') {
    serialMemory();
    cmd = 0;
  }
  if (cmd == 'D') {
    storageStatus();
    sdStatus();
    cmd = 0;
    refresh(false);
  }
  if (cmd == 'I' && !fsReady) {
    storageAction(3);
    cmd = 0;
    refresh(false);
  }
  char physicalCmd = pollPhysical(false);
  if (padReady()) {
    uint16_t b = pad->buttons();
    uint8_t d = pad->dpad(), m = pad->miscButtons();
    int x = pad->axisX(), y = pad->axisY();
    bool neutral =
        !b && !d && !(m & 6) && abs(x) < 80 && abs(y) < 80 && pad->brake() < 100 && pad->throttle() < 100;
    if (neutral)
      armed = true;
    if (armed && !neutral) {
      if (m & 4)
        cmd = (runtime().ui.view == SaveName ||
               (runtime().ui.view == CreateName && !runtime().ui.editingWeapon))
                  ? 'k'
                  : 'j';
      else if (m & 2)
        cmd = 'u';
      else if (b & 8)
        cmd = 'm';
      else if (b & 4)
        cmd = 'x';
      else if (b & 2)
        cmd = 'b';
      else if (b & 1)
        cmd = 'a';
      else if (d & 1)
        cmd = 'w';
      else if (d & 2)
        cmd = 's';
      else if (d & 8)
        cmd = 'l';
      else if (d & 4)
        cmd = 'r';
      else if (abs(x) > 180 || abs(y) > 180)
        cmd = abs(x) > abs(y) ? (x < 0 ? 'l' : 'r') : (y < 0 ? 'w' : 's');
      if (cmd)
        armed = false;
    }
  }
  if (!cmd)
    cmd = physicalCmd;
  if (cmd == 'a' && runtime().ui.view == Town && displayedTown >= 0)
    runtime().ui.selected = displayedTown;
  if (cmd) {
    action(cmd);
    armed = false;
    physical.gate.blockHeld();
  }
  if (gameLoaded && dirty && expeditionReady() && !runtime().game.combat() &&
      millis() - lastActivity >= 12000) {
    static unsigned long lastSaveAttempt = 0;
    if (millis() - lastSaveAttempt >= 12000) {
      lastSaveAttempt = millis();
      saveState();
    }
  }
  if (powered && millis() - lastActivity >= 12000) {
    display.powerOff();
    powered = false;
    Serial.println("Panel idle power off (no refresh).");
  }
  delay(10);
}
