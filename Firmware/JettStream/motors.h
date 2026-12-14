#pragma once
// Two vibration motors driven by PWM (Jett-Stream: MX1616H H-bridge inputs).
// Every input (Lovense, TCode, console, web page) sets a level 0..1 per motor; the most recent
// command wins, unless a source lock (setting "source" or the optional switch) blocks one side.
#include <Arduino.h>

namespace Motors {

enum Src : uint8_t { SRC_NONE = 0, SRC_LOVENSE, SRC_TCODE, SRC_LOCAL };

void begin();
void loop();
// motor: 0 or 1. level 0..1. rampMs: reach the level linearly over this time (0 = now).
// Returns false if the source is locked out.
bool set(int motor, float level, uint32_t rampMs, Src src);
bool allowed(Src src);
void stopSource(Src src, const char* why);   // stop motors last driven by this source
void stopAll(const char* why);
void noteActivity(Src src);                  // a source sent something (for timeouts / LED)
uint32_t lastActivity(Src src);
float level(int motor);                      // current (ramped) input level 0..1
int powerPct(int motor);                     // actual output power % after scale/offset/min/max
Src owner(int motor);
const char* srcName(Src s);
int lockMode();                              // 0 both, 1 Lovense only, 2 TCode only
String status();

}  // namespace Motors
