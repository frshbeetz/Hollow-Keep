"""Generate immutable C++ content from the unmodified v0.0.28 Python tree."""
import sys,json,zipfile,pathlib,hashlib
src=pathlib.Path(sys.argv[1]).resolve(); out=pathlib.Path(sys.argv[2]);sys.path.insert(0,str(src))
import artwork,geomorphs,magic,rules,codex
q=lambda s:json.dumps(str(s),ensure_ascii=True)
with zipfile.ZipFile(src/'adventures/official.hkd') as z: d=json.loads(z.read('adventure.json'))
f=['#pragma once','#include <stdint.h>','namespace hk {','constexpr int Floors=4, W=27,H=19;','struct Coord { int l,x,y; };','struct Link { Coord from,to; int facing; };','struct Feature { Coord at; int face; const char* kind; const char* text; Coord target; };','struct ArtSeg { int16_t x,y,u,v; };','struct Art { const char* name; const ArtSeg* seg; int n; };']
f+=['constexpr const char* maps[Floors][H]={']+['{'+','.join(map(q,r))+'},' for r in d['maps']]+['};','constexpr const char* floorNames[]={'+','.join(map(q,d['floor_names']))+'};']
coord=lambda k:'{'+','.join(map(str,k[:3]))+'}'
for k in ('links','plates','teleports','cross_teleports'):
 f+=['constexpr Link '+k+'[]={']
 for a,b in d[k]:
  if len(b)==2:b=[a[0],*b]
  f+=['{'+coord(a)+','+coord(b)+','+str(b[3] if len(b)>3 else -1)+'},']
 f+=['};']
f+=['constexpr Feature features[]={']
for table in ('features','props','stairs','switches','chest_templates','plates','pits'):
 if table=='pits': continue
 for a,v in d[table]:
  kind,text,target='', '',[-1,-1,-1]
  if table in ('features','props'):kind,val=v;text=val if isinstance(val,str) else json.dumps(val) if isinstance(val,dict) else '';target=val if kind=='Lever' else target
  elif table=='stairs':kind=v
  elif table=='switches':kind='Switch';target=v
  elif table=='chest_templates':kind=v.get('kind','Chest');text=json.dumps(v,separators=(',',':'))
  elif table=='plates':kind='Plate';target=v
  f+=['{'+coord(a)+','+str(a[3] if len(a)>3 else -1)+','+q(kind)+','+q(text)+','+coord(target)+'},']
f+=['};','constexpr Link oneWays[]={']+['{'+coord(a)+','+coord(a)+','+str(v)+'},' for a,v in d['one_way']]+['};']
for k in ('secret','pits','dark_regions'):
 f+=['constexpr Coord '+k+'[]={'+','.join(coord(a) for a in d[k])+'};']
# Exact original artwork, flattened into segment lists, in its original coordinate system.
for prefix,items in [('art',artwork.SYMBOLS),('mapart',artwork.MAP_SYMBOLS),('monsterart',{name:artwork.monster_art(name) for name in codex.MONSTERS})]:
 for i,(name,paths) in enumerate(items.items()):
  segs=[(a,b,c,d) for path in paths for (a,b),(c,d) in zip(path,path[1:])]
  f+=['constexpr ArtSeg '+prefix+str(i)+'[]={'+','.join('{'+','.join(map(str,s))+'}' for s in segs)+'};']
 f+=['constexpr Art '+prefix+'Table[]={']+['{'+q(name)+','+prefix+str(i)+',sizeof('+prefix+str(i)+')/sizeof(ArtSeg)},' for i,name in enumerate(items)]+['};']
f+=['struct Geomorph { const char* theme; const char* name; const char* rows[9]; };','constexpr Geomorph geomorphs[]={']
for theme,mods in geomorphs.LIBRARY.items():
 for name,rows in mods:f+=['{'+q(theme)+','+q(name)+',{'+','.join(map(q,rows))+'}},']
f+=['};','struct Spell {const char* name; const char* school; int level; const char* target; const char* description;};','constexpr Spell spells[]={']
for school,cat in [('Arcane',magic.ARCANE),('Divine',magic.DIVINE)]:
 for name,(level,target,desc) in cat.items():f+=['{'+','.join([q(name),q(school),str(level),q(target),q(desc)])+'},']
f+=['};','}']
(out/'Content.h').write_text('\n'.join(f)+'\n')
# preserve original data for next systems, not imply executable parity
content={'campaign':d,'spells':magic.CATALOGUE,'weapons':rules.WEAPONS,'armor':rules.ARMOR,'jewelry':rules.JEWELRY,'implements':rules.IMPLEMENTS,'implement_spells':rules.IMPLEMENT_SPELLS,'supplies':rules.SUPPLIES,'classes':rules.CLASSES,'monsters':codex.MONSTERS,'features':codex.FEATURES,'effects':codex.EFFECTS,'geomorphs':geomorphs.LIBRARY}
(out.parent/'reference-content.json').write_text(json.dumps(content,indent=2))
print('Generated',len(geomorphs.LIBRARY),sum(map(len,geomorphs.LIBRARY.values())),len(magic.CATALOGUE),'spells',len(artwork.SYMBOLS),'symbols')
