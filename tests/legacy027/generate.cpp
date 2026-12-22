#include "HollowKeep_Native_027/HollowKeep_Native_027.ino"
#include <fstream>
#include <cassert>
int main() {
  fsReady = true;
  resetRuntime();
  gameLoaded = true;
  game.g.won = 1;
  game.g.gold = 2468;
  game.g.party[0].level = 4;
  game.g.party[0].xp = 804;
  int ring = itemId("Ring of iron");
  game.add(ring);
  game.g.copies[0].known = 1;
  assert(game.equip(ring, 0));
  for (int i = 0; i < 16; i++) {
    char name[16];
    snprintf(name, sizeof(name), "Reserve %02d", i);
    assert(game.recruitReserve(i % 4, name));
  }
  game.g.party[0].portrait = 27;
  game.add(0, 4);
  assert(game.equip(0, 0));
  assert(game.sell(0));
  game.add(110);
  game.identify(110);
  game.add(111);
  game.identify(111);
  assert(game.sell(111));
  game.g.plateWeights[1] = 111;
  game.g.plateCopies[1] = 110 | (1u << 16) | (3u << 24);
  game.stock(5);
  game.g.used[2] = 1;
  game.g.plateWeights[0] = 1;
  assert(game.swapReserve(0, 0));
  assert(saveState());
  returnTitle();
  resetRuntime();
  gameLoaded = true;
  endless.prepare(12345, 1);
  endless.furthest = endless.unlocked = 1;
  endless.freshFloor(game);
  game.g.town = 0;
  game.g.chest[0] = 8;
  game.g.used[3] = 1;
  engine.s.seen[0][1][2] = 1;
  assert(snapshotFloor());
  endless.prepare(12345, 2);
  endless.furthest = 2;
  endless.freshFloor(game);
  game.g.gold = 1357;
  assert(game.recruitReserve(1, "Old cleric") == false);
  game.g.town = 1;
  assert(game.recruitReserve(1, "Old cleric"));
  game.g.town = 0;
  assert(saveState());
  for (auto &f : LittleFS.files) {
    if (f.first.find(".bin") == std::string::npos)
      continue;
    std::ofstream o("../rel/tests/legacy027" + f.first, std::ios::binary);
    o.write((char *)f.second.data(), f.second.size());
    assert(o);
  }
}
