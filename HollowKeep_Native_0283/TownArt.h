#pragma once
namespace hk {
// Row indices match Town's existing action table. Coordinates are in 400x300 pixels.
struct TownSpot {int x,y; const char* label; const char* hint;};
static constexpr TownSpot townSpots[]={
 {200,91,"The Keep","The old stairs lead into darkness."}, {76,159,"Inn","Warm beds await at the Weary Lantern."},
 {324,91,"Temple","A bell calls the faithful to prayer."}, {76,91,"Shop","Leather and lamp oil scent the air."},
 {76,227,"Lodgings","Your company and its belongings."}, {324,159,"Codex","Old books whisper of forgotten things."},
 {324,227,"Guild","Veterans gather beneath crossed swords."}, {200,227,"Town Gate","The road beyond Greyhaven awaits."}};
constexpr int TownCount=sizeof(townSpots)/sizeof(townSpots[0]);
inline int townNeighbor(int at,char key,bool keepEnabled){
 if(at<0||at>=TownCount)return keepEnabled?0:1; int best=at,score=100000;
 for(int i=0;i<TownCount;i++){if(i==at||(!i&&!keepEnabled))continue;int dx=townSpots[i].x-townSpots[at].x,dy=townSpots[i].y-townSpots[at].y;
 int along=key=='w'?-dy:key=='s'?dy:key=='l'?-dx:dx;int across=(key=='w'||key=='s')?dx:dy;
 if(along<=0)continue; if(across<0)across=-across;int v=along+across*4;if(v<score){score=v;best=i;}}
 return best;
}
// Tiny vector primitives: no framebuffer or heap allocation, all art scales to the panel.
template<class S> void townPath(S& s,int x,int y,const int* p,int n,int scale=1){for(int i=2;i<n;i+=2)s.line(x+p[i-2]*scale,y+p[i-1]*scale,x+p[i]*scale,y+p[i+1]*scale);}
template<class S> void townBox(S& s,int x,int y,int w,int h){s.line(x,y,x+w,y);s.line(x+w,y,x+w,y+h);s.line(x+w,y+h,x,y+h);s.line(x,y+h,x,y);}
template<class S> void townHouse(S& s,int x,int y,int kind){
 auto L=[&](int a,int b,int c,int d){s.line(x+a,y+b,x+c,y+d);};
 auto B=[&](int a,int b,int w,int h){townBox(s,x+a,y+b,w,h);};
 auto P=[&](const int* a,int n){townPath(s,x,y,a,n);};
 if(kind==0){const int p[]={-36,0,-36,-37,-30,-37,-30,-43,-24,-43,-24,-37,-18,-37,-18,-22,-10,-22,-10,-39,-5,-39,-5,-46,5,-46,5,-39,10,-39,10,-22,18,-22,18,-37,24,-37,24,-43,30,-43,30,-37,36,-37,36,0,-36,0};P(p,sizeof(p)/sizeof(int));L(-18,-22,-18,0);L(18,-22,18,0);B(-29,-29,5,10);B(24,-29,5,10);const int d[]={-7,0,-7,-10,0,-18,7,-10,7,0};P(d,10);return;}
 if(kind==2){const int p[]={-32,0,-32,-20,-39,-20,-17,-34,-10,-29,-10,-38,0,-48,10,-38,10,-29,17,-34,39,-20,32,-20,32,0,-32,0};P(p,sizeof(p)/sizeof(int));L(-10,-38,10,-38);B(-3,-33,6,10);L(-10,-20,-10,0);L(10,-20,10,0);const int d[]={-5,0,-5,-12,0,-17,5,-12,5,0};P(d,10);B(-25,-15,7,10);B(18,-15,7,10);return;}
 if(kind==7){const int p[]={-32,0,-32,-35,-39,-35,-39,-42,-22,-42,-22,-35,22,-35,22,-42,39,-42,39,-35,32,-35,32,0,14,0,14,-19,9,-27,0,-30,-9,-27,-14,-19,-14,0,-32,0};P(p,sizeof(p)/sizeof(int));L(-32,-35,-22,-35);L(22,-35,32,-35);B(-27,-25,7,10);B(20,-25,7,10);return;}
 if(kind==5){B(-34,-32,68,32);const int p[]={-40,-32,0,-46,40,-32};P(p,6);for(int a=-27;a<=27;a+=18){L(a,-29,a,0);L(a+4,-29,a+4,0);}B(-6,-17,12,17);return;}
 if(kind==4){const int p[]={-43,-21,-24,-39,-5,-21,-9,-21,-9,0,-39,0,-39,-21,-43,-21};P(p,16);const int q[]={0,-19,21,-34,42,-19,38,-19,38,0,4,0,4,-19,0,-19};P(q,16);B(-29,-14,9,14);B(14,-12,8,12);B(27,-13,7,7);return;}
 const int roof[]={-40,-25,0,-43,40,-25,34,-25,34,0,-34,0,-34,-25,-40,-25};P(roof,16);
 if(kind==3){L(-34,-25,34,-25);L(-34,-15,34,-15);for(int a=-34;a<34;a+=8)L(a,-25,a+4,-15);B(-27,-12,15,9);B(4,-12,14,12);B(25,-9,6,9);}
 else if(kind==1){L(-34,-25,34,-25);L(-34,-13,34,-13);B(-25,-22,9,6);B(15,-22,9,6);B(-6,-11,12,11);L(24,-36,24,-46);L(24,-46,30,-46);L(30,-46,30,-33);L(34,-23,44,-23);B(38,-23,8,12);L(40,-20,44,-20);}
 else {L(-34,-25,34,-25);L(-34,-25,-22,0);L(34,-25,22,0);B(-8,-18,16,18);L(-26,-22,-16,-12);L(-16,-22,-26,-12);L(16,-22,26,-12);L(26,-22,16,-12);L(0,-43,0,-48);}
}
template<class S> void townLandscape(S& s){
 const int left[]={121,107,145,111,161,122,175,130};townPath(s,0,0,left,8);
 const int right[]={279,107,255,111,239,122,225,130};townPath(s,0,0,right,8);
 const int bottom[]={181,155,161,168,145,177,125,180};townPath(s,0,0,bottom,8);
 const int bottomR[]={219,155,239,168,255,177,275,180};townPath(s,0,0,bottomR,8);
 const int fountain[]={180,139,187,132,213,132,220,139,220,145,213,152,187,152,180,145,180,139};townPath(s,0,0,fountain,18);s.line(200,139,200,120);s.line(200,120,191,128);s.line(200,120,209,128);s.line(191,128,187,138);s.line(209,128,213,138);
 for(int x: {145,255})for(int y: {66,209}){const int tree[]={0,-11,-8,-4,-7,3,0,6,7,3,8,-4,0,-11};townPath(s,x,y,tree,14);s.line(x,y+6,x,y+13);}
}
template<class S> void townPortrait(S& s,int x,int y,int kind){
 auto L=[&](int a,int b,int c,int d){s.line(x+a,y+b,x+c,y+d);};
 auto B=[&](int a,int b,int w,int h){townBox(s,x+a,y+b,w,h);};
 auto P=[&](const int* a,int n){townPath(s,x,y,a,n);};
 B(0,0,150,138);L(5,8,145,8);L(5,8,5,95);L(145,8,145,95);
 if(kind==1){B(11,16,33,62);L(11,46,44,46);for(int a=15;a<39;a+=10){B(a,31,7,12);L(a+7,33,a+9,33);L(a+9,33,a+9,39);L(a+9,39,a+7,39);B(a,59,6,15);}B(112,20,26,44);L(125,20,125,64);L(112,42,138,42);B(117,81,13,15);L(130,84,136,84);L(136,84,136,93);L(136,93,130,93);}
 else if(kind==2){const int arch[]={12,77,12,31,20,20,28,14,36,20,44,31,44,77};P(arch,14);L(28,29,28,62);L(20,40,36,40);B(111,70,27,24);L(117,70,117,53);L(132,70,132,53);const int candle[]={115,52,117,46,119,52,115,52};P(candle,8);const int candle2[]={130,52,132,46,134,52,130,52};P(candle2,8);}
 else if(kind==3){B(11,16,32,65);L(11,46,43,46);for(int a=16;a<=33;a+=9){B(a,30,6,13);L(a+1,27,a+5,27);B(a,60,7,15);}const int blade[]={118,62,118,24,123,16,128,24,128,62};P(blade,10);L(112,62,134,62);B(121,63,4,12);B(109,82,29,14);}
 else if(kind==7){B(10,16,34,61);for(int a=21;a<65;a+=15){B(14,a,26,11);L(17,a+4,36,a+4);}const int shield[]={111,19,138,19,138,46,132,56,124,61,116,56,111,46,111,19};P(shield,16);L(116,27,133,48);L(133,27,116,48);}
 else {B(10,16,34,65);B(110,16,30,65);for(int y1=32;y1<=78;y1+=23){L(10,y1,44,y1);L(110,y1,140,y1);for(int a=15;a<40;a+=6)L(a,y1-13,a,y1);for(int a=115;a<137;a+=6)L(a,y1-13,a,y1);}}
 const int head[]={-15,0,-15,-12,-9,-21,0,-24,10,-21,15,-12,15,0,11,9,0,15,-11,9,-15,0};townPath(s,x+76,y+45,head,sizeof(head)/sizeof(int));
 if(kind==6){L(67,43,69,43);L(83,43,85,43);}else{L(66,41,69,41);L(83,41,86,41);}L(76,43,73,50);L(73,50,78,50);L(69,54,83,54);
 const int body[]={-8,0,-8,8,-20,13,-28,36,28,36,20,13,8,8,8,0};townPath(s,x+76,y+60,body,16);L(68,68,76,78);L(84,68,76,78);L(76,78,76,96);
 if(kind==1){const int hair[]={61,35,65,29,70,33,76,26,82,31,90,34};P(hair,12);L(65,51,76,57);L(76,57,87,51);L(63,80,59,96);L(89,80,93,96);}
 if(kind==2){const int hood[]={59,35,62,24,76,12,90,24,93,35};P(hood,10);L(70,83,82,83);L(76,79,76,92);}
 if(kind==3){L(61,34,91,34);L(65,34,65,25);L(65,25,87,25);L(87,25,87,34);L(65,82,87,82);}
 if(kind==7){L(64,51,69,61);L(69,61,76,65);L(76,65,84,61);L(84,61,88,51);L(57,78,68,89);L(68,89,62,96);}
 if(kind==6){B(63,40,9,7);B(80,40,9,7);L(72,43,80,43);}
 B(5,97,140,36);L(5,105,145,105);for(int a=20;a<140;a+=25)L(a,106,a,133);
}
}
