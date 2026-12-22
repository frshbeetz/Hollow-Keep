#include "../HollowKeep_Native_0283/HollowKeep_Native_0283.ino"
#include <cassert>
#include <iostream>
int main(){
 assert(initializeGameMemory());
 auto baseline=memoryReport();
 assert(baseline.blocks==3);
 assert(baseline.gameBytes==sizeof(RuntimeObjects)+sizeof(StorageWorkspace)+sizeof(State));
 assert(initializeGameMemory());assert(memoryReport().gameBytes==baseline.gameBytes);
 struct Probe {int value=42;};
 MemoryOwner<Probe> p;testAllocationFailure()=true;assert(!p.init());assert(!p.ready());assert(memoryReport().failures==baseline.failures+1);assert(memoryReport().gameBytes==baseline.gameBytes);
 testAllocationFailure()=false;assert(p.init());assert(p.get().value==42);assert(memoryReport().blocks==4);p.reset();assert(memoryReport().blocks==3);
 fsReady=sdReady=SD.available=true;resetRuntime();gameLoaded=true;game.g.gold=1234;assert(saveState());returnTitle();
 for(int i=0;i<12;i++){assert(loadManaged(0,0));assert(game.g.gold==1234);assert(saveState());returnTitle();assert(memoryReport().gameBytes==baseline.gameBytes);assert(memoryReport().blocks==3);}
 ui.go(StorageMenu);ui.build();bool found=false;for(int i=0;i<ui.n;i++)if(ui.rows[i].id==9){ui.selected=i;found=true;break;}assert(found);action('a');assert(ui.view==MemoryStatus);action('a');action('x');action('b');assert(ui.view==StorageMenu);
 assert(memoryReport().gameBytes==baseline.gameBytes);
 std::cout<<"Memory ownership, idempotent init, simulated allocation failure, release accounting, 12 save/load cycles and diagnostics navigation passed; host workspace bytes="<<baseline.gameBytes<<"\n";
}
