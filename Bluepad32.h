#pragma once
#include <cstdint>
struct Controller{bool isConnected(){return true;}bool isGamepad(){return true;}uint16_t buttons(){return 0;}uint8_t dpad(){return 0;}uint8_t miscButtons(){return 0;}int axisX(){return 0;}int axisY(){return 0;}int brake(){return 0;}int throttle(){return 0;}};
using ControllerPtr=Controller*;
struct BP32Stub{void setup(void(*)(ControllerPtr),void(*)(ControllerPtr)){}void enableNewBluetoothConnections(bool){}void update(){}};
static BP32Stub BP32;
