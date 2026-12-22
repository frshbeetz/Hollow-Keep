#pragma once
#if defined(ARDUINO_ARCH_ESP32)
#include <esp_system.h>
#endif
// Legacy saves remain in place. Managed internal slots use distinct flat prefixes;
// SD slots retain the p2 directory/ready format. Never overwrite a destination.
struct ManagedProbe { int mode=-1,best=-1; uint32_t seq=0,meta[4]={},level=0,depth=0; bool won=false,town=false; uint64_t domain=0,recency=0; };
static int managerRoute(int index){return runtime().ui.managedLocations[index];}
static const char* managerRecord(int mode,int copy){return mode?(copy?"/hk-endless-b.bin":"/hk-endless-a.bin"):(copy?"/hk-native-b.bin":"/hk-native-a.bin");}
static int managerMode(int location){if(location>0)return cardSlotMode(location);if(location>=0||!fsReady)return -1;activeSD=location;if(expeditionExists("/retired")){activeSD=0;return -1;}File f=expeditionOpen("/ready","r");uint8_t m=255;if(f&&f.size()==1&&f.read(&m,1)==1){}else m=255;f.close();activeSD=0;return m<=1?m:-1;}
static bool managerProbe(int location,int mode,ManagedProbe& out,bool full=true){
 if(gameLoaded||activeSD||mode<0||mode>1)return false;activeSD=location;
 uint32_t q[2]={},m[2][4]={};bool a=expeditionReady()&&readRecord(managerRecord(mode,0),workspace().probeState,workspace().probeGame,q[0],mode?m[0]:nullptr),b=expeditionReady()&&readRecord(managerRecord(mode,1),workspace().probeState,workspace().probeGame,q[1],mode?m[1]:nullptr);
 int best=a&&(!b||(int32_t)(q[0]-q[1])>0)?0:1;bool ok=(a||b)&&readRecord(managerRecord(mode,best),workspace().probeState,workspace().probeGame,q[best],mode?m[best]:nullptr);
 if(ok&&mode&&full)ok=archivesValid(m[best]);
 if(ok){out.mode=mode;out.best=best;out.seq=q[best];memcpy(out.meta,m[best],sizeof(out.meta));out.level=0;for(auto& h:workspace().probeGame.party)out.level=std::max(out.level,h.level);out.depth=mode?m[best][1]:workspace().probeState.l+1;out.won=workspace().probeGame.won;out.town=workspace().probeGame.town;out.domain=workspace().probeGame.recencyDomain;out.recency=workspace().probeGame.recency;}
 activeSD=0;return ok;
}
// A/B names, checksum and sequence; not part of game codec. Existing p2 saves have defaults.
static const char* namePath(int mode,int copy){return mode?(copy?"/name-e-b":"/name-e-a"):(copy?"/name-c-b":"/name-c-a");}
// New name records support 32 characters; read the existing 16-byte format too.
static bool readManagedName(int location,int mode,int copy,char* name,uint32_t& seqOut){
 activeSD=location;File f=expeditionOpen(namePath(mode,copy),"r");uint8_t bytes[41]={};size_t n=f?f.size():0;bool ok=expeditionReady()&&f&&(n==24||n==41)&&f.read(bytes,n)==n;f.close();activeSD=0;if(!ok)return false;
 const uint8_t* q=bytes;seqOut=get32(q);const uint8_t* c=bytes+n-4;if(get32(c)!=crc32(bytes,n-4)||bytes[n-5]!=0||!bytes[4])return false;for(size_t i=4;i<n-5&&bytes[i];i++)if(bytes[i]<32||bytes[i]>126)return false;memset(name,0,33);memcpy(name,bytes+4,n-8);return true;
}
static int managedName(int location,int mode,char* out,uint32_t& seqOut){char a[33]={},b[33]={};uint32_t qa=0,qb=0;bool va=readManagedName(location,mode,0,a,qa),vb=readManagedName(location,mode,1,b,qb);if(!va&&!vb){snprintf(out,33,"%s",mode?"Endless":"Campaign");seqOut=0;return -1;}bool best=va&&(!vb||(int32_t)(qa-qb)>0);strcpy(out,best?a:b);seqOut=best?qa:qb;return best?0:1;}
static bool renameManaged(int location,int mode,const char* name){if(gameLoaded||activeSD||!name[0]||strlen(name)>32)return false;for(const char* c=name;*c;c++)if(*c<32||*c>126)return false;char previous[33];uint32_t q;int best=managedName(location,mode,previous,q),next=best==0?1:0;uint8_t bytes[41]={};uint8_t* p=bytes;put32(p,q+1);memcpy(p,name,strlen(name));p=bytes+37;put32(p,crc32(bytes,37));activeSD=location;File f=expeditionOpen(namePath(mode,next),"w");bool ok=expeditionReady()&&f&&f.write(bytes,sizeof(bytes))==sizeof(bytes);f.flush();f.close();activeSD=0;char check[33];uint32_t cq;return ok&&readManagedName(location,mode,next,check,cq)&&cq==q+1&&!strcmp(check,name);}
static bool locationExists(int location,const char* path){activeSD=location;bool exists=expeditionExists(path);activeSD=0;return exists;}
// Stable random 128-bit identity, stored separately from the legacy gameplay codec.
// Existing saves receive an identity when first opened in the manager. Copies get
// a new identity; verified moves retain the source identity.
struct ManagedID {uint32_t word[4]={};};
static const char* idPath(int mode){return mode?"/id-e":"/id-c";}
static uint32_t idRandom(){
#if defined(ARDUINO_ARCH_ESP32)
 return esp_random();
#else
 static uint32_t state=0x8a3c9107;state^=state<<13;state^=state>>17;state^=state<<5;return state;
#endif
}
static ManagedID newManagedID(){ManagedID id;for(auto& w:id.word)w=idRandom();if(!(id.word[0]|id.word[1]|id.word[2]|id.word[3]))id.word[0]=1;return id;}
static bool readManagedID(int loc,int mode,ManagedID& id){activeSD=loc;File f=expeditionOpen(idPath(mode),"r");uint8_t b[24];bool ok=expeditionReady()&&f&&f.size()==sizeof(b)&&f.read(b,sizeof(b))==sizeof(b);f.close();activeSD=0;if(!ok)return false;const uint8_t* p=b;if(get32(p)!=0x44494b48)return false;for(auto& w:id.word)w=get32(p);return get32(p)==crc32(b,20)&&(id.word[0]|id.word[1]|id.word[2]|id.word[3]);}
static bool writeManagedID(int loc,int mode,const ManagedID& id){if(locationExists(loc,idPath(mode)))return false;uint8_t b[24];uint8_t* p=b;put32(p,0x44494b48);for(auto w:id.word)put32(p,w);put32(p,crc32(b,20));activeSD=loc;File f=expeditionOpen(idPath(mode),"w");bool ok=expeditionReady()&&f&&f.write(b,sizeof(b))==sizeof(b);f.flush();f.close();activeSD=0;ManagedID check;return ok&&readManagedID(loc,mode,check)&&!memcmp(id.word,check.word,sizeof(id.word));}
static bool ensureManagedID(int loc,int mode,ManagedID& id){if(readManagedID(loc,mode,id))return true;if(locationExists(loc,idPath(mode)))return false;id=newManagedID();return writeManagedID(loc,mode,id);}
static bool copyManagedFile(int src,int dst,const char* path){
 if(locationExists(dst,path))return false;activeSD=src;File a=expeditionOpen(path,"r");activeSD=0;if(!a)return false;size_t n=a.size();if(!n||n>MaxRecord+20)return false;activeSD=dst;File b=expeditionOpen(path,"w");activeSD=0;if(!b)return false;uint8_t data[512],check[512];size_t left=n;while(left){size_t k=std::min(left,sizeof(data));if(a.read(data,k)!=k||b.write(data,k)!=k)return false;left-=k;}a.close();b.flush();b.close();activeSD=src;a=expeditionOpen(path,"r");activeSD=dst;b=expeditionOpen(path,"r");activeSD=0;if(!a||!b||b.size()!=n)return false;left=n;while(left){size_t k=std::min(left,sizeof(data));if(a.read(data,k)!=k||b.read(check,k)!=k||memcmp(data,check,k))return false;left-=k;}return true;
}
static bool managedFree(int location){if(location>0){char dir[80];snprintf(dir,sizeof(dir),"/HollowKeep/Saves/%d",location);return sdReady&&!SD.exists(dir);}return fsReady&&!locationExists(location,"/retired")&&!locationExists(location,"/pending")&&!locationExists(location,"/ready")&&!locationExists(location,managerRecord(0,0))&&!locationExists(location,managerRecord(0,1))&&!locationExists(location,managerRecord(1,0))&&!locationExists(location,managerRecord(1,1));}
static bool copyManaged(int src,int mode,int dst,bool move=false){
 if(gameLoaded||activeSD||!dst||src==dst||!managedFree(dst))return false;ManagedProbe initial;if(!managerProbe(src,mode,initial))return false;ManagedID identity;if(move){if(!ensureManagedID(src,mode,identity))return false;}else identity=newManagedID();
 if(dst>0){if(!ensureSDDirs())return false;char dir[80];snprintf(dir,sizeof(dir),"/HollowKeep/Saves/%d",dst);if(!SD.mkdir(dir))return false;}else{activeSD=dst;File f=expeditionOpen("/pending","w");uint8_t marker=1;bool ok=f&&f.write(&marker,1)==1;f.flush();f.close();activeSD=0;if(!ok||!locationExists(dst,"/pending"))return false;}
 if(!copyManagedFile(src,dst,managerRecord(mode,initial.best)))return false;
 if(mode)for(uint32_t d=1;d<=initial.meta[2];d++)for(int i=0;i<2;i++){char path[64];archivePath(path,initial.meta[0],d,i);uint32_t q;activeSD=src;bool valid=readFloorFor(path,initial.meta[0],d,q);activeSD=0;if(valid&&!copyManagedFile(src,dst,path))return false;}
 ManagedProbe verified;if(!managerProbe(dst,mode,verified)||verified.seq!=initial.seq||memcmp(verified.meta,initial.meta,sizeof(initial.meta)))return false;
 char name[33];uint32_t q;managedName(src,mode,name,q);if(!renameManaged(dst,mode,name)||!writeManagedID(dst,mode,identity))return false;
 activeSD=dst;File f=expeditionOpen("/ready","w");uint8_t marker=mode;bool ok=f&&f.write(&marker,1)==1;f.flush();f.close();activeSD=0;return ok&&managerMode(dst)==mode;
}
// Hide before removing records. Any interrupted cleanup leaves the slot reserved.
// A move first publishes a verified copy. Legacy roots use mode-specific cleanup.
static bool removeManagedFile(int loc,const char* file){activeSD=loc;const char* path=route(file);bool ok=loc>0?(!SD.exists(path)||SD.remove(path)):(!LittleFS.exists(path)||LittleFS.remove(path));activeSD=0;return ok;}
static bool retireManaged(int loc,int mode){
 if(gameLoaded||activeSD||(loc&&managerMode(loc)!=mode))return false;ManagedProbe p;if(!managerProbe(loc,mode,p))return false;
 if(!loc){for(int i=0;i<2;i++)if(!removeManagedFile(0,managerRecord(mode,i)))return false;for(int i=0;i<2;i++)if(!removeManagedFile(0,namePath(mode,i)))return false;if(!removeManagedFile(0,idPath(mode)))return false;scanSaves();if(mode)for(uint32_t d=1;d<=p.meta[2];d++)for(int i=0;i<2;i++){char path[64];archivePath(path,p.meta[0],d,i);if(!removeManagedFile(0,path))return false;}return true;}
 activeSD=loc;File f=expeditionOpen("/retired","w");uint8_t mark=1;bool ok=f&&f.write(&mark,1)==1;f.flush();f.close();activeSD=0;
 if(!ok||!locationExists(loc,"/retired"))return false;
 if(!removeManagedFile(loc,"/ready"))return false;
 for(int i=0;i<2;i++){if(!removeManagedFile(loc,managerRecord(mode,i))||!removeManagedFile(loc,namePath(mode,i)))return false;}
 if(mode)for(uint32_t d=1;d<=p.meta[2];d++)for(int i=0;i<2;i++){char path[64];archivePath(path,p.meta[0],d,i);if(!removeManagedFile(loc,path))return false;}
 if(!removeManagedFile(loc,idPath(mode))||!removeManagedFile(loc,"/pending")||!removeManagedFile(loc,"/retired"))return false;
 if(loc>0){char dir[80];snprintf(dir,sizeof(dir),"/HollowKeep/Saves/%d",loc);return SD.rmdir(dir);}return true;
}
static int freeManagedDestination(bool card){if(card?!sdReady:!fsReady)return 0;for(int n=1;n<2147483647;n++){int slot=card?n:-n;if(managedFree(slot))return slot;}return 0;}
static bool loadManaged(int location,int mode){ManagedProbe p;if(!managerProbe(location,mode,p))return false;ManagedID id;if(!ensureManagedID(location,mode,id))return false;activeSD=location;resetRuntime();runtime().engine.depth=mode?1:0;if(!loadState()){activeSD=0;resetRuntime();runtime().ui.go(SaveManager);return false;}gameLoaded=true;return true;}
// Stream directory names into a bounded six-tile page. Existing numeric routes and
// the persistent expedition ID records remain unchanged, so p3 media needs no migration.
static int parseManagedNumber(const char* text,const char* suffix){if(!text||*text<'1'||*text>'9')return 0;uint64_t n=0;while(*text>='0'&&*text<='9'){n=n*10+(*text++-'0');if(n>=2147483647ULL)return 0;}if(suffix?strncmp(text,suffix,strlen(suffix))!=0:*text!=0)return 0;return int(n);}
static const char* baseName(const char* name){if(!name)return "";const char* slash=strrchr(name,'/');return slash?slash+1:name;}
static uint64_t managedKey(int loc,int mode){return loc==0?uint64_t(mode+1):2ULL+2ULL*uint64_t(abs(loc))-(loc<0?1:0);}
static int keyLocation(uint64_t k){if(k<=2)return 0;return k%2?-int((k-1)/2):int((k-2)/2);}
template<class Visit>static void visitManagedKeys(Visit visit){
 visit(1);visit(2);
 if(fsReady){File root=LittleFS.open("/","r");if(root){for(File f=root.openNextFile();f;f=root.openNextFile()){const char* name=baseName(f.name());if(!strncmp(name,"hk-exp-",7)){int n=parseManagedNumber(name+7,"-");if(n)visit(managedKey(-n,0));}f.close();}root.close();}}
 if(sdReady){File root=SD.open("/HollowKeep/Saves","r");if(root){for(File f=root.openNextFile();f;f=root.openNextFile()){int n=parseManagedNumber(baseName(f.name()),nullptr);if(n)visit(managedKey(n,0));f.close();}root.close();}}
}
// Published slots only, without repeating each internal file as a separate candidate.
template<class Visit>static void visitPublishedKeys(Visit visit){
 visit(1);visit(2);
 if(fsReady){File root=LittleFS.open("/","r");if(root){for(File f=root.openNextFile();f;f=root.openNextFile()){const char* name=baseName(f.name());if(!strncmp(name,"hk-exp-",7)){const char* suffix=strchr(name+7,'-');int n=parseManagedNumber(name+7,"-");if(n&&suffix&&!strcmp(suffix,"-ready"))visit(managedKey(-n,0));}f.close();}root.close();}}
 if(sdReady){File root=SD.open("/HollowKeep/Saves","r");if(root){for(File f=root.openNextFile();f;f=root.openNextFile()){int n=parseManagedNumber(baseName(f.name()),nullptr);if(n)visit(managedKey(n,0));f.close();}root.close();}}
}
static void refreshResume(bool full){if(gameLoaded||activeSD)return;auto& u=runtime().ui;memset(u.resumeCount,0,sizeof(u.resumeCount));memset(u.resumeAmbiguous,0,sizeof(u.resumeAmbiguous));memset(u.resumeName,0,sizeof(u.resumeName));bool haveClock=initRecency();uint64_t best[2]={};bool ties[2]={},uncertain[2]={};
 visitPublishedKeys([&](uint64_t key){int loc=keyLocation(key),mode=loc?managerMode(loc):int(key-1);ManagedProbe p;if(!managerProbe(loc,mode,p,full))return;u.resumeCount[mode]++;if(u.resumeCount[mode]==1)u.resumeLocation[mode]=loc;if(p.domain&&!p.recency)uncertain[mode]=true; if(haveClock&&p.domain==recencyClock.domain&&p.recency){if(p.recency>recencyClock.high)recencyClock.high=p.recency;if(p.recency>best[mode]){best[mode]=p.recency;ties[mode]=false;u.resumeLocation[mode]=loc;}else if(p.recency==best[mode])ties[mode]=true;}});
 for(int mode=0;mode<2;mode++){u.resumeAmbiguous[mode]=u.resumeCount[mode]>1&&(!best[mode]||ties[mode]||uncertain[mode]);if(u.resumeCount[mode]&&!u.resumeAmbiguous[mode]){uint32_t q;managedName(u.resumeLocation[mode],mode,u.resumeName[mode],q);}}
}
template<class Visit>static void visitBrowseKeys(Visit visit){int filter=runtime().ui.browseMode;if(filter<0){visitManagedKeys(visit);return;}visitPublishedKeys([&](uint64_t key){int loc=keyLocation(key),mode=loc?managerMode(loc):int(key-1);if(mode!=(filter==2?0:filter))return;ManagedProbe p;if(managerProbe(loc,mode,p,true)&&(filter!=2||(p.won&&p.town)))visit(key);});}
static void refreshManager(){if(gameLoaded||activeSD)return;
 uint64_t keys[UI::ManagedPageSize+1]={};int count=0;runtime().ui.managedPrev=false;
 visitBrowseKeys([&](uint64_t k){if(k<=runtime().ui.managedAnchor){runtime().ui.managedPrev=true;return;}int i=0;while(i<count&&keys[i]<k)i++;if(i<count&&keys[i]==k)return;if(i>=UI::ManagedPageSize+1)return;if(count<UI::ManagedPageSize+1)count++;for(int j=count-1;j>i;j--)keys[j]=keys[j-1];keys[i]=k;});
 if(!count&&runtime().ui.managedAnchor){runtime().ui.managedAnchor=0;refreshManager();return;}
 runtime().ui.managedNext=count>UI::ManagedPageSize;runtime().ui.managedCount=std::min(count,int(UI::ManagedPageSize));memset(runtime().ui.managedValid,0,sizeof(runtime().ui.managedValid));
 for(int i=0;i<runtime().ui.managedCount;i++){uint64_t k=keys[i];int loc=keyLocation(k),mode=loc?managerMode(loc):int(k-1);runtime().ui.managedKeys[i]=k;runtime().ui.managedLocations[i]=loc;runtime().ui.managedModes[i]=mode;ManagedProbe p;bool valid=managerProbe(loc,mode,p,false);runtime().ui.managedValid[i]=valid;char name[33];uint32_t q;if(valid)managedName(loc,mode,name,q);else strcpy(name,loc?"Unavailable":mode?"Endless (empty)":"Campaign (empty)");char place[24];if(!loc)strcpy(place,"Flash legacy");else snprintf(place,sizeof(place),"%s %d",loc>0?"SD":"Flash",abs(loc));snprintf(runtime().ui.managedRows[i],62,"%s: %s%s",place,name,valid?(mode?" [E]":" [C]"):"");}
}
static void pageManager(bool forward){if(!runtime().ui.managedCount)return;if(forward){if(!runtime().ui.managedNext)return;runtime().ui.managedAnchor=runtime().ui.managedKeys[runtime().ui.managedCount-1];}else{if(!runtime().ui.managedPrev)return;uint64_t keys[UI::ManagedPageSize]={};int count=0;uint64_t before=runtime().ui.managedKeys[0];visitBrowseKeys([&](uint64_t k){if(k>=before)return;int i=0;while(i<count&&keys[i]>k)i++;if(i<count&&keys[i]==k)return;if(i>=UI::ManagedPageSize)return;if(count<UI::ManagedPageSize)count++;for(int j=count-1;j>i;j--)keys[j]=keys[j-1];keys[i]=k;});runtime().ui.managedAnchor=count?keys[count-1]-1:0;}
 refreshManager();runtime().ui.go(SaveManager);runtime().ui.managedIndex=0;for(int i=0;i<runtime().ui.managedCount;i++)if(runtime().ui.managedValid[i]){runtime().ui.selected=i;break;}}
static void openExpeditionPicker(int mode){auto& u=runtime().ui;u.browseMode=mode;u.managedAnchor=0;u.managedIndex=0;refreshManager();u.go(SaveManager);runtime().game.say(mode==2?(u.managedCount?"Choose a victorious company resting in Greyhaven.":"No victorious campaign saved in Greyhaven."):(u.managedCount?"Choose an expedition to continue.":"No valid expedition available."));}
static void continueExpedition(int req){auto& u=runtime().ui;if(gameLoaded||activeSD){runtime().game.say("Return to title before switching expeditions.");return;}int mode=req-1;bool expected=mode||u.mainSaved||u.resumeCount[0];bool advertised=u.resumeCount[mode]&&!u.resumeAmbiguous[mode];int advertisedLoc=u.resumeLocation[mode];refreshResume(true);if(!u.resumeCount[mode]){if(!mode&&!expected){expeditionAction(1);return;}runtime().game.say("No valid expedition. Check mounted storage.");return;}if(!u.resumeAmbiguous[mode]&&(!advertised||advertisedLoc==u.resumeLocation[mode])&&loadManaged(u.resumeLocation[mode],mode))return;openExpeditionPicker(mode);}
static bool selectManagedRoute(int loc,int mode){for(int attempt=0;attempt<2;attempt++){for(int i=0;i<runtime().ui.managedCount;i++)if(runtime().ui.managedLocations[i]==loc&&runtime().ui.managedModes[i]==mode){runtime().ui.managedIndex=i;return true;}runtime().ui.managedAnchor=managedKey(loc,mode)-1;refreshManager();}return false;}
static void managerDetail(){int i=runtime().ui.managedIndex;if(i<0||i>=runtime().ui.managedCount){runtime().ui.go(SaveManager);return;}int loc=managerRoute(i),mode=runtime().ui.managedModes[i];ManagedProbe p;if(!managerProbe(loc,mode,p,false)){refreshManager();runtime().ui.go(SaveManager);runtime().game.say("Expedition unavailable.");return;}ManagedID id;bool identified=ensureManagedID(loc,mode,id);snprintf(runtime().ui.managedInfo,sizeof(runtime().ui.managedInfo),"%s L%lu D%lu%s",mode?"Endless":"Campaign",(unsigned long)p.level,(unsigned long)p.depth,p.won?" Won":"");runtime().ui.go(SaveDetail);runtime().ui.selected=1;if(identified)runtime().game.say("%s | ID %08lx",runtime().ui.managedRows[i],(unsigned long)id.word[0]);else runtime().game.say("%s | Identity unavailable; load/move blocked.",runtime().ui.managedRows[i]);}
// A newly created expedition never uses either legacy root. Publish only after
// validating the staged gameplay record, name and identity.
// Creation and import publish a new destination only after verified save, name and ID.
static bool reserveManagedDestination(int dst){if(dst>0){if(!ensureSDDirs())return false;char dir[80];snprintf(dir,sizeof(dir),"/HollowKeep/Saves/%d",dst);return SD.mkdir(dir);}activeSD=dst;File f=expeditionOpen("/pending","w");uint8_t marker=1;bool ok=f&&f.write(&marker,1)==1;f.flush();f.close();activeSD=0;return ok&&locationExists(dst,"/pending");}
static bool createManaged(bool card,int mode,const char* name,bool importing=false,int source=0){
 if(gameLoaded||activeSD||mode<0||mode>1||!name[0]||strlen(name)>32|| (importing&&mode!=1))return false;
 int dst=freeManagedDestination(card);if(!dst)return false;
 if(importing){ManagedProbe p;if((source&&managerMode(source)!=0)||!managerProbe(source,0,p)||!p.won||!p.town)return false;}
 resetRuntime();if(importing){activeSD=source;bool ok=loadState();activeSD=0;if(!ok||!runtime().game.g.won||!runtime().game.g.town){resetRuntime();return false;}}
 if(!reserveManagedDestination(dst)){resetRuntime();return false;}
 activeSD=dst;seq=0;activeSlot=-1;auto& g=runtime().game.g;g.rng=idRandom();if(!g.rng)g.rng=1;
 if(mode){if(!runtime().game.importGear()){activeSD=0;resetRuntime();return false;}runtime().endless.furthest=runtime().endless.unlocked=1;g.legacyDepthBoundary=1;runtime().endless.prepare(runtime().ui.worldSeed?runtime().ui.worldSeed:runtime().game.roll(99999999),1,true);runtime().endless.freshFloor(runtime().game);g.won=0;}
 g.town=1;bool ok=saveState();activeSD=0;ManagedProbe p;if(!ok||!managerProbe(dst,mode,p)||!renameManaged(dst,mode,name)||!writeManagedID(dst,mode,newManagedID())){resetRuntime();return false;}
 activeSD=dst;File f=expeditionOpen("/ready","w");uint8_t m=mode;ok=f&&f.write(&m,1)==1;f.flush();f.close();activeSD=0;if(!ok||managerMode(dst)!=mode){resetRuntime();return false;}return loadManaged(dst,mode);
}
static void managerAction(int req){if(gameLoaded||activeSD)return;auto& u=runtime().ui;if(req==96){u.importPending=false;openExpeditionPicker(2);return;}if(req==50&&u.importPending){u.importPending=false;u.newSaveName=false;u.go(Expeditions);return;}if(req==90){u.importPending=false;u.go(NewSaveMode);return;}if(req==91||req==92){runtime().ui.newSaveMode=req-91;runtime().ui.go(NewSaveMedium);return;}if(req==93||req==94){runtime().ui.newSaveCard=req==94;runtime().ui.newSaveName=true;strcpy(runtime().ui.name,runtime().ui.newSaveMode?"New Endless":"New Campaign");runtime().ui.go(SaveName);return;}if(req==95){u.newSaveName=false;bool importing=u.importPending;u.importPending=false;if(!createManaged(u.newSaveCard,u.newSaveMode,u.name,importing,u.importSource)){u.managedAnchor=0;if(importing)u.go(Expeditions);else{refreshManager();u.go(SaveManager);}runtime().game.say("Creation failed; existing saves kept.");}return;}if(req==52||req==53){pageManager(req==53);return;}if(req==51||req==50){if(req==51){runtime().ui.managedAnchor=0;runtime().ui.managedIndex=0;}refreshManager();runtime().ui.go(SaveManager);runtime().ui.selected=std::min(runtime().ui.managedIndex,std::max(0,runtime().ui.managedCount-1));return;}if(req>=60&&req<60+u.managedCount){u.managedIndex=req-60;if(u.browseMode>=0){int loc=managerRoute(u.managedIndex),mode=u.managedModes[u.managedIndex];if(u.browseMode==2){ManagedProbe p;if(!managerProbe(loc,0,p)||!p.won||!p.town){runtime().game.say("Campaign unavailable or not resting in town.");return;}u.importSource=loc;u.importPending=true;u.browseMode=-1;u.newSaveMode=1;u.go(NewSaveMedium);}else if(loadManaged(loc,mode))u.browseMode=-1;else runtime().game.say("Load refused: invalid or missing save/archive.");return;}managerDetail();return;}int i=runtime().ui.managedIndex;if(i<0||i>=runtime().ui.managedCount)return;int loc=managerRoute(i),mode=runtime().ui.managedModes[i];if(mode<0)return;if(req==80){if(!loadManaged(loc,mode))runtime().game.say("Load refused: invalid or missing save/archive.");return;}if(req==83){uint32_t q;managedName(loc,mode,runtime().ui.name,q);runtime().ui.cursor=0;runtime().ui.go(SaveName);return;}if(req==84){bool ok=renameManaged(loc,mode,runtime().ui.name);refreshManager();if(selectManagedRoute(loc,mode))managerDetail();else runtime().ui.go(SaveManager);runtime().game.say(ok?"Name saved.":"Rename failed; prior name kept.");return;}if(req>=85&&req<=87){runtime().ui.managedOperation=req;runtime().ui.go(SaveConfirm);runtime().game.say(req==87?"Delete this expedition permanently?":"Copy and verify before deleting source. Continue?");return;}if(req==88){if(runtime().ui.managedOperation<85||runtime().ui.managedOperation>87)return;int op=runtime().ui.managedOperation;runtime().ui.managedOperation=0;if(op!=87){int dest=freeManagedDestination(op==86);if(!dest||!copyManaged(loc,mode,dest,true)){runtime().ui.go(SaveDetail);runtime().ui.selected=1;runtime().game.say("Move copy failed; original kept.");return;}}bool ok=retireManaged(loc,mode);refreshManager();runtime().ui.go(SaveManager);runtime().ui.selected=std::min(i,std::max(0,runtime().ui.managedCount-1));runtime().game.say(ok?(op==87?"Expedition deleted.":"Move complete; destination verified."):(op==87?"Delete incomplete; slot may be reserved.":"Copy verified; source cleanup incomplete."));return;}if(req==81||req==82){int dest=freeManagedDestination(req==82);if(!dest){runtime().game.say("No free destination slot or media unavailable.");return;}bool ok=copyManaged(loc,mode,dest);refreshManager();if(!selectManagedRoute(loc,mode))runtime().ui.go(SaveManager);runtime().game.say(ok?"Verified copy to %s slot %d. Original kept.":"Copy failed; source kept. Slot may be reserved.",dest>0?"SD":"flash",abs(dest));}}
