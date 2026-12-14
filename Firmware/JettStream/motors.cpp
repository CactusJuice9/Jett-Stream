#include "motors.h"
#include "settings.h"

namespace Motors {

static const int RES_BITS = 10;
static const int DUTY_MAX = (1 << RES_BITS) - 1;

struct M {
  int pin = -1;
  float cur = 0, from = 0, to = 0;
  uint32_t t0 = 0, dur = 0;
  uint32_t kickUntil = 0;
  int duty = -1;
  Src owner = SRC_NONE;
};
static M m[2];
static uint32_t lastAct[4] = {0, 0, 0, 0};
static int lastLock = -1;

const char* srcName(Src s) {
  switch (s) {
    case SRC_LOVENSE: return "lovense";
    case SRC_TCODE:   return "tcode";
    case SRC_LOCAL:   return "local";
    default:          return "-";
  }
}

int lockMode() {
  if (cfg.switchPin >= 0) return digitalRead(cfg.switchPin) == LOW ? 1 : 2;
  return cfg.source;
}

bool allowed(Src s) {
  int lock = lockMode();
  if (s == SRC_LOCAL || lock == 0) return true;
  return (lock == 1 && s == SRC_LOVENSE) || (lock == 2 && s == SRC_TCODE);
}

static void writeDuty(M& x, int duty) {
  if (x.pin < 0 || duty == x.duty) return;
  x.duty = duty;
  ledcWrite(x.pin, duty);
}

static void output(int i, uint32_t now) {
  M& x = m[i];
  int mn = i == 0 ? cfg.m1Min : cfg.m2Min;
  int mx = i == 0 ? cfg.m1Max : cfg.m2Max;
  // TCode is passed through raw (0..1 -> 0..100 % power): MultiFunPlayer does range/scale/offset.
  // Everything else (Lovense, test sliders) is shaped: scale, then offset, then min..max power.
  float lvl = x.cur;
  if (x.owner == SRC_TCODE) {
    writeDuty(x, lvl > 0.0005f ? constrain((int)(lvl * DUTY_MAX + 0.5f), 1, DUTY_MAX) : 0);
    return;
  }
  if (lvl > 0.0005f) {
    int sc = i == 0 ? cfg.m1Scale : cfg.m2Scale, of = i == 0 ? cfg.m1Offset : cfg.m2Offset;
    lvl = constrain(lvl * sc / 100.0f + of / 100.0f, 0.0f, 1.0f);
  } else lvl = 0;
  int duty = 0;
  if (lvl > 0.0005f) {
    float pct = mn + (mx - mn) * lvl;
    if (x.kickUntil && (int32_t)(x.kickUntil - now) > 0) pct = 100;
    duty = (int)(pct / 100.0f * DUTY_MAX + 0.5f);
    if (duty < 1) duty = 1;
  }
  writeDuty(x, constrain(duty, 0, DUTY_MAX));
}

void begin() {
  for (int i = 0; i < 2; i++) {
    int pin = i == 0 ? cfg.m1Pin : cfg.m2Pin;
    if (cfg.swap) pin = i == 0 ? cfg.m2Pin : cfg.m1Pin;
    m[i].pin = pin;
    if (pin < 0) continue;
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);                  // motors off before PWM starts
    if (!ledcAttach(pin, cfg.pwmFreq, RES_BITS))
      Serial.printf("[MOTOR] ERROR: PWM on GPIO%d at %d Hz failed\n", pin, cfg.pwmFreq);
    ledcWrite(pin, 0);
    m[i].duty = 0;
  }
  if (cfg.switchPin >= 0) pinMode(cfg.switchPin, INPUT_PULLUP);
  lastLock = lockMode();
  Serial.printf("[MOTOR] motor1=GPIO%d motor2=GPIO%d  %d Hz  range m1 %d-%d%% m2 %d-%d%%\n", m[0].pin, m[1].pin,
                cfg.pwmFreq, cfg.m1Min, cfg.m1Max, cfg.m2Min, cfg.m2Max);
}

bool set(int i, float level, uint32_t rampMs, Src src) {
  if (i < 0 || i > 1) return false;
  if (!allowed(src)) return false;
  level = constrain(level, 0.0f, 1.0f);
  M& x = m[i];
  uint32_t now = millis();
  if (x.cur <= 0.0005f && level > 0 && cfg.kickMs > 0 && src != SRC_TCODE) x.kickUntil = now + cfg.kickMs;
  if (level <= 0) x.kickUntil = 0;
  x.from = x.cur;
  x.to = level;
  x.t0 = now;
  x.dur = rampMs;
  if (!rampMs) x.cur = level;
  x.owner = level > 0 ? src : SRC_NONE;
  noteActivity(src);
  output(i, now);
  return true;
}

void stopSource(Src src, const char* why) {
  bool any = false;
  for (int i = 0; i < 2; i++)
    if (m[i].owner == src && (m[i].cur > 0 || m[i].to > 0)) {
      m[i].cur = m[i].to = 0; m[i].dur = 0; m[i].owner = SRC_NONE; m[i].kickUntil = 0;
      output(i, millis());
      any = true;
    }
  if (any && cfg.debug >= 1) Serial.printf("[MOTOR] stopped %s motors: %s\n", srcName(src), why);
}

void stopAll(const char* why) {
  for (int i = 0; i < 2; i++) {
    m[i].cur = m[i].to = 0; m[i].dur = 0; m[i].owner = SRC_NONE; m[i].kickUntil = 0;
    output(i, millis());
  }
  if (cfg.debug >= 1) Serial.printf("[MOTOR] stop all: %s\n", why);
}

void noteActivity(Src src) { lastAct[src] = millis(); }
uint32_t lastActivity(Src src) { return lastAct[src]; }
int powerPct(int i) { return (i == 0 || i == 1) && m[i].duty > 0 ? (int)(m[i].duty * 100.0f / DUTY_MAX + 0.5f) : 0; }
float level(int i) { return (i == 0 || i == 1) ? m[i].cur : 0; }
Src owner(int i) { return (i == 0 || i == 1) ? m[i].owner : SRC_NONE; }

void loop() {
  uint32_t now = millis();
  // source lock changed (setting or switch flipped): stop whatever is now blocked
  int lock = lockMode();
  if (lock != lastLock) {
    lastLock = lock;
    Serial.printf("[MOTOR] source lock: %s\n", lock == 0 ? "both" : lock == 1 ? "Lovense only" : "TCode only");
    if (!allowed(SRC_LOVENSE)) stopSource(SRC_LOVENSE, "source locked out");
    if (!allowed(SRC_TCODE)) stopSource(SRC_TCODE, "source locked out");
  }
  // TCode silence timeout
  if (cfg.tcTimeout > 0 && now - lastAct[SRC_TCODE] > (uint32_t)cfg.tcTimeout) stopSource(SRC_TCODE, "TCode timeout");

  for (int i = 0; i < 2; i++) {
    M& x = m[i];
    if (x.dur) {
      uint32_t el = now - x.t0;
      if (el >= x.dur) { x.cur = x.to; x.dur = 0; }
      else x.cur = x.from + (x.to - x.from) * (float)el / (float)x.dur;
    }
    if (x.kickUntil && (int32_t)(x.kickUntil - now) <= 0) x.kickUntil = 0;
    output(i, now);
  }
}

String status() {
  char b[200];
  snprintf(b, sizeof(b), "m1=%d%% -> power %d%% (%s) m2=%d%% -> power %d%% (%s) lock=%s", (int)(m[0].cur * 100 + 0.5f),
           powerPct(0), srcName(m[0].owner), (int)(m[1].cur * 100 + 0.5f), powerPct(1), srcName(m[1].owner),
           lockMode() == 0 ? "both" : lockMode() == 1 ? "lovense" : "tcode");
  return b;
}

}  // namespace Motors
