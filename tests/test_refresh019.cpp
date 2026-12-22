#include "../HollowKeep_Native_0283/UI.h"
#include "../HollowKeep_Native_0283/RefreshPolicy.h"
#include <cassert>
#include <iostream>
using namespace hk;
int main(){
 Engine e;Game g(e);UI ui(g);
 assert(!needsFull(true,false,0,0,false,false,false));
 assert(needsFull(false,true,0,0,false,false,false));
 assert(needsFull(false,false,0,1,false,false,false));
 assert(needsFull(false,false,0,0,false,true,false));
 assert(!needsFull(false,false,0,0,true,false,false));
 assert(!needsFull(false,false,0,0,true,true,false));
 assert(needsFull(false,false,0,0,false,false,true));
 ui.go(Combat);ui.n=6;for(int i=0;i<6;i++)ui.rows[i].enabled=true;
 ui.gridMove('r');assert(ui.selected==1);ui.gridMove('s');assert(ui.selected==4);
 ui.gridMove('l');assert(ui.selected==3);ui.gridMove('w');assert(ui.selected==0);
 ui.rows[1].enabled=false;ui.gridMove('r');assert(ui.selected==2);
 ui.rows[5].enabled=false;ui.gridMove('s');assert(ui.selected==2);
 ui.rows[5].enabled=true;ui.gridMove('s');assert(ui.selected==5);
 auto a=selectionWindow(true,0,1);assert(a.y==191&&a.h==15);
 auto b=selectionWindow(true,1,4);assert(b.y==191&&b.h==30);
 auto c=selectionWindow(false,0,1);assert(c.y==38&&c.h==34);
 auto d=selectionWindow(false,8,9);assert(d.y==38&&d.h==197);
 ui.go(Title);ui.build();assert(ui.rows[4].id==3);ui.selected=4;ui.action('a');assert(ui.view==StorageMenu);ui.selected=4;ui.action('a');assert(ui.requestFull);ui.requestFull=false;
 ui.go(Explore);g.g.town=0;ui.action('j');assert(ui.view==Journal);ui.build();ui.selected=9;ui.action('a');assert(ui.requestFull);ui.requestFull=false;ui.selected=7;ui.action('a');assert(ui.requestSave);
 std::cout<<"Refresh policy, four-way grid navigation, disabled-cell skipping, selection windows, journal and town controls passed.\n";
}
