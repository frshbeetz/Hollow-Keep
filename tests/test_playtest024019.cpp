#include "../HollowKeep_Native_0281/HollowKeep_Native_0281.ino"
#include <cassert>
#include <iostream>
int main(){
 fsReady=true; ui.go(Title); LittleFS.files["/hk-native-a.bin"]={1,2,3}; LittleFS.files["/hk-endless-a.bin"]={4,5,6}; auto original=LittleFS.files; scanSaves();
 expeditionAction(1);assert(!gameLoaded&&LittleFS.files==original);
 expeditionAction(3);assert(!gameLoaded&&LittleFS.files==original);
 expeditionAction(4);assert(!gameLoaded&&LittleFS.files==original);
 storageAction(4);assert(LittleFS.files==original);
 fsReady=false;expeditionAction(1);assert(!gameLoaded);storageAction(3);assert(fsReady&&LittleFS.files==original);expeditionAction(1);assert(!gameLoaded);
 SD.available=true;mountSD();assert(sdReady&&sdSPI.bus!=SPI.bus&&SD.lastHz==4000000); SD.maxHz=1000000;mountSD();assert(sdReady&&SD.lastHz==1000000);int attempts=SD.attempts;activeSD=1;mountSD();assert(sdReady&&SD.attempts==attempts);activeSD=0; SD.available=false;mountSD();assert(!sdReady);
 std::cout<<"Playtest guards: invalid legacy records preserved, reset locked, confirmed unmounted initialization, unmounted play refused, SD mount/retry passed.\n";
}
