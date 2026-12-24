#pragma once
#include "Game.h"
#include "TownArt.h"
#include "PortraitArt.h"
namespace hk {
enum Screen {
  Explore,
  Town,
  Combat,
  Interact,
  Chest,
  Inventory,
  Buy,
  Sell,
  Party,
  Temple,
  Codex,
  Spells,
  Targets,
  CreateRole,
  CreateName,
  Dead,
  Journal,
  Jewelry,
  Lore,
  SpellItems,
  CodexCategory,
  Formation,
  Workshop,
  DraftEdit,
  DraftPlay,
  CodexDetail,
  MemberMenu,
  StorageMenu,
  StorageConfirm,
  Ledger,
  Expeditions,
  Lift,
  IdentifyShop,
  SeedEdit,
  Title,
  ShopMenu,
  TempleMenu,
  ResetConfirm,
  CompanyMenu,
  DraftBrush,
  PlateMenu,
  PlateItems,
  Vending,
  Slots,
  ImportConfirm,
  CardMenu,
  DraftArchive,
  SaveManager,
  SaveDetail,
  SaveName,
  SaveConfirm,
  Guild,
  GuildMember,
  GuildSwap,
  GuildDismiss,
  DraftMedium,
  DraftDetail,
  DraftDelete,
  NewSaveMode,
  NewSaveMedium,
  MemoryStatus,
  InnVisit,
  LodgingsVisit,
  GateVisit,
  PortraitPick,
  Casters,
  PotionMode,
  Ritual,
  Offering,
  RitualWeapon,
  RitualBlessing,
  RitualName,
  RitualConfirm,
  WeaponInfo, SellConfirm, ShutdownConfirm, Farewell, Spinning, CoatWeapon, CoatConfirm, FountainConfirm, AudioOptions
};
struct MenuRow {
  char label[62];
  int id;
  bool enabled;
  int copy;
  int dose;
};
class UI {
public:
  Game &game;
  Engine &e;
  Screen view = Town, returnTo = Explore;
  AudioPrefs audioPrefs; Screen audioOrigin=StorageMenu;
  int selected = 0, n = 0, focus = 0, operation = 0, source = -1, which = -1, who = 0, spell = -1,
      scroll = -1;
  struct MenuRows {
    MenuRow small[ItemCount + 32];
    Buffer<MenuRow> more;
    int capacity = ItemCount + 32;
    bool ensure(int count) {
      if (count <= capacity)
        return true;
      if (!more.resize(count))
        return false;
      capacity = count;
      return true;
    }
    MenuRow &operator[](int i) { return more.size ? more[i] : small[i]; }
  } rows;
  int sourceDose=0, coatingCopy=-1;
  int saleId=-1,saleCopy=-1,saleRow=0; bool shutdownRequest=false, spinRequest=false;
  bool unknownOnly = false, lifting = false, editingWeapon = false, renaming = false;
  int ritualSlot = -1, ritualChoice = 0, altarId = -1, overlay = 0, remembered = 0, rememberTab = 0,
      inspected = -1;
  Screen ledgerOrigin = Party, spellOrigin = MemberMenu, inspectOrigin = Ledger;
  Screen home() const { return game.combat() ? Combat : game.g.town ? Town : Explore; }
  void resetSession() {
    overlay = remembered = rememberTab = focus = ledgerTab = guildNameMode = 0;
    unknownOnly = editingWeapon = false;
    source = scroll = ritualSlot = -1;
    ledgerOrigin = Party;
  }
  void inspect(Screen origin) {
    ledgerOrigin = origin;
    focus = remembered;
    ledgerTab = rememberTab;
    go(Ledger);
  }
  void toggle(int mode) {
    source = spell = scroll = ritualSlot = -1;
    operation = guildNameMode = 0;
    editingWeapon = false;
    unknownOnly = false;
    if (overlay == mode || (mode == 2 && (view == Ledger || view == MemberMenu || view == Formation ||
                                          view == Jewelry || view == Party ||
                                          (view == WeaponInfo && inspectOrigin != Inventory &&
                                           inspectOrigin != Buy && inspectOrigin != Sell)))) {
      go(home());
      return;
    }
    overlay = mode;
    if (mode == 2)
      inspect(home());
    else
      go(Journal);
  }
  bool gameplay() const {
    switch (view) {
    case Title:
    case ShutdownConfirm:
    case Farewell:
    case AudioOptions:
    case Spinning:
    case SellConfirm:
    case SaveManager:
    case SaveName:
    case SaveDetail:
    case SaveConfirm:
    case NewSaveMode:
    case NewSaveMedium:
    case StorageMenu:
    case StorageConfirm:
    case ResetConfirm:
    case MemoryStatus:
    case CardMenu:
    case Workshop:
    case DraftEdit:
    case DraftPlay:
    case DraftBrush:
    case DraftMedium:
    case DraftArchive:
    case DraftDetail:
    case DraftDelete:
    case SeedEdit:
    case Expeditions:
    case ImportConfirm:
    case Dead:
      return false;
    default:
      return true;
    }
  }
  const char *reason(int i) const {
    auto &p = game.g.party[who];
    if (!p.hp)
      return "dead";
    if (p.paralyzed)
      return "paralyzed";
    if (game.combat() && who != game.actor)
      return "not your turn";
    if (p.mp < uint32_t(spells[i].level))
      return "low MP";
    if (!game.castOK(who, i))
      return game.combat()                        ? "field only"
             : !strcmp(spells[i].target, "field") ? "dungeon only"
                                                  : "combat only";
    if (!strcmp(spells[i].target, "dead")) {
      for (auto &m : game.g.party)
        if (!m.hp)
          return "";
      return "no fallen ally";
    }
    if (i == 21 || i == 22) {
      for (auto &c : game.g.copies)
        if (c.where == 1 &&
            (i == 22 ? !c.known : c.known && items[c.type].kind == 8 && c.charge < items[c.type].power))
          return "";
      if (i == 22)
        for (int k = 0; k < ItemCount; k++)
          if (game.g.inventory[k] && identifiableStack(k) && game.unknown(k))
            return "";
      return "no target";
    }
    if (i == 32 || i == 30) {
      bool any = false;
      for (int j = 0; j < game.nfoes; j++)
        if (game.foes[j].hp > 0 &&
            (i == 32 ? game.humanoid(game.foes[j].id) : game.undead(game.foes[j].id)))
          any = true;
      if (!any)
        return i == 32 ? "no humanoid" : "no undead";
    }
    if (i == 10) {
      int k = game.chestHere();
      if ((k < 0 || !(game.g.chest[k] & 1)) &&
          e.tile(e.s.x + dx[e.s.facing], e.s.y + dy[e.s.facing]) != '+')
        return "no lock";
    }
    return "";
  }
  char name[33] = "New hero";
  int guildTarget = -1, guildNameMode = 0;
  int rumorIndex = -1;
  int portraitChoice = 1, portraitContext = 0, ledgerTab = 0;
  int browseMode = -1, importSource = 0;
  bool importPending = false;
  int resumeCount[2] = {}, resumeLocation[2] = {};
  bool resumeAmbiguous[2] = {};
  char resumeName[2][33] = {};
  int cursor = 0, keyRow = 0, keyCol = 0;
  bool lowerKeys = false;
  bool requestFull = false, requestSave = false;
  int storageRequest = 0;
  int managedIndex = 0, managedOperation = 0, newSaveMode = 0;
  bool newSaveName = false, newSaveCard = false;
  static constexpr int ManagedPageSize = 5;
  char managedRows[ManagedPageSize][62] = {};
  bool managedValid[ManagedPageSize] = {};
  int managedLocations[ManagedPageSize] = {}, managedModes[ManagedPageSize] = {}, managedCount = 0;
  uint64_t managedKeys[ManagedPageSize] = {}, managedAnchor = 0;
  bool managedPrev = false, managedNext = false;
  char managedInfo[62] = {};
  int templeService = 0;
  Screen codexOrigin = Town, partyOrigin = Town, inventoryOrigin = Explore;
  bool titleRequest = false, draftSaveRequest = false, mainSaved = false, endlessSaved = false;
  int expeditionRequest = 0;
  int travelRequest = 0;
  uint32_t liftTarget = 0, liftUnlocked = 1, worldSeed = 0;
  int seedCursor = 0;
  char seedDigits[9] = "00000001";
  int draftX = 1, draftY = 1, draftFacing = 1, detailID = 0, detailIndex = 0, detailCount = 0;
  Screen companyOrigin = Town, targetOrigin = Combat;
  struct TemplateTile {
    uint64_t key = 0;
    char title[33] = {}, author[33] = {};
    int floors = 0;
    bool valid = false, card = false;
    bool map[H][W] = {};
  };
  TemplateTile templates[3];
  int templateCount = 0, templateIndex = 0, templateNameMode = 0;
  uint64_t templateAnchor = 0;
  bool templatePrev = false, templateNext = false, templateDestCard = false;
  char templateTitle[33] = {};
  static constexpr int DraftLimit = 4;
  DraftFloor draftFloors[DraftLimit];
  int draftCount = 1, draftFloor = 0;
  char draftBrush = '#';
  bool draftOpened[DraftLimit][H][W] = {};
  void resetDraftBook() {
    draftCount = 1;
    draftFloor = 0;
    for (int i = 0; i < DraftLimit; i++)
      draftFloors[i] = DraftFloor{};
    game.g.draft = draftFloors[0];
    draftBrush = '#';
    memset(draftOpened, 0, sizeof(draftOpened));
  }
  void rememberDraft() { draftFloors[draftFloor] = game.g.draft; }
  void changeDraft(int i, bool arriveAtExit = false) {
    if (i < 0 || i >= draftCount)
      return;
    rememberDraft();
    draftFloor = i;
    game.g.draft = draftFloors[i];
    draftX = arriveAtExit ? game.g.draft.exitX : game.g.draft.entranceX;
    draftY = arriveAtExit ? game.g.draft.exitY : game.g.draft.entranceY;
  }
  bool validDraftBook() {
    rememberDraft();
    for (int i = 0; i < draftCount; i++)
      if (!draftFloors[i].validate())
        return false;
    return true;
  }
  bool walkableDraft(int x, int y) const {
    auto &f = game.g.draft;
    return f.passable(x, y) && (strchr(".VSMACEO", f.cells[y][x]) || draftOpened[draftFloor][y][x]);
  }
  UI(Game &g) : game(g), e(g.e) {}
  static int keyCount(int r) { return r == 0 || r == 3 ? 10 : r == 1 ? 9 : r == 2 ? 7 : 5; }
  const char *keyLabel(int r, int c) const {
    static const char *keys[] = {"QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM", "1234567890"};
    static const char *small[] = {"qwertyuiop", "asdfghjkl", "zxcvbnm", "1234567890"};
    static const char *special[] = {"Aa", "-", "Space", "Del", "Done"};
    static char ch[2];
    if (r == 4)
      return special[c];
    ch[0] = (lowerKeys ? small : keys)[r][c];
    ch[1] = 0;
    return ch;
  }
  void appendKey(char c) {
    size_t len = strlen(name);
    if (len < (view == SaveName ? 32u : 15u)) {
      name[len] = c;
      name[len + 1] = 0;
    }
  }
  void keyboard(char c) {
    if (c == 'b') {
      back();
      return;
    }
    if (c == 'w' || c == 's') {
      keyRow = (keyRow + (c == 'w' ? 4 : 1)) % 5;
      keyCol = std::min(keyCol, keyCount(keyRow) - 1);
      return;
    }
    if (c == 'l' || c == 'r') {
      int n = keyCount(keyRow);
      keyCol = (keyCol + (c == 'l' ? n - 1 : 1)) % n;
      return;
    }
    if (c == 'x' || (c == 'a' && keyRow == 4 && keyCol == 3)) {
      size_t n = strlen(name);
      if (n)
        name[n - 1] = 0;
      return;
    }
    if (c == 'm' || (c == 'a' && keyRow == 4 && keyCol == 2)) {
      appendKey(' ');
      return;
    }
    if (c == 'a' && keyRow == 4 && keyCol == 0) {
      lowerKeys = !lowerKeys;
      return;
    }
    if (c == 'a' && keyRow == 4 && keyCol == 1) {
      appendKey('-');
      return;
    }
    if (c == 'a' && keyRow < 4) {
      appendKey(keyLabel(keyRow, keyCol)[0]);
      return;
    }
    if (c != 'k' && !(c == 'a' && keyRow == 4 && keyCol == 4))
      return;
    size_t n = strlen(name);
    while (n && name[n - 1] == ' ')
      name[--n] = 0;
    if (editingWeapon) {
      editingWeapon = false;
      go(RitualConfirm);
      return;
    }
    if (!n) {
      game.say("Enter a name.");
      return;
    }
    if (view == SaveName && newSaveName) {
      storageRequest = 95;
      return;
    }
    if (view == SaveName && templateNameMode) {
      storageRequest = templateNameMode == 1 ? 106 : 107;
      return;
    }
    if (view == SaveName) {
      storageRequest = 84;
      go(SaveDetail);
      selected = 1;
    } else if (guildNameMode == 2) {
      guildNameMode = 0;
      auto &p = guildTarget < 4 ? game.g.party[guildTarget] : game.g.reserve[guildTarget - 4];
      strcpy(p.name, name);
      go(GuildMember);
      requestSave = true;
    } else {
      portraitContext = guildNameMode == 1 ? 3 : 4;
      portraitChoice = which * 8 + 1;
      go(PortraitPick);
    }
  }
  void portraitAction(char c) {
    if (c == 'b') {
      go(portraitContext == 1 ? GuildMember : portraitContext == 2 ? Ledger : CreateName);
      return;
    }
    int d = c == 'l' ? -1 : c == 'r' ? 1 : c == 'w' ? -4 : c == 's' ? 4 : c == 'x' ? -8 : c == 'm' ? 8 : 0;
    if (d) {
      portraitChoice = (portraitChoice - 1 + d + 32) % 32 + 1;
      return;
    }
    if (c != 'a')
      return;
    if (!game.g.town) {
      go(Party);
      return;
    }
    if (portraitContext == 1 || portraitContext == 2) {
      auto &p = portraitContext == 2 ? game.g.party[focus]
                : guildTarget < 4    ? game.g.party[guildTarget]
                                     : game.g.reserve[guildTarget - 4];
      p.portrait = portraitChoice;
      go(portraitContext == 1 ? GuildMember : Ledger);
      requestSave = true;
      return;
    }
    int slot = -1;
    for (int i = 0; i < 16; i++)
      if (!game.g.reserve[i].name[0]) {
        slot = i;
        break;
      }
    if (slot >= 0 && game.recruitReserve(which, name)) {
      game.g.reserve[slot].portrait = portraitChoice;
      if (portraitContext == 4)
        game.swapReserve(focus, slot);
      requestSave = true;
      game.say("Adventurer recruited.");
    } else
      game.say("Reserve roster full.");
    guildNameMode = 0;
    go(portraitContext == 3 ? Guild : Party);
  }
#include "Backpack.h"
  void go(Screen s) {
    if (view == Inventory)
      bagReturn = selected;
    bool restore = s == Inventory && (view == Targets || view == WeaponInfo || view == PotionMode ||
                                      view == SpellItems || view == Jewelry || view == CoatWeapon || view == CoatConfirm);
    if (s == Inventory && !restore)
      unknownOnly = false;
    pager = 0;
    if (s == Town || s == Explore || s == Combat || s == Title)
      overlay = 0;
    view = s;
    selected = restore ? bagReturn : 0;
    if (s == SaveName || s == CreateName) {
      keyRow = keyCol = 0;
      lowerKeys = false;
    }
  }
  void row(const char *label, int id, bool enabled = true, int copy = -1, int dose=0) {
    if (n >= rows.capacity)
      return;
    snprintf(rows[n].label, sizeof(rows[n].label), "%s", label);
    rows[n].id = id;
    rows[n].copy = copy;
    rows[n].dose = dose;
    rows[n++].enabled = enabled;
  }
  void equippedRows() {
    char b[62];
    for (auto &p : game.g.party) {
      for (int j = 0; j < 5; j++) {
        int id = j == 0   ? int(p.weapon)
                 : j == 1 ? int(p.armor)
                 : j == 4 ? int(p.neck) - 1
                          : int(p.ring[j - 2]) - 1;
        if (id < 0 || id >= ItemCount)
          continue;
        snprintf(b, sizeof(b), "%s(E) - %s", p.copies[j] ? game.copyLabel(p.copies[j] - 1) : items[id].name,
                 p.name);
        row(b, id, false, p.copies[j] ? int(p.copies[j]) - 1 : -1);
      }
    }
  }
  void build() {
    n = 0;
    if ((view == Inventory || view == Sell || view == PlateItems || view == Buy || view == RitualWeapon ||
         view == SpellItems || view == IdentifyShop || view == CoatWeapon) &&
        !rows.ensure(ItemCount + 80 + game.g.copies.size)) {
      game.say("Menu memory unavailable.");
      selected = 0;
      return;
    }
    auto &g = game.g;
    char b[62], label[62];
    switch (view) {
    case Title:
      if (resumeCount[0]) {
        if (resumeAmbiguous[0])
          row("Continue Campaign: choose expedition", 0);
        else {
          snprintf(b, sizeof(b), "Continue Campaign: %.32s [%s]", resumeName[0],
                   resumeLocation[0] > 0 ? "SD" : "Flash");
          row(b, 0);
        }
      } else
        row(mainSaved ? "Continue main campaign" : "New main campaign", 0);
      if (resumeCount[1]) {
        if (resumeAmbiguous[1])
          row("Continue Endless Descent: choose expedition", 5);
        else {
          snprintf(b, sizeof(b), "Continue Endless Descent: %.24s [%s]", resumeName[1],
                   resumeLocation[1] > 0 ? "SD" : "Flash");
          row(b, 5);
        }
      } else
        row("The Endless Descent", 1);
      row("Dungeon Workshop", 2);
      row("Save Manager", 4);
      row("System", 3);
      row("Shutdown", 6);
      break;
    case ShutdownConfirm:
      row("Cancel", 0); row("Save and shut down", 1); break;
    case SellConfirm:
      row("Cancel", 0);
      if(saleCopy>=0)snprintf(b,sizeof(b),"Sell %.31s [%d] - %u G",game.copyLabel(saleCopy),saleCopy+1,items[saleId].price/2);
      else snprintf(b,sizeof(b),"Sell %.38s - %u G",items[saleId].name,items[saleId].price/2);
      row(b,1); break;
    case Town:
      row("Enter the Keep", 0, game.alive());
      row("Inn", 1);
      row("Temple", 2);
      row("Shop", 3);
      row("Lodgings", 4);
      row("Codex", 5);
      row("Guild", 8);
      row("Town Gate", 6);
      break;
    case InnVisit:
      row("Return to Greyhaven", 0);
      row("Stay the night (5 G)", 1, g.gold >= 5 && game.alive());
      row("Hear rumor", 2);
      break;
    case LodgingsVisit:
      row("Party", 0);
      row("Inventory", 1);
      row("Return to Greyhaven", 2);
      break;
    case GateVisit:
      row("Save Expedition", 0);
      row("Main Menu", 1);
      row("Return to Greyhaven", 2);
      break;
    case Guild:
      row("Create adventurer", 20);
      for (int i = 0; i < 20; i++) {
        auto &p = i < 4 ? g.party[i] : g.reserve[i - 4];
        if (!p.name[0])
          continue;
        snprintf(b, sizeof(b), "%s %s L%lu %s", i < 4 ? "Party" : "Reserve", p.name, (unsigned long)p.level,
                 roles[p.role]);
        row(b, i);
      }
      row("Return to town", 21);
      break;
    case GuildMember: {
      auto &p = guildTarget < 4 ? g.party[guildTarget] : g.reserve[guildTarget - 4];
      snprintf(b, sizeof(b), "%s L%lu %s HP %lu/%lu", p.name, (unsigned long)p.level, roles[p.role],
               (unsigned long)p.hp, (unsigned long)p.maxhp);
      row(b, 99, false);
      snprintf(b, sizeof(b), "STR %d INT %d WIS %d DEX %d CON %d CHA %d", ability(p, 0), ability(p, 1),
               ability(p, 2), ability(p, 3), ability(p, 4), ability(p, 5));
      row(b, 98, false);
      row("Rename", 0);
      row("Change portrait", 4);
      if (guildTarget >= 4) {
        row("Swap into active party", 1);
        row("Dismiss adventurer", 2);
      }
      row("Guild roster", 3);
      break;
    }
    case GuildSwap:
      for (int i = 0; i < 4; i++)
        row(g.party[i].name, i);
      break;
    case GuildDismiss:
      row("Cancel", 0);
      row("Confirm dismissal", 1);
      break;
    case TempleMenu:
      row("Resurrect - 100 G", 0);
      row("Remove Afflictions - 50 G", 1);
      row("Identify Item - 5 G", 2);
      break;
    case ShopMenu:
      row("Buy", 0);
      row("Sell", 1);
      break;
    case CompanyMenu:
      row("Inventory", 0);
      row("Inspect", 1);
      break;
    case Workshop:
      row("Generate seeded floor", 0);
      row("Edit floor", 1);
      row("Validate connectivity", 2);
      row("Test walk", 3);
      row("Save draft", 4);
      row("Previous floor", 6, draftFloor > 0);
      row("Next floor", 7, draftFloor + 1 < draftCount);
      row("Add floor", 8, draftCount < DraftLimit);
      row("Tile brush", 9);
      row("Main Menu", 5);
      row("Dungeon Save Manager", 10);
      break;
    case DraftBrush:
      row("Wall / passage toggle", 0);
      row("Wooden door", 1);
      row("Secret passage", 2);
      row("Rubble", 3);
      row("Vending machine", 4);
      row("Slot machine", 5);
      for (int i = 0; i < 5; i++)
        row(extras[i], 6 + i);
      break;
    case Journal:
      row("Return to Expedition", 0);
      row("Party", 1);
      row("Inventory", 8, !game.combat() || (g.party[game.actor].hp && !g.party[game.actor].paralyzed));
      row("Light Torch", 2, !game.combat() && !g.town);
      row("Short Rest", 3, !game.combat() && !g.town);
      row("Spells", 9);
      row("Codex", 4);
      row("Save Expedition", 5, !game.combat());
      row("Save & Main Menu", 6, !game.combat());
      row("Refresh Display", 7);
      row("Audio Settings", 10);
      break;
    case Casters:
      for (int i = 0; i < 4; i++) {
        auto &p = g.party[i];
        if (!p.known[0] && !p.known[1])
          continue;
        snprintf(b, sizeof(b), "%s  MP %u/%u", p.name, unsigned(p.mp), unsigned(p.maxmp));
        row(b, i);
      }
      break;
    case PotionMode:
      row("Drink / administer", 0);
      if(game.combat())row("Throw at enemy", 1);
      if(game.coatingPotion(source))row("Coat weapon (1/4)",2);
      break;
    case CoatWeapon:
      for(int k=0;k<g.copies.size;k++)if(game.coatEligible(k)){
        auto &c=g.copies[k];
        if(c.coatUses)snprintf(b,sizeof(b),"C%u %.32s [%d]",unsigned(c.coatUses),game.copyLabel(k),k+1);
        else snprintf(b,sizeof(b),"%.40s [%d]",game.copyLabel(k),k+1);
        row(b,k);
      }
      break;
    case CoatConfirm:
      row("Cancel",0);
      if(coatingCopy>=0 && coatingCopy<g.copies.size)
        snprintf(b,sizeof(b),"%s %.32s",g.copies[coatingCopy].coatUses?"Replace coat:":"Coat",game.copyLabel(coatingCopy));
      else snprintf(b,sizeof(b),"Coat weapon");
      row(b,1);break;
    case FountainConfirm:
      row("Cancel",0);row("Drink from fountain",1);break;
    case Ritual:
      row("Consecrate a weapon", 0);
      row("Lift a binding curse", 1);
      break;
    case RitualWeapon:
      for (int k = 0; k < g.copies.size; k++)
        if (game.eligible(k, lifting)) {
          auto &c = g.copies[k];
          snprintf(b, sizeof(b), "%s [%d] %s", game.copyLabel(k), k + 1,
                   c.where == 3 ? "equipped" : "pack");
          row(b, k);
        }
      break;
    case RitualBlessing:
      for (int i = 0; i < 3; i++) {
        int j = game.offer(altarId, i);
        snprintf(b, sizeof(b), "%s +%u / %s", blessings[j], unsigned(g.copies[ritualSlot].level[j] + 1),
                 blessingInfo[j]);
        row(b, i);
      }
      break;
    case RitualName:
      row("Keep current name", 0);
      row("Inscribe a name", 1);
      break;
    case RitualConfirm:
      if (lifting)
        snprintf(b, sizeof(b), "Unbind %s", game.copyLabel(ritualSlot));
      else
        snprintf(b, sizeof(b), "Bless %s with %s", name[0] ? name : game.copyLabel(ritualSlot),
                 blessings[game.offer(altarId, ritualChoice)]);
      row(b, 1);
      row("Cancel ritual", 0);
      break;
    case Offering:
      for (int i = 0; i < ItemCount; i++)
        if (items[i].kind == 10 && g.inventory[i])
          row(items[i].name, i);
      break;
    case IdentifyShop:
      for (int i = 0; i < ItemCount; i++)
        if (g.inventory[i] && identifiableStack(i) && game.unknown(i))
          row(game.itemLabel(i), i, g.gold >= 5);
      for (int k = 0; k < g.copies.size; k++) {
        auto &c = g.copies[k];
        if (c.where == 1 && !c.known) {
          snprintf(b, sizeof(b), "%s [%d]", game.labelFor(c.type, false), k + 1);
          row(b, c.type, g.gold >= 5, k);
        }
      }
      break;
    case Expeditions:
      if (resumeCount[1] && !resumeAmbiguous[1]) {
        snprintf(b, sizeof(b), "Resume %.32s [%s]", resumeName[1], resumeLocation[1] > 0 ? "SD" : "Flash");
        row(b, 0);
      } else
        row("Resume Endless Descent", 0, endlessSaved || resumeCount[1]);
      row("New endless party", 1, !endlessSaved);
      row("Import victorious party", 2);
      row("Edit world seed", 3);
      row("Main Menu", 4);
      break;
    case ImportConfirm:
      row("Cancel - keep current endless", 0);
      row("Replace endless with victorious party", 1);
      break;
    case Lift:
      for (uint32_t d = 1; d <= liftUnlocked && n < 100; d = d == 1 ? 10 : d + 10) {
        snprintf(b, sizeof(b), "Depth %lu", (unsigned long)d);
        row(b, d);
      }
      break;
    case MemberMenu:
      row("Character statistics", 0);
      row("Cast spell", 1);
      row("Jewelry", 2, !game.combat());
      row("Change formation", 3, !game.combat());
      row("Inspect weapon", 4, g.party[focus].copies[0]);
      row("Remove weapon", 5, !game.combat() && g.party[focus].weapon != NoGear);
      row("Remove armor", 6, !game.combat() && g.party[focus].armor != NoGear);
      break;
    case AudioOptions:
      snprintf(b,sizeof(b),"Master volume: %u%%",unsigned(audioPrefs.master));row(b,0);
      snprintf(b,sizeof(b),"Music: %u%%",unsigned(audioPrefs.music));row(b,1);
      snprintf(b,sizeof(b),"Effects: %u%%",unsigned(audioPrefs.effects));row(b,2);
      snprintf(b,sizeof(b),"Ambience: %u%%",unsigned(audioPrefs.ambience));row(b,3);
      snprintf(b,sizeof(b),"Interface sounds: %s",audioPrefs.interfaceSounds?"ON":"OFF");row(b,4);
      row("Restore defaults",5);row("Done",6);
      break;
    case StorageMenu:
      row("Storage status", 0);
      row("Retry mount / restore", 1);
      row("Initialize flash", 2);
      row("Reset saves (locked)", 3);
      row("Refresh display", 7);
      row("Retry SD mount", 8);
      row("System Status", 9);
      row("Audio Settings", 10);
      row("Main Menu", 4);
      break;
    case SaveManager:
      for (int i = 0; i < managedCount; i++)
        row(managedRows[i], 60 + i, managedValid[i]);
      if (browseMode < 0)
        row("+ New expedition", 90);
      break;
    case NewSaveMode:
      row("New campaign", 91);
      row("New Endless", 92);
      row("Cancel", 50);
      break;
    case NewSaveMedium:
      row("Internal flash", 93);
      row("SD card", 94);
      row("Cancel", 50);
      break;
    case SaveDetail:
      row(managedInfo, 99, false);
      row("Load expedition", 80);
      row("Save As / copy to internal", 81);
      row("Save As / copy to SD", 82);
      row("Rename expedition", 83);
      row("Move to internal", 85);
      row("Move to SD", 86);
      row("Delete expedition", 87);
      row("Save Manager", 50);
      break;
    case SaveConfirm:
      row("Cancel - keep source", 0);
      row(managedOperation == 87 ? "Confirm delete" : "Confirm verified move", 1);
      break;
    case CardMenu:
      row("Mount / retry SD", 10);
      row("Copy main to free SD slot", 11);
      row("Copy endless to free SD slot", 12);
      for (int i = 0; i < 4; i++) {
        snprintf(b, sizeof(b), "Load SD expedition %d", i + 1);
        row(b, 20 + i);
      }
      break;
    case DraftArchive:
      row("Archive current dungeon", 103);
      for (int i = 0; i < templateCount; i++)
        row(templates[i].title, 110 + i);
      break;
    case DraftMedium:
      row("Save to SD", 105);
      row("Cancel", 100);
      break;
    case DraftDetail:
      row(templates[templateIndex].title, 99, false);
      row("Load into working draft", 114, templates[templateIndex].valid);
      row("Delete archive", 115);
      row("Back", 100);
      break;
    case DraftDelete:
      row("Cancel", 100);
      row("Confirm delete", 116);
      break;
    case ResetConfirm:
      row("Cancel - keep everything", 0);
      row("Erase saves (disabled)", 1);
      break;
    case StorageConfirm:
      row("Cancel (keep data)", 0);
      row("Initialize unmounted flash", 1);
      break;
    case Combat: {
      auto &p = g.party[game.actor];
      row("Fight", 0, game.fightOK(game.actor));
      row("Parry", 1, p.hp && !p.paralyzed);
      bool can = false;
      for (int i = 0; i < SpellCount; i++)
        can |= game.castOK(game.actor, i);
      row("Spell", 2, can);
      bool has = hasCombatItem();
      row("Item / scroll", 3, p.hp && !p.paralyzed && has);
      row("Flee", 4, p.hp && !p.paralyzed);
      row("Wait", 5);
      break;
    }
    case Interact: {
      for (int d = 0; d < 4; d++) {
        int x = e.s.x + dx[d], y = e.s.y + dy[d];
        char t = e.tile(x, y);
        if (!e.opened(x, y) && strchr("+|?r", t) && (t != '?' || e.s.discovered[e.s.l][y][x])) {
          const char *ds[] = {"N", "E", "S", "W"};
          snprintf(b, sizeof(b), "%s (%s)",
                   t == '|'   ? "Gate"
                   : t == '?' ? "Secret"
                   : t == 'r' ? "Rubble"
                              : "Door",
                   ds[d]);
          row(b, -10 - d);
        }
      }
      for (int i = 0; i < e.featureCount; i++) {
        auto &f = e.featureData[i];
        if (!eq(f.at, e.here()))
          continue;
        if (!strcmp(f.kind, "Up") || !strcmp(f.kind, "Down")) {
          if (e.depth)
            row(f.kind, !strcmp(f.kind, "Up") ? -4 : -5);
          continue;
        }
        if (!strcmp(f.kind, "Switch") &&
            (!valid(f.target) || !e.s.discovered[f.target.l][f.target.y][f.target.x]))
          continue;
        row(!strcmp(f.kind, "Lever") ? (e.leverSwitched(f) ? "Lever (down)" : "Lever (up)") : f.kind, i);
      }
      if (e.depth && (e.depth == 1 || e.depth % 10 == 0) && eq(e.here(), e.featureData[0].at))
        row("Elevator", -6);
      if (!e.depth)
        for (auto &l : links)
          if (eq(l.from, e.here())) {
            row("Stairs", -3);
            break;
          }
      break;
    }
    case PlateMenu:
      row("Place inventory item", 0, game.plateHere() >= 0 && !g.plateWeights[game.plateHere()]);
      row("Retrieve item", 1, game.plateHere() >= 0 && g.plateWeights[game.plateHere()]);
      break;
    case PlateItems:
      for (int i = 0; i < ItemCount; i++)
        if (game.doseCount(i) && !tracked(i)) {
          game.displayLabel(i, b, sizeof(b));
          row(b, i);
        }
      for (int k = 0; k < g.copies.size; k++)
        if (g.copies[k].where == 1) {
          auto &cp = g.copies[k];
          snprintf(b, sizeof(b), "%s [%d]", game.copyLabel(k), k + 1);
          row(b, cp.type, true, k);
        }
      equippedRows();
      break;
    case Vending:
      game.stock(which);
      for (int j = 0; j < 4; j++) {
        int i = g.vendor[which][j] - 1;
        if (i == 254) {
          row("Sold out", j, false);
          continue;
        }
        if (i < 0 || i >= ItemCount)
          continue;
        if (!game.standard(i)) {
          row("Retired stock", j, false);
          continue;
        }
        snprintf(b, sizeof(b), "%s - %d G", items[i].name, game.vendPrice(i));
        row(b, j, g.gold >= uint32_t(game.vendPrice(i)));
      }
      break;
    case Slots:
      row("Spin - 5 G", 0);
      row("Leave", 1);
      break;
    case Chest:
      row("Inspect", 0);
      row("Disarm", 1);
      row("Use key", 2);
      row("Pick lock", 3);
      row("Open", 4);
      break;
    case Inventory:
      buildBag();
      break;
    case Buy:
    case Sell:
      for (int i = 0; i < ItemCount; i++) {
        auto &d = items[i];
        game.displayLabel(i, label, sizeof(label));
        if (tracked(i) && !(view == Buy && game.standard(i)))
          continue;

        if (view == Buy) {
          if (game.standard(i))
            snprintf(label, sizeof(label), "%s", d.name);
          if (!game.standard(i) && !g.pawn[i])
            continue;
          snprintf(b, sizeof(b), "%s - %u G", label, d.price);
          row(b, i, g.gold >= d.price);
        } else if (game.doseCount(i)) {
          snprintf(b, sizeof(b), "%.38s x%lu - %u G", label, (unsigned long)game.doseCount(i), d.price/2);
          row(b, i);
        }
      }
      for (int k = 0; k < g.copies.size; k++) {
        auto &c = g.copies[k];
        if (c.where != (view == Buy ? 2 : 1))
          continue;
        auto &d = items[c.type];

        if (view == Buy)
          snprintf(b, sizeof(b), "%s [%d] - %u G", game.copyLabel(k), k + 1, d.price);
        else
          snprintf(b, sizeof(b), "%.36s [%d] - %u G", game.copyLabel(k), k + 1,d.price/2);
        row(b, c.type, view == Buy ? g.gold >= d.price : true, k);
      }
      if (view == Sell)
        equippedRows();
      break;
    case Party:
    case Temple:
      for (int i = 0; i < 4; i++) {
        auto &p = g.party[i];
        snprintf(b, sizeof(b), "%s L%lu %s %s", p.name, (unsigned long)p.level, roles[p.role],
                 p.hp ? "" : "DEAD");
        row(b, i, view != Temple || (templeService == 0 ? !p.hp : bool(p.hp)));
      }
      break;
    case CodexCategory:
      row("Bestiary", 0);
      row("Items and equipment", 1);
      row("Arcane spells", 2);
      row("Divine spells", 3);
      row("Lore", 4);
      row("Dungeon Features", 5);
      break;
    case Codex:
      if (which == 0) {
        for (int i = 0; i < 30; i++)
          if (g.monsters[i])
            row(monsterNames[i], 1000 + i);
      } else if (which == 1) {
        for (int i = 0; i < ItemCount; i++)
          if (g.found[i]) {
            if (items[i].kind == 5)
              game.displayLabel(i, b, sizeof(b));
            else
              snprintf(b, sizeof(b), "%s", items[i].name);
            row(b, i);
          }
      } else {
        for (int i = 0; i < SpellCount; i++) {
          bool seen = false;
          for (auto &p : g.party)
            seen |= game.knows(p, i);
          for (int j = 0; j < ItemCount; j++)
            if (items[j].spell == i && g.found[j])
              seen = true;
          if (seen && ((which == 2) == (!strcmp(spells[i].school, "Arcane"))))
            row(spells[i].name, 2000 + i);
        }
      }
      break;
    case Lore: {
      game.rememberFloor();
      bool guide = which == 5;
      auto seen = guide ? g.guidesSeen : g.storiesSeen;
      for (int i = 0; i < (guide ? GuideCount : StoryCount); i++)
        if (seen & (1ULL << i))
          row(guide ? guides[i].title : stories[i].title, (guide ? 4000 : 3000) + i);
      break;
    }
    case Formation:
      for (int i = 0; i < 4; i++)
        row(g.party[i].name, i);
      break;
    case Jewelry: {
      auto &p = g.party[focus];
      for (int i = 0; i < (source >= 0 ? 2 : 3); i++) {
        uint32_t v = i == 2 ? p.neck : p.ring[i];
        snprintf(b, sizeof(b), "%s: %s",
                 i == 0   ? "Ring 1"
                 : i == 1 ? "Ring 2"
                          : "Necklace",
                 v ? items[v - 1].name : "Empty");
        row(b, i);
      }
      break;
    }
    case SpellItems:
      if (spell == 22)
        for (int i = 0; i < ItemCount; i++)
          if (g.inventory[i] && identifiableStack(i) && game.unknown(i))
            row(game.itemLabel(i), i);
      for (int k = 0; k < g.copies.size; k++) {
        auto &c = g.copies[k];
        if (c.where == 1 && ((spell == 22 && !c.known) || (spell == 21 && items[c.type].kind == 8 &&
                                                           c.known && c.charge < items[c.type].power))) {
          snprintf(b, sizeof(b), "%s [%d]", game.copyLabel(k), k + 1);
          row(b, c.type, true, k);
        }
      }
      break;
    case Spells:
      for (int i = 0; i < SpellCount; i++)
        if (game.knows(g.party[who], i)) {
          auto why = reason(i);
          snprintf(b, sizeof(b), "%s %dMP %s", spells[i].name, spells[i].level, why);
          row(b, i, !*why);
        }
      break;
    case Targets:
      if (operation == 7 || operation == 0 || (operation == 2 && !strcmp(spells[spell].target, "foe"))) {
        for (int i = 0; i < game.nfoes; i++)
          if (game.foes[i].hp > 0) {
            snprintf(b, sizeof(b), "%d. %s", i + 1, monsterNames[game.foes[i].id]);
            row(b, i, operation != 2 || spell != 32 || game.humanoid(game.foes[i].id));
          }
      } else
        for (int i = 0; i < 4; i++) {
          auto &p = g.party[i];
          bool mana = operation == 1 && !game.unknown(source) &&
                      (potionIndex(source) == 1 || potionIndex(source) == 3);
          snprintf(b, sizeof(b), "%s %lu/%lu %s", p.name, (unsigned long)(mana ? p.mp : p.hp),
                   (unsigned long)(mana ? p.maxmp : p.maxhp), mana ? (!p.maxmp?"NO MP":p.mp==p.maxmp?"MP FULL":"MP") : !p.hp?"DEAD":"HP");
          row(b, i);
        }
      break;
    case CreateRole:
      for (int i = 0; i < 4; i++)
        row(roles[i], i);
      break;
    case Dead:
      row("Return to town (lose carried gold)", 0);
      break;
    default:
      break;
    }
    if (selected >= n)
      selected = std::max(0, n - 1);
    if (n && !rows[selected].enabled && view != Sell && view != PlateItems && view != Spells) {
      for (int i = 0; i < n; i++)
        if (rows[i].enabled || view == Spells || view == Sell || view == PlateItems) {
          selected = i;
          break;
        }
    }
  }
  void sync() {
    if (game.g.town && (view == Explore || view == Interact || view == Combat || view == Chest ||
                        view == PlateMenu || view == PlateItems || view == Vending || view == Slots))
      go(Town);
    if (!game.g.town &&
        (view == InnVisit || view == Temple || view == TempleMenu || view == IdentifyShop || view == Town))
      go(Explore);
    for (int i = 0; i < game.chestCount; i++) {
      auto c = game.chestData[i].at;
      e.removed[c.l][c.y][c.x] = game.g.chest[i] & 8;
    }
    if (!game.alive() && !game.g.town && view != Dead && view != Title && view != ShutdownConfirm && view != Farewell && view != AudioOptions && view != Expeditions &&
        view != ImportConfirm && view != StorageMenu && view != StorageConfirm && view != ResetConfirm &&
        view != Workshop && view != DraftEdit && view != DraftPlay && view != SeedEdit &&
        view != DraftBrush && view != CardMenu && view != DraftArchive && view != SaveManager &&
        view != SaveDetail && view != SaveName && view != SaveConfirm)
      go(Dead);
    else if (game.combat() && view == Explore)
      go(Combat);
  }
  bool combatPanel() const {
    return game.combat() && (view == Combat || view == PotionMode || view == Targets || view == Spells ||
                             view == Inventory || view == SpellItems || view == CoatWeapon || view == CoatConfirm);
  }
  int columns() const {
    return view == Combat                                                                        ? 3
           : (view == Inventory || combatPanel() || view == SaveManager || view == DraftArchive) ? 2
                                                                                                 : 1;
  }
  void gridMove(char c) {
    if (!n)
      return;
    if (view == Town) {
      selected = townNeighbor(selected, c, game.alive());
      return;
    }
    int cols = columns();
    if (cols == 1) {
      if (c == 'w' || c == 's')
        next(c == 'w' ? -1 : 1);
      return;
    }
    int r = selected / cols, k = selected % cols, rowsN = (n + cols - 1) / cols;
    bool horizontal = c == 'l' || c == 'r';
    int d = (c == 'l' || c == 'w') ? -1 : 1;
    int count = horizontal ? cols : rowsN;
    for (int step = 1; step < count; step++) {
      int rr = horizontal ? r : (r + d * step + rowsN) % rowsN;
      int kk = horizontal ? (k + d * step + cols) % cols : k;
      int i = rr * cols + kk;
      if (i < n && (rows[i].enabled || view == Spells)) {
        selected = i;
        return;
      }
    }
    if (view == SaveManager && !horizontal)
      next(d);
  }
  void next(int d) {
    if (!n)
      return;
    int i = selected;
    for (int k = 0; k < n; k++) {
      i = (i + d + n) % n;
      if (rows[i].enabled || view == Spells || view == Sell || view == PlateItems) {
        selected = i;
        break;
      }
    }
  }
  void back() {
    if(view==AudioOptions){go(audioOrigin);return;}
    if(view==SellConfirm){go(Sell);selected=saleRow;return;}
    if(view==ShutdownConfirm){go(Title);return;}
    if (editingWeapon) {
      editingWeapon = false;
      go(RitualName);
      return;
    }
    if (view == WeaponInfo) {
      go(inspectOrigin);
      return;
    }
    if (view == Ritual || view == Offering || view == Chest) {
      go(Interact);
      return;
    }
    if (view == RitualWeapon) {
      go(Ritual);
      return;
    }
    if (view == RitualBlessing) {
      go(RitualWeapon);
      return;
    }
    if (view == RitualName) {
      go(RitualBlessing);
      return;
    }
    if (view == RitualConfirm) {
      if (!lifting && renaming) {
        editingWeapon = true;
        go(CreateName);
      } else
        go(lifting ? RitualWeapon : RitualName);
      return;
    }
    if (view == Casters) {
      go(Journal);
      return;
    }
    if(view==CoatWeapon){go(PotionMode);return;}
    if(view==CoatConfirm){go(CoatWeapon);return;}
    if(view==FountainConfirm){go(Interact);return;}
    if (view == PotionMode) {
      go(Inventory);
      return;
    }
    if (view == Spells) {
      go(spellOrigin);
      return;
    }
    if (view == SpellItems || view == Targets) {
      if (operation == 2 && scroll >= 0 && !game.combat()) {
        operation = 5;
        targetOrigin = Inventory;
        go(Targets);
      } else
        go(targetOrigin);
      return;
    }
    if (view == SaveManager && browseMode >= 0) {
      int b = browseMode;
      browseMode = -1;
      importPending = false;
      go(b == 0 ? Title : Expeditions);
      return;
    }
    if (importPending && (view == NewSaveMedium || (view == SaveName && newSaveName))) {
      importPending = false;
      newSaveName = false;
      go(Expeditions);
      return;
    }
    if (view == SaveName && newSaveName) {
      newSaveName = false;
      go(SaveManager);
      return;
    }
    if (view == NewSaveMode || view == NewSaveMedium) {
      go(SaveManager);
      return;
    }
    if (view == SaveName && templateNameMode) {
      templateNameMode = 0;
      go(DraftArchive);
      return;
    }
    if (view == DraftMedium || view == DraftDetail || view == DraftDelete) {
      go(DraftArchive);
      return;
    }
    if (view == Guild) {
      go(Town);
      return;
    }
    if (view == GuildMember) {
      go(Guild);
      return;
    }
    if (view == GuildSwap || view == GuildDismiss) {
      go(GuildMember);
      return;
    }
    if (view == CreateName) {
      if (guildNameMode == 2) {
        guildNameMode = 0;
        go(GuildMember);
      } else
        go(CreateRole);
      return;
    }
    if (view == CreateRole && guildNameMode) {
      guildNameMode = 0;
      go(Guild);
      return;
    }
    if (view == SaveConfirm) {
      go(SaveDetail);
      selected = 1;
      return;
    }
    if (view == SaveName) {
      go(SaveDetail);
      selected = 1;
      return;
    }
    if (view == SaveDetail) {
      go(SaveManager);
      selected = managedIndex;
      return;
    }
    if (view == SaveManager) {
      go(Title);
      return;
    }
    if (view == PlateItems) {
      go(PlateMenu);
      return;
    }
    if (view == PlateMenu || view == Vending || view == Slots) {
      go(Interact);
      return;
    }
    if (view == Town || view == Combat || view == Dead || view == Title)
      return;
    if (view == Journal) {
      go(home());
      return;
    }
    if (view == Workshop) {
      draftSaveRequest = true;
      go(Title);
      return;
    }
    if (view == InnVisit || view == TempleMenu || view == ShopMenu || view == LodgingsVisit ||
        view == GateVisit) {
      go(Town);
      return;
    }
    if (view == Temple || view == IdentifyShop) {
      go(TempleMenu);
      return;
    }
    if (view == Buy || view == Sell) {
      go(ShopMenu);
      return;
    }
    if (view == CompanyMenu) {
      go(companyOrigin);
      return;
    }
    if (view == Party) {
      go(partyOrigin);
      return;
    }
    if (view == CodexCategory) {
      go(codexOrigin);
      return;
    }
    if (view == Lore) {
      go(CodexCategory);
      return;
    }
    if (view == ResetConfirm) {
      go(StorageMenu);
      return;
    }
    if (view == DraftEdit || view == DraftPlay || view == DraftBrush) {
      go(Workshop);
      return;
    }
    if (view == SeedEdit) {
      go(Expeditions);
      return;
    }
    if (view == ImportConfirm) {
      go(Expeditions);
      return;
    }
    if (view == Expeditions) {
      go(Title);
      return;
    }
    if (view == Lift) {
      go(Interact);
      return;
    }
    if (view == Ledger) {
      go(ledgerOrigin);
      return;
    }
    if (view == StorageConfirm) {
      go(StorageMenu);
      return;
    }
    if (view == CardMenu) {
      go(StorageMenu);
      return;
    }
    if (view == DraftArchive) {
      go(Workshop);
      return;
    }
    if (view == StorageMenu) {
      go(Title);
      return;
    }
    if (view == MemberMenu) {
      go(Ledger);
      return;
    }
    if (view == CodexDetail) {
      go(which >= 4 ? Lore : Codex);
      selected = detailIndex;
      return;
    }
    if (view == Codex) {
      go(CodexCategory);
      return;
    }
    if (view == Jewelry) {
      if (source >= 0)
        operation = 4;
      go(source >= 0 ? Targets : MemberMenu);
      return;
    }
    if (view == Formation) {
      go(MemberMenu);
      return;
    }
    if (view == Inventory) {
      unknownOnly = false;
      go(inventoryOrigin);
      return;
    }
    if (view == CreateRole) {
      go(Party);
      return;
    }
    go(game.g.town ? Town : Explore);
  }
  void after() {
    go(game.combat() ? Combat : game.g.town ? Town : Explore);
    sync();
  }
  void spellTarget(int s, int scr) {
    targetOrigin = view;
    spell = s;
    scroll = scr;
    operation = 2;
    const char *t = spells[s].target;
    if (!strcmp(t, "unknown") || !strcmp(t, "implement"))
      go(SpellItems);
    else if (!strcmp(t, "foe") || !strcmp(t, "ally") || !strcmp(t, "dead"))
      go(Targets);
    else {
      game.cast(who, s, who, scr);
      after();
    }
  }
  void action(char c) {
    if(view==AudioOptions){
      build();
      if(c=='b'){back();return;}
      if(c=='w'||c=='s'){next(c=='w'?-1:1);return;}
      int id=rows[selected].id;
      if(c=='a'&&id==6){back();return;}
      if(c=='a'&&id==5){audioPrefs=AudioPrefs{};return;}
      if(c=='l'||c=='r'||c=='a'){
        if(id==4){audioPrefs.interfaceSounds=!audioPrefs.interfaceSounds;return;}
        if(id<4){
          uint8_t* v=id==0?&audioPrefs.master:id==1?&audioPrefs.music:id==2?&audioPrefs.effects:&audioPrefs.ambience;
          *v=uint8_t(std::max(0,std::min(100,int(*v)+(c=='l'?-5:5))));
        }
      }
      return;
    }
    if ((c == 'j' || c == 'u') && gameplay()) {
      toggle(c == 'j' ? 1 : 2);
      return;
    }
    if (view == WeaponInfo) {
      if (c == 'b')
        back();
      return;
    }
    if (view == Title && c == 'x') {
      go(Expeditions);
      return;
    }
    if (view == Inventory && pager && c == 'm')
      return;
    if (view == Inventory && c == 'x') {
      pager = 0;
      unknownOnly = !unknownOnly;
      selected = 0;
      return;
    }
    if ((view == Inventory || view == Sell || view == Buy) && c == 'm') {
      build();
      if (n && rows[selected].copy >= 0 && items[rows[selected].id].kind == 1 &&
          game.g.copies[rows[selected].copy].known) {
        inspected = rows[selected].copy;
        inspectOrigin = view;
        go(WeaponInfo);
      }
      return;
    }
    if (view == PortraitPick) {
      portraitAction(c);
      return;
    }
    if (view == MemoryStatus) {
      if (c == 'b')
        go(StorageMenu);
      return;
    }
    if ((game.g.town && view == Explore) ||
        (!game.g.town && (view == InnVisit || view == Temple || view == TempleMenu ||
                          view == IdentifyShop || view == Town))) {
      sync();
      return;
    }
    if (view == CodexDetail) {
      if (c == 'b') {
        back();
        return;
      }
      if (c == 'l' || c == 'r') {
        view = which >= 4 ? Lore : Codex;
        selected = detailIndex;
        build();
        if (n) {
          next(c == 'l' ? -1 : 1);
          detailIndex = selected;
          detailCount = n;
          detailID = rows[selected].id;
        }
        view = CodexDetail;
        return;
      }
      return;
    }
    if (view == SeedEdit) {
      if (c == 'l' || c == 'r')
        seedCursor = (seedCursor + (c == 'l' ? 7 : 1)) % 8;
      else if (c == 'w' || c == 's')
        seedDigits[seedCursor] = '0' + (seedDigits[seedCursor] - '0' + (c == 'w' ? 1 : 9)) % 10;
      else if (c == 'a') {
        worldSeed = atoi(seedDigits);
        if (!worldSeed)
          worldSeed = 1;
        go(Expeditions);
        game.say("Seed set to %lu.", (unsigned long)worldSeed);
      } else if (c == 'b')
        back();
      return;
    }
    if (view == Ledger) {
      if (c == 'w' || c == 's')
        remembered = focus = (focus + (c == 'w' ? 3 : 1)) % 4;
      else if (c == 'l' || c == 'r')
        rememberTab = ledgerTab = (ledgerTab + (c == 'l' ? 2 : 1)) % 3;
      else if (c == 'a')
        go(MemberMenu);
      else if (c == 'm' && game.g.party[focus].copies[0]) {
        inspected = game.g.party[focus].copies[0] - 1;
        inspectOrigin = Ledger;
        go(WeaponInfo);
      } else if (c == 'x' && game.g.town) {
        portraitChoice = portraitId(game.g.party[focus]);
        portraitContext = 2;
        go(PortraitPick);
      } else if (c == 'x') {
        who = focus;
        spellOrigin = Ledger;
        go(Spells);
      } else if (c == 'b')
        back();
      return;
    }
    if (view == DraftPlay) {
      auto &f = game.g.draft;
      if (c == 'b') {
        go(Workshop);
        return;
      }
      if (c == 'a' && draftX == f.exitX && draftY == f.exitY) {
        if (draftFloor + 1 < draftCount) {
          changeDraft(draftFloor + 1);
          game.say("Descend to draft floor %d.", draftFloor + 1);
        } else
          game.say("Final test exit reached.");
        return;
      }
      if (c == 'x' && draftX == f.entranceX && draftY == f.entranceY && draftFloor > 0) {
        changeDraft(draftFloor - 1, true);
        game.say("Ascend to draft floor %d.", draftFloor + 1);
        return;
      }
      if (c == 'a' && strchr("VSMACEO", f.cells[draftY][draftX])) {
        const char *marks = "MACEO";
        auto key = strchr(marks, f.cells[draftY][draftX]);
        game.say("%s / sandbox preview only.", key ? extras[key - marks] : "Machine");
        return;
      }
      if (c == 'a') {
        int x = draftX + dx[draftFacing], y = draftY + dy[draftFacing];
        if (f.interior(x, y) && strchr("+?r", f.cells[y][x])) {
          draftOpened[draftFloor][y][x] = true;
          game.say("The test passage opens.");
        }
        return;
      }
      if (c == 'l' || c == 'r')
        draftFacing = (draftFacing + (c == 'l' ? 3 : 1)) % 4;
      else if (c == 'w' || c == 's') {
        int d = (draftFacing + (c == 's' ? 2 : 0)) % 4, x = draftX + dx[d], y = draftY + dy[d];
        if (walkableDraft(x, y)) {
          draftX = x;
          draftY = y;
          if (x == f.exitX && y == f.exitY)
            game.say("Test exit: A descends or finishes.");
        }
      }
      return;
    }
    if (view == DraftEdit) {
      auto &f = game.g.draft;
      if (c == 'b') {
        go(Workshop);
        return;
      }
      int d = c == 'w' ? 0 : c == 'r' ? 1 : c == 's' ? 2 : c == 'l' ? 3 : -1;
      if (d >= 0) {
        int x = draftX + dx[d], y = draftY + dy[d];
        if (f.interior(x, y) && (view == DraftEdit || f.passable(x, y))) {
          draftX = x;
          draftY = y;
          if (view == DraftPlay && x == f.exitX && y == f.exitY)
            game.say("Test exit reached.");
        }
        return;
      }
      if (view == DraftEdit) {
        if (c == 'a')
          f.carve(draftX, draftY,
                  draftBrush == '#' ? (f.cells[draftY][draftX] == '#' ? '.' : '#') : draftBrush);
        else if (c == 'x') {
          f.carve(draftX, draftY);
          f.entranceX = draftX;
          f.entranceY = draftY;
        } else if (c == 'm') {
          f.carve(draftX, draftY);
          f.exitX = draftX;
          f.exitY = draftY;
        }
      }
      return;
    }
    if (view == SaveName || view == CreateName) {
      keyboard(c);
      return;
    }
    if (view == Explore) {
      Coord old = e.here();
      if (c == 'l' || c == 'r')
        e.turn(c == 'l' ? -1 : 1);
      else if (c == 'w' || c == 's' || c == 'q' || c == 'e') {
        int direction = (e.s.facing + (c == 'w' ? 0 : c == 's' ? 2 : c == 'q' ? 3 : 1)) % 4;
        Coord dest = {old.l, old.x + dx[direction], old.y + dy[direction]};
        if (!e.depth)
          for (auto &door : oneWays)
            if (eq(old, door.from) || eq(dest, door.from))
              game.discover("One-way door");
        if (e.move(direction)) {
          if (!eq(e.here(), dest))
            game.discover("Teleport");
          if (!e.depth)
            for (auto &plate : plates)
              if (eq(e.here(), plate.from))
                game.discover("Plate");
          game.afterMove(old);
        }
      } else if (c == 'x')
        e.search();
      else if (c == 't')
        e.light();
      else if (c == 'b') {
        inventoryOrigin = Explore;
        go(Inventory);
      } else if (c == 'a') {
        go(Interact);
        build();
        if (!n) {
          e.message = "Nothing to interact with.";
          go(Explore);
        }
      } else if (c == 'z')
        game.rest();
      else if (c == 'u') {
        partyOrigin = Explore;
        go(Party);
      } else if (c == 'j') {
        go(Journal);
      }
      sync();
      return;
    }
    if (view == DraftArchive && (c == 'x' || c == 'm')) {
      storageRequest = c == 'x' ? 102 : 101;
      return;
    }
    if (view == SaveManager && (c == 'x' || c == 'm')) {
      storageRequest = c == 'x' ? 52 : 53;
      return;
    }
    if (c == 'b') {
      back();
      return;
    }
    if (view == Party && c == 'e') {
      build();
      focus = rows[selected].id;
      go(Formation);
      return;
    }
    if (view == Party && c == 't') {
      build();
      focus = rows[selected].id;
      source = -1;
      go(Jewelry);
      return;
    }
    if (view == Party && c == 'x') {
      build();
      who = rows[selected].id;
      spellOrigin = Party;
      go(Spells);
      return;
    }
    build();
    if (c == 'w' || c == 's' || c == 'l' || c == 'r') {
      if (view == Inventory)
        bagMove(c);
      else
        gridMove(c);
      return;
    }
    if (view == Inventory && pager && c == 'a') {
      bagFlip(pager);
      return;
    }
    if (c != 'a' || !n)
      return;
    if (!rows[selected].enabled) {
      if (view == Sell || view == PlateItems)
        game.say("Equipped gear cannot be sold or placed.");
      return;
    }
    int id = rows[selected].id;
    game.selectCopy(rows[selected].copy);
    auto &g = game.g;
    switch (view) {
    case Title:
      if (id == 0)
        expeditionRequest = 1;
      else if (id == 5)
        expeditionRequest = 2;
      else if (id == 1)
        go(Expeditions);
      else if (id == 2) {
        go(Workshop);
        draftSaveRequest = true;
      } else if (id == 6) {
        go(ShutdownConfirm);
      } else if (id == 3) {
        go(StorageMenu);
        storageRequest = 1;
      } else {
        browseMode = -1;
        go(SaveManager);
        storageRequest = 51;
      }
      break;
    case Town:
      {switch(id){case 0:sound(SoundEvent::Keep);break;case 1:sound(SoundEvent::Inn);break;case 2:sound(SoundEvent::Temple);break;case 3:sound(SoundEvent::Shop);break;case 4:sound(SoundEvent::Lodgings);break;case 6:sound(SoundEvent::Gate);break;case 8:sound(SoundEvent::Guild);break;default:break;}}
      if (id == 0) {
        g.town = 0;
        go(Explore);
        game.say("The descent begins.");
      } else if (id == 1) {
        rumorIndex = -1;
        go(InnVisit);
        game.say("Bram welcomes your company.");
      } else if (id == 2)
        go(TempleMenu);
      else if (id == 3)
        go(ShopMenu);
      else if (id == 4)
        go(LodgingsVisit);
      else if (id == 5) {
        codexOrigin = Town;
        go(CodexCategory);
      } else if (id == 6)
        go(GateVisit);
      else if (id == 8)
        go(Guild);
      break;
    case InnVisit:
      if (id == 1) {
        game.inn();
        go(Town);
      } else if (id == 2) {
        rumorIndex = (rumorIndex + 1) % 12;
      } else
        go(Town);
      break;
    case LodgingsVisit:
      if (id == 0) {
        partyOrigin = LodgingsVisit;
        go(Party);
      } else if (id == 1) {
        inventoryOrigin = LodgingsVisit;
        go(Inventory);
      } else
        go(Town);
      break;
    case GateVisit:
      if (id == 0)
        requestSave = true;
      else if (id == 1)
        titleRequest = true;
      else
        go(Town);
      break;
    case Guild:
      if (id == 20) {
        guildNameMode = 1;
        go(CreateRole);
      } else if (id == 21)
        go(Town);
      else {
        guildTarget = id;
        go(GuildMember);
      }
      break;
    case GuildMember:
      if (id == 0) {
        guildNameMode = 2;
        strcpy(name, (guildTarget < 4 ? g.party[guildTarget] : g.reserve[guildTarget - 4]).name);
        go(CreateName);
      } else if (id == 1)
        go(GuildSwap);
      else if (id == 2)
        go(GuildDismiss);
      else if (id == 4) {
        portraitContext = 1;
        portraitChoice = portraitId(guildTarget < 4 ? g.party[guildTarget] : g.reserve[guildTarget - 4]);
        go(PortraitPick);
      } else
        go(Guild);
      break;
    case GuildSwap:
      if (game.swapReserve(id, guildTarget - 4)) {
        requestSave = true;
        go(Guild);
        game.say("Party formation updated.");
      }
      break;
    case GuildDismiss:
      if (id == 1 && game.dismissReserve(guildTarget - 4)) {
        requestSave = true;
        go(Guild);
        game.say("Adventurer dismissed.");
      } else
        go(GuildMember);
      break;
    case ShopMenu:
      if (id == 0)
        go(Buy);
      else
        go(Sell);
      break;
    case CompanyMenu:
      if (id == 0) {
        inventoryOrigin = CompanyMenu;
        go(Inventory);
      } else {
        partyOrigin = CompanyMenu;
        go(Party);
      }
      break;
    case TempleMenu:
      if (id == 2)
        go(IdentifyShop);
      else {
        templeService = id;
        go(Temple);
      }
      break;
    case IdentifyShop:
      if (g.gold >= 5 && game.identify(id)) {
        g.gold -= 5;
        game.say("Identified: %s.", items[id].name);
      }
      break;
    case Expeditions:
      if (id == 4)
        go(Title);
      else if (id == 3) {
        snprintf(seedDigits, sizeof(seedDigits), "%08lu", (unsigned long)(worldSeed ? worldSeed : 1));
        seedCursor = 0;
        go(SeedEdit);
      } else if (id == 2)
        storageRequest = 96;
      else
        expeditionRequest = id + 2;
      break;
    case ImportConfirm:
      if (id == 1)
        expeditionRequest = 5;
      else
        go(Expeditions);
      break;
    case Lift:
      liftTarget = id;
      travelRequest = 3;
      break;
    case Workshop:
      if (id == 0) {
        generateDraft(g.draft, game.roll(1000000000), draftFloor + 1);
        game.say("Generated floor %d, seed %lu.", draftFloor + 1, (unsigned long)g.draft.seed);
      } else if (id == 1) {
        draftX = g.draft.entranceX;
        draftY = g.draft.entranceY;
        go(DraftEdit);
      } else if (id == 2)
        game.say(validDraftBook() ? "All draft floors connected."
                                  : "Invalid: check each floor's entry, exit and passages.");
      else if (id == 3) {
        if (validDraftBook()) {
          changeDraft(0);
          draftFacing = 1;
          memset(draftOpened, 0, sizeof(draftOpened));
          game.say("Test walk: A descends at exit; X ascends at entry.");
          go(DraftPlay);
        } else
          game.say("Validate all floors first.");
      } else if (id == 4)
        draftSaveRequest = true;
      else if (id == 5) {
        draftSaveRequest = true;
        go(Title);
      } else if (id == 6) {
        changeDraft(draftFloor - 1);
        game.say("Editing floor %d / %d.", draftFloor + 1, draftCount);
      } else if (id == 7) {
        changeDraft(draftFloor + 1);
        game.say("Editing floor %d / %d.", draftFloor + 1, draftCount);
      } else if (id == 8) {
        if (draftCount < DraftLimit) {
          rememberDraft();
          int i = draftCount++;
          generateDraft(draftFloors[i], game.roll(1000000000), i + 1);
          changeDraft(i);
          game.say("Added floor %d / %d.", draftFloor + 1, draftCount);
        }
      } else if (id == 9)
        go(DraftBrush);
      else if (id == 10) {
        go(DraftArchive);
        storageRequest = 100;
      }
      break;
    case DraftBrush:
      draftBrush = "#+?rVSMACEO"[id];
      go(Workshop);
      break;
    case Journal:
      if (id == 0)
        go(home());
      else if (id == 1)
        inspect(Journal);
      else if (id == 8) {
        inventoryOrigin = Journal;
        go(Inventory);
      } else if (id == 9)
        go(Casters);
      else if (id == 2) {
        e.light();
        go(Explore);
      } else if (id == 3) {
        game.rest();
        go(Explore);
      } else if (id == 4) {
        codexOrigin = Journal;
        go(CodexCategory);
      } else if (id == 5)
        requestSave = true;
      else if (id == 6)
        titleRequest = true;
      else if(id==10){audioOrigin=Journal;go(AudioOptions);}
      else
        requestFull = true;
      break;
    case Casters:
      who = id;
      spellOrigin = Casters;
      go(Spells);
      break;
    case CoatWeapon:
      coatingCopy=id;go(CoatConfirm);break;
    case CoatConfirm:
      if(!id)go(CoatWeapon);else if(game.coatWeapon(source,coatingCopy,sourceDose))after();break;
    case FountainConfirm:
      if(!id)go(Interact);else {operation=6;targetOrigin=FountainConfirm;go(Targets);}break;
    case PotionMode:
      if(id==2){go(CoatWeapon);break;}
      operation = id ? 7 : 1;
      targetOrigin = PotionMode;
      go(Targets);
      break;
    case Ritual:
      lifting = id;
      go(RitualWeapon);
      break;
    case RitualWeapon:
      ritualSlot = id;
      go(lifting ? RitualConfirm : RitualBlessing);
      break;
    case RitualBlessing:
      ritualChoice = id;
      go(RitualName);
      break;
    case RitualName:
      renaming = id;
      strcpy(name, g.copies[ritualSlot].name);
      editingWeapon = id;
      go(id ? CreateName : RitualConfirm);
      break;
    case RitualConfirm:
      if (id) {
        if (lifting)
          game.unbind(altarId, ritualSlot);
        else
          game.consecrate(altarId, ritualSlot, ritualChoice, name);
      } else
        game.say("Ritual cancelled.");
      after();
      break;
    case Offering:
      game.fixture(altarId, id);
      after();
      break;
    case Combat:
      who = game.actor;
      if (id == 0) {
        operation = 0;
        targetOrigin = Combat;
        go(Targets);
      } else if (id == 1) {
        game.guard();
        after();
      } else if (id == 2) {
        spellOrigin = Combat;
        go(Spells);
      } else if (id == 3) {
        inventoryOrigin = Combat;
        unknownOnly = false;
        go(Inventory);
      } else if (id == 4) {
        game.flee();
        after();
      } else {
        game.finish();
        after();
      }
      break;
    case Interact:
      if (id <= -10) {
        int d = -10 - id;
        int x = e.s.x + dx[d], y = e.s.y + dy[d];
        char tile = e.tile(x, y);
        game.rememberOpening(tile);
        if (e.tile(x, y) == '|')
          game.say("Find the lever.");
        else {
          e.reveal({e.s.l, x, y});
          sound(tile=='?'?SoundEvent::Secret:tile=='r'?SoundEvent::Dig:SoundEvent::Door);
          game.say("The passage opens.");
          e.observe();
        }
        go(Explore);
      } else if (id == -4 || id == -5) {
        game.discover("Stairs");
        travelRequest = id == -4 ? -1 : 1;
      } else if (id == -6) {
        game.discover("Elevator");
        travelRequest = 2;
      } else if (id == -3) {
        game.discover("Stairs");
        Coord old = e.here();
        for (auto l : links)
          if (eq(l.from, old)) {
            e.s.l = l.to.l;
            e.s.x = l.to.x;
            e.s.y = l.to.y;
            e.s.facing = l.facing;
            sound(SoundEvent::Stairs);
            e.observe();
            game.afterMove(old);
            break;
          }
        after();
      } else {
        auto &f = e.featureData[id];
        g.lore[id] = 1;
        game.discover(f.kind, f.text);
        int x = extraIndex(f.kind);
        if (x >= 0)
          g.discoveries |= 1u << x;
        if (g.used[id]) {
          game.exhausted(f.kind);
          go(Explore);
        } else if (!strcmp(f.kind, "Altar")) {
          altarId = id;
          go(Ritual);
        } else if (x == 4) {
          altarId = id;
          go(Offering);
        } else if (!strcmp(f.kind, "Plate")) {
          go(PlateMenu);
        } else if (!strcmp(f.kind, "Vending Machine")) {
          which = id;
          game.stock(id);
          go(Vending);
        } else if (!strcmp(f.kind, "Slot Machine")) {
          go(Slots);
        } else if (!strcmp(f.kind, "Fountain")) {
          source = id;
          if(g.used[id]){game.exhausted("Fountain");go(Explore);}
          else if(g.inventory[itemId("Empty flask")]){game.bottleFountain(id);go(Explore);}
          else go(FountainConfirm);
        } else if (!strcmp(f.kind, "Surface")) {
          game.surface();
          go(Town);
        } else if (!strcmp(f.kind, "Chest") || !strcmp(f.kind, "Sarcophagus")) {
          which = game.chestHere();
          if (which >= 0)
            go(Chest);
          else {
            game.fixture(id);
            go(Explore);
          }
        } else if (!strcmp(f.kind, "Lever") || !strcmp(f.kind, "Switch")) {
          if (e.leverSwitched(f))
            game.say("The lever has already been switched.");
          else {
            e.reveal(f.target);
            sound(SoundEvent::Lever);
            e.observe();
            game.say("The iron gate opens.");
          }
          go(Explore);
        } else {
          game.fixture(id);
          go(Explore);
        }
      }
      break;
    case PlateMenu:
      if (id == 0)
        go(PlateItems);
      else
        game.retrieveWeight();
      break;
    case PlateItems:
      if (game.putWeight(id))
        go(PlateMenu);
      break;
    case Vending:
      game.vend(which, id);
      break;
    case Slots:
      if (id == 0)
        spinRequest=true;
      else
        go(Interact);
      break;
    case Chest:
      game.chestAction(which, id);
      if (g.chest[which] & 8)
        go(Explore);
      break;
    case Inventory: {
      if (id == itemId("Torch")) {
        if (g.town)
          game.say("Light a torch in the dungeon.");
        else {
          e.light();
          go(Explore);
        }
        break;
      }
      auto &d = items[id];
      source = id;
      sourceDose=rows[selected].dose;
      targetOrigin = Inventory;
      if (d.kind == 4 || d.kind == 8) {
        if (d.kind == 8 && game.unknown(id)) {
          game.say("Identify the implement first.");
          break;
        }
        if (d.kind == 8 && d.spell < 0) {
          if (!game.combat() && e.depth && strstr(d.name, "Digging") && game.charge(id)) {
            int x = e.s.x + dx[e.s.facing], y = e.s.y + dy[e.s.facing];
            char t = e.tile(x, y);
            if (t == '#' && x > 0 && x < W - 1 && y > 0 && y < H - 1) {
              e.reveal({e.s.l, x, y});
              game.chargeBy(id, -1);
              sound(SoundEvent::Dig);
              game.say("The barrier crumbles.");
              go(Explore);
            } else
              game.say("No diggable barrier ahead.");
          } else if (!strcmp(d.name, "Staff of Misfortune") && game.misfortune(id))
            after();
          else
            game.say("Cannot use this implement here.");
          break;
        }
        if (!game.combat()) {
          operation = 5;
          go(Targets);
        } else {
          who = game.actor;
          if (game.castOK(who, d.spell, id))
            spellTarget(d.spell, id);
          else
            game.say("This scroll cannot be cast by this character.");
        }
      } else if (d.kind == 5 && !game.combat()) {
        operation = 3;
        go(Targets);
      } else if ((d.kind == 1 || d.kind == 2 || d.kind == 6 || d.kind == 7) && !game.combat()) {
        operation = 4;
        go(Targets);
      } else if (d.potion >= 0 && (game.combat() || game.coatingPotion(id)))
        go(PotionMode);
      else if (game.consumable(id)) {
        operation = 1;
        go(Targets);
      } else
        game.say("Item use not available in this preview.");
      break;
    }
    case Buy:
      if (!game.buy(id, rows[selected].copy < 0 && game.standard(id)))
        game.say("Cannot purchase.");
      break;
    case Sell:
      saleId=id; saleCopy=rows[selected].copy; saleRow=selected;
      if(game.unknown(id)) {game.say("Identify the item before selling.");break;}
      go(SellConfirm); break;
    case SellConfirm:
      if(id==1){
        if(saleCopy>=0 && (saleCopy>=g.copies.size || g.copies[saleCopy].where!=1 || g.copies[saleCopy].type!=saleId))
          game.say("Item no longer available.");
        else {game.selectCopy(saleCopy); if(!game.sell(saleId)) game.say("Cannot sell this item.");}
      }
      go(Sell);selected=saleRow;break;
    case ShutdownConfirm:
      if(id==1) shutdownRequest=true; else go(Title);
      break;
    case Party:
      ledgerOrigin = Party;
      remembered = focus = id;
      ledgerTab = rememberTab;
      if (!g.party[id].hp && g.town)
        go(CreateRole);
      else
        go(Ledger);
      break;
    case MemberMenu:
      if (id == 0) {
        go(Ledger);
        auto &p = g.party[focus];
        game.say("%s: AC %d XP %lu. STR %d INT %d WIS %d DEX %d CON %d CHA %d.", p.name, game.armor(p),
                 (unsigned long)p.xp, ability(p, 0), ability(p, 1), ability(p, 2), ability(p, 3),
                 ability(p, 4), ability(p, 5));
      } else if (id == 1) {
        who = focus;
        spellOrigin = MemberMenu;
        go(Spells);
      } else if (id == 2) {
        source = -1;
        go(Jewelry);
      } else if (id == 4) {
        inspected = g.party[focus].copies[0] - 1;
        inspectOrigin = MemberMenu;
        go(WeaponInfo);
      } else if (id >= 5) {
        game.say(game.removeGear(focus, id - 5) ? "Gear removed." : "Cannot remove gear.");
      } else
        go(Formation);
      break;
    case StorageMenu:
      if (id == 0)
        storageRequest = 1;
      else if (id == 1)
        storageRequest = 2;
      else if (id == 2) {
        go(StorageConfirm);
        game.say("May erase internal saves; SD untouched.");
      } else if (id == 3) {
        go(ResetConfirm);
        game.say("Global reset is locked.");
      } else if (id == 7)
        requestFull = true;
      else if (id == 8)
        storageRequest = 10;
      else if (id == 9)
        go(MemoryStatus);
      else if(id==10){audioOrigin=StorageMenu;go(AudioOptions);}
      else
        back();
      break;
    case SaveManager:
      if (id == 50)
        go(Title);
      else
        storageRequest = id;
      break;
    case SaveDetail:
    case NewSaveMode:
    case NewSaveMedium:
      storageRequest = id;
      break;
    case SaveConfirm:
      if (id == 1)
        storageRequest = 88;
      else
        back();
      break;
    case CardMenu:
    case DraftArchive:
    case DraftMedium:
    case DraftDetail:
    case DraftDelete:
      storageRequest = id;
      break;
    case ResetConfirm:
      if (id == 1)
        storageRequest = 4;
      go(StorageMenu);
      break;
    case StorageConfirm:
      if (id == 1)
        storageRequest = 3;
      go(StorageMenu);
      break;
    case Temple:
      if ((templeService == 0 && !g.party[id].hp) || (templeService == 1 && g.party[id].hp))
        game.temple(id);
      break;
    case CodexCategory:
      which = id;
      go(id >= 4 ? Lore : Codex);
      break;
    case Lore:
      detailID = id;
      detailIndex = selected;
      detailCount = n;
      go(CodexDetail);
      break;
    case Formation:
      std::swap(g.party[id], g.party[focus]);
      go(ledgerOrigin == Party ? Party : Ledger);
      game.say("Formation changed.");
      break;
    case Jewelry:
      if (source >= 0) {
        game.equip(source, focus, id);
        go(Inventory);
      } else
        game.removeJewel(focus, id);
      break;
    case SpellItems:
      if (game.cast(who, spell, id, scroll))
        after();
      break;
    case Codex:
      detailID = id;
      detailIndex = selected;
      detailCount = n;
      go(CodexDetail);
      break;
    case Spells:
      spellTarget(id, -1);
      break;
    case Targets:
      if (operation == 7) {
        if (game.toss(source, id,sourceDose))
          after();
      } else if (operation == 0) {
        game.attack(id);
        after();
      } else if (operation == 1) {
        if (game.supply(source, id,sourceDose))
          after();
      } else if (operation == 2) {
        if (game.cast(who, spell, id, scroll))
          after();
        else if(!strcmp(spells[spell].target,"dead")&&g.party[id].hp)game.say("Choose a fallen companion.");
        else if(!strcmp(spells[spell].target,"ally")&&!g.party[id].hp)game.say("Choose a living companion.");
        else game.say("Invalid target.");
      } else if (operation == 3) {
        game.study(source, id);
        go(Inventory);
      } else if (operation == 4) {
        if (items[source].kind == 6) {
          focus = id;
          go(Jewelry);
        } else {
          game.equip(source, id);
          go(Inventory);
        }
      } else if (operation == 5) {
        who = id;
        auto &d = items[source];
        if (game.castOK(who, d.spell, source)) {
          spellTarget(d.spell, source);
          targetOrigin = Inventory;
        } else
          game.say("This companion cannot cast that scroll.");
      } else if (operation == 6) {
        if (g.party[id].hp) {
          game.fixture(source, id);
          go(Explore);
        } else
          game.say("Choose a living companion.");
      }
      break;
    case CreateRole:
      which = id;
      strcpy(name, "HERO");
      cursor = 0;
      go(CreateName);
      break;
    case Dead:
      if (e.depth) {
        game.nfoes = 0;
        g.treasure = 0;
        g.gold = 0;
        travelRequest = 4;
        break;
      }
      game.nfoes = 0;
      g.treasure = 0;
      g.gold = 0;
      g.town = 1;
      e.s.l = 0;
      e.s.x = 1;
      e.s.y = 8;
      e.s.facing = 1;
      go(Town);
      game.say("The fallen are brought to town. Recruit replacements.");
      break;
    default:
      break;
    }
    sync();
  }
};
} // namespace hk
