#pragma once
#include "Storage.h"
#include "Game.h"
namespace hk {
// Versioned combined envelope. The underlying exploration record remains unchanged.
constexpr size_t LegacyWords = 4 * (15 + 4) + 7 + 3 * 123 + EncounterCount + ChestCount + 18 + FeatureCount;
constexpr size_t PreviousWords =
    LegacyWords + 4 * 7 + 2 * 123 + FeatureCount + 6 + H * W + 128 + 20 + 32 + 6 + 4 * FeatureCount;
constexpr size_t LegacyTotal = SaveSize + 12 + LegacyWords * 4;
constexpr size_t RosterWords = 24 + 16 * 45;
constexpr size_t RosterGameWords = PreviousWords + RosterWords;
constexpr size_t RosterTotal = SaveSize + 12 + RosterGameWords * 4;
constexpr size_t GameWords = RosterGameWords + 24; // 20 portrait IDs and two uint64 recency fields
constexpr size_t PreviousTotal = SaveSize + 12 + PreviousWords * 4;
constexpr size_t Total027 = SaveSize + 12 + GameWords * 4;
constexpr size_t Fixed028 = Total027 + 4 * (5 * (182 - 123) + 12 - 128 + 8 + 20);
constexpr size_t Fixed0281 = Fixed028 + 20 * (183 - 182) + 16;
constexpr size_t Fixed0283=Fixed0281+20*(ItemCount-183)+48*4;
static_assert(Fixed0283 < 20000, "update record budget");
inline size_t recordSize(const GameData &g) { return Fixed0283 + g.copies.size * InstanceWords * 4; }
inline void put64(uint8_t *&p, uint64_t v) {
  put32(p, v);
  put32(p, v >> 32);
}
inline uint64_t read64(const uint8_t *&p) {
  uint64_t v = get32(p);
  return v | (uint64_t(get32(p)) << 32);
}
inline size_t encodeGame(const Engine &e, const Game &game, uint32_t seq, uint8_t *bytes) {
  encode(e.s, seq, bytes);
  uint8_t *p = bytes + SaveSize;
  size_t n = recordSize(game.g);
  put32(p, 0x3b474b48);
  put32(p, (n - SaveSize - 12) / 4);
  put32(p, 0);
  auto &g = game.g;
  for (auto &m : g.party) {
    for (uint32_t v : {m.role, m.hp, m.maxhp, m.mp, m.maxmp, m.level, m.xp, m.weapon, m.armor, m.known[0],
                       m.known[1], m.poison, m.paralyzed, m.ward, m.bless})
      put32(p, v);
    memcpy(p, m.name, 16);
    p += 16;
  }
  for (uint32_t v : {g.gold, g.treasure, g.rng, g.won, g.town, g.stepsToFight, g.legacyDepthBoundary})
    put32(p, v);
  for (auto a : {g.inventory, g.pawn, g.found})
    for (int i = 0; i < ItemCount; i++)
      put32(p, a[i]);
  for (auto v : g.defeated)
    put32(p, v);
  for (auto v : g.chest)
    put32(p, v);
  for (auto v : g.monsters)
    put32(p, v);
  for (auto v : g.used)
    put32(p, v);
  for (auto &m : g.party)
    for (auto v : {m.ring[0], m.ring[1], m.neck, m.haste, m.veil, m.mirror, m.shield})
      put32(p, v);
  for (auto a : {g.unknown, g.charges})
    for (int i = 0; i < ItemCount; i++)
      put32(p, a[i]);
  for (auto v : g.lore)
    put32(p, v);
  for (uint32_t v : {g.draft.seed, g.draft.depth, uint32_t(g.draft.entranceX), uint32_t(g.draft.entranceY),
                     uint32_t(g.draft.exitX), uint32_t(g.draft.exitY)})
    put32(p, v);
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++)
      put32(p, uint8_t(g.draft.cells[y][x]));
  for (auto &m : g.party)
    put32(p, m.burning);
  for (auto &m : g.reserve)
    put32(p, m.burning);
  put64(p, g.origin);
  put64(p, g.guidesSeen);
  put64(p, g.storiesSeen);
  put32(p, g.knowledge);
  put32(p, g.discoveries);
  memcpy(p, g.appearance, 16);
  p += 16;
  for (auto &c : g.copies) {
    put32(p, c.type | (uint32_t(c.coating)<<16) | (uint32_t(c.coatUses)<<24));
    put32(p, c.where | (uint32_t(c.known) << 8) | (uint32_t(c.charge) << 16) | (uint32_t(c.unbound) << 24));
    put64(p, c.uid);
    put64(p, c.origin);
    memcpy(p, c.name, 16);
    p += 16;
    memcpy(p, c.first, 16);
    p += 16;
    for (auto v : {c.total, c.kills, c.bosses, c.deepest})
      put32(p, v);
    for (auto v : c.level)
      put32(p, v);
  }
  for (auto &m : g.party) {
    for (auto v : m.copies)
      put32(p, v);
    for (auto v : {m.blind, m.curse, m.prayer, m.protection, m.ice, m.acid, m.water, m.healing})
      put32(p, v);
  }
  for (auto v : g.plateWeights)
    put32(p, v);
  for (auto v : g.plateCopies)
    put32(p, v);
  for (auto &a : g.vendor)
    for (auto v : a)
      put32(p, v);
  for (auto &m : g.party)
    for (auto a : m.ability)
      put32(p, a);
  for (auto &m : g.reserve) {
    for (uint32_t v : {m.role, m.hp, m.maxhp, m.mp, m.maxmp, m.level, m.xp, m.weapon, m.armor, m.known[0],
                       m.known[1], m.poison, m.paralyzed, m.ward, m.bless})
      put32(p, v);
    memcpy(p, m.name, 16);
    p += 16;
    for (auto v : {m.ring[0], m.ring[1], m.neck, m.haste, m.veil, m.mirror, m.shield})
      put32(p, v);
    for (auto v : m.copies)
      put32(p, v);
    for (auto v : {m.blind, m.curse, m.prayer, m.protection, m.ice, m.acid, m.water, m.healing})
      put32(p, v);
    for (auto a : m.ability)
      put32(p, a);
  }
  for (auto &m : g.party)
    put32(p, m.portrait);
  for (auto &m : g.reserve)
    put32(p, m.portrait);
  for (uint64_t v : {g.recencyDomain, g.recency}) {
    put32(p, uint32_t(v));
    put32(p, uint32_t(v >> 32));
  }
  for(auto &bins:g.partial)for(auto v:bins)put32(p,v);
  if (p != bytes + n)
    return 0;
  p = bytes + SaveSize + 8;
  put32(p, crc32(bytes + SaveSize + 12, n - SaveSize - 12) ^ crc32(bytes, SaveSize));
  return n;
}
inline bool decodeGame(const uint8_t *bytes, size_t n, State &s, GameData &g, uint32_t &seq,
                       bool procedural = false) {
  bool alchemy=n>=Fixed0283 && n<=MaxRecord && (n-Fixed0283)%(4*InstanceWords)==0;
  bool latest = alchemy || (n >= Fixed0281 && n <= MaxRecord && (n - Fixed0281) % (4 * InstanceWords) == 0);
  bool modern = latest || (n >= Fixed028 && n <= MaxRecord && (n - Fixed028) % (4 * InstanceWords) == 0);
  if (!modern && n != Total027 && n != RosterTotal && n != PreviousTotal)
    return false;
  int limit = alchemy ? ItemCount : latest ? 183
              : modern ? 182
                       : 123,
      slots = modern ? (n - (alchemy ? Fixed0283 : latest ? Fixed0281 : Fixed028)) / (4 * InstanceWords) : 128;
  if (slots > InstanceBudget || !decode(bytes, SaveSize, s, seq, procedural))
    return false;
  const uint8_t *p = bytes + SaveSize;
  uint32_t signature=get32(p);
  if ((alchemy ? signature!=0x3b474b48 : latest ? (signature!=0x39474b48 && signature!=0x3a474b48) : signature!=(modern?0x38474b48:0x33474b48)) ||
      get32(p) != (n - SaveSize - 12) / 4 ||
      get32(p) != (crc32(bytes + SaveSize + 12, n - SaveSize - 12) ^ crc32(bytes, SaveSize)))
    return false;
  g.~GameData();
  new (&g) GameData();
  g.needsIndex = !latest;
  if (!g.copies.resize(slots))
    return false;
  for (auto &m : g.party) {
    for (auto v : {&m.role, &m.hp, &m.maxhp, &m.mp, &m.maxmp, &m.level, &m.xp, &m.weapon, &m.armor,
                   &m.known[0], &m.known[1], &m.poison, &m.paralyzed, &m.ward, &m.bless})
      *v = get32(p);
    memcpy(m.name, p, 16);
    p += 16;
    if (m.role > 3 || m.level < 1 || m.level > 20 || m.hp > m.maxhp || m.maxhp > 1000 || m.mp > m.maxmp ||
        m.maxmp > 1000 || (m.weapon != NoGear && (m.weapon >= limit || items[m.weapon].kind != 1)) ||
        (m.armor != NoGear && (m.armor >= limit || items[m.armor].kind != 2)) || !memchr(m.name, 0, 16))
      return false;
  }
  for (auto v : {&g.gold, &g.treasure, &g.rng, &g.won, &g.town, &g.stepsToFight})
    *v = get32(p);
  g.legacyDepthBoundary=get32(p);
  if(signature!=0x3a474b48 && signature!=0x3b474b48)g.legacyDepthBoundary=0;
  if(g.legacyDepthBoundary>4097 || (!procedural && g.legacyDepthBoundary))return false;
  if (!g.rng || g.town > 1 || g.won > 1)
    return false;
  for (auto a : {g.inventory, g.pawn, g.found})
    for (int i = 0; i < limit; i++) {
      a[i] = get32(p);
      if (a[i] > 999)
        return false;
    }
  for (auto &v : g.defeated) {
    v = get32(p);
    if (v > 1)
      return false;
  }
  for (auto &v : g.chest) {
    v = get32(p);
    if (v > 15)
      return false;
  }
  for (int i = 0; i < (modern ? 30 : 18); i++) {
    g.monsters[i] = get32(p);
    if (g.monsters[i] > 1)
      return false;
  }
  for (auto &v : g.used) {
    v = get32(p);
    if (v > 1)
      return false;
  }
  if (n == LegacyTotal)
    return p == bytes + n;
  for (auto &m : g.party) {
    for (auto v : {&m.ring[0], &m.ring[1], &m.neck, &m.haste, &m.veil, &m.mirror, &m.shield})
      *v = get32(p);
    for (int i = 0; i < 2; i++)
      if (m.ring[i] && (m.ring[i] > limit || items[m.ring[i] - 1].kind != 6))
        return false;
    if (m.neck && (m.neck > limit || items[m.neck - 1].kind != 7))
      return false;
    if (m.haste > 24 || m.veil > 24 || m.mirror > 24 || m.shield > 24)
      return false;
  }
  for (int i = 0; i < limit; i++) {
    g.unknown[i] = get32(p);
    if (g.unknown[i] > 1)
      return false;
  }
  for (int i = 0; i < limit; i++) {
    g.charges[i] = get32(p);
    if (g.charges[i] > 20)
      return false;
  }
  for (auto &v : g.lore) {
    v = get32(p);
    if (v > 1)
      return false;
  }
  g.draft.seed = get32(p);
  g.draft.depth = get32(p);
  g.draft.entranceX = get32(p);
  g.draft.entranceY = get32(p);
  g.draft.exitX = get32(p);
  g.draft.exitY = get32(p);
  if (!g.draft.interior(g.draft.entranceX, g.draft.entranceY) ||
      !g.draft.interior(g.draft.exitX, g.draft.exitY))
    return false;
  for (int y = 0; y < H; y++) {
    for (int x = 0; x < W; x++) {
      uint32_t v = get32(p);
      if (v > 127 || !strchr(".#+?rVSMACEO", char(v)) || !v || (!g.draft.interior(x, y) && v != '#'))
        return false;
      g.draft.cells[y][x] = char(v);
    }
    g.draft.cells[y][W] = 0;
  }
  if (modern) {
    for (int i = 0; i < 20; i++) {
      auto &m = i < 4 ? g.party[i] : g.reserve[i - 4];
      m.burning = get32(p);
      if (m.burning > 2)
        return false;
    }
    g.origin = read64(p);
    if (latest) {
      g.guidesSeen = read64(p);
      g.storiesSeen = read64(p);
    }
    uint32_t bits = get32(p);
    if (!g.origin || bits > 65535)
      return false;
    g.knowledge = bits;
    g.discoveries = get32(p);
    if (g.discoveries > 31)
      return false;
    uint32_t seen = 0;
    for (auto &a : g.appearance) {
      a = *p++;
      if (a >= 16 || (seen & (1u << a)))
        return false;
      seen |= 1u << a;
    }
  } else {
    // Deterministic migration within an old snapshot, with no fabricated kills.
    g.initialize((uint64_t(crc32(bytes, n)) << 32) | g.rng);
    for (int i = 0; i < limit; i++)
      if (potionIndex(i) >= 0 && (g.found[i] || g.inventory[i] || g.pawn[i])) {
        g.knowledge |= 1u << potionIndex(i);
        g.found[i] = 1;
      }
  }
  uint16_t inv[ItemCount] = {}, pawn[ItemCount] = {};
  Buffer<uint8_t> equipped;
  if (!equipped.resize(slots))
    return false;
  for (auto &c : g.copies) {
    uint32_t v = get32(p);
    if (modern) {
      if(alchemy){c.coating=v>>16;c.coatUses=v>>24;v&=65535;}
      if (v >= uint32_t(limit))
        return false;
      c.type = v;
      v = get32(p);
      c.where = v;
      c.known = v >> 8;
      c.charge = v >> 16;
      c.unbound = v >> 24;
      c.uid = read64(p);
      c.origin = read64(p);
      memcpy(c.name, p, 16);
      p += 16;
      memcpy(c.first, p, 16);
      p += 16;
      c.total = get32(p);
      c.kills = get32(p);
      c.bosses = get32(p);
      c.deepest = get32(p);
      uint64_t total = 0;
      for (auto &l : c.level) {
        l = get32(p);
        total += l;
      }
      if (total != c.total || c.bosses > c.kills || !memchr(c.name, 0, 16) || !memchr(c.first, 0, 16) ||
          c.unbound > 1 || (!total && c.name[0]) ||
          (total && (items[c.type].kind != 1 || items[c.type].magic)))
        return false;
      if((c.coating==0)!=(c.coatUses==0) || (c.coating && (c.coating<13 || c.coating>16 || c.coatUses>6 || items[c.type].kind!=1 || !c.where)))return false;
      if (!c.where) {
        if (c.uid || c.origin || c.total || v || c.type || c.kills || c.deepest || c.first[0])
          return false;
        continue;
      }
      if ((c.unbound && (c.type != itemId("Grief mace") && c.type != itemId("Shroud mail") &&
                         c.type != itemId("Ring of frailty") && c.type != itemId("Necklace of sorrow"))) ||
          (items[c.type].kind != 1 && (c.first[0] || c.deepest || c.kills)) ||
          (items[c.type].kind == 8 ? c.charge > items[c.type].power : c.charge != 0))
        return false;
      if (!c.uid || !c.origin || !tracked(c.type) || (!items[c.type].magic && !c.known))
        return false;
      for (auto *a = g.copies.begin(); a != &c; a++)
        if (a->uid == c.uid)
          return false;
    } else {
      c.type = v & 255;
      c.where = (v >> 8) & 255;
      c.known = (v >> 16) & 255;
      c.charge = v >> 24;
      if (!c.where) {
        c = ItemCopy();
        continue;
      }
      if (c.type >= limit || !items[c.type].magic)
        return false;
      c.origin = g.origin;
      c.uid = g.origin + (&c - g.copies.data) + 1;
    }
    if (c.where > (modern ? 4 : 3) || c.known > 1 || c.charge > 20 ||
        (c.where != 1 && c.where != 4 && !c.known))
      return false;
    if (c.where == 1)
      inv[c.type]++;
    if (c.where == 2)
      pawn[c.type]++;
  }
  for (auto &m : g.party) {
    for (int i = 0; i < 5; i++) {
      uint32_t v = get32(p);
      m.copies[i] = v;
      if (!v)
        continue;
      if (v > slots || equipped[v - 1])
        return false;
      auto &c = g.copies[v - 1];
      int type = i == 0 ? m.weapon : i == 1 ? m.armor : i == 4 ? int(m.neck) - 1 : int(m.ring[i - 2]) - 1;
      if (c.where != 3 || c.type != type)
        return false;
      equipped[v - 1] = true;
    }
    for (auto v : {&m.blind, &m.curse, &m.prayer, &m.protection, &m.ice, &m.acid, &m.water, &m.healing}) {
      *v = get32(p);
      if (*v > 24)
        return false;
    }
  }
  for (int i = 0; i < limit; i++)
    if (items[i].magic || (modern && tracked(i))) {
      if (inv[i] != g.inventory[i] || pawn[i] != g.pawn[i])
        return false;
    }
  for (auto &v : g.plateWeights) {
    v = get32(p);
    if (v > limit)
      return false;
  }
  for (auto &v : g.plateCopies)
    v = get32(p);
  for (int i = 0; i < 3; i++) {
    uint32_t v = g.plateCopies[i];
    if (!g.plateWeights[i]) {
      if (v)
        return false;
      continue;
    }
    int id = g.plateWeights[i] - 1;
    if (modern && tracked(id)) {
      if (!v || v > slots || equipped[v - 1] || g.copies[v - 1].where != 4 || g.copies[v - 1].type != id)
        return false;
      equipped[v - 1] = 1;
    } else if (!modern && items[id].magic) {
      if ((v & 65535) != uint32_t(id) || ((v >> 16) & 255) > 1 || (v >> 24) > 20)
        return false;
    } else if (v)
      return false;
  }
  for (auto &a : g.vendor)
    for (auto &v : a) {
      uint32_t k = get32(p);
      if (k > limit && k != 255)
        return false;
      v = k;
    }
  if (modern || n == Total027 || n == RosterTotal) {
    for (auto &m : g.party)
      for (auto &a : m.ability) {
        a = get32(p);
        if (a && (a < 3 || a > 18))
          return false;
      }
    for (auto &m : g.reserve) {
      for (auto v : {&m.role, &m.hp, &m.maxhp, &m.mp, &m.maxmp, &m.level, &m.xp, &m.weapon, &m.armor,
                     &m.known[0], &m.known[1], &m.poison, &m.paralyzed, &m.ward, &m.bless})
        *v = get32(p);
      memcpy(m.name, p, 16);
      p += 16;
      for (auto v : {&m.ring[0], &m.ring[1], &m.neck, &m.haste, &m.veil, &m.mirror, &m.shield})
        *v = get32(p);
      for (auto &v : m.copies)
        v = get32(p);
      for (auto v : {&m.blind, &m.curse, &m.prayer, &m.protection, &m.ice, &m.acid, &m.water, &m.healing}) {
        *v = get32(p);
        if (*v > 24)
          return false;
      }
      for (auto &a : m.ability) {
        a = get32(p);
        if (a && (a < 3 || a > 18))
          return false;
      }
      if (!memchr(m.name, 0, 16))
        return false;
      if (!m.name[0]) {
        for (auto v : m.copies)
          if (v)
            return false;
        continue;
      }
      if (m.role > 3 || m.level < 1 || m.level > 20 || m.hp > m.maxhp || m.maxhp > 1000 || m.mp > m.maxmp ||
          m.maxmp > 1000 || (m.weapon != NoGear && (m.weapon >= limit || items[m.weapon].kind != 1)) ||
          (m.armor != NoGear && (m.armor >= limit || items[m.armor].kind != 2)))
        return false;
      for (auto v : m.ring)
        if (v && (v > limit || items[v - 1].kind != 6))
          return false;
      if (m.neck && (m.neck > limit || items[m.neck - 1].kind != 7))
        return false;
      if (m.haste > 24 || m.veil > 24 || m.mirror > 24 || m.shield > 24)
        return false;
      for (int i = 0; i < 5; i++) {
        auto v = m.copies[i];
        if (!v)
          continue;
        if (v > slots || equipped[v - 1])
          return false;
        auto &c = g.copies[v - 1];
        int type = i == 0 ? m.weapon : i == 1 ? m.armor : i == 4 ? int(m.neck) - 1 : int(m.ring[i - 2]) - 1;
        if (c.where != 3 || c.type != type)
          return false;
        equipped[v - 1] = true;
      }
    }
  }
  for (int k = 0; k < slots; k++)
    if (g.copies[k].where >= 3 && !equipped[k])
      return false;
  if (modern || n == Total027) {
    for (auto &m : g.party) {
      m.portrait = get32(p);
      if (m.portrait > 32)
        return false;
    }
    for (auto &m : g.reserve) {
      m.portrait = get32(p);
      if (m.portrait > 32 || (!m.name[0] && m.portrait))
        return false;
    }
    uint64_t lo = get32(p), hi = get32(p);
    g.recencyDomain = lo | (hi << 32);
    lo = get32(p);
    hi = get32(p);
    g.recency = lo | (hi << 32);
    if (!g.recencyDomain && g.recency)
      return false;
  } else {
    for (auto &m : g.party)
      m.portrait = portraitId(m);
    for (auto &m : g.reserve)
      if (m.name[0])
        m.portrait = portraitId(m);
  }
  if(alchemy){for(int a=0;a<16;a++){uint32_t sum=0;for(auto &v:g.partial[a]){v=get32(p);if(v>999)return false;sum+=v;}
    for(int i=0;i<ItemCount;i++)if(potionIndex(i)==a && sum>g.inventory[i])return false;}}
  if (p != bytes + n)
    return false;
  if (modern)
    for (int i = 0; i < ItemCount; i++)
      if (potionIndex(i) >= 0 && bool(g.found[i]) != bool(g.knowledge & (1u << potionIndex(i))))
        return false;
  if (!modern) {
    int last = slots;
    while (last && !g.copies[last - 1].where)
      last--;
    g.copies.resize(last);
    auto migrate = [&](int id, int where, uint32_t packed) -> uint32_t {
      int k = g.copies.size;
      if (k >= InstanceBudget || !g.copies.resize(k + 1))
        return 0;
      auto &c = g.copies[k];
      c.type = id;
      c.uid = g.origin + k + 1;
      c.origin = g.origin;
      c.where = where;
      c.known = items[id].magic ? ((packed >> 16) & 1) : 1;
      c.charge = packed >> 24;
      return k + 1;
    };
    for (int i = 0; i < limit; i++)
      if (items[i].kind == 1 && !items[i].magic) {
        for (uint32_t j = 0; j < g.inventory[i]; j++)
          if (!migrate(i, 1, 0))
            return false;
        for (uint32_t j = 0; j < g.pawn[i]; j++)
          if (!migrate(i, 2, 0))
            return false;
      }
    for (int i = 0; i < 3; i++)
      if (g.plateWeights[i] && tracked(g.plateWeights[i] - 1)) {
        auto &r = g.plateCopies[i];
        r = migrate(g.plateWeights[i] - 1, 4, r);
        if (!r)
          return false;
      }
    for (int i = 0; i < 20; i++) {
      auto &m = i < 4 ? g.party[i] : g.reserve[i - 4];
      if (!m.name[0] || m.weapon == NoGear || m.copies[0] || items[m.weapon].magic)
        continue;
      m.copies[0] = migrate(m.weapon, 3, 0);
      if (!m.copies[0])
        return false;
      strcpy(g.copies[m.copies[0] - 1].first, m.name);
    }
  }
  for (int i = 0; i < 20; i++) {
    auto &m = i < 4 ? g.party[i] : g.reserve[i - 4];
    if (i >= 4 && !m.name[0])
      continue;
    int ids[] = {int(m.weapon), int(m.armor), int(m.ring[0]) - 1, int(m.ring[1]) - 1, int(m.neck) - 1};
    for (int j = 0; j < 5; j++)
      if (tracked(ids[j]) != bool(m.copies[j]))
        return false;
  }
  return true;
}
} // namespace hk
