#pragma once
#include "GameStorage.h"
namespace hk {
struct EndlessWorld {
  uint32_t seed = 0, depth = 1, furthest = 1, unlocked = 1;
  DraftFloor floor;
  Feature fixtures[24];
  Encounter foes[6];
  ChestDef loot[3];
  int environment = 0;
  int fn = 0, en = 0, cn = 0;
  char title[48];
  bool darkMask[H][W]={};
  void prepare(uint32_t sd, uint32_t d, bool revised=false) {
    memset(darkMask,0,sizeof(darkMask));
    seed = sd;
    depth = d;
    generateDraft(floor, sd, d);
    DraftRng r{(sd ^ (d * 0xd1b54a35u)) | 1u};
    fn = en = cn = 0;
    snprintf(title, sizeof(title), "%s / Depth %lu", floor.themeName, (unsigned long)d);
    bool used[H][W] = {};
    used[floor.entranceY][floor.entranceX] = used[floor.exitY][floor.exitX] = true;
    auto place = [&]() {
      int k = r.choose(W * H);
      for (int i = 0; i < W * H; i++) {
        int j = (k + i) % (W * H), x = j % W, y = j / W;
        if (floor.interior(x, y) && floor.cells[y][x] == '.' && !used[y][x]) {
          used[y][x] = true;
          return Coord{0, x, y};
        }
      }
      return Coord{0, floor.entranceX, floor.entranceY};
    };
    auto feature = [&](Coord p, const char *k, const char *text) {
      fixtures[fn++] = {p, -1, k, text, {-1, -1, -1}};
    };
    feature({0, floor.entranceX, floor.entranceY}, d == 1 ? "Surface" : "Up", "");
    feature({0, floor.exitX, floor.exitY}, "Down", "");
    feature(place(), "Inscription", "The deep stone remembers the vanished party.");
    feature(place(), "Fountain", "");
    feature(place(), "Alcove", "");
    feature(place(), "Shrine", "");
    for (int i = 0; i < 3; i++) {
      Coord c = place();
      feature(c, "Chest", "");
      auto &a = loot[cn++];
      a = {c,
           r.choose(3) == 0,
           r.choose(3) == 0,
           int(10 + std::min(200u, d * 3) + r.choose(12)),
           1,
           {uint16_t(itemId("Healing potion"))},
           {1}};
      r.next(); // Keep the old placement sequence. The second item now rolls when opened.
    }
    const char *themes[] = {"Buried Barracks",    "Flooded Cloister", "Obsidian Archive",
                            "Sepulchral Gardens", "Broken Foundry",   "Dreaming Vault"};
    const int pools[6][5] = {{1, 11, 0, 18, 19}, {2, 12, 5, 20, 21},  {4, 13, 7, 22, 23},
                             {6, 14, 3, 24, 25}, {8, 15, 11, 26, 27}, {16, 13, 5, 28, 29}};
    int theme = 0;
    for (int i = 0; i < 6; i++)
      if (!strcmp(floor.themeName, themes[i]))
        theme = i;
    for (int i = 0; i < 5; i++) {
      Coord c = place();
      int n = 1 + (r.choose(100) < 35);
      int hp = 6 + int(std::min(100u, d)) * 2 + r.choose(6);
      foes[en++] = {c,
                    n,
                    {pools[theme][r.choose(5)], pools[theme][r.choose(5)], 0},
                    {hp, 6 + int(std::min(100u, d)) * 2 + r.choose(6), 0}};
    }
    // Optional doors must not disconnect any ordinary passage.
    auto safe = [&](int gx, int gy) {
      bool seen[H][W] = {};
      uint16_t q[H * W];
      int a = 0, b = 0;
      q[b++] = floor.entranceY * W + floor.entranceX;
      seen[floor.entranceY][floor.entranceX] = true;
      while (a < b) {
        int k = q[a++], x = k % W, y = k / W;
        for (int j = 0; j < 4; j++) {
          int xx = x + dx[j], yy = y + dy[j];
          if (floor.interior(xx, yy) && floor.cells[yy][xx] == '.' && !(xx == gx && yy == gy) &&
              !seen[yy][xx]) {
            seen[yy][xx] = true;
            q[b++] = yy * W + xx;
          }
        }
      }
      for (int y = 1; y < H - 1; y++)
        for (int x = 1; x < W - 1; x++)
          if (floor.cells[y][x] == '.' && !(x == gx && y == gy) && !seen[y][x])
            return false;
      return true;
    };
    for (char kind : {'|', '?', '+'}) {
      int start = r.choose(W * H);
      for (int k = 0; k < W * H; k++) {
        int i = (start + k) % (W * H), x = i % W, y = i / W;
        if (!floor.interior(x, y) || used[y][x] || floor.cells[y][x] != '.')
          continue;
        auto &c = floor.cells;
        if (!((c[y - 1][x] == '#' && c[y + 1][x] == '#' && c[y][x - 1] == '.' && c[y][x + 1] == '.') ||
              (c[y][x - 1] == '#' && c[y][x + 1] == '#' && c[y - 1][x] == '.' && c[y + 1][x] == '.')))
          continue;
        if (!safe(x, y))
          continue;
        c[y][x] = kind;
        if (kind == '|') {
          Coord lever = place();
          fixtures[fn++] = {lever, -1, "Lever", "", {0, x, y}};
        }
        break;
      }
    }
    if (d % 2 == 0)
      feature(place(), "Vending Machine", "");
    if (d % 3 == 0)
      feature(place(), "Slot Machine", "");
    if (d % 3 == 0)
      feature(place(), "Pit", "");
    if (d % 10 == 0) {
      Coord c = place();
      feature(c, "Statue", "The guardian bars the lift.");
      foes[en++] = {c, 1, {17, 0, 0}, {int(25 + std::min(100u, d) * 4), 0, 0}};
    }
    // Append after all historic RNG draws so old positions and fixture indices survive.
    environment = theme;
    feature(place(), "Altar", "");
    int first = r.choose(5);
    for (int i = 0; i < 2; i++) {
      int j = (first + i) % 5;
      feature(place(), extras[j], extraInfo[j]);
    }
    if(revised) refine(sd,d,theme);
  }
  void refine(uint32_t sd,uint32_t d,int theme){
    DraftRng r{(sd ^ (d*0x9e3779b9u) ^ 0x282abcedu)|1u};
    Feature original[24];ChestDef oldLoot[3];
    memcpy(original,fixtures,fn*sizeof(Feature));memcpy(oldLoot,loot,sizeof(oldLoot));
    int oldFn=fn;fn=2;cn=0;
    auto position=[&](){
      int start=r.choose(W*H);
      for(int k=0;k<W*H;k++){
        int i=(start+k)%(W*H),x=i%W,y=i/W;
        if(!floor.interior(x,y)||floor.cells[y][x]!='.')continue;
        bool legal=true;
        for(int j=0;j<fn;j++)if(abs(x-fixtures[j].at.x)<=1&&abs(y-fixtures[j].at.y)<=1)legal=false;
        for(int j=0;j<en;j++)if(x==foes[j].at.x&&y==foes[j].at.y)legal=false;
        if(legal)return Coord{0,x,y};
      }
      return Coord{-1,-1,-1};
    };
    auto add=[&](Feature f){Coord c=position();if(c.l<0)return false;f.at=c;fixtures[fn++]=f;return true;};
    // Place mandatory linked fixtures first. If space runs out, open the optional gate;
    // the sentinel remains required and can use its original reachable tile.
    for(int i=2;i<oldFn;i++){
      auto f=original[i];
      if(!strcmp(f.kind,"Lever")){
        if(!add(f))floor.cells[f.target.y][f.target.x]='.';
      }else if(!strcmp(f.kind,"Statue")){
        if(add(f))foes[en-1].at=fixtures[fn-1].at;
        else fixtures[fn++]=f;
      }
    }
    int ch=0;
    for(int i=2;i<oldFn;i++){
      auto f=original[i];const char* k=f.kind;
      if(!strcmp(k,"Lever")||!strcmp(k,"Statue"))continue;
      if(!strcmp(k,"Chest")){
        auto a=oldLoot[ch++];
        if((ch==1||r.choose(100)<55)&&add(f)){a.at=fixtures[fn-1].at;loot[cn++]=a;}
        continue;
      }
      int chance=!strcmp(k,"Altar")?23:!strcmp(k,"Inscription")?80:
        !strcmp(k,"Shrine")?55:!strcmp(k,"Fountain")?55:!strcmp(k,"Alcove")?65:65;
      if(r.choose(100)>=chance)continue;
      if(!strcmp(k,"Inscription"))f.text=stories[EndlessStoryStart+theme*3+r.choose(3)].body;
      add(f);
    }
    if(r.choose(100)<(theme==2?65:20)){
      const char* stock[]={"{\"Torch\": 2, \"Ward scroll\": 1}","{\"Restore book\": 1}","{\"Arc lightning scroll\": 2}"};
      add({{0,0,0},-1,"Bookshelf",stock[r.choose(3)],{-1,-1,-1}});
    }
    // A connected patch grown from a walkable cell; leave the entrance and exit lit.
    if(r.choose(100)<45){
      Coord start=position();
      if(start.l>=0){
        int queue[H*W],a=0,b=0;queue[b++]=start.y*W+start.x;darkMask[start.y][start.x]=true;
        int limit=8+r.choose(15);
        while(a<b&&b<limit){int pos=queue[a++],x=pos%W,y=pos/W;
          for(int j=0;j<4&&b<limit;j++){int xx=x+dx[j],yy=y+dy[j];
            if(!floor.interior(xx,yy)||floor.cells[yy][xx]!='.'||darkMask[yy][xx])continue;
            if((xx==floor.entranceX&&yy==floor.entranceY)||(xx==floor.exitX&&yy==floor.exitY))continue;
            darkMask[yy][xx]=true;queue[b++]=yy*W+xx;
          }
        }
      }
    }
  }
  void bind(Game &g) {
    g.environment = environment;
    g.e.depth = depth;
    g.e.generated = floor.cells;
    g.e.darkTiles=darkMask;
    g.e.featureData = fixtures;
    g.e.featureCount = fn;
    g.encounterData = foes;
    g.encounterCount = en;
    g.chestData = loot;
    g.chestCount = cn;
  }
  void unbind(Game &g) {
    g.environment = 0;
    g.e.depth = 0;
    g.e.generated = nullptr;
    g.e.darkTiles=nullptr;
    g.e.featureData = features;
    g.e.featureCount = FeatureCount;
    g.encounterData = encounters;
    g.encounterCount = EncounterCount;
    g.chestData = chests;
    g.chestCount = ChestCount;
  }
  void freshFloor(Game &g, bool ascent = false) {
    bind(g);
    g.depthHistory();
    auto &s = g.e.s;
    s.l = 0;
    s.x = ascent ? floor.exitX : floor.entranceX;
    s.y = ascent ? floor.exitY : floor.entranceY;
    s.facing = 1;
    memset(s.opened, 0, sizeof(s.opened));
    memset(s.discovered, 0, sizeof(s.discovered));
    memset(s.seen, 0, sizeof(s.seen));
    memset(g.e.removed, 0, sizeof(g.e.removed));
    memset(g.g.defeated, 0, sizeof(g.g.defeated));
    memset(g.g.chest, 0, sizeof(g.g.chest));
    memset(g.g.used, 0, sizeof(g.g.used));
    memset(g.g.lore, 0, sizeof(g.g.lore));
    memset(g.g.vendor, 0, sizeof(g.g.vendor));
    for (int i = 0; i < cn; i++)
      g.g.chest[i] = (loot[i].locked ? 1 : 0) | (loot[i].trap ? 2 : 0);
    g.e.observe();
  }
  bool canLift(const Game &g) const { return depth == 1 || (depth % 10 == 0 && g.g.defeated[en - 1]); }
};
} // namespace hk
