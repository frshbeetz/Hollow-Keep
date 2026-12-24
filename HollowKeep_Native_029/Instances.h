#pragma once
// Included within hk. The save ceiling is the size of the flash volume.
// Allocation follows actual ownership, independently of the old 128-slot table.
constexpr size_t MaxRecord = 512 * 1024;
constexpr int InstanceWords = 32;
constexpr int InstanceBudget = (MaxRecord - 20000) / (InstanceWords * 4);
inline uint64_t freshId() {
#ifdef ARDUINO_ARCH_ESP32
  uint64_t n = uint64_t(esp_random()) << 32;
  n |= esp_random();
  return n ? n : 1;
#else
  static uint64_t state = 0x9e3779b97f4a7c15ULL;
  state ^= state << 13;
  state ^= state >> 7;
  state ^= state << 17;
  return state;
#endif
}
struct ItemCopy {
  uint16_t type = 0;
  uint8_t where = 0, known = 0, charge = 0, unbound = 0;
  uint8_t coating = 0, coatUses = 0;
  uint64_t uid = 0, origin = 0;
  char name[16] = {}, first[16] = {};
  uint32_t total = 0, kills = 0, bosses = 0, deepest = 0, level[14] = {};
};
template <class T> struct Buffer {
  T *data = nullptr;
  int size = 0, capacity = 0;
  Buffer() = default;
  Buffer(const Buffer &) = delete;
  Buffer &operator=(const Buffer &) = delete;
  ~Buffer() { clear(); }
  void clear() {
    for (int i = 0; i < size; i++)
      data[i].~T();
    releaseGameMemory(data, capacity * sizeof(T));
    data = nullptr;
    capacity = size = 0;
  }
  void swap(Buffer &b) {
    std::swap(data, b.data);
    std::swap(size, b.size);
    std::swap(capacity, b.capacity);
  }
  bool resize(int count) {
    if (count < 0 || count > InstanceBudget + 512)
      return false;
    if (count > capacity) {
      int cap = std::max(count, capacity + capacity / 2 + 4);
      T *next = static_cast<T *>(allocateGameMemory(sizeof(T) * cap));
      if (!next)
        return false;
      int old = size;
      for (int i = 0; i < old; i++)
        new (next + i) T(data[i]);
      clear();
      data = next;
      size = old;
      capacity = cap;
    }
    while (size > count)
      data[--size].~T();
    while (size < count) {
      new (data + size) T();
      size++;
    }
    return true;
  }
  T *begin() { return data; }
  T *end() { return size ? data + size : data; }
  const T *begin() const { return data; }
  const T *end() const { return size ? data + size : data; }
  T &operator[](int i) { return data[i]; }
  const T &operator[](int i) const { return data[i]; }
};
inline bool tracked(int id) {
  return id >= 0 && id < ItemCount && (items[id].magic || items[id].kind == 1);
}
inline int potionIndex(int id) { return id >= 0 && id < ItemCount ? items[id].potion : -1; }
constexpr const char *appearances[] = {
    "Cloudy draught",   "Foaming draught",  "Silver draught", "Inky draught",
    "Milky draught",    "Syrupy draught",   "Smoky draught",  "Speckled draught",
    "Oily draught",     "Layered draught",  "Fizzy draught",  "Pale draught",
    "Luminous draught", "Swirling draught", "Clear draught",  "Glittering draught"};
constexpr const char *blessings[] = {"Accuracy",   "Might",   "Flame",     "Frost",     "Storm",
                                     "Radiance",   "Venom",   "Binding",   "Silence",   "Mercy",
                                     "Protection", "Resolve", "Swiftness", "Banishment"};
constexpr const char *blessingInfo[] = {
    "attack",      "damage", "fire damage",  "cold and slow",      "lightning",
    "vs undead",   "poison", "paralyze",     "block magic",        "heal bearer",
    "armor class", "saves",  "extra strike", "repel lesser undead"};
constexpr const char *extras[] = {"Mushroom patch", "Alchemy table", "Crystal formation",
                                  "Enchanted mirror", "Offering bowl"};
constexpr const char *extraInfo[] = {
    "Pick a cap and choose who eats it later.", "Salvage a bottled draught or a field supply.",
    "Break off a valuable shard or draw mana from the seam.", "Glimpse the paths ahead and gain a veil.",
    "Offer a valuable for a party ward and renewed mana."};
inline int extraIndex(const char *k) {
  for (int i = 0; i < 5; i++)
    if (!strcmp(k, extras[i]))
      return i;
  return -1;
}
constexpr const char *potionText[] = {"Recover 10 HP.",
                                      "Recover 4 MP.",
                                      "Recover 25 HP.",
                                      "Recover 10 MP.",
                                      "Clear poison.",
                                      "Restore sight.",
                                      "End paralysis.",
                                      "Purge harmful conditions.",
                                      "+2 attack for six turns.",
                                      "+2 AC for six turns.",
                                      "Extra actions for four turns.",
                                      "Avoid attacks for four turns.",
                                      "Poison a drinker or a foe on contact.",
                                      "Corrosive damage on contact.",
                                      "May paralyze for two turns.",
                                      "Burns the drinker or ignites a foe."};
constexpr const char *utilityNames[] = {"Smelling salts", "Eye wash",     "Splint",
                                        "Herb poultice",  "Smoke pellet", "Guard seal"};
constexpr const char *utilityText[] = {
    "Revive a paralyzed ally.", "Wash away blindness.",           "Restore 8 HP.",
    "Draw out poison.",         "Conceal an ally for two turns.", "Ward an ally for four turns."};
