#include "tcode.h"
#include "motors.h"
#include "settings.h"
#include "config.h"

namespace TCode {

static uint32_t count = 0;
uint32_t commandCount() { return count; }

static void axis(const String& c) {
  char type = toupper(c[0]);
  int ch = c[1] - '0';
  if (type != 'V' || ch < 0 || ch > 1) return;        // only V0 / V1 drive anything

  // level digits = decimal fraction
  size_t i = 2;
  float val = 0, scale = 0.1f;
  bool any = false;
  while (i < c.length() && isdigit(c[i])) {
    val += (c[i] - '0') * scale;
    scale *= 0.1f;
    i++;
    any = true;
  }
  if (!any) return;

  uint32_t ramp = 0;
  if (i < c.length()) {
    char ext = toupper(c[i]);
    long n = c.substring(i + 1).toInt();
    if (ext == 'I' && n > 0) ramp = (uint32_t)n;
    else if (ext == 'S' && n > 0) {
      float delta = fabsf(val - Motors::level(ch));
      ramp = (uint32_t)(delta * 10000.0f / (float)n * 100.0f);
    }
  }
  count++;
  if (!Motors::set(ch, val, ramp, Motors::SRC_TCODE) && cfg.debug >= 1)
    Serial.println("[TCODE] ignored: TCode is locked out (source setting / switch)");
}

static void device(const String& c, ReplyFn reply) {
  String u = c;
  u.toUpperCase();
  if (u == "DSTOP") {
    Motors::stopSource(Motors::SRC_TCODE, "DSTOP");
    if (reply) reply("STOP\n");
  } else if (!reply) {
    return;
  } else if (u == "D0") {
    reply("Jett-Stream v" JETT_VERSION "\n");
  } else if (u == "D1") {
    reply("TCode v0.4\n");
  } else if (u == "D2") {
    reply("V0 0 9999 Vibe1\nV1 0 9999 Vibe2\n");
  }
}

void line(const String& text, ReplyFn reply) {
  Motors::noteActivity(Motors::SRC_TCODE);
  if (cfg.debug >= 2) Serial.printf("[TCODE] %s\n", text.c_str());
  int start = 0, n = text.length();
  while (start < n) {
    while (start < n && isspace((unsigned char)text[start])) start++;
    int end = start;
    while (end < n && !isspace((unsigned char)text[end])) end++;
    if (end > start) {
      String c = text.substring(start, end);
      char t = toupper(c[0]);
      if (c.length() >= 3 && (t == 'L' || t == 'R' || t == 'V' || t == 'A')) axis(c);
      else if (t == 'D') device(c, reply);
    }
    start = end;
  }
}

}  // namespace TCode
