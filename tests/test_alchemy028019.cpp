#include "../HollowKeep_Native_0281/HollowKeep_Native_0281.ino"
#include <cassert>
#include <iostream>
#include <set>
int main() {
  fsReady = true;
  resetRuntime();
  auto &g = game.g;
  uint8_t first[16];
  memcpy(first, g.appearance, 16);
  game.reset();
  assert(memcmp(first, g.appearance, 16));
  std::set<int> perm;
  for (auto i : g.appearance)
    assert(i < 16 && perm.insert(i).second);
  int ids[16];
  for (int i = 0; i < ItemCount; i++)
    if (items[i].potion >= 0)
      ids[items[i].potion] = i;
  int mana = ids[1], acid = ids[13];
  assert(game.buy(mana) && !game.unknown(mana));
  game.add(acid, 3);
  assert(game.unknown(acid));
  std::string label = game.itemLabel(acid);
  assert(label != items[acid].name && saveState() && loadState() && label == game.itemLabel(acid));
  auto &cleric = g.party[1];
  game.learn(cleric, 22);
  assert(game.cast(1, 22, acid));
  game.add(acid);
  assert(!game.unknown(acid));
  for (int i = 0; i < 16; i++) {
    game.reset();
    auto &p = g.party[1];
    p.hp = 1;
    p.maxhp = 80;
    p.mp = 0;
    p.maxmp = 20;
    p.poison = p.paralyzed = p.blind = p.curse = 1;
    if (i >= 12) {
      p.hp = 60;
      p.poison = p.paralyzed = 0;
      g.rng = 1;
    }
    int id = ids[i];
    assert(game.add(id));
    assert(game.supply(id, 1) && !game.unknown(id));
    switch (i) {
    case 0:
      assert(p.hp == 11);
      break;
    case 1:
      assert(p.mp == 4);
      break;
    case 2:
      assert(p.hp == 26);
      break;
    case 3:
      assert(p.mp == 10);
      break;
    case 4:
      assert(!p.poison);
      break;
    case 5:
      assert(!p.blind);
      break;
    case 6:
      assert(!p.paralyzed);
      break;
    case 7:
      assert(!p.poison && !p.blind && !p.curse && !p.paralyzed);
      break;
    case 8:
      assert(p.bless);
      break;
    case 9:
      assert(p.protection);
      break;
    case 10:
      assert(p.haste);
      break;
    case 11:
      assert(p.veil);
      break;
    case 12:
      assert(p.poison);
      break;
    case 14:
      assert(p.paralyzed);
      break;
    default:
      assert(p.hp < 60);
    }
  }
  assert(g.party[1].burning == 2 && saveState() && loadState() && g.party[1].burning == 2);
  auto hp = g.party[1].hp;
  g.party[1].poison = 0;
  game.tick();
  assert(g.party[1].hp == hp - 2 && g.party[1].burning == 1);
  for (int a = 12; a <= 15; a++) {
    game.reset();
    g.town = 0;
    game.nfoes = 1;
    game.actor = 0;
    auto &f = game.foes[0];
    f = game.makeFoe(0, 200);
    f.ac = 100;
    f.hd = -10;
    g.rng = 1;
    int id = ids[a];
    game.add(id, 3);
    assert(game.toss(id, 0) && game.actor == 1 && g.inventory[id] == 2 && game.unknown(id) &&
           f.hp == f.maxhp);
    f.ac = 0;
    g.rng = 1;
    assert(game.toss(id, 0) && game.actor == 2 && g.inventory[id] == 1 && !game.unknown(id));
    assert(a == 12 ? f.poison > 0 : a == 13 ? f.hp < f.maxhp : a == 14 ? f.stun > 0 : f.burn > 0);
  }
  game.reset();
  g.town = 0;
  game.actor = 0;
  game.nfoes = 1;
  game.foes[0] = game.makeFoe(26, 5);
  game.foes[0].ac = 0;
  g.rng = 1;
  game.add(ids[12]);
  assert(game.toss(ids[12], 0) && !game.foes[0].poison && game.unknown(ids[12]));
  std::cout << "16 draughts, shuffled appearances, persistence, shop, Identify, all drink effects, four "
               "thrown effects, immunity, hit and miss resource costs passed.\n";
}
