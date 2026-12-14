// =====================================================================
//  Jett-Stream  (ESP32)
//  Two-motor vibrator controller (built for the Jett-Stream / Hot Octopuss Jett) that
//  listens to BOTH at the same time:
//    * the Lovense Remote app  - over Bluetooth, as a Lovense Edge (2 motors) or Diamo
//    * TCode (MultiFunPlayer)  - over WiFi (ws://tcode.local/ws, UDP tcode.local:8000) or USB serial
//  The most recent command wins; a setting or optional switch can lock out one side.
//
//  Author: CactusJuice. License: MIT (see LICENSE). See Firmware/README.md.
// =====================================================================
#include <NimBLEDevice.h>
#include <esp_partition.h>
#include <esp_ota_ops.h>
#include "config.h"
#include "settings.h"
#include "motors.h"
#include "lovense.h"
#include "tcode.h"
#include "net.h"
#include "serial_ota.h"

static String lineBuf;
static bool ledOn = false;

static void printHelp() {
  Serial.println(F(
    "\n==== Jett-Stream commands ====\n"
    "  !status              one-line state summary\n"
    "  !get                 list all settings\n"
    "  !set <key> <value>   change + save a setting (\"-\" clears text)\n"
    "  !defaults            factory-reset all settings\n"
    "  !m <1|2> <0-100>     run a motor at a level (test)\n"
    "  !stop                stop both motors\n"
    "  !lv <cmds>           inject Lovense commands as if from the app, e.g. !lv Vibrate1:10;\n"
    "  !lvlog               recent Lovense app commands/replies\n"
    "  !parts               flash partitions / whether serial update works\n"
    "  !reboot              restart\n"
    "  !ping                -> PONG (used by tools/jettstream.py)\n"
    "  !ota <size> <md5>    serial firmware update (used by tools/jettstream.py)\n"
    "  anything else        is treated as TCode, e.g.  V05  V1750I1000  DSTOP  D0\n"));
}

static void printStatus() {
  Serial.printf("STATUS v%s | %s | app=%s | tcode=%u cmds | %s | wifi=%s | heap=%u\n", JETT_VERSION, Lovense::toyName(),
                !cfg.ble ? "off" : Lovense::connected() ? "connected" : "advertising",
                (unsigned)TCode::commandCount(), Motors::status().c_str(), Net::status().c_str(),
                (unsigned)ESP.getFreeHeap());
}

static void printPartitions() {
  Serial.println("---- flash partitions ----");
  const esp_partition_t* run = esp_ota_get_running_partition();
  esp_partition_iterator_t it = esp_partition_find(ESP_PARTITION_TYPE_ANY, ESP_PARTITION_SUBTYPE_ANY, nullptr);
  while (it) {
    const esp_partition_t* p = esp_partition_get(it);
    Serial.printf("  %-10s type %d sub 0x%02x  @0x%06x  %7u bytes%s\n", p->label, p->type, p->subtype,
                  (unsigned)p->address, (unsigned)p->size, p == run ? "  <- running" : "");
    it = esp_partition_next(it);
  }
  esp_partition_iterator_release(it);
  Serial.println(esp_ota_get_next_update_partition(nullptr) ? "  serial/web update: supported"
                                                             : "  serial/web update: NOT possible (no OTA slot) - reflash once with esptool");
}

static void serialReply(const String& s) { Serial.print(s); }

static void handleLine(String line) {
  line.trim();
  if (!line.length()) return;
  if (line[0] != '!' && line != "help" && line != "?") { TCode::line(line, serialReply); return; }

  String cmd = line, arg = "";
  int sp = line.indexOf(' ');
  if (sp > 0) { cmd = line.substring(0, sp); arg = line.substring(sp + 1); arg.trim(); }

  if (cmd == "!help" || cmd == "help" || cmd == "?") printHelp();
  else if (cmd == "!ping") Serial.printf("PONG JETT %s\n", JETT_VERSION);
  else if (cmd == "!status") printStatus();
  else if (cmd == "!get") Settings::printAll();
  else if (cmd == "!set") {
    int s2 = arg.indexOf(' ');
    String k = s2 < 0 ? arg : arg.substring(0, s2);
    String v = s2 < 0 ? "" : arg.substring(s2 + 1);
    v.trim();
    String msg;
    Settings::set(k, v, msg);
    Serial.println(msg);
  }
  else if (cmd == "!defaults") { Settings::resetDefaults(); Serial.println("OK defaults restored (some need !reboot)"); }
  else if (cmd == "!m") {
    int s2 = arg.indexOf(' ');
    int motor = arg.substring(0, s2).toInt();
    int pct = s2 < 0 ? 0 : arg.substring(s2 + 1).toInt();
    if (motor < 1 || motor > 2) Serial.println("usage: !m <1|2> <0-100>");
    else { Motors::set(motor - 1, constrain(pct, 0, 100) / 100.0f, 0, Motors::SRC_LOCAL); Serial.println("OK " + Motors::status()); }
  }
  else if (cmd == "!stop") Motors::stopAll("console");
  else if (cmd == "!lv") Lovense::inject(arg);
  else if (cmd == "!lvlog") Lovense::printLog();
  else if (cmd == "!parts") printPartitions();
  else if (cmd == "!reboot") { Lovense::disconnectApp(); Serial.println("rebooting"); Serial.flush(); delay(100); ESP.restart(); }
  else if (cmd == "!ota") SerialOta::run(arg);
  else Serial.printf("unknown command '%s' - type !help\n", cmd.c_str());
}

static void consoleLoop() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (lineBuf.length()) { String l = lineBuf; lineBuf = ""; handleLine(l); }
      return;   // !ota consumes the binary stream itself, so return right after a command
    }
    if (lineBuf.length() < 300) lineBuf += c;
  }
}

static void ledLoop() {
  if (cfg.led < 0 || cfg.led == cfg.m1Pin || cfg.led == cfg.m2Pin) return;
  bool active = Motors::level(0) > 0 || Motors::level(1) > 0;
  bool linked = Lovense::connected() || (millis() - Motors::lastActivity(Motors::SRC_TCODE) < 3000 &&
                                         Motors::lastActivity(Motors::SRC_TCODE));
  bool want = active ? ((millis() / 100) & 1)          // fast flicker: motors running
              : linked ? true                          // solid: app connected / TCode streaming
              : ((millis() / 1000) & 1);               // slow blink: waiting
  if (want != ledOn) { ledOn = want; digitalWrite(cfg.led, want ? HIGH : LOW); }
}

void setup() {
  Serial.setRxBufferSize(8192);
  Serial.begin(115200);
  Settings::begin();
  Motors::begin();                       // motors off as early as possible
  delay(200);
  Serial.printf("\n\n=== Jett-Stream v%s ===  (type !help)\n", JETT_VERSION);

  if (cfg.led >= 0 && cfg.led != cfg.m1Pin && cfg.led != cfg.m2Pin) { pinMode(cfg.led, OUTPUT); digitalWrite(cfg.led, LOW); }

  if (cfg.ble) {
    NimBLEDevice::init(cfg.lvName.c_str());
    if (cfg.toy != 0) {
      // own Bluetooth address per toy (random static, derived from the chip ID), see config.h
      uint64_t chip = ESP.getEfuseMac();
      uint8_t a[6];
      for (int i = 0; i < 6; i++) a[i] = (uint8_t)(chip >> (8 * i));
      a[0] ^= (uint8_t)(0x5A + cfg.toy);
      a[5] |= 0xC0;                                   // random static address marker
      NimBLEDevice::setOwnAddrType(BLE_OWN_ADDR_RANDOM);
      if (!NimBLEDevice::setOwnAddr(a)) Serial.println("[LV] could not set the per-toy Bluetooth address");
    }
    NimBLEDevice::setMTU(247);
    NimBLEDevice::setPower(9);
    NimBLEDevice::setSecurityAuth(true, false, true);
    NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT);
    Lovense::begin();
  } else {
    Serial.println("[LV] Lovense Bluetooth disabled (setting ble = 0)");
  }
  Net::begin();
  printStatus();
}

void loop() {
  consoleLoop();
  if (cfg.ble) Lovense::loop();
  Net::loop();
  Motors::loop();
  ledLoop();

  static uint32_t lastStat = 0;
  if (cfg.debug >= 1 && millis() - lastStat > 30000) { lastStat = millis(); printStatus(); }
  delay(1);
}
