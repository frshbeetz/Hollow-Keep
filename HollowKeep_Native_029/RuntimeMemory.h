#pragma once
// Allocate after Arduino has initialized PSRAM, before any save I/O.
struct RuntimeObjects {
  Engine engine;
  Game game;
  UI ui;
  EndlessWorld endless;
  RuntimeObjects() : game(engine), ui(game) {}
};
static MemoryOwner<RuntimeObjects> runtimeOwner;
static RuntimeObjects &runtime() {
  return runtimeOwner.get();
}
constexpr size_t OldFloorBytes = 20 + 3 * H * W + EncounterCount + ChestCount + 6 * FeatureCount,
                 FloorPayload = OldFloorBytes - 20 + 4 * FeatureCount, FloorBytes = 20 + FloorPayload;
constexpr size_t DraftRecord = 12 + H * W, DraftBytes = 16 + UI::DraftLimit * DraftRecord + 4;
constexpr size_t TemplateBytes = 4 + 33 + 33 + DraftBytes + 4;
struct StorageWorkspace {
  uint8_t saveBytes[MaxRecord + 20], floorBuf[FloorBytes], floorBest[FloorBytes], draftBuf[DraftBytes],
      templateBuf[TemplateBytes];
  State check, a, b, probeState;
  GameData cg, ga, gb, probeGame;
  DraftFloor checkedDraft[UI::DraftLimit];
};
static MemoryOwner<StorageWorkspace> storageOwner;
static StorageWorkspace &workspace() {
  return storageOwner.get();
}
#ifdef ARDUINO_ARCH_ESP32
static bool memoryReady = false;
#else
static bool memoryReady = true;
#endif
static bool initializeGameMemory() {
  if (runtimeOwner.init() && storageOwner.init() && decodeWorkspace().init())
    return true;
  runtimeOwner.reset();
  storageOwner.reset();
  decodeWorkspace().reset();
  return false;
}
