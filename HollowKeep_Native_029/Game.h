#pragma once
#include "AudioEvents.h"
#include "Engine.h"
#include "GameContent.h"
#include "DungeonDraft.h"
#include <cstdarg>
#include <cstdlib>
#include <new>
#include "Memory.h"
namespace hk {
constexpr int FeatureCount = sizeof(features) / sizeof(features[0]);
constexpr int SpellCount = sizeof(spells) / sizeof(spells[0]);
inline int itemId(const char *n) {
  for (int i = 0; i < ItemCount; i++)
    if (!strcmp(items[i].name, n))
      return i;
  return -1;
}
inline int spellId(const char *n) {
  for (int i = 0; i < SpellCount; i++)
    if (!strcmp(spells[i].name, n))
      return i;
  return -1;
}
constexpr const char *roles[] = {"Fighter", "Cleric", "Mage", "Thief"};
constexpr int stats[4][6] = {
    {15, 10, 10, 12, 14, 10}, {12, 10, 15, 10, 13, 12}, {9, 16, 12, 12, 12, 10}, {11, 12, 10, 16, 12, 13}};
constexpr int hd[] = {8, 6, 4, 4}, baseXP[] = {100, 90, 120, 80}, attackBase[] = {2, 1, 0, 1},
              saveBase[] = {14, 13, 15, 14};
inline int mod(int n) {
  return n <= 3 ? -3 : n <= 5 ? -2 : n <= 8 ? -1 : n <= 12 ? 0 : n <= 15 ? 1 : n <= 17 ? 2 : 3;
}
struct Member {
  uint32_t burning = 0, portrait = 0;
  uint32_t ability[6] = {};
  uint32_t role = 0, hp = 0, maxhp = 0, mp = 0, maxmp = 0, level = 1, xp = 0, weapon = 0, armor = 0,
           known[2] = {}, poison = 0, paralyzed = 0, ward = 0, bless = 0;
  char name[16] = {};
  uint32_t ring[2] = {0, 0}, neck = 0, haste = 0, veil = 0, mirror = 0, shield = 0;
  uint32_t copies[5] = {}, blind = 0, curse = 0, prayer = 0, protection = 0, ice = 0, acid = 0, water = 0,
           healing = 0;
};
inline int portraitId(const Member &p) {
  if (p.portrait >= 1 && p.portrait <= 32)
    return int(p.portrait);
  return int(p.role) * 8 + (!strcmp(p.name, "Elara") && p.role == 3 ? 5 : 1);
}
inline int ability(const Member &p, int i) { return p.ability[i] ? p.ability[i] : stats[p.role][i]; }
constexpr uint32_t NoGear = UINT32_MAX;
#include "Instances.h"
#include "Discovery.h"
struct GameFields {
  bool needsIndex = false;
  uint32_t legacyDepthBoundary=0; // zero: pre-282 record; otherwise old floor count + 1
  uint64_t recencyDomain = 0, recency = 0, origin = 0;
  uint16_t knowledge = 0;
  uint8_t appearance[16] = {};
  uint32_t discoveries = 0;
  void initialize(uint64_t seed) {
    origin = seed;
    for (int i = 0; i < 16; i++) {
      seed ^= seed << 13;
      seed ^= seed >> 7;
      seed ^= seed << 17;
      int j = seed % (i + 1);
      appearance[i] = appearance[j];
      appearance[j] = i;
    }
  }
  Member party[4];
  Member reserve[16];
  uint32_t gold = 60, treasure = 0, rng = 0x4e4b1234, won = 0, town = 1, stepsToFight = 12;
  uint32_t inventory[ItemCount] = {}, pawn[ItemCount] = {}, defeated[EncounterCount] = {},
           chest[ChestCount] = {}, found[ItemCount] = {}, monsters[30] = {}, used[FeatureCount] = {},
           unknown[ItemCount] = {}, charges[ItemCount] = {}, lore[FeatureCount] = {};
  uint32_t partial[16][3] = {}; // counts of bottles with 1, 2, 3 quarters
  uint64_t guidesSeen = 0, storiesSeen = 0;
  DraftFloor draft;
  uint32_t plateWeights[3] = {}, plateCopies[3] = {};
  uint16_t vendor[FeatureCount][4] = {};
};
struct GameData : GameFields {
  Buffer<ItemCopy> copies;
  GameData() { initialize(freshId()); }
  GameData(const GameData &) = delete;
  bool assign(const GameData &other) {
    if (this == &other)
      return true;
    if (!copies.resize(other.copies.size))
      return false;
    for (int i = 0; i < copies.size; i++)
      copies[i] = other.copies[i];
    static_cast<GameFields &>(*this) = other;
    return true;
  }
  GameData &operator=(const GameData &) = delete;
  void adopt(GameData &other) {
    static_cast<GameFields &>(*this) = other;
    copies.swap(other.copies);
    other.copies.clear();
  }
  bool space(int n) {
    for (auto &c : copies)
      if (!c.where && n > 0)
        n--;
    return copies.size + n <= InstanceBudget && (!n || copies.resize(copies.size + n));
  }
};
struct Foe {
  int id, hp, maxhp, stun;
  int silence, confuse, hd, ac, burn, slow;
  bool polymorphed;
  int poison;
  uint32_t poisonSource;
};
class Game {
public:
  Engine &e;
  int environment = 0;
  GameData g;
  int chosen[ItemCount] = {};
  const Encounter *encounterData = encounters;
  int encounterCount = EncounterCount;
  const ChestDef *chestData = chests;
  int chestCount = ChestCount;
  int difficulty() const { return e.depth ? int(std::min(e.depth, 100u)) - 1 : e.s.l; }
  char msg[480] = {};
  Foe foes[3] = {};
  int nfoes = 0, actor = 0, enc = -1, round = 1;
  bool enemyFirst = false, parry[4] = {}, extra[4] = {};
  Coord retreat = {-1, -1, -1};
  explicit Game(Engine &engine) : e(engine) {
    e.weights = g.plateWeights; e.usedFeatures=g.used;
    reset();
  }
  void say(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vsnprintf(msg, sizeof(msg), fmt, args);
    va_end(args);
    e.message = msg;
  }
  void append(const char *fmt, ...) {
    size_t len = strlen(msg);
    if (len >= sizeof(msg) - 1)
      return;
    va_list args;
    va_start(args, fmt);
    vsnprintf(msg + len, sizeof(msg) - len, fmt, args);
    va_end(args);
    e.message = msg;
  }
  uint32_t roll(int n) {
    g.rng ^= g.rng << 13;
    g.rng ^= g.rng >> 17;
    g.rng ^= g.rng << 5;
    return g.rng % n + 1;
  }
  void learn(Member &p, int i) { p.known[i / 32] |= uint32_t(1) << (i % 32); }
  bool knows(const Member &p, int i) const { return p.known[i / 32] & (uint32_t(1) << (i % 32)); }
  void create(int i, int r, const char *name) {
    if (g.party[i].name[0] && g.party[i].armor != NoGear && !g.party[i].copies[1])
      add(g.party[i].armor);
    for (auto ref : g.party[i].copies)
      if (ref && ref <= g.copies.size) {
        auto &c = g.copies[ref - 1];
        if (c.where == 3) {
          c.where = 1;
          g.inventory[c.type]++;
        }
      }
    Member p;
    p.role = r;
    snprintf(p.name, sizeof(p.name), "%s", name);
    p.portrait = portraitId(p);
    p.maxhp = hd[r] + mod(stats[r][4]) + 6;
    p.hp = p.maxhp;
    p.mp = p.maxmp = (r == 1 || r == 2) ? 3 : 0;
    p.weapon = p.armor = NoGear;
    if (r == 1)
      learn(p, spellId("Mend"));
    if (r == 2)
      learn(p, spellId("Ember"));
    g.party[i] = p;
  }
  bool recruitReserve(int r, const char *name) {
    if (!g.town || r < 0 || r > 3 || !name[0] || strlen(name) > 15)
      return false;
    for (auto &p : g.reserve)
      if (!p.name[0]) {
        p = Member();
        p.role = r;
        strcpy(p.name, name);
        for (auto &a : p.ability)
          a = roll(6) + roll(6) + roll(6);
        p.hp = p.maxhp = std::max(1, int(roll(hd[r])) + mod(ability(p, 4)));
        p.mp = p.maxmp = (r == 1 || r == 2) ? 3 : 0;
        p.weapon = p.armor = NoGear;
        if (r == 1)
          learn(p, spellId("Mend"));
        if (r == 2)
          learn(p, spellId("Ember"));
        return true;
      }
    return false;
  }
  bool swapReserve(int i, int j) {
    if (!g.town || i < 0 || i >= 4 || j < 0 || j >= 16 || !g.reserve[j].name[0])
      return false;
    std::swap(g.party[i], g.reserve[j]);
    return true;
  }
  bool dismissReserve(int j) {
    if (!g.town || j < 0 || j >= 16 || !g.reserve[j].name[0])
      return false;
    auto &p = g.reserve[j];
    for (int k = 0; k < ItemCount; k++) {
      uint32_t count = g.inventory[k];
      for (auto ref : p.copies)
        if (ref && ref <= g.copies.size && g.copies[ref - 1].where == 3 && g.copies[ref - 1].type == k)
          count++;
      if (!tracked(k)) {
        if (p.weapon == uint32_t(k))
          count++;
        if (p.armor == uint32_t(k))
          count++;
      }
      if (count > 999) {
        say("Inventory full; dismissal cancelled.");
        return false;
      }
    }
    for (auto ref : p.copies)
      if (ref && ref <= g.copies.size) {
        auto &c = g.copies[ref - 1];
        if (c.where == 3) {
          c.where = 1;
          g.inventory[c.type]++;
        }
      }
    for (int i = 0; i < 2; i++) {
      uint32_t id = i ? p.armor : p.weapon;
      if (id != NoGear && !tracked(id))
        g.inventory[id]++;
    }
    p = Member();
    return true;
  }
  void reset() {
    memset(chosen, 0, sizeof(chosen));
    g.~GameData();
    new (&g) GameData();
    g.draft.clear();
    const char *names[] = {"Aldric", "Theron", "Morwen", "Elara"};
    for (int i = 0; i < 4; i++) {
      create(i, i, names[i]);
      g.party[i].hp = g.party[i].maxhp = (i == 0 ? 20 : i == 1 ? 16 : i == 2 ? 12 : 15);
    }
    add(itemId("Healing potion"), 3);
    identify(itemId("Healing potion"));
    add(itemId("Bandage"), 2);
    add(itemId("Lockpick"), 3);
    for (int i = 0; i < chestCount; i++)
      g.chest[i] = (chestData[i].locked ? 1 : 0) | (chestData[i].trap ? 2 : 0);
    nfoes = 0;
  }
  bool magical(int id) const { return id >= 0 && id < ItemCount && items[id].magic; }
  bool cursed(int id) const {
    return id == itemId("Grief mace") || id == itemId("Shroud mail") || id == itemId("Ring of frailty") ||
           id == itemId("Necklace of sorrow");
  }
  int copyIndex(int id, int where = 1) const {
    if (id < 0 || id >= ItemCount)
      return -1;
    int k = chosen[id] - 1;
    if (k >= 0 && k < g.copies.size && g.copies[k].where == where && g.copies[k].type == id)
      return k;
    for (int i = 0; i < g.copies.size; i++)
      if (g.copies[i].where == where && g.copies[i].type == id)
        return i;
    return -1;
  }
  void selectCopy(int k) {
    if (k >= 0 && k < g.copies.size && g.copies[k].where)
      chosen[g.copies[k].type] = k + 1;
  }
  bool unknown(int id) const {
    if (id == WildCap)
      return !g.found[id];
    int pi = potionIndex(id);
    if (pi >= 0)
      return !(g.knowledge & (1u << pi));
    int k = copyIndex(id);
    return k >= 0 && !g.copies[k].known;
  }
  int charge(int id) const {
    int k = copyIndex(id);
    return k < 0 ? 0 : g.copies[k].charge;
  }
  void chargeBy(int id, int delta) {
    int k = copyIndex(id);
    if (k >= 0)
      g.copies[k].charge = std::max(0, std::min(int(items[id].power), int(g.copies[k].charge) + delta));
  }
  bool identify(int id) {
    if (id == WildCap) {
      bool fresh = unknown(id);
      g.found[id] = 1;
      return fresh;
    }
    int pi = potionIndex(id);
    if (pi >= 0) {
      if (!unknown(id))
        return false;
      g.knowledge |= 1u << pi;
      g.found[id] = 1;
      return true;
    }
    int k = copyIndex(id);
    if (k < 0 || g.copies[k].known)
      return false;
    g.copies[k].known = 1;
    g.found[id] = 1;
    return true;
  }
  const char *labelFor(int id, bool known) const {
    if (id < 0 || id >= ItemCount)
      return "?";
    if (known)
      return items[id].name;
    if (id == WildCap)
      return "Unidentified mushroom";
    if (potionIndex(id) >= 0)
      return appearances[g.appearance[potionIndex(id)]];
    switch (items[id].kind) {
    case 1:
      return "Unidentified weapon";
    case 2:
      return "Unidentified armor";
    case 6:
      return "Unidentified ring";
    case 7:
      return "Unidentified necklace";
    case 8:
      return strstr(items[id].name, "Staff") ? "Unidentified staff" : "Unidentified wand";
    default:
      return items[id].name;
    }
  }
  const char *itemLabel(int id) const { return labelFor(id, !unknown(id)); }
  void displayLabel(int id, char *out, size_t len) const {
    if (items[id].kind == 5) {
      auto &sp = spells[items[id].spell];
      snprintf(out, len, "%s - %cL%d", items[id].name, sp.school[0], sp.level);
    } else
      snprintf(out, len, "%s", itemLabel(id));
  }
  void lootSummary(const uint32_t *before, int torches, uint32_t gold) {
    bool any = false;
    say("Found:");
    if (g.treasure > gold) {
      append(" %lu G", (unsigned long)(g.treasure - gold));
      any = true;
    }
    if (e.s.torches > torches) {
      append("%s %d Torch", any ? "," : "", e.s.torches - torches);
      any = true;
    }
    for (int i = 0; i < ItemCount; i++)
      if (g.inventory[i] > before[i]) {
        char b[62];
        displayLabel(i, b, sizeof(b));
        append("%s %lu %s", any ? "," : "", (unsigned long)(g.inventory[i] - before[i]),
               magical(i) ? labelFor(i, false) : b);
        any = true;
      }
    if (!any)
      say("Nothing else remains.");
    else
      append(".");
  }
  int newCopy(int id, bool known = false) {
    if (!tracked(id) || g.inventory[id] >= 999 || !g.space(1)) {
      say("No room for another item.");
      return -1;
    }
    known |= !magical(id);
    for (int i = 0; i < g.copies.size; i++)
      if (!g.copies[i].where) {
        auto &c = g.copies[i];
        c = ItemCopy();
        c.uid = freshId();
        c.origin = g.origin;
        if (!g.town && items[id].kind == 1)
          c.deepest = e.depth ? e.depth : e.s.l + 1;
        c.type = id;
        c.where = 1;
        c.known = known;
        int minimum = 2;
        const char *n = items[id].name;
        if (!strcmp(n, "Staff of Digging"))
          minimum = 4;
        else if (!strcmp(n, "Wand of Polymorph"))
          minimum = 1;
        else if (!strcmp(n, "Wand of Light") || !strcmp(n, "Staff of Healing") ||
                 !strcmp(n, "Staff of Ward") || !strcmp(n, "Staff of Silence"))
          minimum = 3;
        c.charge =
            items[id].kind == 8 ? minimum - 1 + roll(std::max(1, int(items[id].power) - minimum + 1)) : 0;
        g.inventory[id]++;
        if (known)
          g.found[id] = 1;
        return i;
      }
    say("Magic item capacity reached.");
    return -1;
  }
  bool roomFor(int id, int n) const {
    return id == itemId("Torch") ? e.s.torches + n <= 255 : g.inventory[id] + n <= 999;
  }
  bool add(int id, int n = 1) {
    if (id < 0 || id >= ItemCount || n < 1 || n > 999)
      return false;
    if (items[id].kind == 9) {
      int wanted = id == itemId("Unmarked blade") ? 1 : 2, count = 0;
      for (int i = 0; i < ItemCount; i++)
        if (items[i].kind == wanted && magical(i) && roll(++count) == 1)
          id = i;
    }
    if (id == itemId("Torch")) {
      if (e.s.torches + n > 255)
        return false;
      e.s.torches += n;
      g.found[id] = 1;
      return true;
    }
    if (g.inventory[id] + n > 999)
      return false;
    if (tracked(id)) {
      if (!g.space(n)) {
        say("No room for treasure.");
        return false;
      }
      for (int i = 0; i < n; i++)
        if (newCopy(id) < 0)
          return false;
    } else {
      g.inventory[id] += n;
      if (!unknown(id))
        g.found[id] = 1;
    }
    return true;
  }
#include "Treasures.h"
  void describeItem(int id, char *out, size_t n) const {
    if(id==itemId("Empty flask")){snprintf(out,n,"Bottle a magical fountain. Recovered when a potion is drained.");return;}
    if (id == WildCap) {
      snprintf(out, n, "Eat: pass a Constitution save to heal 6 HP. Failure causes poison.");
      return;
    }
    auto &d = items[id];
    const char *name = d.name;
    if (d.kind == 1)
      snprintf(out, n, "1d%d %s / %s / %s hit %+d / pierce %d / AC %+d / %s%s%s%s%s", d.power,
               d.damage == 1   ? "blunt"
               : d.damage == 2 ? "piercing"
                               : "slashing",
               d.reach == 1   ? "reach"
               : d.reach == 2 ? "ranged"
                              : "front",
               d.reach == 2 || d.finesse ? "DEX" : "STR", d.attack, d.penetration, d.defense,
               d.mask & 1 ? "F" : "", d.mask & 2 ? "C" : "", d.mask & 4 ? "M" : "", d.mask & 8 ? "T" : "",
               cursed(id) ? " cursed"
               : d.magic  ? " magical"
                          : "");
    else if (d.potion >= 0)
      snprintf(out, n, "%s%s", potionText[d.potion], d.potion>=12?" Coat: 1/4 bottle, 6 uses.":"");
    else if (d.kind == 10)
      snprintf(out, n,
               "A relic worth %u G to Osric. Sacrifice at an offering bowl for protection and mana.",
               d.price / 2);
    else if (utility(id) >= 0)
      snprintf(out, n, "%s", utilityText[utility(id)]);
    else if (d.kind == 2)
      snprintf(out, n, "Armor class: %+d. %s", d.power,
               cursed(id) ? "Cursed." : "A barrier between flesh and steel.");
    else if (d.kind == 4 || d.kind == 5)
      snprintf(out, n, "%s level %d. %s %s", spells[d.spell].school, spells[d.spell].level,
               d.kind == 5 ? "Teaches an eligible caster."
                           : "Single-use spell; thief or appropriate caster.",
               spells[d.spell].description);
    else if (d.kind == 6 || d.kind == 7) {
      Member p;
      p.ring[0] = id + 1;
      snprintf(out, n, "AC %+d; attack %+d; saves %+d. %s", jewelBonus(p, 0), jewelBonus(p, 1),
               jewelBonus(p, 2), cursed(id) ? "Cursed." : "Old magic lingers in its setting.");
    } else if (d.kind == 8)
      snprintf(out, n, "Charged implement. %s %s",
               d.spell >= 0              ? spells[d.spell].description
               : strstr(name, "Digging") ? "Opens a diggable wall ahead."
                                         : "Its power is treacherous.",
               "Recharge with arcane magic.");
    else
      snprintf(out, n, "%s",
               !strcmp(name, "Bandage")
                   ? "Restores up to 5 HP to a living ally. Clean linen for the wounded."
               : !strcmp(name, "Lockpick")   ? "Used to attempt opening locked containers."
               : !strcmp(name, "Bronze key") ? "Used to unlock a container."
               : !strcmp(name, "Torch")      ? "Illuminates dark passages for a limited duration."
                                             : "An object of uncertain provenance.");
  }
  int jewelBonus(const Member &p, int stat) const {
    int n = 0;
    for (auto k : {p.ring[0], p.ring[1], p.neck})
      if (k) {
        int id = k - 1;
        const char *name = items[id].name;
        if (stat == 0)
          n += items[id].power;
        else if (stat == 1) {
          n += items[id].attack;
          if (!strcmp(name, "Ring of blades") || !strcmp(name, "Amber necklace"))
            n += 2;
          if (!strcmp(name, "Ring of frailty"))
            n--;
          if (!strcmp(name, "Necklace of sorrow"))
            n -= 2;
        } else {
          n += items[id].saves;
          if (!strcmp(name, "Ring of resolve") || !strcmp(name, "Moonstone necklace"))
            n += 2;
          if (!strcmp(name, "Amber necklace"))
            n++;
          if (!strcmp(name, "Necklace of sorrow"))
            n -= 2;
        }
      }
    return n;
  }
  uint32_t doseCount(int id, int q=4) const {
    if(id<0 || id>=ItemCount || q<1 || q>4) return 0;
    int a=potionIndex(id);
    if(a<0) return q==4?g.inventory[id]:0;
    auto &b=g.partial[a];
    return q<4?b[q-1]:g.inventory[id]-b[0]-b[1]-b[2];
  }
  int pickDose(int id,int q=0) const {
    if(q) return doseCount(id,q)?q:0;
    for(int i=1;i<=4;i++) if(doseCount(id,i)) return i;
    return 0;
  }
  bool removeDose(int id,int q) {
    int a=potionIndex(id);
    if(a<0 || !doseCount(id,q)) return false;
    if(q<4) --g.partial[a][q-1];
    --g.inventory[id]; return true;
  }
  bool take(int id) {
    if (id < 0 || id >= ItemCount || !doseCount(id))
      return false;
    if (tracked(id)) {
      int k = copyIndex(id);
      if (k < 0)
        return false;
      g.copies[k] = ItemCopy{};
    }
    --g.inventory[id];
    return true;
  }
  bool alive() const {
    for (auto &p : g.party)
      if (p.hp)
        return true;
    return false;
  }
  int front(int i) const { return (g.party[0].hp || g.party[1].hp) ? i < 2 : i >= 2; }
  bool fightOK(int i) const {
    return g.party[i].hp && !g.party[i].paralyzed &&
           (front(i) || (g.party[i].weapon != NoGear && items[g.party[i].weapon].reach));
  }
  int armor(const Member &p) const {
    return 10 + blessing(p, 10) + (p.weapon == NoGear ? 0 : items[p.weapon].defense) + mod(ability(p, 3)) +
           (p.armor == NoGear ? 0 : items[p.armor].power) + (p.protection ? 2 : 0) + (p.shield ? 3 : 0) +
           jewelBonus(p, 0);
  }
  bool hit(int bonus, int ac) {
    int r = roll(20);
    return r == 20 || (r != 1 && r + bonus >= ac);
  }
  void hurt(Member &p, int n) { bool living=p.hp!=0; p.hp = n >= int(p.hp) ? 0 : p.hp - n; if(living&&!p.hp)sound(SoundEvent::Death); }
  void heal(Member &p, int n) {
    if (p.hp)
      p.hp = std::min(p.maxhp, p.hp + n);
  }
  bool save(const Member &p, int stat) {
    return int(roll(20)) + blessing(p, 11) + jewelBonus(p, 2) + (p.prayer ? 2 : 0) >=
           std::max(5, saveBase[p.role] - int(p.level) + 1 - mod(ability(p, stat)));
  }
  int thief() const {
    for (int i = 0; i < 4; i++)
      if (g.party[i].role == 3 && g.party[i].hp && !g.party[i].paralyzed)
        return i;
    return -1;
  }
  int skill(int i, bool lock) const {
    return std::min(95, 45 + 10 * (int(g.party[i].level) - 1) + 5 * mod(ability(g.party[i], 3)) +
                            (lock ? 5 : 0));
  }
  int chestHere() const {
    for (int i = 0; i < chestCount; i++)
      if (eq(e.here(), chestData[i].at) && !(g.chest[i] & 8))
        return i;
    return -1;
  }
  bool spent(Coord c) const {
    for (int i = 0; i < chestCount; i++)
      if (eq(c, chestData[i].at) && (g.chest[i] & 8))
        return true;
    return false;
  }
  bool chestAction(int i, int a) {
    if (i < 0 || i >= chestCount || g.chest[i] & 8)
      return false;
    auto &state = g.chest[i];
    int t = thief();
    if (a == 0) {
      state |= 4;
      say("%s, %s.", state & 1 ? "Locked" : "Unlocked", state & 2 ? "trapped" : "no trap");
    } else if (a == 1) {
      if (!(state & 4) || t < 0) {
        say("Inspect first; a living thief is required.");
        return false;
      }
      if (!(state & 2)) {
        say("No trap.");
        return false;
      }
      state &= ~2u;
      if (int(roll(100)) <= skill(t, false))
        say("Trap disarmed.");
      else {
        int dmg = save(g.party[t], 3) ? 4 : 8;
        hurt(g.party[t], dmg);
        sound(SoundEvent::Trap);
        say("Disarm failed! %s takes %d damage.", g.party[t].name, dmg);
      }
    } else if (a == 2 || a == 3) {
      if (!(state & 1)) {
        say("Already unlocked.");
        return false;
      }
      if (a == 3 && t < 0) {
        say("A living thief is required.");
        return false;
      }
      if (!take(itemId(a == 2 ? "Bronze key" : "Lockpick"))) {
        say("No %s.", a == 2 ? "key" : "lockpicks");
        return false;
      }
      if (a == 2 || int(roll(100)) <= skill(t, true)) {
        state &= ~1u;
        say("The lock opens.");
      } else
        say("Lockpick breaks.");
    } else if (a == 4) {
      if (state & 1) {
        say("The chest is locked.");
        return false;
      }
      auto &def = chestData[i];
      int need = 0;
      for (int j = 0; j < def.n; j++)
        if (tracked(def.ids[j]) || items[def.ids[j]].kind == 9)
          need += def.counts[j];
      for (int j = 0; j < def.n; j++)
        if (!roomFor(def.ids[j], def.counts[j])) {
          say("Pack full. Make room before opening.");
          return false;
        }
      if (!g.space(need + 1)) {
        say("No room for treasure.");
        return false;
      }
      if (state & 2) {
        sound(SoundEvent::Trap);
        for (auto &p : g.party)
          if (p.hp) {
            hurt(p, save(p, 3) ? 4 : 8);
            break;
          }
      }
      uint32_t before[ItemCount];
      memcpy(before, g.inventory, sizeof(before));
      uint32_t gold = g.treasure;
      int torches = e.s.torches;
      auto &c = chestData[i];
      state = 8;
      sound(SoundEvent::Chest);
      g.treasure += c.gold;
      for (int j = 0; j < c.n; j++)
        add(c.ids[j], c.counts[j]);
      if (e.depth || roll(100) <= 30)
        add(loot(c.trap ? Trapped : c.locked ? Locked : Ordinary));
      lootSummary(before, torches, gold);
    }
    return true;
  }
  void tick() {
    for (auto &p : g.party) {
      if (p.burning) {
        hurt(p, 2);
        p.burning--;
      }
      if (p.poison) {
        hurt(p, 1);
        p.poison--;
      }
      if (p.healing) {
        heal(p, 2);
        p.healing--;
      }
      if (p.prayer)
        p.prayer--;
      if (p.protection)
        p.protection--;
      if (p.ice)
        p.ice--;
      if (p.acid)
        p.acid--;
      if (p.water)
        p.water--;
      if (p.ward)
        p.ward--;
      if (p.bless)
        p.bless--;
      if (p.haste)
        p.haste--;
      if (p.veil)
        p.veil--;
      if (p.shield)
        p.shield--;
    }
  }
  bool combat() const { return nfoes > 0; }
  Foe makeFoe(int id, int hp) const {
    hp = std::max(1, (hp * 14 + 9) / 10);
    int hdv = 3 + (e.depth ? std::min(18, difficulty() / 2) : difficulty()),
        acv = 13 + (e.depth ? std::min(12, difficulty() / 3) : difficulty());
    if (id >= 18) {
      static const int traits[][3] = {{2, 1, 2}, {4, 0, 0},  {6, -1, -1}, {-1, 1, 1},
                                      {1, 0, 3}, {-2, 2, 0}, {0, 1, 1},   {8, 1, -2},
                                      {6, 0, 4}, {3, 2, 2},  {-1, 1, 3},  {2, 2, 1}};
      auto &t = traits[id - 18];
      hp = std::max(1, hp + t[0]);
      hdv += t[1];
      acv += t[2];
    }
    return {id, hp, hp, 0, 0, 0, hdv, acv, 0, 0, false, 0, 0};
  }
  bool undead(int id) const {
    return id == 19 || id == 21 || id == 1 || id == 5 || id == 6 || id == 8 || id == 9 || id == 10;
  }
  bool humanoid(int id) const {
    return id == 18 || id == 23 || id == 29 || id == 7 || id == 8 || id == 9 || id == 10 || id == 11 ||
           id == 17;
  }
  uint32_t threshold(const Member &p) const {
    if (e.depth && p.level > 4) {
      uint32_t k = p.level - 4;
      return baseXP[p.role] * (8 + 5 * k + 2 * k * k);
    }
    return uint32_t(baseXP[p.role]) * (1u << (p.level - 1));
  }
  void start(int idx, Coord prev) {
    enc = idx;
    retreat = prev;
    round = 1;
    memset(parry, 0, sizeof(parry));
    memset(extra, 0, sizeof(extra));
    if (idx >= 0) {
      auto &c = encounterData[idx];
      nfoes = c.n;
      for (int i = 0; i < nfoes; i++)
        foes[i] = makeFoe(c.ids[i], c.hp[i]);
    } else {
      nfoes = 1;
      int id = std::min(8, difficulty() * 2 + int(roll(3)) - 1);
      int hp = 7 + difficulty() * 3;
      foes[0] = makeFoe(id, hp);
    }
    for (int i = 0; i < nfoes; i++)
      g.monsters[foes[i].id] = 1;
    int a = roll(6), b = roll(6);
    enemyFirst = b > a;
    actor = 0;
    say("%s approaches. Surprise %d-%d.", monsterNames[foes[0].id], a, b);
    bool major=false;for(int i=0;i<nfoes;++i)major|=boss(foes[i].id);
    sound(major?SoundEvent::GreaterEncounter:SoundEvent::Encounter);
    if (enemyFirst)
      enemyTurn();
    while (actor < 4 && !g.party[actor].hp)
      actor++;
    if (actor == 4)
      actor = 0;
  }
  bool afterMove(Coord prev) {
    depthHistory();
    tick();
    bool pit = !e.depth && eq(e.here(), {3, 21, 12});
    if (e.depth)
      for (auto &f : e.fixtures())
        if (eq(f.at, e.here()) && !strcmp(f.kind, "Pit"))
          pit = true;
    if (pit) {
      discover("Pit");
      sound(SoundEvent::Trap);
      for (auto &p : g.party)
        if (p.hp)
          hurt(p, save(p, 3) ? 2 : 6);
      say("The party stumbles into a pit trap!");
    }
    if (!alive())
      return false;
    for (int i = 0; i < encounterCount; i++)
      if (!g.defeated[i] && eq(e.here(), encounterData[i].at)) {
        start(i, prev);
        return true;
      }
    if (g.stepsToFight > 0)
      --g.stepsToFight;
    if (!g.stepsToFight) {
      g.stepsToFight = 10 + roll(8);
      if (roll(3) == 1) {
        start(-1, prev);
        return true;
      }
    }
    return false;
  }
  void enemyTurn() {
    bool audibleHit=false;
    for (int i = 0; i < nfoes; i++) {
      auto &f = foes[i];
      if (f.hp <= 0)
        continue;
      if (f.poison) {
        f.hp -= 2;
        f.poison--;
        if (f.hp <= 0) {
          credit(f.poisonSource, f.id);
          continue;
        }
      }
      if (!f.burn && (f.id == 20 || f.id == 25) && f.hp > 0 && round % 2 == 0)
        f.hp = std::min(f.maxhp, f.hp + 2);
      if (f.burn) {
        f.burn--;
        f.hp -= 2;
        append(" %s burns.", monsterNames[f.id]);
      }
      if (f.hp <= 0)
        continue;
      bool slow = f.slow > 0, silenced = f.silence > 0, confused = f.confuse > 0;
      if (f.slow)
        f.slow--;
      if (f.silence)
        f.silence--;
      if (f.confuse)
        f.confuse--;
      if (f.stun) {
        f.stun--;
        continue;
      }
      if (confused && roll(2) == 1) {
        for (int j = 0; j < nfoes; j++)
          if (j != i && foes[j].hp > 0) {
            foes[j].hp -= 4;
            break;
          }
        continue;
      }
      int targets[4], n = 0;
      for (int k = 0; k < 4; k++)
        if (g.party[k].hp && front(k) && !g.party[k].veil)
          targets[n++] = k;
      if (!n) {
        for (int k = 0; k < 4; k++)
          if (g.party[k].hp && !g.party[k].veil)
            targets[n++] = k;
      }
      if (!n)
        continue;
      int k = targets[roll(n) - 1];
      auto &p = g.party[k];
      int dmg = 0;
      if (!silenced && (f.id == 6 || f.id == 9 || f.id == 10 || f.id == 21 || f.id == 23 || f.id == 29) &&
          round % 3 == 0) {
        if (!save(p, 2))
          dmg = p.water ? 2 : 5;
      } else if (hit(f.hd - (slow ? 2 : 0), armor(p) + (p.haste ? 2 : 0) + (p.ward ? 2 : 0) -
                                                (p.acid ? 2 : 0) - (p.curse ? 2 : 0)))
        dmg = roll(7) + 1 + (e.depth ? difficulty() / 4 : 0);
      if ((f.id == 18 || f.id == 24 || f.id == 27) && hit(f.hd - (slow ? 2 : 0), armor(p)))
        dmg += roll(4);
      if (!dmg)
        continue;
      if (p.mirror) {
        p.mirror--;
        append(" %s image shatters.", p.name);
        continue;
      }
      if (parry[k])
        dmg = std::max(1, dmg / 2);
      hurt(p, dmg);
      audibleHit=true;
      if (f.id == 19 || f.id == 22 || f.id == 28)
        f.hp = std::min(f.maxhp, f.hp + dmg / 2);
      append(" %s takes %d.", p.name, dmg);
      if (!p.hp)
        continue;
      int cond = f.id == 21 && !silenced                   ? 4
                 : f.id == 23 && !silenced                 ? 3
                 : f.id == 29 && !silenced                 ? 2
                 : (f.id == 2 || f.id == 12 || f.id == 14) ? 1
                 : (f.id == 3 || f.id == 16)               ? 2
                 : (f.id == 4 || f.id == 7 || f.id == 13)  ? 3
                 : (f.id == 5 || f.id == 8 || f.id == 15)  ? 4
                                                           : 0;
      if (cond && !save(p, 2)) {
        if (cond == 1 && !p.poison) {
          p.poison = 6;
          append(" Poisoned.");
        } else if (cond == 2 && !p.paralyzed) {
          p.paralyzed = 1;
          append(" Paralyzed.");
        } else if (cond == 3 && !p.blind) {
          p.blind = 1;
          append(" Blinded.");
        } else if (cond == 4 && !p.curse) {
          p.curse = 1;
          append(" Cursed.");sound(SoundEvent::Curse);
        }
      }
    }
    if(audibleHit)sound(SoundEvent::Hurt);
    memset(parry, 0, sizeof(parry));
  }
  bool victory() {
    for (int i = 0; i < nfoes; i++)
      if (foes[i].hp > 0)
        return false;
    int xp = enc < 0 ? 3 + 2 * difficulty() : 12 + 6 * difficulty(),
        gold = enc < 0 ? 6 + 2 * difficulty() : 20 + 4 * difficulty() + 5 * (nfoes - 1);
    if (e.depth) {
      xp = (18 + 11 * difficulty()) * (enc >= 0 ? 2 : 1);
      gold = enc >= 0 ? 18 + 4 * difficulty() : 6 + difficulty();
    } else if (enc < 0)
      xp = 3;
    if (enc >= 0) {
      g.defeated[enc] = 1;
      if (!e.depth && eq(encounterData[enc].at, {3, 22, 15}))
        g.won = 1;
    }
    g.gold += gold;
    int reward = -1;
    bool guardian = false;
    for (int i = 0; i < nfoes; i++)
      guardian |= boss(foes[i].id);
    if (guardian || roll(100) <= (enc < 0 ? 6 : 12)) {
      int id = loot(guardian ? Boss : Ordinary);
      if (add(id))
        reward = id;
    }
    for (auto &p : g.party)
      if (p.hp)
        p.xp += xp;
    nfoes = 0;
    sound(guardian?SoundEvent::Level:SoundEvent::Victory);
    if(reward>=0)sound(SoundEvent::Treasure);
    say(!e.depth && g.won && enc >= 0 && eq(encounterData[enc].at, {3, 22, 15})
            ? "The final guardian falls. The Hollow falls silent."
            : "Victory! %d gold, %d XP each.",
        gold, xp);
    if (reward >= 0)
      append(" Found: %s.", magical(reward) ? labelFor(reward, false) : itemLabel(reward));
    return true;
  }
  void finish() {
    if (victory())
      return;
    if (g.party[actor].hp && !g.party[actor].paralyzed && g.party[actor].haste && !extra[actor]) {
      extra[actor] = true;
      append(" Haste: extra action.");
      return;
    }
    for (int i = actor + 1; i < 4; i++)
      if (g.party[i].hp) {
        actor = i;
        return;
      }
    if (enemyFirst) {
      tick();
      round++;
      if (alive())
        enemyTurn();
    } else {
      enemyTurn();
      tick();
      round++;
    }
    if (victory())
      return;
    memset(extra, 0, sizeof(extra));
    for (int i = 0; i < 4; i++)
      if (g.party[i].hp) {
        actor = i;
        return;
      }
    actor = 0;
    if (!alive())
      say("Your party has fallen.");
    else
      say("The party is unable to act. Wait.");
  }
  bool attack(int target) {
    if (!combat() || !fightOK(actor) || target < 0 || target >= nfoes || foes[target].hp <= 0)
      return false;
    auto &p = g.party[actor];
    auto &f = foes[target];
    auto *coated=p.copies[0]? &g.copies[p.copies[0]-1]:nullptr;
    int prior=coated?coated->coatUses:0;
    int dmg = strike(p, f);
    bool again = f.hp > 0 && proc(p, 12);
    if (again)
      dmg += strike(p, f);
    say("%s %s for %d damage.", p.name, again ? "strikes twice" : dmg ? "hits" : "misses", dmg);
    sound(p.weapon!=NoGear&&items[p.weapon].reach==2?SoundEvent::Ranged:dmg?SoundEvent::Hit:SoundEvent::Miss);
    if(coated && prior!=coated->coatUses) append(" Coating: %u left.",unsigned(coated->coatUses));
    finish();
    return true;
  }
  void guard() {
    if (!combat() || !g.party[actor].hp || g.party[actor].paralyzed)
      return;
    parry[actor] = true;
    say("%s parries.", g.party[actor].name);
    finish();
  }
  void flee() {
    if (!combat())
      return;
    auto &p = g.party[actor];
    Coord d = retreat;
    if (!valid(d) || d.l != e.s.l || abs(d.x - e.s.x) + abs(d.y - e.s.y) != 1 || e.blocked(d.x, d.y)) {
      d = {-1, -1, -1};
      for (int i = 0; i < 4; i++)
        if (!e.blocked(e.s.x + dx[i], e.s.y + dy[i])) {
          d = {e.s.l, e.s.x + dx[i], e.s.y + dy[i]};
          break;
        }
    }
    if (valid(d) && int(roll(20)) + mod(ability(p, 3)) >= 11) {
      e.s.x = d.x;
      e.s.y = d.y;
      e.observe();
      nfoes = 0;
      say("The party retreats one tile.");
    } else {
      say("Escape failed!");
      finish();
    }
  }
  bool supported(int s) const { return s >= 0 && s < SpellCount; }
  bool castOK(int who, int s, int scroll = -1) const {
    if (!supported(s) || who < 0 || who > 3 || (combat() && who != actor))
      return false;
    auto &p = g.party[who];
    if (!p.hp || p.paralyzed)
      return false;
    if (scroll >= 0) {
      if (scroll >= ItemCount || !g.inventory[scroll] || !(items[scroll].mask & (1 << p.role)))
        return false;
      if (items[scroll].spell != s || (items[scroll].kind != 4 && items[scroll].kind != 8))
        return false;
      if (items[scroll].kind == 8 && (!charge(scroll) || unknown(scroll)))
        return false;
    } else if (!knows(p, s) || p.mp < uint32_t(spells[s].level))
      return false;
    const char *t = spells[s].target;
    if (g.town && !strcmp(t, "field") && s != 7)
      return false;
    return combat() ? (strcmp(t, "field") && strcmp(t, "unknown") && strcmp(t, "implement"))
                    : (strcmp(t, "foe") && strcmp(t, "group"));
  }
  bool cast(int who, int s, int target, int scroll = -1) {
    if (!castOK(who, s, scroll))
      return false;
    auto &p = g.party[who];
    const char *n = spells[s].name;
    const char *t = spells[s].target;
    bool foe = !strcmp(t, "foe"), group = !strcmp(t, "group"), unknown = !strcmp(t, "unknown"),
         implement = !strcmp(t, "implement");
    if (foe && (target < 0 || target >= nfoes || foes[target].hp <= 0))
      return false;
    if (unknown && (target < 0 || target >= ItemCount || !g.inventory[target] || !this->unknown(target)))
      return false;
    if (implement &&
        (target < 0 || target >= ItemCount || !g.inventory[target] || items[target].kind != 8 ||
         this->unknown(target) || charge(target) >= items[target].power))
      return false;
    if (!foe && !group && !unknown && !implement && (target < 0 || target > 3))
      return false;
    auto &a = g.party[(foe || group || unknown || implement) ? who : target];
    if (!strcmp(t, "ally") && !a.hp)
      return false;
    if (!strcmp(t, "dead") && a.hp)
      return false;
    if (s == 32 && !humanoid(foes[target].id)) {
      say("Not a humanoid.");
      return false;
    }
    if (g.town && !strcmp(t, "field") && s != 7) {
      say("Use this in the dungeon.");
      return false;
    }
    if (s == 10) {
      int c = chestHere(), x = e.s.x + dx[e.s.facing], y = e.s.y + dy[e.s.facing];
      if (c >= 0 && (g.chest[c] & 1))
        g.chest[c] &= ~1u;
      else if (e.tile(x, y) == '+')
        e.reveal({e.s.l, x, y});
      else {
        say("Nothing to unlock.");
        return false;
      }
    }
    Member before=a;
    Foe prior[8]={}; for(int i=0;i<nfoes;i++)prior[i]=foes[i];
    if (scroll >= 0) {
      if (items[scroll].kind == 8)
        chargeBy(scroll, -1);
      else
        take(scroll);
    } else
      p.mp -= spells[s].level;
    sound(!strcmp(spells[s].school,"Divine")?SoundEvent::Divine:(s==0||s==1||s==2||s==13||s==16)?SoundEvent::Elemental:SoundEvent::Arcane);
    int b = mod(ability(p, !strcmp(spells[s].school, "Divine") ? 2 : 1));
    auto resist = [&](const Foe &f) { return savesAgainst(f, b); };
    auto damage = [&](Foe &f, int n) {
      f.hp -= element(f.id,
                      s == 0 || s == 13   ? 2
                      : s == 1 || s == 16 ? 3
                      : s == 2            ? 4
                                          : -1,
                      std::max(1, n + b + (e.depth ? 2 * std::max(0, int(p.level) - 4) : 0)));
    };
    int resisted=0,immune=0;
    if (foe) {
      auto &f = foes[target];
      int d = s == 2 ? 11 : s == 25 ? 10 : s == 5 ? 5 : s == 0 ? 7 : 6;
      if (s == 25 && undead(f.id))
        d += 4;
      if (s == 19) {
        if (boss(f.id) || resist(f)){
          resisted++;damage(f, 12);
        }
        else
          f.hp = 0;
      } else if (s == 20) {
        if(f.id==10||f.id==17)immune++;
        else if(!f.polymorphed && resist(f))resisted++;
        else if (!f.polymorphed) {
          f.polymorphed = true;
          f.hp = std::max(1, f.hp / 2);
          f.hd = std::max(1, f.hd / 2);
          f.ac = std::max(8, f.ac - 3);
        }
      } else if (s == 32) {
        if(bindProof(f.id))immune++;else if(resist(f))resisted++;else f.stun=3;
      } else if (s == 34)
        f.silence = 4;
      else {
        damage(f, d);
        if (s == 0 && element(f.id, 2, 1) && !resist(f))
          f.burn = 2;
        else if (s == 1 && !resist(f))
          f.slow = 2;
      }
    } else if (group) {
      for (int i = 0; i < nfoes; i++) {
        auto &f = foes[i];
        if (f.hp <= 0)
          continue;
        if (s == 13 || s == 16) {
          damage(f, s == 13 ? 12 : 15);
          if (s == 16)
            f.slow = 3;
          continue;
        }
        if (s == 30 && !undead(f.id)){immune++;continue;}
        if (s == 4 && f.hd > 4){immune++;continue;}
        if (resist(f)){resisted++;continue;}
        if (s == 17)
          f.confuse = 2;
        else if (s == 30 && f.hd <= 3)
          f.hp = 0;
        else if (!bindProof(f.id))
          f.stun = 2;
        else immune++;
      }
    } else if (s == 22) {
      identify(target);
      say("%s casts %s. Revealed: %s.",p.name,n,items[target].name);
      return true;
    } else if (s == 21) {
      chargeBy(target, 2);
    } else if (s == 7) {
      int count = 0;
      for (int i = 0; i < ItemCount; i++)
        if (identifiableStack(i) && this->unknown(i))
          count += g.inventory[i];
      for (auto &c : g.copies)
        if (c.where == 1 && !c.known)
          count++;
      say("%s casts %s. %d unidentified items.",p.name,n,count);
      return true;
    } else if (s == 18) {
      e.s.l = 0;
      e.s.x = e.depth ? e.featureData[0].at.x : 1;
      e.s.y = e.depth ? e.featureData[0].at.y : 8;
      e.s.facing = 1;
      e.observe();
    } else if (s == 23 || s == 33 || s == 26) {
      heal(a, s == 26 ? 10 : s == 23 ? 6 + b : 14 + b);
      if (s == 26)
        a.burning = a.poison = a.paralyzed = a.blind = a.curse = 0;
    } else if (s == 37) {
      a.hp = std::max(1u, a.maxhp / 2);
      a.mp = 0;
      a.burning = a.poison = a.paralyzed = a.blind = a.curse = a.ward = a.bless = a.haste = a.veil =
          a.mirror = a.shield = a.prayer = a.protection = a.ice = a.acid = a.water = a.healing = 0;
    } else if (s == 29)
      a.poison = 0;
    else if (s == 6 || s == 31) {
      e.s.torch = 24;
      e.observe();
    } else if (s == 27 || s == 35) {
      for (auto &k : g.party)
        if (k.hp) {
          if (s == 35)
            k.prayer = 5;
          else
            k.bless = 5;
        }
    } else if (s == 8)
      a.shield = 4;
    else if (s == 11 || s == 36)
      a.veil = 3;
    else if (s == 12)
      a.mirror = 2;
    else if (s == 14)
      a.haste = 3;
    else if (s == 15)
      a.burning = a.poison = a.paralyzed = a.blind = a.curse = a.ward = a.bless = a.haste = a.veil =
          a.mirror = a.shield = a.prayer = a.protection = a.ice = a.acid = a.water = a.healing = 0;
    else if (s == 3)
      a.ward = 6;
    else if (s == 28)
      a.protection = 5;
    if(foe){
      auto &f=foes[target];auto &old=prior[target];
      say("%s casts %s on %s.",p.name,n,monsterNames[f.id]);
      int hit=std::max(0,old.hp-std::max(0,f.hp));
      if(hit)append(" %d damage.",hit);
      if(f.hp<=0)append(" Foe falls.");
      else {
        bool effect=hit;
        if(f.polymorphed!=old.polymorphed){append(" Form twists.");effect=true;}
        if(f.stun!=old.stun){append(" Bound.");effect=true;}
        if(f.silence!=old.silence){append(" Silenced.");effect=true;}
        if(f.burn!=old.burn){append(" Ignites.");effect=true;}
        if(f.slow!=old.slow){append(" Slowed.");effect=true;}
        if(resisted)append(s==19?" Resists death.":" Resisted.");
        else if(immune||(!hit&&(s==0||s==1||s==2)))append(" Immune.");
        else if(!effect)append(" No effect.");
      }
    }else if(group){
      int damageDone=0,affected=0,fallen=0;
      for(int i=0;i<nfoes;i++)if(prior[i].hp>0){
        auto &f=foes[i];auto &old=prior[i];int hit=std::max(0,old.hp-std::max(0,f.hp));
        damageDone+=hit;fallen+=f.hp<=0;
        if(hit||f.stun!=old.stun||f.slow!=old.slow||f.confuse!=old.confuse)affected++;
      }
      say("%s casts %s. %d/%d foes affected.",p.name,n,affected,nfoes);
      if(damageDone)append(" %d damage.",damageDone);
      if(fallen)append(" %d fall.",fallen);
      if(resisted)append(" %d resist.",resisted);
      if(immune)append(" %d immune.",immune);
      if(!affected&&!resisted&&!immune)append(" No effect.");
    }else if(s==27||s==35){
      say("%s casts %s. The living party receives %s.",p.name,n,s==35?"prayer":"a blessing");
    }else if(s==6||s==31) say("%s casts %s. Radiance illuminates the halls.",p.name,n);
    else if(s==18) say("%s casts %s. The party returns to the entrance.",p.name,n);
    else if(s==10) say("%s casts %s. The lock opens.",p.name,n);
    else if(s==21) say("%s casts %s. %s gains charges.",p.name,n,items[target].name);
    else {
      say("%s casts %s on %s.",p.name,n,a.name);
      size_t initial=strlen(msg);
      if(s==37)append(" Life returns (%lu HP).",(unsigned long)a.hp);
      else if(a.hp>before.hp)append(" Heals %lu HP.",(unsigned long)(a.hp-before.hp));
      if(before.poison&&!a.poison)append(" Poison purged.");
      if(before.paralyzed&&!a.paralyzed)append(" Paralysis lifted.");
      if(before.blind&&!a.blind)append(" Sight restored.");
      if(before.curse&&!a.curse)append(" Curse lifted.");
      if(before.burning&&!a.burning)append(" Flames quenched.");
      if(s==15 && (before.ward||before.bless||before.haste||before.veil||before.mirror||before.shield||before.prayer||before.protection||before.ice||before.acid||before.water||before.healing))append(" Magic dispelled.");
      if(s==8&&a.shield!=before.shield)append(" Shield of force.");
      if((s==11||s==36)&&a.veil!=before.veil)append(" Hidden from foes.");
      if(s==12&&a.mirror!=before.mirror)append(" Mirror ward.");
      if(s==14&&a.haste!=before.haste)append(" Quickened.");
      if(s==3&&a.ward!=before.ward)append(" Divine ward.");
      if(s==28&&a.protection!=before.protection)append(" Protected.");
      if(strlen(msg)==initial)append(" No effect.");
    }
    if (combat()){
      char result[200];snprintf(result,sizeof(result),"%s",msg);
      finish();
      if(strncmp(msg,result,strlen(result))!=0){char end[240];snprintf(end,sizeof(end),"%s",msg);say("%s %s",result,end);}
    }
    return true;
  }
  bool study(int id, int who) {
    if (id < 0 || id >= ItemCount || who < 0 || who > 3)
      return false;
    auto &d = items[id];
    auto &p = g.party[who];
    if (d.kind != 5 || !supported(d.spell)) {
      say("Not a spellbook.");
      return false;
    }
    if (!(d.mask & (1 << p.role))) {
      say("Requires a %s.", roles[!strcmp(spells[d.spell].school, "Divine") ? 1 : 2]);
      return false;
    }
    if (!p.hp) {
      say("Choose a living party member.");
      return false;
    }
    if (p.level < uint32_t(spells[d.spell].level)) {
      say("Requires level %d %s.", spells[d.spell].level, roles[p.role]);
      return false;
    }
    if (knows(p, d.spell)) {
      say("%s already knows %s.", p.name, spells[d.spell].name);
      return false;
    }
    if (!take(id)) {
      say("Book unavailable.");
      return false;
    }
    learn(p, d.spell);
    say("%s learns %s.", p.name, spells[d.spell].name);
    return true;
  }
  void releaseCopy(Member &p, int slot, bool destroy = false) {
    uint32_t ref = p.copies[slot];
    if (ref && ref <= g.copies.size) {
      auto &c = g.copies[ref - 1];
      if (c.where == 3) {
        if (destroy)
          c = ItemCopy{};
        else {
          c.where = 1;
          g.inventory[c.type]++;
        }
      }
    }
    p.copies[slot] = 0;
  }
  bool equip(int id, int who, int ringSlot = 0) {
    if (id < 0 || id >= ItemCount || who < 0 || who > 3)
      return false;
    auto &d = items[id];
    auto &p = g.party[who];
    if (!(d.mask & (1 << p.role)) || !p.hp || !g.inventory[id] ||
        (d.kind != 1 && d.kind != 2 && d.kind != 6 && d.kind != 7)) {
      say("Cannot equip this item.");
      return false;
    }
    int si = d.kind == 1 ? 0 : d.kind == 2 ? 1 : d.kind == 6 ? 2 + (ringSlot ? 1 : 0) : 4;
    uint32_t *slot = si == 0 ? &p.weapon : si == 1 ? &p.armor : si == 4 ? &p.neck : &p.ring[si - 2];
    bool jewel = si >= 2;
    int old = jewel ? int(*slot) - 1 : int(*slot);
    if (old >= 0 && old != id && g.inventory[old] >= 999)
      return false;
    if (old >= 0 && bound(p, si, old)) {
      say("Cursed equipment cannot be removed.");
      return false;
    }
    int k = tracked(id) ? copyIndex(id) : -1;
    if (tracked(id) && k < 0)
      return false;
    if (k >= 0) {
      g.copies[k].where = 3;
      g.copies[k].unbound = 0;
      if (si == 0)
        recordBearer(g.copies[k], p);
      g.copies[k].known = 1;
      g.found[id] = 1;
      g.inventory[id]--;
    } else if (!take(id))
      return false;
    if (p.copies[si])
      releaseCopy(p, si);
    else if (old >= 0)
      add(old);
    p.copies[si] = k + 1;
    *slot = jewel ? id + 1 : id;
    say("%s equips %s%s.", p.name, d.name, cursed(id) ? " (cursed)" : "");
    return true;
  }
  bool removeJewel(int who, int slot) {
    if (who < 0 || who > 3 || slot < 0 || slot > 2)
      return false;
    auto &p = g.party[who];
    uint32_t &v = slot == 2 ? p.neck : p.ring[slot];
    if (!v)
      return false;
    if (g.inventory[v - 1] >= 999)
      return false;
    if (bound(p, slot + 2, v - 1)) {
      say("The jewel is cursed.");
      return false;
    }
    if (p.copies[slot + 2])
      releaseCopy(p, slot + 2);
    else
      add(v - 1);
    v = 0;
    say("Jewelry removed.");
    return true;
  }
  void inn() {
    if (g.gold < 5) {
      say("The inn costs 5 gold.");
      return;
    }
    g.gold -= 5;
    int lv = 0;
    for (auto &p : g.party)
      if (p.hp) {
        while (p.level < 20 && p.xp >= threshold(p)) {
          p.level++;
          p.maxhp += std::max(1, int(roll(hd[p.role])) + mod(ability(p, 4)));
          if (p.maxmp)
            p.maxmp++;
          lv++;
        }
        p.hp = p.maxhp;
        p.mp = p.maxmp;
      }
    say("The party rests. %d levels gained.", lv);sound(lv?SoundEvent::Level:SoundEvent::Rest);
  }
  void temple(int who) {
    auto &p = g.party[who];
    int cost = p.hp ? 50 : 100;
    if (g.gold < uint32_t(cost)) {
      say("Temple service costs %d gold.", cost);
      return;
    }
    bool binding = bound(p, 0, p.weapon) || bound(p, 1, p.armor) ||
                   (p.ring[0] && bound(p, 2, p.ring[0] - 1)) || (p.ring[1] && bound(p, 3, p.ring[1] - 1)) ||
                   (p.neck && bound(p, 4, p.neck - 1));
    if (p.hp && !p.poison && !p.paralyzed && !p.blind && !p.curse && !p.ice && !p.acid && !binding &&
        !p.burning) {
      say("No condition to remove.");
      return;
    }
    g.gold -= cost;
    if (!p.hp) {
      p.hp = p.maxhp;
      p.mp = 0;
    }
    p.burning = p.poison = p.paralyzed = p.blind = p.curse = p.ice = p.acid = 0;
    if (bound(p, 0, p.weapon)) {
      releaseCopy(p, 0, true);
      p.weapon = NoGear;
    }
    if (bound(p, 1, p.armor)) {
      releaseCopy(p, 1, true);
      p.armor = NoGear;
    }
    for (int j = 0; j < 2; j++)
      if (p.ring[j] && bound(p, j + 2, p.ring[j] - 1)) {
        releaseCopy(p, j + 2, true);
        p.ring[j] = 0;
      }
    if (p.neck && bound(p, 4, p.neck - 1)) {
      releaseCopy(p, 4, true);
      p.neck = 0;
    }
    say("The temple restores %s.", p.name);sound(SoundEvent::Divine);
  }
  bool standard(int id) const { return id >= 0 && id < ItemCount && items[id].stock; }
  bool buy(int id, bool retail = false) {
    if (id < 0 || id >= ItemCount || g.gold < items[id].price || g.inventory[id] >= 999)
      return false;
    if (!retail && g.pawn[id]) {
      if (tracked(id)) {
        int k = copyIndex(id, 2);
        if (k < 0)
          return false;
        g.copies[k].where = 1;
        g.inventory[id]++;
        selectCopy(k);
      } else if (!add(id))
        return false;
      g.pawn[id]--;
    } else if (!standard(id) || !add(id))
      return false;
    if (potionIndex(id) >= 0)
      identify(id);
    g.gold -= items[id].price;
    say("Bought %s.", items[id].name);
    return true;
  }
  bool sell(int id) {
    if (id < 0 || id >= ItemCount || g.pawn[id] >= 999 || !g.inventory[id])
      return false;
    if (unknown(id)) {
      say("Identify the item before selling.");
      return false;
    }
    if (tracked(id)) {
      int k = copyIndex(id);
      if (k < 0)
        return false;
      g.copies[k].where = 2;
      g.inventory[id]--;
      g.pawn[id]++;
    } else {
      if (!take(id))
        return false;
      if (!standard(id))
        g.pawn[id]++;
    }
    g.gold += items[id].price / 2;
    say("Sold %s.", items[id].name);
    return true;
  }
  int plateHere() const {
    if (e.generated)
      return -1;
    for (int i = 0; i < 3; i++)
      if (eq(plates[i].from, e.here()))
        return i;
    return -1;
  }
  bool putWeight(int id) {
    int i = plateHere();
    if (i < 0 || g.plateWeights[i] || id < 0 || id >= ItemCount || !g.inventory[id])
      return false;
    if (tracked(id)) {
      int k = copyIndex(id);
      if (k < 0)
        return false;
      g.copies[k].where = 4;
      g.plateCopies[i] = k + 1;
      g.inventory[id]--;
    } else if (!take(id))
      return false;
    g.plateWeights[i] = id + 1;
    say("The item holds the pressure plate down.");
    return true;
  }
  bool recover(int i) {
    if (i < 0 || !g.plateWeights[i])
      return false;
    int id = g.plateWeights[i] - 1;
    if (g.inventory[id] >= 999)
      return false;
    if (tracked(id)) {
      int k = g.plateCopies[i] - 1;
      if (k < 0 || k >= g.copies.size || g.copies[k].where != 4)
        return false;
      g.copies[k].where = 1;
      g.inventory[id]++;
    } else if (!add(id))
      return false;
    g.plateWeights[i] = g.plateCopies[i] = 0;
    return true;
  }
  bool retrieveWeight() {
    if (!recover(plateHere()))
      return false;
    say("Item recovered from the plate.");
    return true;
  }
  bool importGear() {
    for (int i = 0; i < 3; i++)
      if (g.plateWeights[i] && !recover(i))
        return false;
    g.origin = freshId();
    return true;
  }
  void stock(int id) {
    if (g.vendor[id][0])
      return;
    for (auto &slot : g.vendor[id]) {
      int n = 0;
      for (int i = 0; i < ItemCount; i++)
        if (standard(i) && roll(++n) == 1)
          slot = i + 1;
    }
  }
  int vendPrice(int id) const { return items[id].price + 2; }
  bool vend(int f, int j) {
    if (f < 0 || f >= FeatureCount || j < 0 || j >= 4 || !g.vendor[f][j] || g.vendor[f][j] == 255)
      return false;
    int id = g.vendor[f][j] - 1, cost = vendPrice(id);
    if (g.gold < uint32_t(cost))
      return false;
    if (g.inventory[id] >= 999 || (id == itemId("Torch") && e.s.torches == 255))
      return false;
    if (!standard(id) || !add(id))
      return false;
    if (potionIndex(id) >= 0)
      identify(id);
    g.gold -= cost;
    g.vendor[f][j] = 255;
    say("Purchased %s.", items[id].name);
    return true;
  }
  bool gamble() {
    if (g.gold < 5) {
      say("A spin costs 5 gold.");
      return false;
    }
    g.gold -= 5;
    int r = roll(100), pay = r <= 55 ? 0 : r <= 80 ? 5 : r <= 92 ? 10 : r <= 99 ? 15 : 100;
    g.gold += pay;
    say(pay == 100 ? "Jackpot! 100 gold!" : "The reels return %d gold.", pay);
    return true;
  }
  void discover(const char *kind, const char *body = "") {
    if (!strcmp(kind, "Up") || !strcmp(kind, "Down"))
      kind = "Stairs";
    for (int j = 0; j < GuideCount; j++)
      if (!strcmp(kind, guides[j].title))
        g.guidesSeen |= 1ULL << j;
    if (body && body[0] && body[0] != '{')
      for (int j = 0; j < StoryCount; j++)
        if (!strcmp(body, stories[j].body))
          g.storiesSeen |= 1ULL << j;
  }
  void rememberOpening(char tile) {
    if (tile == '+' || tile == '|' || tile == '?' || tile == 'r')
      discover(tile == '+' ? "Door" : tile == '|' ? "Gate" : tile == '?' ? "Secret" : "Rubble");
  }
  void rememberFloor() {
    for (int i = 0; i < e.featureCount; i++)
      if (g.lore[i])
        discover(e.featureData[i].kind, e.featureData[i].text);
    for (int i = 0; i < 5; i++)
      if (g.discoveries & (1u << i))
        discover(extras[i]);
  }
  int fountainPotion(int id) const {
    // Stable across floor visits and saves, independent of combat RNG.
    uint64_t h=g.origin ^ (uint64_t(e.depth?e.depth:e.s.l+1)*0x9e3779b97f4a7c15ULL) ^ (uint64_t(id+1)*0xbf58476d1ce4e5b9ULL);
    h ^= h>>30; h*=0xbf58476d1ce4e5b9ULL; h^=h>>27; h*=0x94d049bb133111ebULL; h^=h>>31;
    const int pool[]={0,9,10,8,13,12};
    int a=pool[h%6]; for(int i=0;i<ItemCount;i++) if(potionIndex(i)==a) return i;
    return -1;
  }
  bool fountainReady(int id) const {
    return !g.town && !combat() && id>=0 && id<e.featureCount && !strcmp(e.featureData[id].kind,"Fountain") && eq(e.featureData[id].at,e.here()) && !g.used[id];
  }
  bool bottleFountain(int id) {
    if(!fountainReady(id)){say("The fountain is exhausted or out of reach.");return false;}
    int flask=itemId("Empty flask"), potion=fountainPotion(id);
    if(!g.inventory[flask]){say("No empty flask.");return false;}
    if(!add(potion)){say("Pack full. The fountain remains untouched.");return false;}
    take(flask); g.used[id]=g.lore[id]=1; discover("Fountain");
    char label[62];displayLabel(potion,label,sizeof(label));
    say("Bottled %s.",label);sound(SoundEvent::Fountain);return true;
  }
  void fixture(int id, int target = -1) {
    if (id < 0 || id >= e.featureCount)
      return;
    g.lore[id] = 1;
    auto &f = e.featureData[id];
    discover(f.kind, f.text);
    const char *k = f.kind;
    if (g.used[id] || ((!strcmp(k, "Chest") || !strcmp(k, "Sarcophagus")) && spent(f.at))) {
      exhausted(k);
      return;
    }
    int x = extraIndex(k);
    if (x >= 0) {
      g.discoveries |= 1u << x;
      extraAction(id, x, target);
      return;
    }
    if (!strcmp(k, "Altar")) {
      say("Choose a ritual.");
      return;
    }
    if (!strcmp(k, "Prison cell") || !strcmp(k, "Ritual circle") ||
        (!strcmp(k, "Sarcophagus") && f.text[0] != '{')) {
      g.used[id] = 1;
      say("%s", f.text);
      return;
    }
    if (!strcmp(k, "Brazier")) {
      e.s.torch = 24;
      e.observe();
      say("The brazier throws light into the dark.");
      return;
    }
    if(!strcmp(k,"Fountain")){
      if(!fountainReady(id) || target<0 || target>=4 || !g.party[target].hp){say("Choose a living companion at the fountain.");return;}
      int potion=fountainPotion(id);
      applyDraught(potion,g.party[target],4);g.used[id]=1;
      say("%s drinks %s.",g.party[target].name,items[potion].name);sound(SoundEvent::Fountain);return;
    }
    if (!strcmp(k, "Alcove") || !strcmp(k, "Shrine") || f.text[0] == '{') {
      if (f.text[0] == '{')
        for (int j = 0; j < ItemCount; j++) {
          char key[85];
          snprintf(key, sizeof(key), "\"%s\"", items[j].name);
          const char *at = strstr(f.text, key);
          if (!at)
            continue;
          auto colon = strchr(at, ':');
          if (colon && !roomFor(j, std::max(1, atoi(colon + 1)))) {
            say("Pack full. Make room before searching.");
            return;
          }
        }
      if ((f.text[0] == '{' || !strcmp(k, "Alcove")) && !g.space(3)) {
        say("No room for loot.");
        return;
      }
      g.used[id] = 1;
      uint32_t before[ItemCount];
      memcpy(before, g.inventory, sizeof(before));
      uint32_t priorGold = g.treasure;
      int torches = e.s.torches;
      if (!strcmp(k, "Alcove")) {
        if (roll(3) == 1) {
          g.treasure += 6 + difficulty() * 2;
          lootSummary(before, torches, priorGold);
        } else {
          int item = loot(Concealed);
          if (!add(item)) {
            g.used[id] = 0;
            say("Pack full.");
            return;
          }
          lootSummary(before, torches, priorGold);
        }
      } else if (!strcmp(k, "Shrine")) {
        for (auto &p : g.party)
          if (p.hp) {
            heal(p, 4);
            p.poison = p.paralyzed = p.blind = 0;
          }
        say("The shrine heals wounds and lifts poison, paralysis and blindness.");sound(SoundEvent::Divine);
      } else {
        int found = 0;
        for (int i = 0; i < ItemCount; i++)
          if (strstr(f.text, items[i].name)) {
            char needle[85];
            snprintf(needle, sizeof(needle), "\"%s\"", items[i].name);
            const char *at = strstr(f.text, needle);
            if (at) {
              const char *colon = strchr(at, ':');
              int qty = colon ? atoi(colon + 1) : 1;
              add(i, std::max(1, qty));
              found++;
            }
          }
        const char *gold = strstr(f.text, "\"Gold\"");
        if (gold) {
          g.treasure += atoi(strchr(gold, ':') + 1);
          found++;
        }
        if (found){
          lootSummary(before, torches, priorGold);sound(SoundEvent::Chest);}
        else
          say("Your search turns up nothing.");
      }
      return;
    }
    say("%s", f.text[0] ? f.text : k);
  }
  void surface() {
    if (!e.depth) {
      e.s.l = 0;
      e.s.x = 1;
      e.s.y = 8;
      e.s.facing = 1;
    }
    uint32_t v = g.treasure;
    int n = 0;
    for (auto &p : g.party)
      if (p.hp)
        n++;
    if (n)
      for (auto &p : g.party)
        if (p.hp)
          p.xp += v / n;
    g.gold += v;
    g.treasure = 0;
    g.town = 1;
    e.s.torch = 0;
    say("Welcome to Greyhaven. Recovered %lu gold.", (unsigned long)v);
  }
  bool misfortune(int id) {
    if (g.town || combat() || !charge(id) || unknown(id))
      return false;
    for (auto &p : g.party)
      if (p.hp && !p.paralyzed) {
        hurt(p, 5);
        p.curse = 1;
        chargeBy(id, -1);
        say("The staff curses %s.", p.name);
        return true;
      }
    return false;
  }
  void rest() {
    for (int i = 0; i < 3; i++) {
      tick();
      e.s.steps++;
      if (e.s.torch)
        e.s.torch--;
      if (!alive())
        return;
      if (e.s.steps % 6 == 0 && roll(3) == 1) {
        start(-1, e.here());
        return;
      }
    }
    for (auto &p : g.party)
      if (p.hp) {
        heal(p, std::max(1u, p.maxhp / 10));
        p.mp = std::min(p.maxmp, p.mp + 1);
      }
    say("The party rests.");sound(SoundEvent::Rest);
  }
};
} // namespace hk
