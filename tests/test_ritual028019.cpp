#include "../HollowKeep_Native_0283/HollowKeep_Native_0283.ino"
#include <set>
#include <cassert>
#include <iostream>
int findFixture(const char *kind) {
  for (int i = 0; i < FeatureCount; i++)
    if (!strcmp(features[i].kind, kind)) {
      auto a = features[i].at;
      engine.s.x = a.x;
      engine.s.y = a.y;
      engine.s.l = a.l;
      return i;
    }
  abort();
}
int main() {
  fsReady = true;
  resetRuntime();
  auto &g = game.g;
  g.town = 0;
  auto &p = g.party[0];
  p.hp = 1;
  int altar = findFixture("Altar");
  game.fixture(altar);
  assert(p.hp == 1 && !g.used[altar]);
  int a = game.offer(altar, 0), b = game.offer(altar, 1), c = game.offer(altar, 2);
  assert(a != b && b != c && a != c);
  assert(saveState() && loadState() && game.offer(altar, 1) == b);
  int w = itemId("Warhammer");
  testAllocationFailure() = true;
  assert(!game.add(w, 2) && !g.inventory[w]);
  testAllocationFailure() = false;
  assert(game.add(w, 2));
  int k = game.copyIndex(w);
  auto uid = g.copies[k].uid;
  assert(game.equip(w, 0));
  int second = game.copyIndex(w);
  assert(second != k && uid != g.copies[second].uid);
  assert(game.consecrate(altar, k, 1, "Bell") && !game.consecrate(altar, k, 2, "Again"));
  assert(g.copies[k].level[b] == 1);
  g.used[altar] = 0;
  assert(game.consecrate(altar, k, 1, ""));
  assert(!strcmp(game.copyLabel(k), "Bell") && g.copies[k].level[b] == 2 && p.hp == 1);
  assert(game.removeGear(0, 0));
  game.selectCopy(k);
  assert(game.sell(w));
  assert(game.buy(w));
  assert(game.copyIndex(w) == k);
  auto loc = plates[0].from;
  engine.s.l = loc.l;
  engine.s.x = loc.x;
  engine.s.y = loc.y;
  assert(game.putWeight(w) && saveState() && loadState() && game.retrieveWeight());
  game.selectCopy(k);
  assert(game.equip(w, 0));
  g.town = 1;
  assert(game.recruitReserve(0, "New") && game.swapReserve(0, 0) && game.dismissReserve(0));
  assert(g.inventory[w] == 2 && g.copies[k].uid == uid && g.copies[k].total == 2);
  g.town = 0;
  findFixture("Altar");
  g.used[altar] = 0;
  int curse = itemId("Grief mace");
  game.add(curse);
  int bad = game.copyIndex(curse);
  assert(game.equip(curse, 1) && !game.removeGear(1, 0) && !game.eligible(bad));
  assert(game.unbind(altar, bad) && game.removeGear(1, 0) && !game.eligible(bad) && game.cursed(curse));
  int rune = itemId("Runeblade");
  game.add(rune);
  assert(!game.eligible(game.copyIndex(rune)));
  game.selectCopy(k);
  assert(game.equip(w, 0));
  engine.depth = 32;
  game.depthHistory();
  engine.depth = 0;
  assert(g.copies[k].deepest == 32 && items[p.weapon].penetration == 2);
  assert(game.add(0, 400));
  std::set<uint64_t> unique;
  for (auto &cp : g.copies)
    if (cp.where)
      assert(unique.insert(cp.uid).second);
  ui.go(Inventory);
  ui.build();
  assert(ui.n >= 400);
  GameData clone;
  testAllocationFailure() = true;
  assert(!clone.assign(g) && clone.copies.size == 0);
  testAllocationFailure() = false;
  assert(clone.assign(g));
  clone.copies[k].level[b]++;
  assert(g.copies[k].level[b] == 2);
  auto &r = g.copies[k];
  for (auto &n : r.level)
    n = 0;
  r.total = 0;
  int bonus = game.attackBonus(p), ac = game.armor(p);
  for (int i = 0; i < 14; i++) {
    r.level[i] = 3;
    r.total += 3;
    assert(game.blessing(p, i) == 2);
  }
  assert(game.attackBonus(p) == bonus + 2 && game.armor(p) == ac + 2);
  // Replay the same d20 and damage die with one passive removed.
  for (int index : {1, 2, 3, 4, 5}) {
    auto trial = [&]() {
      g.rng = 1;
      auto f = game.makeFoe(index == 5 ? 9 : 0, 100);
      f.ac = 0;
      return game.strike(p, f);
    };
    int full = trial();
    r.level[index] = 0;
    int without = trial();
    r.level[index] = 3;
    assert(full - without == (index == 5 ? 4 : 2));
  }
  auto target = game.makeFoe(0, 100);
  g.rng = 1; // First d20 is 10.
  target.ac = game.attackBonus(p) + 12;
  assert(game.strike(p, target) > 0);
  g.rng = 1;
  target.ac++;
  assert(game.strike(p, target) == 0);
  int nsave = 0, base = 0;
  g.rng = 42;
  for (int i = 0; i < 2000; i++)
    nsave += game.save(p, 2);
  r.level[11] = 0;
  g.rng = 42;
  for (int i = 0; i < 2000; i++)
    base += game.save(p, 2);
  assert(nsave > base);
  r.level[11] = 3;
  bool slow = false, venom = false, bind = false, silence = false, mercy = false, banish = false,
       extra = false;
  for (int i = 0; i < 500; i++) {
    auto f = game.makeFoe(0, 100);
    f.ac = 0;
    f.hd = 0;
    p.hp = 1;
    game.strike(p, f);
    slow |= f.slow;
    venom |= f.poison;
    bind |= f.stun;
    silence |= f.silence;
    mercy |= p.hp > 1;
    f = game.makeFoe(1, 100);
    f.ac = f.hd = 0;
    game.strike(p, f);
    banish |= f.hp <= 0;
    game.foes[0] = game.makeFoe(0, 500);
    game.foes[0].ac = 0;
    game.actor = 0;
    game.nfoes = 1;
    game.attack(0);
    extra |= strstr(game.msg, "twice") != nullptr;
    assert(game.foes[0].maxhp - game.foes[0].hp <= 40);
  }
  assert(slow && venom && bind && silence && mercy && banish && extra);
  auto boss = game.makeFoe(10, 1);
  boss.ac = 0;
  auto kills = r.kills;
  while (boss.hp > 0)
    game.strike(p, boss);
  assert(r.bosses == 1 && r.kills == kills + 1 && g.copies[second].kills == 0);
  game.nfoes = 0;
  assert(saveState() && loadState() && g.copies[k].total == 42 && g.copies[k].bosses == 1 &&
         g.copies[k].uid == uid);
  int shrine = findFixture("Shrine");
  p.hp = 1;
  p.poison = 1;
  game.fixture(shrine);
  assert(p.hp == std::min(5u, p.maxhp) && !p.poison);
  std::cout
      << "Stable offers, repeat blessings, 14 effects, bounded strikes, boss credit, curse release, "
         "Shrine, pressure plate, merchant, reserve, copy isolation and allocation failure passed with "
      << unique.size() << " distinct instances.\n";
}
