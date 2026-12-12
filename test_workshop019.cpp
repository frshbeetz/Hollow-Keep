#include "../HollowKeep_Native_022/UI.h"
#include "../HollowKeep_Native_022/GameStorage.h"
#include <cassert>
#include <iostream>
using namespace hk;
int main(){Engine e; Game g(e); UI ui(g);ui.go(Title);ui.build();ui.selected=2;ui.action('a');assert(ui.view==Workshop);ui.action('a');assert(g.g.draft.validate());ui.selected=1;ui.action('a');assert(ui.view==DraftEdit);ui.action('a');assert(!g.g.draft.validate());ui.action('a');assert(g.g.draft.validate());ui.action('b');ui.selected=3;ui.action('a');assert(ui.view==DraftPlay);ui.action('b');uint8_t bytes[TotalSave];encodeGame(e,g,5,bytes);State state;GameData data;uint32_t seq;assert(decodeGame(bytes,sizeof(bytes),state,data,seq));assert(data.draft.validate()&&data.draft.seed==g.g.draft.seed);std::cout<<"Workshop generation, edits, validation, test walk and save passed\n";}
