#pragma once
namespace hk {
struct RefreshWindow {int x,y,w,h;};
inline bool needsFull(bool beforeTown,bool afterTown,int beforeFloor,int afterFloor,bool beforeCombat,bool afterCombat,bool manual){return manual||(!beforeTown&&afterTown)||beforeFloor!=afterFloor||(!beforeCombat&&afterCombat);}
inline RefreshWindow selectionWindow(bool combat,int previous,int current){
 if(combat){int lo=previous<current?previous:current,hi=previous>current?previous:current;return {0,191+(lo/3)*15,400,(hi/3-lo/3+1)*15};}
 int oldStart=previous>8?previous-8:0,newStart=current>8?current-8:0;
 if(oldStart!=newStart)return {0,38,400,197};
 int lo=previous<current?previous:current,hi=previous>current?previous:current;
 return {0,38+(lo-newStart)*17,400,(hi-lo+1)*17};
}
}
