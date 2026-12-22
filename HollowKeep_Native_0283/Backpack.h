// Included inside UI. Keep one row per stack or physical copy, with global selection.
int bagStart[6] = {}, bagReturn = 0, pager = 0;
bool usableNow(int id, int k = -1) {
  if (game.consumable(id))
    return true;
  auto &d = items[id];
  if (d.kind != 4 && d.kind != 8)
    return false;
  int prior = game.chosen[id];
  if (k >= 0)
    game.selectCopy(k);
  bool ok = game.castOK(game.actor, d.spell, id);
  game.chosen[id] = prior;
  if (!ok)
    return false;
  if (!strcmp(spells[d.spell].target, "dead")) {
    for (auto &p : game.g.party)
      if (!p.hp)
        return true;
    return false;
  }
  if (d.spell == 32 || d.spell == 30) {
    for (int j = 0; j < game.nfoes; j++)
      if (game.foes[j].hp > 0 &&
          (d.spell == 32 ? game.humanoid(game.foes[j].id) : game.undead(game.foes[j].id)))
        return true;
    return false;
  }
  return true;
}
bool hasCombatItem() {
  for (int i = 0; i < ItemCount; i++)
    if (game.g.inventory[i] && !tracked(i) && usableNow(i))
      return true;
  for (int k = 0; k < game.g.copies.size; k++) {
    auto &c = game.g.copies[k];
    if (c.where == 1 && items[c.type].kind == 8 && usableNow(c.type, k))
      return true;
  }
  return false;
}
void buildBag() {
  auto &g = game.g;
  char b[72], label[62];
  const int torch = itemId("Torch");
  auto stack = [&](int i) {
    unsigned long qty = i == torch ? e.s.torches : g.inventory[i];
    if (!qty || (unknownOnly && !game.unknown(i)) || (game.combat() && !usableNow(i)))
      return;
    game.displayLabel(i, label, sizeof(label));
    if(potionIndex(i)>=0){for(int q=4;q>=1;q--){
      auto count=game.doseCount(i,q);if(!count)continue;
      if(q==4)snprintf(b,sizeof(b),"%s x%lu",label,(unsigned long)count);
      else snprintf(b,sizeof(b),"%d/4 %.42s x%lu",q,label,(unsigned long)count);
      row(b,i,true,-1,q);
    }}else {snprintf(b, sizeof(b), "%s x%lu", label, qty);row(b,i);}
  };
  int bottles[32] = {};
  for (int i = 0; i < ItemCount; i++) {
    int pi = potionIndex(i);
    if (pi >= 0 && g.inventory[i])
      bottles[game.unknown(i) ? 16 + g.appearance[pi] : pi] = i + 1;
  }
  for (int v : bottles)
    if (v)
      stack(v - 1);
  int first[] = {itemId("Bandage"), torch, itemId("Bronze key"), itemId("Lockpick")};
  for (int i : first)
    stack(i);
  for (int i = 0; i < ItemCount; i++) {
    if (items[i].kind != 3 || potionIndex(i) >= 0)
      continue;
    bool skip = false;
    for (int j : first)
      skip |= j == i;
    if (!skip)
      stack(i);
  }
  auto stacks = [&](int kind) {
    for (int i = 0; i < ItemCount; i++)
      if (items[i].kind == kind && !tracked(i))
        stack(i);
  };
  stacks(4);
  for (int category = 1; category <= 2; category++) {
    bagStart[category] = n;
    if (category == 2 && !game.combat())
      stacks(2);
    for (int k = 0; k < g.copies.size; k++) {
      auto &c = g.copies[k];
      if (c.where != 1 || (unknownOnly && c.known))
        continue;
      bool wand = items[c.type].kind == 8;
      if (wand != (category == 1) || (game.combat() && (!wand || !usableNow(c.type, k))))
        continue;
      if (wand && c.known)
        snprintf(b, sizeof(b), "%s [%d] %u ch", game.copyLabel(k), k + 1, c.charge);
      else if(c.coatUses)
        snprintf(b,sizeof(b),"C%u %.38s [%d]",unsigned(c.coatUses),game.copyLabel(k),k+1);
      else
        snprintf(b, sizeof(b), "%s [%d]", game.copyLabel(k), k + 1);
      row(b, c.type, true, k);
    }
  }
  bagStart[3] = n;
  if (!game.combat())
    stacks(5);
  bagStart[4] = n;
  if (!game.combat())
    stacks(10);
  bagStart[5] = n;
}
int bagSize() const { return game.combat() ? 4 : 16; }
int bagGroup() const {
  int j = 0;
  while (n && j < 4 && selected >= bagStart[j + 1])
    j++;
  return j;
}
int bagTop() const {
  int start = bagStart[bagGroup()];
  return start + ((selected - start) / bagSize()) * bagSize();
}
int bagEnd() const { return std::min(bagTop() + bagSize(), bagStart[bagGroup() + 1]); }
int bagPages(int j) const { return (bagStart[j + 1] - bagStart[j] + bagSize() - 1) / bagSize(); }
void bagFlip(int dir) {
  if (!n)
    return;
  int start = bagTop(), end = bagEnd();
  selected = dir > 0 ? end % n : (start + n - 1) % n;
  selected = bagTop();
  pager = 0;
}
void bagMove(char key) {
  if (!n)
    return;
  int top = bagTop(), end = bagEnd(), col = (selected - top) % 2;
  if (pager) {
    if (key == 'l' || key == 'r') {
      pager = -pager;
      return;
    }
    col = pager > 0;
    pager = 0;
    int y = key == 's' ? top : top + ((end - top - 1) / 2) * 2;
    selected = std::min(y + col, end - 1);
    return;
  }
  if (key == 'l' || key == 'r') {
    if (key == 'l' && col)
      selected--;
    else if (key == 'r' && !col && selected + 1 < end)
      selected++;
    else
      bagFlip(key == 'r' ? 1 : -1);
  } else {
    int next = selected + (key == 's' ? 2 : -2);
    if (next >= top && next < end)
      selected = next;
    else if (next == end && col)
      selected = end - 1;
    else
      pager = col ? 1 : -1;
  }
}
