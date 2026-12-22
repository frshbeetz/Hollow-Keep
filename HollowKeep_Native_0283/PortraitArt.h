#pragma once
#include <initializer_list>
namespace hk {
constexpr int PortraitCount=32;
// 8 portraits per class; four masculine and four feminine. Geometry is outline-only.
template<class S> void adventurerPortrait(S& s,int x,int y,int w,int h,int id){
 if(id<1||id>PortraitCount)id=1;int role=(id-1)/8,v=(id-1)%8,k=v%4;bool female=v>=4;
 auto L=[&](int a,int b,int c,int d){s.line(x+a*w/100,y+b*h/120,x+c*w/100,y+d*h/120);};
 auto P=[&](std::initializer_list<int> pts){auto a=pts.begin();for(size_t i=2;i<pts.size();i+=2)L(a[i-2],a[i-1],a[i],a[i+1]);};
 int left=29+(female?2:0)+(k==2?2:0),right=100-left,jaw=female?8:5+(k==1?3:0);
 P({left,33,left,50,left+4,59,50-jaw,68,50+jaw,68,right-4,59,right,50,right,33});
 P({left+5,43,left+8,43});P({right-8,43,right-5,43});P({50,44,47,53,51,53});
 if(k==1)P({43,59,57,59});else P({43,59,50,61,57,59});
 P({40,65,40,77,20,85,12,116});P({60,65,60,77,80,85,88,116});P({40,77,50,87,60,77});
 if(role==0){ // armor and helmet styles
  if(k==0)P({left-4,34,left-4,18,39,8,61,8,right+4,18,right+4,34,left-4,34,50,34,50,9});
  else if(k==1)P({left-3,33,left-2,18,50,11,right+2,18,right+3,33,left-3,33});
  else P({left,33,left+2,19,44,13,63,16,right,33});
  P({20,85,29,94,24,116});P({80,85,71,94,76,116});P({39,91,61,91,61,116,39,116,39,91});L(50,91,50,116);
 }else if(role==1){ // temple vestments
  if(k<2)P({left,33,24,23,33,10,50,6,67,10,76,23,right,33});
  else P({left,33,left,17,50,10,right,17,right,33});
  P({20,85,50,102,80,85});L(50,90,50,112);L(44,99,56,99);P({30,91,30,116});P({70,91,70,116});
 }else if(role==2){ // wizard caps and staff
  if(k<2)P({14,34,86,34,66,24,51,3,43,19,34,24,14,34});
  else P({left,33,26,20,35,10,50,6,65,10,74,20,right,33});
  P({20,85,50,111,80,85});L(50,111,50,116);P({8,116,8,72,4,65,8,59,12,65,8,72});
 }else{ // leather and hoods
  if(k<2)P({left,33,50,16,right,33,right+8,56,75,72,50,81,25,72,left-8,56,left,33,24,22,50,6,76,22,right,33});
  else P({left,33,left-3,20,40,13,64,13,right+3,20,right,33});
  P({24,87,67,116});P({31,84,77,116});P({70,91,76,86,81,90,75,96,70,91});
 }
 if(female){if(k==0||k==2){P({left,35,left-4,51,left-5,68,left-1,78});P({right,35,right+4,51,right+5,68,right+1,78});}else if(k==1){P({left+1,35,left-3,57,left-1,72,left-5,81});P({right-1,35,right+3,57,right+1,72,right+5,81});}else {L(left,37,left-2,52);L(right,37,right+2,52);}}
 else if(k==0||k==2){P({left+5,55,40,68,50,role==2?84:75,60,68,right-5,55});}else if(k==1){P({42,56,50,54,58,56});}
 if(k==3){L(left+5,39,left+10,39);L(right-10,39,right-5,39);}
}
}
