#include "../HollowKeep_Native_0281/HollowKeep_Native_0281.ino"
#include <fstream>
#include <cassert>
#include <iostream>
#include <set>
static void fixture(const char *path) {
  std::ifstream f(std::string("tests/legacy027/") + path, std::ios::binary);
  assert(f);
  LittleFS.files[std::string("/") + path] = std::vector<uint8_t>(std::istreambuf_iterator<char>(f), {});
}
int main() {
  fsReady = sdReady = SD.available = true;
  for (auto path : {"hk-native-a.bin", "hk-native-b.bin", "hk-endless-a.bin", "hk-f-00003039-1-0.bin"})
    fixture(path);
  auto original = LittleFS.files;
  auto &g = game.g;
  assert(copyManaged(0, 0, 1) && copyManaged(0, 1, 2) && loadManaged(1, 0));
  assert(g.recency && g.recencyDomain && g.used[2] && g.won && g.reserve[0].portrait == 27);
  for (auto &m : g.reserve)
    assert(*m.name);
  assert(g.reserve[0].weapon == 0 && g.reserve[0].copies[0] && g.reserve[0].copies[2]);
  assert(g.inventory[0] == 2 && g.pawn[111] == 1 && g.inventory[110] == 1);
  assert(g.plateWeights[0] == 1 && g.plateWeights[1] == 111 && g.vendor[5][0]);
  assert(g.copies[g.plateCopies[1] - 1].charge == 3);
  std::set<uint64_t> ids;
  for (auto &c : g.copies)
    if (c.where) {
      assert(c.uid && ids.insert(c.uid).second && !c.kills && !c.total);
    }
  auto uid = g.copies[g.reserve[0].copies[0] - 1].uid;
  auto charge = game.charge(110);
  assert(charge && game.buy(111));
  assert(saveState());
  auto before = g.recency;
  SD.writeBudget = 8;
  g.gold = 1;
  assert(!saveState());
  SD.writeBudget = -1;
  assert(loadState() && g.gold != 1 && g.recency == before &&
         g.copies[g.reserve[0].copies[0] - 1].uid == uid && game.charge(110) == charge);
  returnTitle();
  assert(loadManaged(2, 1) && endless.depth == 2);
  travelAction(-1);
  assert(endless.depth == 1 && g.used[3] && g.chest[0] == 8 && engine.s.seen[0][1][2]);
  g.vendor[5][2] = 182;
  int altar = -1;
  for (int i = 0; i < endless.fn; i++)
    if (!strcmp(endless.fixtures[i].kind, "Altar"))
      altar = i;
  assert(altar >= 0);
  int offer = game.offer(altar, 1);
  g.used[altar] = 1;
  assert(snapshotFloor());
  travelAction(1);
  travelAction(-1);
  assert(g.vendor[5][2] == 182 && g.used[altar] && game.offer(altar, 1) == offer);
  returnTitle();
  assert(LittleFS.files == original);
  resetRuntime();
  assert(loadState());
  assert(game.recover(0) && game.recover(1));
  assert(g.inventory[0] == 3 && g.inventory[110] == 2);
  int sword = game.copyIndex(0);
  game.selectCopy(sword);
  assert(game.equip(0, 0));
  auto &w = g.copies[sword];
  w.level[3] = w.total = 4;
  w.kills = 27;
  w.bosses = 2;
  w.deepest = 16;
  strcpy(w.name, "Shiver");
  auto key = w.uid;
  int acid = itemId("Acid potion");
  game.add(acid);
  game.identify(acid);
  uint8_t map[16];
  memcpy(map, g.appearance, 16);
  auto knowledge = g.knowledge;
  gameLoaded = true;
  returnTitle();
  auto saved = LittleFS.files;
  assert(createManaged(true, 1, "Unbroken", true, 0));
  assert(g.knowledge == knowledge && !memcmp(map, g.appearance, 16) && g.copies[sword].uid == key &&
         g.copies[sword].kills == 27 && g.copies[sword].bosses == 2 && g.copies[sword].deepest == 16);
  g.copies[sword].kills++;
  returnTitle();
  assert(saved == LittleFS.files && loadManaged(0, 0));
  assert(g.copies[sword].kills == 27 && !strcmp(g.copies[sword].name, "Shiver"));
  size_t n = encodeGame(engine, game, 1, saveBytes);
  assert(n == recordSize(g));
  State state;
  GameData dst;
  uint32_t q;
  for (size_t len = 0; len < n; len += 13)
    assert(!decodeGame(saveBytes, len, state, dst, q));
  assert(!decodeGame(saveBytes, n - 1, state, dst, q));
  g.copies[1].uid = g.copies[0].uid;
  encodeGame(engine, game, 1, saveBytes);
  assert(!decodeGame(saveBytes, n, state, dst, q));
  std::cout << "027 campaign and two-depth archives migrated on both media. Verified 16 reserves, "
               "portraits, charges, pawn, plates, recency, truncated writes, duplicate rejection and "
               "independent named weapon import.\n";
}
