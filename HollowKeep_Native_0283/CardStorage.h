#pragma once
// Included after the existing save and draft codecs. Never format or overwrite an export.
static bool ensureSDDirs(){if(!sdReady){Serial.println("SD directory setup: card not mounted");return false;}for(const char* p:{"/HollowKeep","/HollowKeep/Saves","/HollowKeep/Adventures"}){if(!SD.exists(p)&&!SD.mkdir(p)){Serial.printf("SD directory creation failed: %s\n",p);return false;}}return true;}
static void cardSlotPath(char* out,size_t n,int slot,const char* name){snprintf(out,n,"/HollowKeep/Saves/%d/%s",slot,*name=='/'?name+1:name);}
static int cardSlotMode(int slot){if(!sdReady)return -1;char path[100];cardSlotPath(path,sizeof(path),slot,"retired");if(SD.exists(path))return -1;cardSlotPath(path,sizeof(path),slot,"ready");File f=SD.open(path,"r");uint8_t m=255;if(!f||f.size()!=1||f.read(&m,1)!=1)return -1;f.close();return m<=1?m:-1;}
static bool copyInternalFile(const char* source,const char* dest){
 if(SD.exists(dest))return false;File a=LittleFS.open(source,"r");if(!a)return false;size_t n=a.size();if(!n||n>MaxRecord+20)return false;File b=SD.open(dest,"w");if(!b)return false;uint8_t chunk[512],check[512];size_t left=n;while(left){size_t k=std::min(left,sizeof(chunk));if(a.read(chunk,k)!=k||b.write(chunk,k)!=k)return false;left-=k;}a.close();b.flush();b.close();a=LittleFS.open(source,"r");b=SD.open(dest,"r");if(!a||!b||b.size()!=n)return false;left=n;while(left){size_t k=std::min(left,sizeof(chunk));if(a.read(chunk,k)!=k||b.read(check,k)!=k||memcmp(chunk,check,k))return false;left-=k;}a.close();b.close();return true;
}
static bool exportExpedition(int slot,bool proc){
 if(activeSD||gameLoaded||slot<1||slot>4||!fsReady||!ensureSDDirs())return false;char dir[80],dest[128];snprintf(dir,sizeof(dir),"/HollowKeep/Saves/%d",slot);if(SD.exists(dir))return false;
 const char* paths[2]={proc?"/hk-endless-a.bin":"/hk-native-a.bin",proc?"/hk-endless-b.bin":"/hk-native-b.bin"};uint32_t q[2]={},m[2][4]={};bool valid[2];for(int i=0;i<2;i++)valid[i]=readRecord(paths[i],workspace().probeState,workspace().probeGame,q[i],proc?m[i]:nullptr);if(!valid[0]&&!valid[1])return false;int best=valid[0]&&(!valid[1]||(int32_t)(q[0]-q[1])>0)?0:1;if(proc&&!archivesValid(m[best]))return false;if(!SD.mkdir(dir))return false;
 cardSlotPath(dest,sizeof(dest),slot,paths[best]);if(!copyInternalFile(paths[best],dest))return false;
 if(proc){
  // Copy only verified records owned by this seed, never unrelated files.
  for(uint32_t d=1;d<=m[best][2];d++)for(int i=0;i<2;i++){
   char source[64];uint32_t q;archivePath(source,m[best][0],d,i);
   if(readFloorFor(source,m[best][0],d,q)){cardSlotPath(dest,sizeof(dest),slot,source);if(!copyInternalFile(source,dest))return false;}
  }
 }
 // Verify the staged destination using the actual codecs before publishing.
 activeSD=slot;uint32_t verifyQ=0,verifyMeta[4]={};
 bool verified=readRecord(paths[best],workspace().probeState,workspace().probeGame,verifyQ,proc?verifyMeta:nullptr)&&verifyQ==q[best];
 if(proc)verified=verified&&!memcmp(verifyMeta,m[best],sizeof(verifyMeta))&&archivesValid(verifyMeta);
 activeSD=0;if(!verified)return false;
 cardSlotPath(dest,sizeof(dest),slot,"ready");File f=SD.open(dest,"w");uint8_t mode=proc?1:0;if(!f||f.write(&mode,1)!=1)return false;f.flush();f.close();return cardSlotMode(slot)==mode;
}
static bool loadCardSlot(int slot){int mode=cardSlotMode(slot);if(mode<0||gameLoaded)return false;activeSD=slot;
 if(mode){uint32_t q[2]={},m[2][4]={};bool a=readRecord("/hk-endless-a.bin",workspace().probeState,workspace().probeGame,q[0],m[0]),b=readRecord("/hk-endless-b.bin",workspace().probeState,workspace().probeGame,q[1],m[1]);int best=a&&(!b||(int32_t)(q[0]-q[1])>0)?0:1;if((!a&&!b)||!archivesValid(m[best])){activeSD=0;return false;}}
 resetRuntime();runtime().engine.depth=mode?1:0;if(!loadState()){activeSD=0;resetRuntime();runtime().ui.go(CardMenu);return false;}gameLoaded=true;return true;}
static void cardAction(int req){
 if(req==10){mountSD();runtime().game.say(sdReady?"SD ready. Select an expedition slot.":"SD unavailable; internal saves unchanged.");return;}
 if(req>=20&&req<24){int slot=req-19;runtime().game.say(loadCardSlot(slot)?"SD expedition restored.":"No valid SD expedition in that slot.");return;}
 if(req==11||req==12){if(!ensureSDDirs()){runtime().game.say(sdReady?"SD directory setup failed; see serial.":"SD unavailable; use Mount / retry SD.");return;}for(int i=1;i<=4;i++){char dir[80];snprintf(dir,sizeof(dir),"/HollowKeep/Saves/%d",i);if(!SD.exists(dir)){bool ok=exportExpedition(i,req==12);runtime().game.say(ok?"Copied to SD slot %d.":"Copy failed. Internal save unchanged.",i);return;}}runtime().game.say("No free SD slots. Manage files on computer.");return;}
 if(req>=30&&req<34){char path[80];snprintf(path,sizeof(path),"/HollowKeep/Adventures/Dungeon%d.hkdraft",req-29);if(!ensureSDDirs()||SD.exists(path)){runtime().game.say("SD unavailable or archive already exists.");return;}runtime().game.say(writeDraft(path,true)?"Dungeon archived on SD.":"Archive write failed.");return;}
 if(req>=40&&req<44){char path[80];snprintf(path,sizeof(path),"/HollowKeep/Adventures/Dungeon%d.hkdraft",req-39);runtime().game.say(loadDraft(path,true)?"Dungeon loaded into workshop.":"Invalid or missing archive; draft unchanged.");return;}
}
