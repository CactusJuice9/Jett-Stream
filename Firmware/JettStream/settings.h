#pragma once
#include <Arduino.h>

struct Config {
  // motors
  int m1Pin, m2Pin;
  int m1Min, m1Max, m2Min, m2Max;
  int pwmFreq, kickMs;
  bool swap;
  int m1Scale, m2Scale, m1Offset, m2Offset;
  // sources
  bool ble, wifi;
  int tcTimeout;
  int source;      // 0 both, 1 Lovense only, 2 TCode only
  int switchPin;   // optional source switch, -1 = none
  // Lovense
  int toy;          // 0 Edge, 1 Diamo
  String lvName, lvType, lvFw, lvId, lvSvc;
  // network
  String ssid, pass, hostname, apPass;
  int udpPort;
  // system
  int debug, led;
};

extern Config cfg;

namespace Settings {
void begin();
// msg receives a human readable result ("OK ..." / "ERR ..."). Returns true if the key exists.
bool set(const String& key, const String& value, String& msg);
void printAll();
void resetDefaults();
String json();          // all settings as JSON for the web page (secrets masked)
}
