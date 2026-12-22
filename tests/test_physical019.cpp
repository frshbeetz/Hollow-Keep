#include "../HollowKeep_Native_0283/HollowKeep_Native_0283.ino"
#include <cassert>
#include <iostream>
int main(){
  assert(PhysicalMask==0x077F);
  const uint16_t masks[]={1,2,4,8,16,32,64,256,512,1024};
  const char cmds[]={'w','s','l','r','a','b','x','j','u','m'};
  for(unsigned i=0;i<10;i++){assert(physicalCommand(masks[i],true,false,false)==cmds[i]);assert(physicalCommand(masks[i],true,false,true)==(i<4?cmds[i]:0));}
  for(unsigned i=0;i<65536;i++){char c=physicalCommand(i,true,false,false);bool valid=false;for(auto m:masks)if(i==m)valid=true;assert(bool(c)==valid);}
  assert(physicalCommand(256,false,true,false)=='v');assert(physicalCommand(512,false,true,false)==0);assert(physicalCommand(256,true,false,false,true)==0);
  PhysicalGate gate;gate.reset(0,0);assert(!gate.sample(24,0));assert(!gate.armed);assert(!gate.sample(25,0));assert(gate.armed);
  assert(!gate.sample(30,1));assert(!gate.sample(35,0));assert(!gate.sample(40,1));assert(!gate.sample(64,1));assert(gate.sample(65,1)==1);assert(!gate.sample(200,1));
  assert(!gate.sample(210,0));assert(!gate.sample(235,0));assert(gate.armed);assert(!gate.sample(240,3));assert(gate.sample(265,3)==3);assert(!gate.sample(300,1));assert(!gate.sample(325,1));
  gate.reset(400,1);assert(!gate.sample(500,1));assert(!gate.sample(510,0));assert(!gate.sample(535,0));assert(gate.armed);assert(!gate.sample(540,16));gate.blockHeld();assert(!gate.sample(565,16));
  gate.reset(0xfffffff0u,0);assert(!gate.sample(10,0));assert(gate.armed);
  // Device detection and configuration use actual production register code.
  Wire.present=false;physical.begin();assert(!physical.ready);assert(Wire.sda==17&&Wire.scl==18&&Wire.frequency==100000);
  Wire.present=true;Wire.buttons(0);testMillis=3000;assert(!physical.poll(true));assert(!physical.ready);assert(!physical.poll(false));assert(physical.ready);
  assert(Wire.regs[0]==0x7f&&Wire.regs[1]==0x7f&&Wire.regs[0x0c]==0x7f&&Wire.regs[0x0d]==0x7f&&Wire.regs[0x14]==0&&Wire.regs[0x15]==0);
  // No Bluetooth required: queue one menu direction while display is busy.
  ui.go(Title);ui.build();int old=ui.selected;captureNav=true;testMillis=3030;duringBusy(nullptr);Wire.buttons(2);testMillis=3040;duringBusy(nullptr);testMillis=3065;duringBusy(nullptr);assert(navCount==1&&navQueue[0]=='s'&&navPhysical[0]);
  captureNav=false;loop();assert(navCount==0&&ui.selected!=old);
  // A held button during refresh is not delivered afterwards.
  Wire.buttons(0);testMillis=3100;duringBusy(nullptr);testMillis=3130;duringBusy(nullptr);Wire.buttons(16);testMillis=3140;duringBusy(nullptr);testMillis=3170;duringBusy(nullptr);assert(navCount==0);testMillis=3200;assert(!pollPhysical(false));
  // Movement while the exploration refresh is busy must never queue.
  Wire.buttons(0);testMillis=3210;duringBusy(nullptr);testMillis=3240;duringBusy(nullptr);ui.go(Explore);game.g.town=0;Wire.buttons(1);testMillis=3250;duringBusy(nullptr);testMillis=3280;duringBusy(nullptr);assert(!navCount);testMillis=3300;assert(!pollPhysical(false));
  // Connection failure clears only the failed source, then retry requires neutral.
  queueNav('w',true);queueNav('s',false);Wire.present=false;testMillis=3310;assert(!pollPhysical(true));assert(!physical.ready&&navCount==1&&!navPhysical[0]);discardNav(false);assert(!navCount);
  Wire.present=true;Wire.buttons(16);testMillis=6310;assert(!pollPhysical(false));assert(physical.ready);testMillis=6350;assert(!pollPhysical(false));Wire.buttons(0);testMillis=6360;assert(!pollPhysical(false));testMillis=6390;assert(!pollPhysical(false));Wire.buttons(16);testMillis=6400;assert(!pollPhysical(false));testMillis=6430;assert(pollPhysical(false)=='a');
  // Queue limit and independent source removal.
  for(int i=0;i<10;i++)queueNav('w',true);assert(navCount==8);discardNav(false);assert(navCount==8);discardNav(true);assert(navCount==0);
  std::cout<<"Physical controller mapping (65536 masks), debounce, held/chord suppression, wraparound, register configuration, optional detection, busy queue without Bluetooth, no busy dungeon actions, fault recovery and queue isolation passed.\n";
}
