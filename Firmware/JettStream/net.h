#pragma once
// WiFi (station, or a setup hotspot), http://<hostname>.local, TCode over UDP and the web page.
#include <Arduino.h>

namespace Net {
void begin();
void loop();
String status();       // one-line summary
}
