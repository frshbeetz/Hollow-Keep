#include "../HollowKeep_Native_0281/HollowKeep_Native_0281.ino"
#include <cassert>
#include <iostream>
static int row(int id) {
  ui.build();
  for (int i = 0; i < ui.n; i++)
    if (ui.rows[i].id == id)
      return i;
  abort();
}
static void pick(int id) {
  ui.selected = row(id);
  assert(ui.rows[ui.selected].enabled);
  action('a');
}
int main() {
  fsReady = sdReady = SD.available = true;
  resetRuntime();
  auto &g = game.g;
  gameLoaded = true;
  Controller fake;
  pad = &fake;
  Screen places[] = {Explore,       InnVisit,      TempleMenu, ShopMenu,
                     LodgingsVisit, CodexCategory, Guild,      GateVisit};
  int moves = 0;
  for (int i = 0; i < 8; i++)
    for (char d : {'l', 'r', 'w', 's'})
      for (char z : {'l', 'r', 'w', 's'}) {
        g.town = 1;
        ui.go(Town);
        ui.selected = i;
        refresh(false);
        assert(displayedTown == i);
        int next = townNeighbor(townNeighbor(i, d, true), z, true);
        queueNav(d, false);
        queueNav(z, false);
        loop();
        assert(displayedTown == next && ui.selected == next);
        if (i != next) {
          moves++;
          for (int k : {i, next})
            assert(display.lastY <= townSpots[k].y - 2 &&
                   display.lastY + display.lastH >= townSpots[k].y + 11);
        }
        action('a');
        assert(ui.view == places[next]);
      }
  g.town = 0;
  ui.go(Explore);
  action('u');
  assert(ui.view == Ledger);
  action('s');
  action('r');
  action('a');
  pick(2);
  action('u');
  assert(ui.view == Explore);
  action('u');
  assert(ui.focus == 1 && ui.ledgerTab == 1);
  action('u');
  assert(ui.view == Explore);
  action('j');
  assert(row(9) + 1 == row(4));
  pick(1);
  assert(ui.view == Ledger);
  action('b');
  assert(ui.view == Journal);
  pick(8);
  assert(ui.view == Inventory);
  int acid = itemId("Acid potion");
  game.add(acid);
  game.add(0);
  action('x');
  ui.build();
  assert(ui.n == 1 && ui.rows[0].id == acid && !strstr(ui.rows[0].label, "Acid"));
  pick(acid);
  action('j');
  assert(ui.view == Explore && g.inventory[acid] == 1);
  auto &p = g.party[1];
  game.learn(p, 27);
  game.learn(p, 24);
  action('j');
  pick(9);
  assert(strstr(ui.rows[row(1)].label, "MP"));
  pick(1);
  assert(!ui.rows[row(24)].enabled && strstr(ui.rows[row(24)].label, "combat only"));
  auto mp = p.mp;
  ui.selected = row(24);
  action('a');
  assert(ui.view == Spells && p.mp == mp);
  pick(23);
  assert(ui.view == Targets);
  action('b');
  assert(ui.view == Spells);
  pick(23);
  action('j');
  assert(ui.view == Explore && p.mp == mp);
  action('j');
  pick(9);
  pick(1);
  pick(27);
  assert(ui.view == Explore && p.mp == mp - 1 && p.bless);
  int altar = -1;
  for (int i = 0; i < FeatureCount; i++)
    if (!strcmp(features[i].kind, "Altar"))
      altar = i;
  auto at = features[altar].at;
  engine.s.x = at.x;
  engine.s.y = at.y;
  engine.s.l = at.l;
  int k = game.copyIndex(0);
  auto ritual = [&]() {
    action('a');
    pick(altar);
    pick(0);
    pick(k);
    pick(1);
    pick(1);
    assert(ui.editingWeapon);
    action('a');
    action('k');
    assert(ui.view == RitualConfirm);
  };
  ritual();
  action('b');
  assert(ui.view == CreateName);
  action('b');
  action('b');
  action('b');
  action('b');
  action('b');
  action('b');
  assert(ui.view == Explore && !g.used[altar] && !g.copies[k].name[0]);
  ritual();
  pick(1);
  assert(g.used[altar] && g.copies[k].total == 1 && !strcmp(g.copies[k].name, "Q"));
  action('b');
  ui.selected = row(0);
  action('m');
  assert(ui.view == WeaponInfo);
  action('b');
  action('b');
  game.actor = 0;
  game.nfoes = 1;
  game.foes[0] = game.makeFoe(1, 20);
  ui.go(Combat);
  pick(3);
  pick(acid);
  pick(1);
  action('b');
  assert(ui.view == PotionMode);
  action('j');
  action('j');
  assert(ui.view == Combat && game.actor == 0 && g.inventory[acid] == 1);
  int heal = itemId("Healing potion");
  g.party[0].hp = 3;
  pick(3);
  pick(heal);
  pick(0);
  pick(0);
  assert(g.party[0].hp == 13 && game.actor == 1);
  pick(3);
  pick(heal);
  pick(0);
  pick(0);
  assert(g.party[0].hp == 20 && game.actor == 2);
  resetRuntime();
  assert(!ui.remembered && !ui.rememberTab);
  ui.resetDraftBook();
  ui.go(Workshop);
  pick(0);
  for (int i = 0; i < 5; i++) {
    pick(9);
    pick(6 + i);
    assert(ui.draftBrush == "MACEO"[i]);
    assert(g.draft.carve(1 + i, 1, ui.draftBrush));
  }
  encodeDraft();
  uint32_t n, a;
  assert(decodeDraft(n, a));
  for (int i = 0; i < 5; i++)
    assert(checkedDraft[0].cells[1][1 + i] == "MACEO"[i]);
  std::cout << "128 queued Greyhaven paths (" << moves
            << " moves), dirty bounds, displayed destinations, journal, spells, nested cancellation, altar "
               "naming, unknown filter, self/ally and Workshop brushes passed.\n";
}
