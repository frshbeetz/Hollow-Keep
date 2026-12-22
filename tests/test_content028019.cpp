#include "../HollowKeep_Native_0283/HollowKeep_Native_0283.ino"
#include <iostream>
#include <cassert>
#include <set>
#include <string>
#include <cmath>
std::set<std::string> shapes;
template <size_t N> void checkArt(const Art (&table)[N], const char *name) {
  auto a = findArt(table, N, name);
  assert(a && a->n >= 6);
  for (int i = 0; i < a->n; i++) {
    auto z = a->seg[i];
    for (int v : {z.x, z.y, z.u, z.v})
      assert(v >= 0 && v <= 100);
  }
  assert(shapes.insert(std::string((const char *)a->seg, a->n * sizeof(ArtSeg))).second);
}
int main() {
  static_assert(ItemCount == 184 && SpellCount == 38, "content counts");
  static_assert(sizeof(monsterNames) / sizeof(*monsterNames) == 30 &&
                    sizeof(geomorphs) / sizeof(*geomorphs) == 96,
                "world counts");
  std::set<std::string> featuresSeen;
  for (auto &a : artTable)
    if (strcmp(a.name, "Lever down"))
      featuresSeen.insert(a.name);
  assert(featuresSeen.size() == 40);
  int kinds[11] = {}, potions = 0;
  int masks[] = {1, 3, 15, 13, 9, 1, 1, 2, 4, 8, 2, 9, 1, 3, 1, 1, 7, 11, 9, 3, 9};
  for (int i = 0; i < ItemCount; i++) {
    auto &d = items[i];
    assert(itemId(d.name) == i);
    if (i >= 123) {
      checkArt(itemPlates, d.name);
      char buf[200];
      game.describeItem(i, buf, sizeof(buf));
      assert(!strstr(buf, "uncertain"));
    }
    if (d.kind == 1) {
      assert(d.mask == masks[kinds[1]]);
      if (d.mask & 2)
        assert(d.damage == 1);
      for (int j = 0; j < 4; j++) {
        game.reset();
        game.add(i);
        assert(game.equip(i, j) == bool(d.mask & (1 << j)));
      }
    }
    if (d.potion >= 0)
      potions++;
    if (game.standard(i))
      assert(!d.magic && (d.kind == 1 || d.kind == 2 || (d.kind == 3 && d.potion < 2)));
    kinds[d.kind]++;
  }
  int expected[] = {0, 21, 16, 28, 38, 38, 10, 8, 13, 2, 10};
  for (int i = 0; i < 11; i++)
    assert(kinds[i] == expected[i]);
  assert(potions == 16);
  for (int i = 18; i < 30; i++)
    checkArt(monsterartTable, monsterNames[i]);
  for (auto k : extras)
    checkArt(artTable, k);
  game.reset();
  auto &p = game.g.party[3];
  p.ability[0] = 3;
  p.ability[3] = 18;
  int base = game.attackBonus(p);
  for (auto n : {"Crossbow", "Rapier", "Dagger"}) {
    int w = itemId(n);
    game.add(w);
    assert(game.equip(w, 3));
    assert(game.fightOK(3) == bool(items[w].reach));
    assert(game.attackBonus(p) - base ==
           (items[w].damage == 2 && strcmp(n, "Dagger") ? 6 : 0) + items[w].attack);
  }
  int staff = itemId("Quarterstaff");
  game.add(staff);
  auto &mage = game.g.party[2];
  int ac = game.armor(mage);
  assert(game.equip(staff, 2) && game.armor(mage) == ac + 1 && game.fightOK(2));
  assert(game.physicalDamage(1, 1, 8, false) > game.physicalDamage(1, 3, 8, false));
  assert(game.element(27, 2, 8) == 0 && game.element(14, 2, 8) > 8);
  int hist[4], seen[ItemCount] = {};
  int expectedPct[][4] = {
      {50, 30, 15, 5}, {40, 35, 20, 5}, {35, 35, 23, 7}, {25, 35, 30, 10}, {0, 25, 50, 25}};
  game.g.rng = 0x12345678;
  for (int src = 0; src < 5; src++)
    for (int depth : {1, 40}) {
      engine.depth = depth;
      for (int &h : hist)
        h = 0;
      int paper = 0;
      for (int i = 0; i < 20000; i++) {
        game.environment = i % 6;
        int id = game.loot(Game::LootSource(src));
        assert(id >= 0 && id < ItemCount && items[id].kind != 9);
        hist[items[id].tier]++;
        seen[id]++;
        paper += items[id].kind == 4 || items[id].kind == 5;
      }
      assert(paper < 5000);
      std::cout << "source " << src << " depth " << depth << " / 20000 rolls";
      for (int j = 0; j < 4; j++) {
        std::cout << " " << hist[j];
        assert(std::abs(hist[j] - 200 * expectedPct[src][j]) < 300);
      }
      std::cout << "\n";
    }
  for (int i = 0; i < ItemCount; i++)
    if (items[i].kind != 9 && i!=WildCap && i!=itemId("Empty flask"))
      assert(seen[i]);
  bool species[30] = {}, found[5] = {};
  game.g.town = 0;
  for (int i = 1; i <= 300; i++) {
    endless.prepare(95 + i, i);
    endless.freshFloor(game);
    for (int j = 0; j < endless.en; j++)
      for (int k = 0; k < endless.foes[j].n; k++) {
        int id = endless.foes[j].ids[k];
        species[id] = true;
        if (id >= 18)
          assert((id - 18) / 2 == game.environment);
      }
    for (int j = 0; j < endless.fn; j++) {
      int x = extraIndex(endless.fixtures[j].kind);
      if (x < 0 || found[x])
        continue;
      found[x] = true;
      if (x == 4) {
        game.fixture(j);
        assert(!game.g.used[j]);
        game.add(172);
      }
      game.fixture(j, 172);
      assert(game.g.used[j]);
      game.fixture(j);
      assert(!strstr(game.msg, "Its power is spent"));
    }
  }
  for (int i = 18; i < 30; i++)
    assert(species[i]);
  assert(game.g.discoveries == 31);
  for (int j = 0; j < 100; j++) {
    game.g.vendor[0][0] = 0;
    game.stock(0);
    for (auto k : game.g.vendor[0])
      assert(game.standard(k - 1));
  }
  for (auto kind : {"Alcove", "Bookshelf", "Skeleton", "Sarcophagus", "Weapon rack", "Chest", "Prison cell",
                    "Shrine", "Altar", "Fountain", "Ritual circle"}) {
    game.exhausted(kind);
    assert(strlen(game.msg) > 8 && !strstr(game.msg, "Its power is spent"));
  }
  int drops = 0;
  engine.depth = 1;
  for (int i = 0; i < 5000; i++) {
    game.nfoes = 1;
    game.enc = -1;
    game.foes[0] = game.makeFoe(1, 1);
    game.foes[0].hp = 0;
    assert(game.victory());
    drops += strstr(game.msg, "Found:") != nullptr;
  }
  assert(drops >= 220 && drops < 380);
  std::cout << shapes.size()
            << " distinct bounded new illustrations. 180 items sampled, 30 species, 36 feature types plus four depleted variants, 6 "
               "environments, masks, ranks, stats, interactions and vending passed. Wandering drops "
            << drops << "/5000.\n";
}
