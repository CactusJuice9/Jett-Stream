#include "settings.h"
#include "config.h"
#include <Preferences.h>
#include <nvs.h>

Config cfg;
static Preferences prefs;

enum SType { S_INT, S_BOOL, S_STR };

struct Setting {
  const char* key;    // also the NVS key (max 15 chars)
  SType type;
  void* ptr;
  int defI;
  const char* defS;
  int minV, maxV;     // ints: range. strings: max length in maxV (0 = any)
  bool reboot;        // needs a reboot to take effect
  bool secret;        // never printed or sent to the web page
  const char* group;
  const char* help;
};

static const Setting TABLE[] = {
  {"m1Min",     S_INT,  &cfg.m1Min,     DEF_M_MIN,    nullptr, 0, 100, false, false, "Feel", "Lovense: motor 1 power % at the lowest level above 0"},
  {"m1Max",     S_INT,  &cfg.m1Max,     DEF_M_MAX,    nullptr, 0, 100, false, false, "Feel", "Lovense: motor 1 power % at full level"},
  {"m2Min",     S_INT,  &cfg.m2Min,     DEF_M_MIN,    nullptr, 0, 100, false, false, "Feel", "Lovense: motor 2 power % at the lowest level above 0"},
  {"m2Max",     S_INT,  &cfg.m2Max,     DEF_M_MAX,    nullptr, 0, 100, false, false, "Feel", "Lovense: motor 2 power % at full level"},
  {"m1Scale",   S_INT,  &cfg.m1Scale,   100,          nullptr, 0, 200, false, false, "Feel", "Lovense: multiply motor 1 levels by this %"},
  {"m1Offset",  S_INT,  &cfg.m1Offset,  0,            nullptr, -100, 100, false, false, "Feel", "Lovense: add this % to motor 1 levels above 0 (0 stays off)"},
  {"m2Scale",   S_INT,  &cfg.m2Scale,   100,          nullptr, 0, 200, false, false, "Feel", "Lovense: multiply motor 2 levels by this %"},
  {"m2Offset",  S_INT,  &cfg.m2Offset,  0,            nullptr, -100, 100, false, false, "Feel", "Lovense: add this % to motor 2 levels above 0 (0 stays off)"},
  {"kickMs",    S_INT,  &cfg.kickMs,    DEF_KICK_MS,  nullptr, 0, 500, false, false, "Feel", "Full power for this many ms when a motor starts from 0 (helps stiff motors), 0 = off"},
  {"swap",      S_BOOL, &cfg.swap,      0,            nullptr, 0, 1,   false, false, "Hardware", "1 = swap motor 1 and 2"},
  {"m1Pin",     S_INT,  &cfg.m1Pin,     DEF_M1_PIN,   nullptr, -1, 48, true,  false, "Hardware", "Motor 1 GPIO (Jett-Stream: 18), -1 = none"},
  {"m2Pin",     S_INT,  &cfg.m2Pin,     DEF_M2_PIN,   nullptr, -1, 48, true,  false, "Hardware", "Motor 2 GPIO (Jett-Stream: 19), -1 = none"},
  {"pwmFreq",   S_INT,  &cfg.pwmFreq,   DEF_PWM_FREQ, nullptr, 100, 40000, true, false, "Hardware", "PWM frequency, Hz"},
  {"ble",       S_BOOL, &cfg.ble,       1,            nullptr, 0, 1,   true,  false, "Sources", "Lovense Bluetooth on/off"},
  {"wifi",      S_BOOL, &cfg.wifi,      1,            nullptr, 0, 1,   true,  false, "Sources", "WiFi (TCode over UDP + web page) on/off"},
  {"source",    S_INT,  &cfg.source,    0,            nullptr, 0, 2,   false, false, "Sources", "Which input may drive the motors: 0 both (last command wins), 1 Lovense only, 2 TCode only"},
  {"switchPin", S_INT,  &cfg.switchPin, -1,           nullptr, -1, 39, true,  false, "Sources", "Optional source switch GPIO (switch to GND): closed = Lovense only, open = TCode only. -1 = none"},
  {"tcTimeout", S_INT,  &cfg.tcTimeout, 0,            nullptr, 0, 600000, false, false, "TCode", "Stop TCode-driven motors after this many ms without TCode, 0 = never"},
  {"toy",       S_INT,  &cfg.toy,       DEF_TOY,      nullptr, 0, 1,   true,  false, "Lovense", "Lovense toy to emulate: 0 Edge (2 motors), 1 Diamo (1 motor -> both motors)"},
  {"lvName",    S_STR,  &cfg.lvName,    0, DEF_LV_NAME, 0, 29, true,  false, "Lovense", "Bluetooth name shown in the Lovense app"},
  {"lvType",    S_STR,  &cfg.lvType,    0, "",          0, 4,  false, false, "Lovense", "Advanced: override the Lovense type code (empty = from toy: Edge P, Diamo R)"},
  {"lvFw",      S_STR,  &cfg.lvFw,      0, DEF_LV_FW,   0, 6,  false, false, "Lovense", "Firmware number reported to the app (high = no update prompt)"},
  {"lvId",      S_STR,  &cfg.lvId,      0, DEF_LV_ID,   0, 12, true,  false, "Lovense", "Toy ID (12 hex) reported to the app; \"-\" = chip MAC"},
  {"lvSvc",     S_STR,  &cfg.lvSvc,     0, DEF_LV_SVC,  0, 36, true,  false, "Lovense", "Lovense GATT service UUID"},
  {"ssid",      S_STR,  &cfg.ssid,      0, "",          0, 32, true,  false, "WiFi", "WiFi network name (empty = setup hotspot only)"},
  {"pass",      S_STR,  &cfg.pass,      0, "",          0, 64, true,  true,  "WiFi", "WiFi password"},
  {"hostname",  S_STR,  &cfg.hostname,  0, DEF_HOSTNAME,0, 31, true,  false, "WiFi", "Network name: http://<hostname>.local"},
  {"udpPort",   S_INT,  &cfg.udpPort,   DEF_UDP_PORT, nullptr, 1, 65535, true, false, "TCode", "TCode UDP port (MultiFunPlayer)"},
  {"apPass",    S_STR,  &cfg.apPass,    0, DEF_AP_PASS, 0, 64, true,  true,  "WiFi", "Setup hotspot password (8+ characters)"},
  {"debug",     S_INT,  &cfg.debug,     DEF_DEBUG,    nullptr, 0, 2,   false, false, "System", "Log level 0..2"},
  {"led",       S_INT,  &cfg.led,       DEF_LED_PIN,  nullptr, -1, 48, true,  false, "Hardware", "Status LED GPIO, -1 = none"},
};
static const size_t N = sizeof(TABLE) / sizeof(TABLE[0]);

static void loadOne(const Setting& s) {
  switch (s.type) {
    case S_INT:  *(int*)s.ptr = prefs.getInt(s.key, s.defI); break;
    case S_BOOL: *(bool*)s.ptr = prefs.getBool(s.key, s.defI != 0); break;
    case S_STR:  *(String*)s.ptr = prefs.getString(s.key, s.defS); break;
  }
}

static String valueOf(const Setting& s) {
  switch (s.type) {
    case S_INT:  return String(*(int*)s.ptr);
    case S_BOOL: return String(*(bool*)s.ptr ? 1 : 0);
    case S_STR:  return *(String*)s.ptr;
  }
  return "";
}

static String jsonEsc(const String& v) {
  String o;
  for (char c : v) {
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if ((uint8_t)c < 0x20) o += ' ';
    else o += c;
  }
  return o;
}

namespace Settings {

// Settings saved by the pre-release build (namespace "jettbridge") are moved over once,
// so a board that was already set up keeps its WiFi and motor settings.
static void migrateOld() {
  nvs_iterator_t it = nullptr;
  if (nvs_entry_find("nvs", "jettbridge", NVS_TYPE_ANY, &it) != ESP_OK) return;
  Preferences old;
  old.begin("jettbridge", false);
  int moved = 0;
  while (it) {
    nvs_entry_info_t e;
    nvs_entry_info(it, &e);
    if (!prefs.isKey(e.key)) {
      if (e.type == NVS_TYPE_I32) prefs.putInt(e.key, old.getInt(e.key));
      else if (e.type == NVS_TYPE_U8) prefs.putBool(e.key, old.getBool(e.key));
      else if (e.type == NVS_TYPE_STR) prefs.putString(e.key, old.getString(e.key));
      moved++;
    }
    if (nvs_entry_next(&it) != ESP_OK) break;
  }
  nvs_release_iterator(it);
  old.clear();
  old.end();
  Serial.printf("[SET] moved %d saved settings from the pre-release build\n", moved);
}

void begin() {
  prefs.begin("jettstream", false);
  migrateOld();
  for (size_t i = 0; i < N; i++) loadOne(TABLE[i]);
  if (cfg.toy != 1) cfg.toy = 0;     // values from older builds (e.g. the removed Domi) -> Edge
}

bool set(const String& key, const String& value, String& msg) {
  for (size_t i = 0; i < N; i++) {
    const Setting& s = TABLE[i];
    if (!key.equalsIgnoreCase(s.key)) continue;
    if (s.type == S_STR) {
      String v = value;
      if (v == "\"\"" || v == "-") v = "";   // allow clearing a string
      if (s.maxV && (int)v.length() > s.maxV) { msg = String("ERR ") + s.key + " is at most " + s.maxV + " characters"; return true; }
      *(String*)s.ptr = v;
      prefs.putString(s.key, v);
    } else {
      String t = value; t.trim();
      if (!t.length() || (!isdigit(t[0]) && t[0] != '-')) { msg = String("ERR ") + s.key + " needs a number"; return true; }
      long v = t.toInt();
      if (v < s.minV || v > s.maxV) { msg = String("ERR ") + s.key + " must be " + s.minV + ".." + s.maxV; return true; }
      if (s.type == S_INT) { *(int*)s.ptr = (int)v; prefs.putInt(s.key, (int)v); }
      else { *(bool*)s.ptr = v != 0; prefs.putBool(s.key, v != 0); }
    }
    msg = String("OK ") + s.key + " = " + (s.secret ? String("(hidden)") : valueOf(s)) +
          (s.reboot ? "  (takes effect after reboot)" : "");
    return true;
  }
  msg = "ERR unknown setting '" + key + "' (see !get)";
  return false;
}

void printAll() {
  Serial.println("---- settings (!set <key> <value>) ----");
  for (size_t i = 0; i < N; i++) {
    const Setting& s = TABLE[i];
    String v = s.secret ? (valueOf(s).length() ? "(set)" : "(empty)") : valueOf(s);
    Serial.printf("  %-10s = %-38s %s%s\n", s.key, v.c_str(), s.help, s.reboot ? " [reboot]" : "");
  }
}

void resetDefaults() {
  prefs.clear();
  for (size_t i = 0; i < N; i++) loadOne(TABLE[i]);
}

String json() {
  String o = "[";
  for (size_t i = 0; i < N; i++) {
    const Setting& s = TABLE[i];
    if (i) o += ",";
    o += "{\"key\":\"" + String(s.key) + "\",\"group\":\"" + s.group + "\",\"help\":\"" + jsonEsc(s.help) +
         "\",\"type\":\"" + (s.type == S_STR ? "str" : s.type == S_BOOL ? "bool" : "int") +
         "\",\"min\":" + s.minV + ",\"max\":" + s.maxV + ",\"reboot\":" + (s.reboot ? "true" : "false") +
         ",\"secret\":" + (s.secret ? "true" : "false") + ",\"value\":\"" +
         (s.secret ? String("") : jsonEsc(valueOf(s))) + "\"}";
  }
  return o + "]";
}

}  // namespace Settings
