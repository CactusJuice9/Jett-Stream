#pragma once
// Lovense toy emulation (default: Edge, 2 motors) - a BLE peripheral for the Lovense Remote app.
#include <Arduino.h>

namespace Lovense {
void begin();                  // call after NimBLEDevice::init()
void loop();
bool connected();
const char* toyName();         // "Edge" / "Diamo"
void disconnectApp();          // drop the app connection cleanly (before reboot / toy switch)
String typeCode();             // type letter reported in DeviceType
String toyId();                // ID reported in DeviceType
void inject(const String& cmds);   // feed commands as if from the app (console testing)
void printLog();               // recent app traffic (!lvlog)
}
