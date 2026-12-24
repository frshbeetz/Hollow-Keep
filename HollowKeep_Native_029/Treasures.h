// Game methods. Offer rolls derive from immutable expedition, floor and fixture
// keys. Inspecting an altar never advances the combat or loot RNG.
int offer(int f, int pick) const {
  uint64_t s = g.origin ^ (uint64_t(e.depth) << 32) ^ uint64_t(f + 1) * 0x9e3779b97f4a7c15ULL;
  int pool[14];
  for (int i = 0; i < 14; i++)
    pool[i] = i;
  for (int i = 0; i <= pick; i++) {
    s ^= s >> 12;
    s ^= s << 25;
    s ^= s >> 27;
    std::swap(pool[i], pool[i + s % (14 - i)]);
  }
  return pool[pick];
}
bool altar(int i) const {
  return i >= 0 && i < e.featureCount && !g.used[i] && !strcmp(e.featureData[i].kind, "Altar") &&
         eq(e.here(), e.featureData[i].at) && !combat() && !g.town;
}
bool activeCopy(int k) const {
  for (auto &p : g.party)
    for (auto r : p.copies)
      if (r == uint32_t(k + 1))
        return true;
  return false;
}
bool eligible(int k, bool lift = false) const {
  if (k < 0 || k >= g.copies.size)
    return false;
  auto &c = g.copies[k];
  bool worn = c.where == 3 && activeCopy(k);
  if (lift)
    return worn && cursed(c.type) && !c.unbound;
  return (c.where == 1 || worn) && items[c.type].kind == 1 && !magical(c.type) && !cursed(c.type);
}
bool unbind(int f, int k) {
  if (!altar(f) || !eligible(k, true))
    return false;
  g.copies[k].unbound = 1;
  g.used[f] = 1;
  say("Binding lifted. The curse remains.");sound(SoundEvent::Consecrate);
  return true;
}
bool bound(const Member &p, int slot, int id) const {
  return cursed(id) && (!p.copies[slot] || !g.copies[p.copies[slot] - 1].unbound);
}
bool removeGear(int who, int slot) {
  if (who < 0 || who >= 4 || slot < 0 || slot > 1 || combat())
    return false;
  auto &p = g.party[who];
  auto &id = slot ? p.armor : p.weapon;
  if (id == NoGear || bound(p, slot, id) || g.inventory[id] >= 999)
    return false;
  if (p.copies[slot])
    releaseCopy(p, slot);
  else if (!add(id))
    return false;
  id = NoGear;
  return true;
}
bool consecrate(int f, int k, int choice, const char *name) {
  if (!altar(f) || !eligible(k) || choice < 0 || choice > 2 || !name || strlen(name) > 15)
    return false;
  auto &c = g.copies[k];
  if (c.total == UINT32_MAX)
    return false;
  int b = offer(f, choice);
  c.level[b]++;
  c.total++;
  if (name[0])
    strcpy(c.name, name);
  g.used[f] = 1;
  say("%s receives %s.", c.name[0] ? c.name : items[c.type].name, blessings[b]);sound(SoundEvent::Consecrate);
  return true;
}
const char *copyLabel(int k) const {
  auto &c = g.copies[k];
  return c.name[0] ? c.name : labelFor(c.type, c.known);
}
void recordBearer(ItemCopy &c, const Member &p) {
  if (!c.first[0])
    strcpy(c.first, p.name);
  if (!g.town)
    c.deepest = std::max(c.deepest, e.depth ? e.depth : uint32_t(e.s.l + 1));
}
void depthHistory() {
  if (g.town)
    return;
  for (auto &c : g.copies)
    if (items[c.type].kind == 1 && (c.where == 1 || (c.where == 3 && activeCopy(&c - g.copies.data))))
      c.deepest = std::max(c.deepest, e.depth ? e.depth : uint32_t(e.s.l + 1));
}
int blessing(const Member &p, int i) const {
  if (!p.copies[0])
    return 0;
  uint32_t v = g.copies[p.copies[0] - 1].level[i];
  int n = 0;
  while (v) {
    n++;
    v >>= 1;
  }
  return n;
}
bool boss(int id) const { return id == 9 || id == 10 || id == 17; }
bool poisonProof(int id) const { return undead(id) || id == 17 || id == 26 || id == 22; }
bool bindProof(int id) const { return boss(id) || id == 26 || id == 29; }
bool savesAgainst(const Foe &f, int bonus = 0) { return int(roll(20)) + f.hd >= 15 + bonus; }
int element(int id, int kind, int amount) const {
  if (kind == 2) {
    if (id == 27 || id == 15)
      return 0;
    if (id == 14 || id == 24 || id == 25)
      return amount + 2;
  }
  if (kind == 3) {
    if (id == 28 || id == 6)
      return amount / 2;
    if (id == 27 || id == 15)
      return amount + 2;
  }
  if (kind == 4 && (id == 22 || id == 26))
    return amount / 2;
  return amount;
}
int physicalDamage(int id, int weapon, int dmg, bool holy) const {
  if (weapon < 0)
    return dmg;
  int type = items[weapon].damage;
  if (id == 1 || id == 19 || id == 17 || id == 26)
    dmg += type == 1 ? 2 : type == 2 ? -2 : 0;
  if (id == 14 || id == 24 || id == 25)
    dmg += type == 0 ? 2 : type == 1 ? -1 : 0;
  if ((id == 5 || id == 26) && !holy && !magical(weapon))
    dmg -= 2;
  return std::max(1, dmg);
}
int attackBonus(const Member &p) const {
  auto *d = p.weapon == NoGear ? nullptr : &items[p.weapon];
  return attackBase[p.role] + mod(ability(p, d && (d->reach == 2 || d->finesse) ? 3 : 0)) +
         (int(p.level) - 1) / 2 + ((p.bless || p.prayer) ? 2 : 0) + jewelBonus(p, 1) + (p.haste ? 2 : 0) +
         (d ? d->attack : 0) + blessing(p, 0) - (p.ice ? 2 : 0) - (p.blind ? 4 : 0) - (p.curse ? 2 : 0);
}
bool proc(const Member &p, int i) {
  int n = blessing(p, i);
  return n && roll(100) <= uint32_t(std::min(85, 12 + 9 * n));
}
void credit(uint32_t ref, int species) {
  if (!ref || ref > uint32_t(g.copies.size))
    return;
  auto &c = g.copies[ref - 1];
  if (c.kills < UINT32_MAX)
    c.kills++;
  if (boss(species) && c.bosses < UINT32_MAX)
    c.bosses++;
}
int strike(Member &p, Foe &f) {
  const ItemDef *d = p.weapon == NoGear ? nullptr : &items[p.weapon];
  ItemCopy *c = p.copies[0] ? &g.copies[p.copies[0] - 1] : nullptr;
  if(f.hp<=0) return 0;
  bool landed=hit(attackBonus(p),f.ac-(d?d->penetration:0));
  int coating=0;
  if(c && c->coatUses && (landed || (d && d->reach==2))) {
    coating=c->coating; if(!--c->coatUses)c->coating=0;
  }
  if(!landed)return 0;
  int dmg = physicalDamage(f.id, int(p.weapon),
                           int(roll(d ? d->power : 2)) + mod(ability(p, 0)) + blessing(p, 1) +
                               (e.depth ? std::max(0, int(p.level) - 4) : 0),
                           c && c->total);
  dmg = std::max(1, dmg);
  for (int i = 2; i <= 4; i++) {
    int n = blessing(p, i);
    if (n)
      dmg += element(f.id, i, n);
  }
  if (undead(f.id))
    dmg += 2 * blessing(p, 5);
  if (proc(p, 3) && !savesAgainst(f))
    f.slow = 2;
  if (!poisonProof(f.id) && proc(p, 6) && !savesAgainst(f)) {
    f.poison = 3;
    f.poisonSource = p.copies[0];
  }
  if (!bindProof(f.id) && proc(p, 7) && !savesAgainst(f))
    f.stun = 1;
  if (proc(p, 8) && !savesAgainst(f))
    f.silence = 2;
  if (proc(p, 9))
    heal(p, blessing(p, 9));
  if (undead(f.id) && !boss(f.id) && f.hd <= 4 && proc(p, 13) && !savesAgainst(f))
    dmg = std::max(dmg, f.hp);
  if(coating==13 && !poisonProof(f.id) && !savesAgainst(f)){f.poison=std::max(f.poison,2);f.poisonSource=p.copies[0];}
  if(coating==14)dmg+=savesAgainst(f)?1:3;
  if(coating==15 && !bindProof(f.id) && !savesAgainst(f))f.stun=std::max(f.stun,1);
  if(coating==16){int fire=element(f.id,2,2);dmg+=fire;if(fire && !savesAgainst(f))f.burn=std::max(f.burn,1);}
  f.hp -= dmg;
  if (f.hp <= 0)
    credit(p.copies[0], f.id);
  return dmg;
}
enum LootSource { Ordinary, Locked, Trapped, Concealed, Boss };
int rarity(LootSource src) {
  static const int thresholds[][3] = {{50, 80, 95}, {40, 75, 95}, {35, 70, 93}, {25, 60, 90}, {0, 25, 75}};
  int r = roll(100);
  auto &t = thresholds[src];
  return r <= t[0] ? 0 : r <= t[1] ? 1 : r <= t[2] ? 2 : 3;
}
int loot(LootSource src = Ordinary) {
  int tier = rarity(src), choice[12] = {}, count[12] = {}, category = -1, n = 0;
  for (int i = 0; i < ItemCount; i++) {
    auto &d = items[i];
    if (d.kind == 9 || d.tier != tier)
      continue;
    int cat = d.potion >= 0 ? 11 : d.kind == 5 ? 4 : d.kind;
    int weight = 1 + int(i % 6 == environment) + int(d.price > 40 && difficulty() > 3);
    if (!count[cat] && roll(++n) == 1)
      category = cat;
    count[cat] += weight;
    if (int(roll(count[cat])) <= weight)
      choice[cat] = i;
  }
  return choice[category];
}
int utility(int id) const {
  for (int i = 0; i < 6; i++)
    if (!strcmp(items[id].name, utilityNames[i]))
      return i;
  return -1;
}
bool consumable(int id) const {
  return identifiableStack(id) || id == itemId("Bandage") || utility(id) >= 0;
}
int scaled(int n,int q) const { return (n*q+3)/4; }
bool coatingPotion(int id) const {return potionIndex(id)>=12 && !unknown(id);}
bool coatEligible(int k) const {
  if(k<0 || k>=g.copies.size)return false;
  auto &c=g.copies[k]; if(!c.where || items[c.type].kind!=1)return false;
  if(combat())return g.party[actor].hp && !g.party[actor].paralyzed && g.party[actor].copies[0]==uint32_t(k+1);
  if(c.where==1)return true;
  for(auto &m:g.party)if(m.copies[0]==uint32_t(k+1))return true;
  return false;
}
bool coatWeapon(int id,int k,int q=0) {
  q=pickDose(id,q); if(!q || !coatingPotion(id) || !coatEligible(k)){say("Cannot coat this weapon.");return false;}
  int flask=itemId("Empty flask"), a=potionIndex(id);
  if(q==1 && !roomFor(flask,1)){say("No room for an empty flask.");return false;}
  removeDose(id,q);
  if(q>1){++g.inventory[id];++g.partial[a][q-2];}else add(flask);
  auto &c=g.copies[k];c.coating=a+1;c.coatUses=6;
  say("%s coated: 6 %s.",copyLabel(k),items[c.type].reach==2?"shots":"hits");sound(SoundEvent::Potion);
  if(combat())finish();return true;
}
void applyDraught(int id,Member &p,int q){
  int a=potionIndex(id);identify(id);
    switch (a) {
    case 0:
    case 2:
      heal(p, scaled(a ? 25 : 10,q));
      break;
    case 1:
    case 3:
      p.mp = std::min(p.maxmp, p.mp + scaled(a == 1 ? 4 : 10,q));
      break;
    case 4:
      p.poison = 0;
      break;
    case 5:
      p.blind = 0;
      break;
    case 6:
      p.paralyzed = 0;
      break;
    case 7:
      p.burning = p.poison = p.blind = p.paralyzed = p.curse = p.ice = p.acid = 0;
      break;
    case 8:
      p.bless = std::max(p.bless,uint32_t(scaled(6,q)));
      break;
    case 9:
      p.protection = std::max(p.protection,uint32_t(scaled(6,q)));
      break;
    case 10:
      p.haste = std::max(p.haste,uint32_t(scaled(4,q)));
      break;
    case 11:
      p.veil = std::max(p.veil,uint32_t(scaled(4,q)));
      break;
    case 12:
      if (!save(p, 4))
        p.poison = std::max(p.poison,uint32_t(scaled(6,q)));
      break;
    case 13:
      hurt(p, scaled(save(p, 3) ? 4 : 9,q));
      break;
    case 14:
      if (!save(p, 4))
        p.paralyzed = std::max(p.paralyzed,uint32_t(scaled(2,q)));
      break;
    case 15:
      if (save(p, 3))
        hurt(p, scaled(5,q));
      else {
        hurt(p, scaled(8,q));
        p.burning = std::max(p.burning,uint32_t(scaled(2,q)));
      }
      break;
    }
}
bool supply(int id, int target,int q=0) {
  if ((combat() && (!g.party[actor].hp || g.party[actor].paralyzed)) || id < 0 || id >= ItemCount ||
      target < 0 || target > 3 || !consumable(id)) {say("Invalid supply or target.");return false;}
  if(!g.party[target].hp){say("Choose a living companion.");return false;}
  auto &p = g.party[target];
  int a = potionIndex(id), u = utility(id);
  if ((a == 1 || a == 3) && p.mp >= p.maxmp && !unknown(id)){say(!p.maxmp?"%s has no MP pool.":"%s has full mana.",p.name);return false;}
  if(a>=0){
    q=pickDose(id,q);int flask=itemId("Empty flask");
    if(!q)return false;
    if(!roomFor(flask,1)){say("No room for an empty flask.");return false;}
    removeDose(id,q);add(flask);applyDraught(id,p,q);
  }else{
    if(!take(id))return false;
    if (id == WildCap) {
      identify(id);
      if (save(p, 4)) {heal(p, 6);say("%s eats a healing cap.", p.name);}
      else {p.poison = 4;say("%s eats a toxic cap.", p.name);}
      if (combat())finish();return true;
    }
  if (u == 0)
    p.paralyzed = 0;
  else if (u == 1)
    p.blind = 0;
  else if (u == 2)
    heal(p, 8);
  else if (u == 3)
    p.poison = 0;
  else if (u == 4)
    p.veil = 2;
  else if (u == 5)
    p.ward = 4;
  else
    heal(p, 5);
  }
  say("%s uses %s.", p.name, items[id].name);sound(SoundEvent::Potion);
  if(a>=0 && q<4)append(" (%d/4 bottle)",q);
  if (combat())
    finish();
  return true;
}
bool toss(int id, int target,int q=0) {
  int a = potionIndex(id);
  if (a < 0 || target < 0 || target >= nfoes || foes[target].hp <= 0)
    return false;
  auto &p = g.party[actor];
  q=pickDose(id,q);
  if (!p.hp || p.paralyzed || !q || !removeDose(id,q))
    return false;
  auto &f = foes[target];
  if (!hit(attackBase[p.role] + mod(ability(p, 3)) + (p.level - 1) / 2, f.ac))
    say("The bottle misses.");
  else {
    bool seen = false;
    if (a == 12 && !poisonProof(f.id) && !savesAgainst(f)) {
      f.poison = std::max(f.poison,scaled(4,q));
      f.poisonSource = 0;
      seen = true;
    }
    if (a == 13) {
      f.hp -= scaled(savesAgainst(f) ? 5 : 11,q);
      seen = true;
    }
    if (a == 14 && !bindProof(f.id) && !savesAgainst(f)) {
      f.stun = std::max(f.stun,scaled(2,q));
      seen = true;
    }
    if (a == 15) {
      int d = element(f.id, 2, scaled(8,q));
      if (d) {
        f.hp -= d;
        if (!savesAgainst(f))
          f.burn = std::max(f.burn,scaled(3,q));
        seen = true;
      }
    }
    if (seen) {
      identify(id);
      say("Hit with %s.", items[id].name);
    } else
      say("Hit. No visible effect.");
  }
  finish();
  return true;
}
void exhausted(const char *k) {
  const char *labels[][2] = {{"Alcove", "The alcove is empty."},
                             {"Bookshelf", "Nothing of interest remains on the shelves."},
                             {"Skeleton", "Already searched."},
                             {"Sarcophagus", "Nothing of value remains."},
                             {"Weapon rack", "The rack is empty."},
                             {"Chest", "The chest is empty."},
                             {"Prison cell", "Nothing else of interest here."},
                             {"Shrine", "Its restorative power is spent."},
                             {"Altar", "Its divine power is exhausted."},
                             {"Fountain", "The water has lost its magical properties."},
                             {"Ritual circle", "The magic has faded."},
                             {"Enchanted mirror", "The glass is dark."},
                             {"Offering bowl", "The bowl accepts no more offerings."}};
  for (auto &x : labels)
    if (!strcmp(k, x[0])) {
      say("%s", x[1]);
      return;
    }
  say("Nothing remains here.");
}
void extraAction(int id, int x, int target) {
  if (x == 0) {
    if (!add(WildCap)) {
      say("Pack full. Leave the cap growing.");
      return;
    }
    say("Picked: %s.", itemLabel(WildCap));sound(SoundEvent::Harvest);
  }
  if (x == 1 || x == 2) {
    if (x == 2 && roll(2) == 1) {
      for (auto &p : g.party)
        if (p.hp)
          p.mp = std::min(p.maxmp, p.mp + 3);
      say("Crystal light restores mana.");
    } else {
      int n = 0, found = -1;
      for (int i = 0; i < ItemCount; i++)
        if ((x == 2 ? items[i].kind == 10 : potionIndex(i) >= 0 || utility(i) >= 0) && roll(++n) == 1)
          found = i;
      if (!add(found)) {
        say("Pack full.");
        return;
      }
      say("Recovered %s.", itemLabel(found));
    }
  }
  if (x == 3) {
    for (auto &p : g.party)
      if (p.hp)
        p.veil = 5;
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++)
        if (e.tile(x, y) != '#')
          e.s.seen[e.s.l][y][x] = 1;
    say("A vision reveals the floor and hides your party.");
  }
  if (x == 4) {
    if (target < 0 || target >= ItemCount || items[target].kind != 10 || !take(target)) {
      say("Choose a valuable to offer.");
      return;
    }
    for (auto &p : g.party)
      if (p.hp) {
        p.ward = 10;
        p.mp = p.maxmp;
      }
    say("Your gift returns as mana and protection.");
  }
  g.used[id] = 1;
  if(x==1)sound(SoundEvent::Chest);else if(x==2)sound(SoundEvent::Crystal);else if(x>=3)sound(SoundEvent::Divine);
}
