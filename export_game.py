import json
from pathlib import Path
j=json.loads(Path('reference-content.json').read_text()); c=j['campaign']
q=json.dumps
roles=list(j['classes'])
items=[]
def item(n,kind,mask=15,power=0,price=0,spell=-1):items.append((n,kind,mask,power,price,spell))
for n,(r,p,v) in j['weapons'].items():item(n,1,1<<roles.index(r),p,v or 75)
for n,(rs,p,v) in j['armor'].items():item(n,2,sum(1<<roles.index(r) for r in rs),p,v or 75)
for n,v in j['supplies'].items():item(n,3,15,0,v)
for i,(n,v) in enumerate(j['spells'].items()):
 school=2 if i<22 else 1
 item(n+' scroll',4,(1<<school)|8,0,12+v[0]*5,i)
 item(n+' book',5,1<<school,0,30+v[0]*10,i)
for n,v in j['jewelry'].items():item(n,6 if v[0]=='ring' else 7,15,v[1],v[5])
for n,v in j['implements'].items():item(n,8,15,v[1],v[2],list(j['spells']).index(j['implement_spells'][n]) if j['implement_spells'].get(n) in j['spells'] else -1)
for n in ('Unmarked blade','Unmarked mail'):item(n,9,15,0,40)
names=[x[0] for x in items]; mons=list(j['monsters'])
out=['#pragma once','#include "Content.h"','namespace hk {','struct ItemDef {const char* name; uint8_t kind,mask; int8_t power; uint16_t price; int8_t spell;};','constexpr ItemDef items[]={']
for n,*v in items:out.append('{'+q(n)+','+','.join(map(str,v))+'},')
out+=['};','constexpr int ItemCount=sizeof(items)/sizeof(items[0]);','constexpr const char* monsterNames[]={'+','.join(map(q,mons))+'};','struct Encounter {Coord at; int n; int ids[3]; int hp[3];};','constexpr Encounter encounters[]={']
for at,group in c['encounters']+c['groups']:
 if isinstance(group[0],str):group=[group]
 out.append('{'+str(at).replace('[','{').replace(']','}')+','+str(len(group))+',{'+','.join(str(mons.index(v[0])) for v in group)+'},{'+','.join(str(v[1]) for v in group)+'}},')
out+=['};','struct ChestDef {Coord at; bool locked,trap; int gold; int n; uint8_t ids[8], counts[8];};','constexpr ChestDef chests[]={']
for at,v in c['chest_templates']:
 loot=v['loot']; ls=[(names.index(n),k) for n,k in loot.items() if n!='Gold']
 out.append('{'+str(at).replace('[','{').replace(']','}')+','+str(int(v['locked']))+','+str(int(v['trap']))+','+str(loot.get('Gold',0))+','+str(len(ls))+',{'+','.join(str(a) for a,b in ls)+'},{'+','.join(str(b) for a,b in ls)+'}},')
out+=['};','constexpr int ChestCount=sizeof(chests)/sizeof(chests[0]), EncounterCount=sizeof(encounters)/sizeof(encounters[0]);','}']
Path('HollowKeep_Native_011/GameContent.h').write_text('\n'.join(out)+'\n')
