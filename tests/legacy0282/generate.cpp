// Compile against unmodified v0.2.8.2 with its test stubs. Run in the output fixture directory.
#include "HollowKeep_Native_0282/HollowKeep_Native_0282.ino"
#include <cassert>
#include <fstream>
int main() {
  fsReady = true;
  resetRuntime();
  gameLoaded = true;
  assert(game.add(4) && game.equip(4, 3));
  auto &bow = game.g.copies[game.g.party[3].copies[0] - 1];
  strcpy(bow.name, "Basilisk Bow");
  bow.total = bow.level[7] = 1;
  bow.kills = 17;
  game.g.lore[2] = game.g.lore[9] = 1;
  for (int i = 0; i < FeatureCount; i++)
    if (!strcmp(features[i].kind, "Chest"))
      game.g.lore[i] = 1;
  game.g.chest[0] = 8;
  game.g.chest[1] = 3;
  game.g.chest[2] = 1;
  assert(saveState());
  returnTitle();
  resetRuntime();
  gameLoaded = true;
  endless.prepare(12345, 1,true);game.g.legacyDepthBoundary=1;
  endless.furthest = endless.unlocked = 1;
  endless.freshFloor(game);
  game.g.town = 0;
  game.g.lore[2] = game.g.lore[3] = 1; game.g.used[4]=1; game.g.chest[0]=8;
  assert(snapshotFloor());
  endless.prepare(12345, 2,true);
  endless.furthest = 2;
  endless.freshFloor(game);
  game.g.lore[6] = game.g.lore[7] = game.g.lore[8] = 1; game.g.used[5]=1; game.g.chest[1]=3;
  assert(saveState());
  for (auto &f : LittleFS.files)
    if (f.first.find(".bin") != std::string::npos) {
      std::ofstream o("." + f.first, std::ios::binary);
      o.write((char *)f.second.data(), f.second.size());
      assert(o);
    }
}
