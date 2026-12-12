#include "../HollowKeep_Native_022/UI.h"
#include <cassert>
#include <iostream>
using namespace hk;
int main(){Engine e;Game g(e);UI ui(g);
ui.go(Title);ui.build();ui.selected=3;ui.action('a');assert(ui.view==StorageMenu&&ui.storageRequest==1);ui.storageRequest=0;
ui.selected=2;ui.action('a');assert(ui.view==StorageConfirm&&!ui.storageRequest);ui.action('a');assert(ui.view==StorageMenu&&!ui.storageRequest);
ui.selected=2;ui.action('a');ui.selected=1;ui.action('a');assert(ui.storageRequest==3);
ui.go(Town);ui.selected=4;ui.action('a');assert(ui.view==CompanyMenu);ui.selected=1;ui.action('a');assert(ui.view==Party);ui.action('a');assert(ui.view==Ledger);ui.action('a');assert(ui.view==MemberMenu);ui.selected=2;ui.action('a');assert(ui.view==Jewelry);ui.action('b');assert(ui.view==MemberMenu);ui.selected=3;ui.action('a');assert(ui.view==Formation);ui.selected=1;ui.action('a');assert(ui.view==Party);
ui.go(Explore);g.g.town=0;ui.action('j');assert(ui.view==Journal);ui.selected=1;ui.action('a');assert(ui.view==CompanyMenu);
std::cout<<"Storage confirmation and basic controller routes passed\n";}
