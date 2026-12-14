#include "../HollowKeep_Native_0281/HollowKeep_Native_0281.ino"
#include <fstream>
#include <iostream>
#include <cassert>
#include <set>
int rowFor(int id) {
  ui.build();
  for (int i = 0; i < ui.n; i++)
    if (ui.rows[i].id == id)
      return i;
  std::cerr << "Missing row " << id << " in " << ui.view << "\n";
  abort();
}
void pickRow(int id) {
  ui.selected = rowFor(id);
  ui.action('a');
}
bool printed(const char *part) {
  for (auto &s : display.printed)
    if (s.find(part) != std::string::npos)
      return true;
  return false;
}
void paint() {
  display.captureText = true;
  display.printed.clear();
  menuScene();
}
void checkTitle(const char *label) {
  ui.go(Title);
  ui.build();
  assert(ui.n == 5 && strstr(ui.rows[1].label, label));
  for (int i = 0; i < ui.n; i++)
    if (i != 1)
      assert(!strstr(ui.rows[i].label, "Endless Descent"));
}
void migration() {
  fsReady = true;
  resetRuntime();
  refreshResume();
  checkTitle("The Endless Descent");
  ui.selected = 1;
  ui.action('a');
  assert(ui.view == Expeditions);
  ui.go(Title);
  for (auto path : {"hk-native-a.bin", "hk-native-b.bin", "hk-endless-a.bin", "hk-f-00003039-1-0.bin"}) {
    std::ifstream f(std::string("tests/legacy028/") + path, std::ios::binary);
    assert(f);
    LittleFS.files[std::string("/") + path] = std::vector<uint8_t>(std::istreambuf_iterator<char>(f), {});
  }
  auto old = LittleFS.files;
  refreshResume();
  checkTitle("Continue Endless Descent");
  assert(strstr(ui.rows[1].label, "Flash"));
  ui.action('x');
  assert(ui.view == Expeditions);
  pickRow(3);
  assert(ui.view == SeedEdit);
  resetRuntime();
  assert(loadState());
  auto &g = game.g;
  auto bow = [&]() -> ItemCopy & {
    assert(g.party[3].copies[0]);
    return g.copies[g.party[3].copies[0] - 1];
  };
  assert(!strcmp(bow().name, "Basilisk Bow") && bow().level[7] == 1 && bow().kills == 17 &&
         bow().type == 4);
  auto uid = bow().uid;
  assert(uid && old == LittleFS.files);
  ui.go(CodexCategory);
  pickRow(5);
  ui.build();
  assert(ui.n == 1 && !strcmp(ui.rows[0].label, "Chest"));
  ui.action('a');
  paint();
  assert(printed("Chest") && !printed("loot") && !printed("{"));
  ui.action('r');
  assert(ui.detailCount == 1);
  ui.action('b');
  ui.action('b');
  pickRow(4);
  ui.build();
  assert(ui.n == 2);
  ui.action('a');
  int first = ui.detailID;
  ui.action('r');
  assert(ui.detailID != first);
  ui.action('r');
  assert(ui.detailID == first);
  assert(g.chest[0] == 8 && g.chest[1] == 3 && g.chest[2] == 1);
  assert(saveState() && loadState() && bow().uid == uid && bow().level[7] == 1 &&
         !strcmp(bow().name, "Basilisk Bow"));
  resetRuntime();
  engine.depth = 1;
  assert(loadState() && endless.depth == 2);
  ui.which = 5;
  ui.go(Lore);
  paint();
  assert(ui.n == 2 && printed("Chest") && printed("Fountain"));
  ui.which = 4;
  paint();
  assert(ui.n == 1 && printed("vanished party"));
  game.discover("Inscription", stories[StoryCount - 2].body);
  ui.build();
  assert(ui.n == 1);
  assert(saveState() && loadState());
  ui.which = 4;
  ui.go(Lore);
  ui.build();
  assert(ui.n == 1);
  resetRuntime();
  LittleFS.files = old;
  sdReady = SD.available = true;
  scanSaves();
  assert(copyManaged(0, 1, 1));
  refreshResume();
  checkTitle("choose expedition");
  ui.selected = 1;
  action('a');
  assert(ui.view == SaveManager && ui.browseMode == 1);
  fsReady = false;
  refreshResume();
  checkTitle("Continue Endless Descent");
  assert(strstr(ui.rows[1].label, "[SD]"));
  fsReady = true;
  SD.files.clear();
  LittleFS.files.clear();
  activeSD = 0;
  resetRuntime();
  std::cout << "v0.2.8 Flash and SD, tied picker, Basilisk Bow, independent chests, archived and current "
               "discoveries passed.\n";
}
void artAudit() {
  const ArtSeg box[] = {{15, 15, 85, 15}, {85, 15, 85, 85}, {85, 85, 15, 85}, {15, 85, 15, 15},
                        {34, 34, 50, 24}, {50, 24, 66, 34}, {66, 34, 66, 49}, {66, 49, 50, 60},
                        {50, 60, 50, 67}, {50, 75, 50, 78}};
  std::set<std::string> unique;
  for (int i = 0; i < ItemCount; i++) {
    if (items[i].kind == 9)
      continue;
    auto a = findArt(itemPlates, sizeof(itemPlates) / sizeof(Art), items[i].name);
    assert(a && a->n > 0 && (a->n != 10 || memcmp(a->seg, box, sizeof(box))));
    bool ink = false;
    for (int j = 0; j < a->n; j++) {
      auto z = a->seg[j];
      for (int v : {z.x, z.y, z.u, z.v})
        assert(v >= 0 && v <= 100);
      ink |= z.x != z.u || z.y != z.v;
    }
    assert(ink);
    if (!unique.insert(std::string((const char *)a->seg, a->n * sizeof(ArtSeg))).second) {
      std::cerr << "Duplicate " << a->name << "\n";
      abort();
    }
  }
  for (auto &a : guides)
    assert(findArt(artTable, sizeof(artTable) / sizeof(Art), a.art) && !strchr(a.body, '{'));
  for (auto &a : stories)
    assert(findArt(artTable, sizeof(artTable) / sizeof(Art), a.art) && a.body[0] && a.body[0] != '{');
  assert(unique.size() == 181);
  std::cout << unique.size() << " distinct obtainable item plates, " << GuideCount
            << " illustrated guides and " << StoryCount << " narrative entries passed.\n";
}
void pack() {
  resetRuntime();
  auto &g = game.g;
  g.town = 0;
  for (int i = 0; i < ItemCount; i++)
    if (items[i].kind != 9 && i != WildCap) {
      assert(game.add(i));
      if (potionIndex(i) >= 0 && potionIndex(i) < 4)
        game.identify(i);
    }
  assert(game.add(0, 400));
  ui.go(Explore);
  ui.action('b');
  paint();
  assert(printed("Dungeon supplies") && printed("Previous") && printed("Next"));
  for (int j = 0; j < 4; j++)
    assert(potionIndex(ui.rows[j].id) == j);
  int torches = 0;
  for (int j = 0; j < ui.n; j++)
    torches += ui.rows[j].id == itemId("Torch");
  assert(torches == 1 && ui.n > 500);
  ui.action('w');
  assert(ui.pager == -1);
  ui.action('r');
  ui.action('a');
  assert(ui.bagTop() == 16);
  ui.action('l');
  assert(ui.selected == 0);
  ui.action('l');
  assert(ui.bagGroup() == 4);
  ui.action('r');
  ui.action('r');
  assert(ui.selected == 0);
  int total = 0;
  do {
    int end = ui.bagEnd();
    total += end - ui.bagTop();
    ui.selected = end - 1;
    ui.action('r');
  } while (ui.selected && total <= ui.n);
  assert(total == ui.n);
  int index = rowFor(0) + 1;
  ui.selected = index;
  ui.action('a');
  assert(ui.view == Targets);
  ui.action('b');
  assert(ui.selected == index);
  ui.selected = rowFor(0);
  index = ui.selected;
  ui.action('m');
  assert(ui.view == WeaponInfo);
  ui.action('b');
  assert(ui.selected == index);
  auto before = engine.s.torches;
  pickRow(itemId("Torch"));
  assert(engine.s.torches == before - 1 && engine.s.torch == 24);
  int wand = itemId("Wand of Ember");
  int empty = game.copyIndex(wand);
  game.g.copies[empty].charge = 0;
  game.g.copies[empty].known = 1;
  int charged = game.newCopy(wand, true);
  assert(charged >= 0);
  game.selectCopy(empty);
  game.nfoes = 3;
  game.actor = 0;
  for (int j = 0; j < 3; j++)
    game.foes[j] = game.makeFoe(j + 10, 10);
  g.party[0].curse = g.party[0].ward = g.party[1].paralyzed = 1;
  ui.go(Combat);
  paint();
  assert(printed("Warden") && printed("CUR WAR") && printed("PAR") && printed("HP") && printed("MP"));
  pickRow(3);
  paint();
  assert(ui.view == Inventory && printed("CUR WAR") && printed("PAR") && ui.bagEnd() == 4);
  for (int j = 0; j < 4; j++)
    assert(potionIndex(ui.rows[j].id) == j);
  assert(ui.rows[rowFor(wand)].copy == charged && game.copyIndex(wand) == empty);
  int wandCount = 0;
  for (int j = 0; j < ui.n; j++)
    wandCount += ui.rows[j].id == wand;
  assert(wandCount == 1);
  for (int j = 0; j < ui.n; j++)
    assert(ui.usableNow(ui.rows[j].id, ui.rows[j].copy));
  auto count = g.inventory[20];
  int round = game.round;
  ui.action('a');
  paint();
  assert(ui.view == PotionMode && printed("CUR WAR"));
  ui.action('a');
  paint();
  assert(ui.view == Targets && printed("PAR") && ui.rows[0].enabled && ui.rows[2].enabled);
  ui.action('b');
  ui.action('b');
  assert(ui.view == Inventory && game.round == round && game.actor == 0 && g.inventory[20] == count);
  ui.action('x');
  ui.build();
  int last = -1;
  for (int j = 0; j < ui.n; j++) {
    int id = ui.rows[j].id, pi = potionIndex(id);
    assert(pi >= 4 && g.appearance[pi] > last && strstr(ui.rows[j].label, "draught"));
    last = g.appearance[pi];
  }
  assert(ui.n == 12);
  ui.action('x');
  game.tick();
  g.party[1].paralyzed = 0;
  paint();
  assert(!printed("WAR") && !printed("PAR") && printed("CUR"));
  auto &p = g.party[0];
  p.paralyzed = p.poison = p.ward = p.blind = p.burning = p.bless = p.haste = p.veil = p.mirror = p.shield =
      p.prayer = p.protection = p.ice = p.acid = p.water = p.healing = 1;
  game.parry[0] = true;
  paint();
  assert(printed("PAR CUR WAR POI BLD BRN") && printed("BLS HST VEL MIR SHD PRY") &&
         printed("PRO ICE ACD WTR REG DEF"));
  std::cout << "Full pack, edge and button paging, cancellation, inspection, torch, four priority potions, "
               "appearance order and live combat labels passed.\n";
}
void gather() {
  resetRuntime();
  auto &g = game.g;
  int cap = -1;
  for (int seed = 1; seed < 100 && cap < 0; seed++) {
    endless.prepare(seed, 1);
    endless.furthest = endless.unlocked = 1;
    endless.freshFloor(game);
    for (int j = 0; j < endless.fn; j++)
      if (extraIndex(endless.fixtures[j].kind) == 0)
        cap = j;
  }
  assert(cap >= 0);
  g.town = 0;
  ui.go(Interact);
  pickRow(-6);
  assert(ui.travelRequest == 2);
  ui.travelRequest = 0;
  auto prior = g.rng;
  Member original[4];
  memcpy(original, g.party, sizeof(original));
  g.inventory[WildCap] = 999;
  game.fixture(cap);
  assert(!g.used[cap]);
  g.inventory[WildCap] = 0;
  game.fixture(cap);
  game.fixture(cap);
  assert(g.rng == prior && !memcmp(original, g.party, sizeof(original)) && g.inventory[WildCap] == 1 &&
         g.used[cap]);
  assert(snapshotFloor());
  auto seed = endless.seed;
  endless.prepare(seed, 2);
  endless.furthest = 2;
  endless.freshFloor(game);
  assert(saveState());
  resetRuntime();
  engine.depth = 1;
  assert(loadState());
  endless.prepare(seed, 1);
  endless.freshFloor(game, true);
  restoreFloor();
  assert(g.used[cap] && g.inventory[WildCap] == 1 && game.unknown(WildCap));
  ui.which = 5;
  ui.go(Lore);
  paint();
  assert(printed("Elevator") && printed("Mushroom patch"));
  ui.go(Inventory);
  ui.action('x');
  paint();
  assert(printed("Unidentified mushroom"));
  pickRow(WildCap);
  ui.action('b');
  assert(ui.view == Inventory && g.inventory[WildCap]);
  ui.go(IdentifyShop);
  rowFor(WildCap);
  ui.go(SpellItems);
  ui.spell = 22;
  rowFor(WildCap);
  g.party[2].hp = 1;
  ui.go(Inventory);
  pickRow(WildCap);
  pickRow(2);
  assert(!g.inventory[WildCap] && !game.unknown(WildCap) && (g.party[2].hp == 7 || g.party[2].poison == 4));
  resetRuntime();
  g.town = 0;
  for (int y = 1; y < H - 1; y++)
    for (int x = 1; x < W - 1; x++)
      if (engine.tile(x, y) == '+') {
        engine.s.x = x - 1;
        engine.s.y = y;
        ui.go(Interact);
        pickRow(-11);
        ui.which = 5;
        ui.go(Lore);
        paint();
        assert(printed("Door"));
        std::cout << "Mushroom capacity, harvest, cancellation, identification, target, revisit, elevator "
                     "and door passed.\n";
        return;
      }
  assert(false);
}
int main() {
  migration();
  artAudit();
  pack();
  gather();
}
